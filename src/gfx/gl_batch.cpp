// ps5-homebrew-ui - OpenGL backend for the 2D draw list.
// Copyright (C) 2026 BlackBearReloaded
// SPDX-License-Identifier: GPL-3.0-or-later

#include "gfx/gl_batch.hpp"

#include "gfx/gl_program.hpp"
#include "platform/ps5/system.hpp"

#include <algorithm>
#include <cmath>
#include <string>

namespace hui::gfx
{

namespace
{

// Both pipelines use the same plane and mask coordinates. Preserve clip w
// so the rasterizer interpolates UVs and distance fields in perspective.
constexpr const char *kPlane = R"(
layout(location = 0) uniform vec4 u_viewport;
layout(location = 1) uniform vec2 u_surface;
layout(location = 9) uniform vec4 u_plane;
layout(location = 10) uniform vec3 u_pitch;
vec4 project_plane(vec2 pos)
{
    float w = 1.0;
    if (u_pitch.z > 0.0) {
        vec2 d = pos - u_plane.xy;
        float z = d.y * u_pitch.y;
        w += (d.x * u_plane.w - z * u_plane.z) * u_pitch.z;
        pos = u_plane.xy * w + vec2(d.x * u_plane.z + z * u_plane.w, d.y * u_pitch.x);
    }
    vec2 surface = pos * u_viewport.x + u_viewport.yz * w;
    vec2 ndc = surface / u_surface * 2.0 - w;
    return vec4(ndc.x, -ndc.y, 0.0, w);
}
)";

constexpr const char *kMask = R"(
layout(location = 11) uniform vec4 u_region;
layout(location = 12) uniform vec2 u_mask;
float coverage(vec2 p)
{
    if (u_mask.x < 0.5) return 1.0;
    if (u_mask.y <= 0.0 || any(lessThanEqual(u_region.zw,vec2(0)))) return 0.0;
    vec2 uv = (p - u_region.xy) / u_region.zw;
    vec2 d = p - u_region.xy - u_region.zw * 0.5;
    float edge = length(d) / length(u_region.zw * 0.5);
    if (u_mask.x > 2.5)
        edge *= 0.87 + 0.08 * sin(uv.x * 17.0 + uv.y * 5.0) + 0.05 * cos(uv.y * 21.0);
    else if (u_mask.x > 1.5) edge = uv.x;
    float aa = max(fwidth(edge), 0.00001);
    if (any(lessThan(uv,vec2(0))) || any(greaterThan(uv,vec2(1)))) return 0.0;
    return u_mask.y >= 1.0 ? 1.0 : clamp(0.5 + (u_mask.y-edge)/aa,0.0,1.0);
}
)";

constexpr const char *kVertex = R"(
layout(location = 0) in vec4 a_rect;
layout(location = 1) in vec4 a_top;
layout(location = 2) in vec4 a_bottom;
layout(location = 3) in vec4 a_border;
layout(location = 4) in vec4 a_params;
layout(location = 5) in vec4 a_extra;
out vec2 v_local;
out vec2 v_virtual;
out vec2 v_uv;
out float v_t;
flat out vec2 v_half;
flat out vec4 v_top;
flat out vec4 v_bottom;
flat out vec4 v_border;
flat out vec4 v_params;
flat out vec4 v_extra;
const vec2 kCorners[6] = vec2[6](vec2(0.0, 0.0), vec2(1.0, 0.0), vec2(0.0, 1.0),
                                 vec2(1.0, 0.0), vec2(1.0, 1.0), vec2(0.0, 1.0));
void main()
{
    vec2 corner = kCorners[gl_VertexID];
    int shape = int(a_params.w + 0.5);
    vec2 size = a_rect.zw;
    // Grow shapes by their softness plus one output pixel for anti-aliasing;
    // glyph and image quads map texels exactly and are not grown.
    float pad = (shape == 1 || shape == 3 || shape == 10) ? 0.0 : a_params.z + 1.0 / u_viewport.x;
    vec2 local = mix(vec2(-pad), size + vec2(pad), corner);
    vec2 centred = local - 0.5 * size;
    vec2 virt = a_rect.xy + local;
    // Rounded rectangles, shadows and triangles may turn about their centre: the quad
    // rotates, the distance field keeps working in the unrotated frame.
    bool box = shape == 0 || shape == 2 || shape == 5;
    if (box && a_extra.x != 0.0)
    {
        float c = cos(a_extra.x);
        float s = sin(a_extra.x);
        virt = a_rect.xy + 0.5 * size + vec2(c * centred.x - s * centred.y,
                                             s * centred.x + c * centred.y);
    }
    v_virtual = virt;
    v_local = centred;
    v_half = 0.5 * size;
    v_t = (shape == 0 && a_extra.y > 0.5) ? clamp(local.x / max(size.x, 1e-3), 0.0, 1.0)
                                          : clamp(local.y / max(size.y, 1e-3), 0.0, 1.0);
    vec2 uvCorner = corner;
    if (shape == 3) {
        int turns = int(a_params.y);
        if (turns == 1) uvCorner = vec2(corner.y, 1.0 - corner.x);
        if (turns == 2) uvCorner = 1.0 - corner;
        if (turns == 3) uvCorner = vec2(1.0 - corner.y, corner.x);
    }
    v_uv = mix(a_extra.xy, a_extra.zw, uvCorner);
    v_top = a_top;
    v_bottom = a_bottom;
    v_border = a_border;
    v_params = a_params;
    v_extra = a_extra;
    gl_Position = project_plane(virt);
}
)";

constexpr const char *kFragment = R"(
layout(location = 0) uniform vec4 u_viewport;
layout(location = 2) uniform sampler2D u_texture;
layout(location = 3) uniform sampler2D u_fonts[6];
in vec2 v_local;
in vec2 v_virtual;
in vec2 v_uv;
in float v_t;
flat in vec2 v_half;
flat in vec4 v_top;
flat in vec4 v_bottom;
flat in vec4 v_border;
flat in vec4 v_params;
flat in vec4 v_extra;
out vec4 frag_color;

float round_box(vec2 p, vec2 b, float r)
{
    vec2 q = abs(p) - b + r;
    return length(max(q, 0.0)) + min(max(q.x, q.y), 0.0) - r;
}

float triangle(vec2 p, vec2 p0, vec2 p1, vec2 p2)
{
    vec2 e0 = p1 - p0, e1 = p2 - p1, e2 = p0 - p2;
    vec2 v0 = p - p0, v1 = p - p1, v2 = p - p2;
    vec2 q0 = v0 - e0 * clamp(dot(v0, e0) / dot(e0, e0), 0.0, 1.0);
    vec2 q1 = v1 - e1 * clamp(dot(v1, e1) / dot(e1, e1), 0.0, 1.0);
    vec2 q2 = v2 - e2 * clamp(dot(v2, e2) / dot(e2, e2), 0.0, 1.0);
    float s = sign(e0.x * e2.y - e0.y * e2.x);
    vec2 d = min(min(vec2(dot(q0, q0), s * (v0.x * e0.y - v0.y * e0.x)),
                     vec2(dot(q1, q1), s * (v1.x * e1.y - v1.y * e1.x))),
                 vec2(dot(q2, q2), s * (v2.x * e2.y - v2.y * e2.x)));
    return -sqrt(d.x) * sign(d.y);
}

float star5(vec2 p, float r, float rf)
{
    const vec2 k1 = vec2(0.809016994375, -0.587785252292);
    const vec2 k2 = vec2(-k1.x, k1.y);
    p.x = abs(p.x);
    p -= 2.0 * max(dot(k1, p), 0.0) * k1;
    p -= 2.0 * max(dot(k2, p), 0.0) * k2;
    p.x = abs(p.x);
    p.y -= r;
    vec2 ba = rf * vec2(-k1.y, k1.x) - vec2(0.0, 1.0);
    float h = clamp(dot(p, ba) / dot(ba, ba), 0.0, r);
    return length(p - ba * h) * sign(p.y * ba.x - p.x * ba.y);
}

void main()
{
    float px = 1.0 / u_viewport.x; // virtual units per output pixel
    int shape = int(v_params.w + 0.5);
    vec4 fill = mix(v_top, v_bottom, v_t);
    vec4 color;
    if (shape == 0)
    {
        float radius = min(v_params.x, min(v_half.x, v_half.y));
        float d = round_box(v_local, v_half, radius);
        color = fill;
        if (v_params.y > 0.0)
        {
            float inner = clamp(0.5 - (d + v_params.y) / px, 0.0, 1.0);
            color = mix(v_border, fill, inner);
        }
        color.a *= clamp(0.5 - d / px, 0.0, 1.0);
    }
    else if (shape == 1)
    {
        // The font atlases stay bound to their own units; the slot picks one.
        int slot = int(v_params.z + 0.5);
        float sdf;
        if (slot == 1)
            sdf = texture(u_fonts[0], v_uv).r;
        else if (slot == 2)
            sdf = texture(u_fonts[1], v_uv).r;
        else if (slot == 3)
            sdf = texture(u_fonts[2], v_uv).r;
        else if (slot == 4)
            sdf = texture(u_fonts[3], v_uv).r;
        else if (slot == 5)
            sdf = texture(u_fonts[4], v_uv).r;
        else if (slot == 6)
            sdf = texture(u_fonts[5], v_uv).r;
        else
            sdf = texture(u_texture, v_uv).r;
        float distance = (sdf - 0.5) * 2.0 * v_params.x;
        color = vec4(fill.rgb, fill.a * clamp(distance / px + 0.5, 0.0, 1.0));
    }
    else if (shape == 2)
    {
        float radius = min(v_params.x, min(v_half.x, v_half.y));
        float d = round_box(v_local, v_half, radius);
        color = vec4(fill.rgb, fill.a * (1.0 - smoothstep(-v_params.z, v_params.z, d)));
    }
    else if (shape == 9)
    {
        vec2 p = v_local / max(v_half, vec2(0.01));
        float grain = fract(52.982 * fract(dot(floor(v_local),vec2(0.06711,0.00584)))) - 0.5;
        int finish = int(v_extra.x + 0.5);
        float sweep = p.x + 0.52*p.y + 0.8*sin(v_extra.y);
        color = fill;
        if (finish == 0) {
            float brush = fract(sin(floor(v_local.y)*1.7)*437.53);
            color.rgb *= 0.63 + 0.12*brush + 0.52*exp(-8.0*sweep*sweep);
            color.rgb += 0.22*exp(-60.0*sweep*sweep);
        } else if (finish == 1) {
            vec2 weave = sin(v_local*1.65);
            color.rgb *= 0.86 + 0.14*weave.x*weave.y + grain*0.12;
        } else if (finish == 2) {
            color.rgb *= 0.96 + grain*0.14 - 0.04*dot(p,p);
        } else if (finish == 3) {
            vec3 foil = 0.6 + 0.4*cos(vec3(0.0,2.1,4.2) + sweep*5.0 + p.y*p.y*2.0);
            color.rgb = mix(fill.rgb, foil, 0.65) + 0.24*exp(-18.0*sweep*sweep);
        } else {
            color.rgb += 0.18*(1.0-p.y);
            color.a *= 0.32 + 0.35*pow(clamp(abs(p.y),0.0,1.0),6.0);
        }
        float radius = min(v_params.x, min(v_half.x, v_half.y));
        color.a *= clamp(0.5 - round_box(v_local,v_half,radius)/px,0.0,1.0);
    }
    else if (shape == 3 || shape == 10)
    {
        vec2 uv = v_uv;
        if (shape == 10) {
            vec2 p = v_local / max(v_half, vec2(0.01));
            float t = v_border.y;
            float r = length(p);
            vec2 delta;
            if (v_border.x < 0.5)
                delta = p / max(0.08,r) * sin(32.0*r-5.0*t) * max(0.0,1.0-r);
            else if (v_border.x < 1.5)
                delta = vec2(sin(24.0*p.y+4.0*t+3.0*p.x),cos(p.x*9.0+t)*0.3)*(1.0-p.y*p.y);
            else {
                vec2 lens = p - 0.4*vec2(sin(t),cos(t));
                delta = -lens * 4.0 * (1.0-smoothstep(0.0,0.6,length(lens)));
            }
            uv = clamp(uv + delta*v_border.z*(v_extra.zw-v_extra.xy),
                       min(v_extra.xy,v_extra.zw),max(v_extra.xy,v_extra.zw));
        }
        color = texture(u_texture, uv) * fill;
        if (v_params.x > 0.0)
        {
            float radius = min(v_params.x, min(v_half.x, v_half.y));
            color.a *= clamp(0.5 - round_box(v_local, v_half, radius) / px, 0.0, 1.0);
        }
    }
    else if (shape == 4)
    {
        vec2 pa = v_virtual - v_extra.xy;
        vec2 ba = v_extra.zw - v_extra.xy;
        float h = clamp(dot(pa, ba) / max(dot(ba, ba), 1e-6), 0.0, 1.0);
        float d = length(pa - ba * h) - 0.5 * v_params.y;
        color = vec4(fill.rgb, fill.a * clamp(0.5 - d / px, 0.0, 1.0));
    }
    else if (shape == 8)
    {
        // Box with 45 degree corner cuts: the box distance, limited by the
        // diagonal plane through each corner.
        float cut = min(v_params.x, min(v_half.x, v_half.y));
        vec2 q = abs(v_local) - v_half;
        float box = length(max(q, 0.0)) + min(max(q.x, q.y), 0.0);
        float d = max(box, (q.x + q.y + cut) * 0.70710678);
        color = fill;
        if (v_params.y > 0.0)
        {
            float inner = clamp(0.5 - (d + v_params.y) / px, 0.0, 1.0);
            color = mix(v_border, fill, inner);
        }
        color.a *= clamp(0.5 - d / px, 0.0, 1.0);
    }
    else if (shape == 7)
    {
        // Ring sector, after Inigo Quilez's arc: turn the sector upright,
        // fold it on its axis, then measure to the ring or to its end.
        float rb = 0.5 * v_params.y;
        float ra = min(v_half.x, v_half.y) - rb;
        float half_sweep = 0.5 * v_extra.x;
        float mid = v_params.x + half_sweep;
        float cm = cos(mid);
        float sm = sin(mid);
        vec2 p = vec2(v_local.x, -v_local.y);
        p = vec2(abs(p.x * cm - p.y * sm), p.x * sm + p.y * cm);
        vec2 sc = vec2(sin(half_sweep), cos(half_sweep));
        float ring = abs(length(p) - ra);
        float d;
        if (v_extra.y > 0.5)
            d = max(ring - rb, p.x * sc.y - p.y * sc.x);
        else
            d = ((sc.y * p.x > sc.x * p.y) ? length(p - sc * ra) : ring) - rb;
        color = vec4(fill.rgb, fill.a * clamp(0.5 - d / px, 0.0, 1.0));
    }
    else if (shape == 6)
    {
        vec2 p = vec2(v_local.x, -v_local.y);
        float d = star5(p, min(v_half.x, v_half.y), 0.45);
        if (v_params.y > 0.0)
            d = abs(d + 0.5 * v_params.y) - 0.5 * v_params.y;
        color = vec4(fill.rgb, fill.a * clamp(0.5 - d / px, 0.0, 1.0));
    }
    else
    {
        float d = triangle(v_local, vec2(0.0, -v_half.y), vec2(-v_half.x, v_half.y),
                           vec2(v_half.x, v_half.y));
        if (v_params.y > 0.0)
            d = abs(d + 0.5 * v_params.y) - 0.5 * v_params.y;
        color = vec4(fill.rgb, fill.a * clamp(0.5 - d / px, 0.0, 1.0));
    }
    color.a *= coverage(v_virtual);
    if (color.a <= 0.0)
        discard;
    frag_color = color;
}
)";

constexpr const char *kMeshVertex = R"(
layout(location = 0) in vec2 a_position;
layout(location = 1) in vec4 a_color;
out vec4 v_color;
out vec2 v_virtual;
void main()
{
    gl_Position = project_plane(a_position);
    v_virtual = a_position;
    v_color = a_color;
}
)";

constexpr const char *kMeshFragment = R"(
in vec4 v_color;
in vec2 v_virtual;
out vec4 frag_color;
void main()
{
    frag_color = v_color;
    frag_color.a *= coverage(v_virtual);
}
)";

} // namespace

GlBatch::~GlBatch()
{
    release();
}

void GlBatch::release()
{
    if (buffer_ != 0)
        glDeleteBuffers(1, &buffer_);
    if (vao_ != 0)
        glDeleteVertexArrays(1, &vao_);
    if (program_ != 0)
        glDeleteProgram(program_);
    if (mesh_buffer_ != 0)
        glDeleteBuffers(1, &mesh_buffer_);
    if (mesh_vao_ != 0)
        glDeleteVertexArrays(1, &mesh_vao_);
    if (mesh_program_ != 0)
        glDeleteProgram(mesh_program_);
    if (font_count_ != 0)
        glDeleteTextures(static_cast<GLsizei>(font_count_), font_textures_);
    for (GLuint &texture : font_textures_)
        texture = 0;
    font_count_ = 0;
    buffer_ = vao_ = program_ = mesh_buffer_ = mesh_vao_ = mesh_program_ = 0;
    capacity_ = 0;
    mesh_capacity_ = 0;
}

bool GlBatch::init()
{
    auto build = [](const char *name, const char *vertex, const char *fragment)
    {
        return build_program(name, (std::string(kPlane) + vertex).c_str(),
                             (std::string(kMask) + fragment).c_str());
    };
    program_ = build("batch2d", kVertex, kFragment);
    mesh_program_ = build("mesh2d", kMeshVertex, kMeshFragment);
    if (program_ == 0 || mesh_program_ == 0)
        return false;
    glGenVertexArrays(1, &mesh_vao_);
    glGenBuffers(1, &mesh_buffer_);
    glBindVertexArray(mesh_vao_);
    glBindBuffer(GL_ARRAY_BUFFER, mesh_buffer_);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, sizeof(MeshVertex), nullptr);
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 4, GL_FLOAT, GL_FALSE, sizeof(MeshVertex),
                          reinterpret_cast<const void *>(static_cast<std::uintptr_t>(8)));
    glGenVertexArrays(1, &vao_);
    glGenBuffers(1, &buffer_);
    glBindVertexArray(vao_);
    glBindBuffer(GL_ARRAY_BUFFER, buffer_);
    constexpr GLsizei stride = sizeof(Instance);
    for (GLuint attribute = 0; attribute < 6; ++attribute)
    {
        glEnableVertexAttribArray(attribute);
        glVertexAttribPointer(
            attribute, 4, GL_FLOAT, GL_FALSE, stride,
            reinterpret_cast<const void *>(static_cast<std::uintptr_t>(attribute * 16)));
        glVertexAttribDivisor(attribute, 1);
    }
    glBindVertexArray(0);
    return true;
}

std::uint32_t GlBatch::create_font_texture(const Font &font)
{
    GLuint texture = 0;
    glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_2D, texture);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_R8, font.atlas_width(), font.atlas_height(), 0, GL_RED,
                 GL_UNSIGNED_BYTE, font.atlas().data());
    // One level only: mip chains leave ps5-opengl's batched fast path.
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAX_LEVEL, 0);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    if (font_count_ < kFontSlots)
    {
        font_textures_[font_count_] = texture;
        ++font_count_;
        return kFontHandleBase | font_count_;
    }
    return texture;
}

void GlBatch::sync_font_texture(std::uint32_t handle, const Font &font)
{
    int first = 0;
    int last = 0;
    if (handle == 0 || !font.take_changed_rows(&first, &last))
        return;
    GLuint texture = handle;
    if (is_font_handle(handle))
    {
        const std::uint32_t slot = (handle & 0xfu) - 1u;
        if (slot >= font_count_)
            return;
        texture = font_textures_[slot];
    }
    glBindTexture(GL_TEXTURE_2D, texture);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    const auto started = sys::monotonic_us();
    glTexSubImage2D(GL_TEXTURE_2D, 0, 0, first, font.atlas_width(), last - first, GL_RED,
                    GL_UNSIGNED_BYTE,
                    font.atlas().data() + static_cast<std::size_t>(first) * font.atlas_width());
    font_upload_us_ += sys::monotonic_us() - started;
}

std::uint32_t GlBatch::create_texture(int width, int height, const std::uint8_t *rgba)
{
    GLuint texture = 0;
    glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_2D, texture);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, rgba);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAX_LEVEL, 0);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    return texture;
}

void GlBatch::draw(const DrawList &list, const Viewport &viewport, int surface_width,
                   int surface_height)
{
    draw_calls_ = 0;
    const auto &instances = list.instances();
    const auto &mesh = list.mesh_vertices();
    if (instances.empty() && mesh.empty())
        return;
    // Orphan, then fill: re-specifying storage avoids waiting on the GPU's
    // reads of the previous frame (ps5-opengl drains on same-size reuse).
    if (!instances.empty())
    {
        glBindBuffer(GL_ARRAY_BUFFER, buffer_);
        capacity_ = std::max(capacity_, instances.size());
        glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(capacity_ * sizeof(Instance)),
                     nullptr, GL_STREAM_DRAW);
        glBufferSubData(GL_ARRAY_BUFFER, 0,
                        static_cast<GLsizeiptr>(instances.size() * sizeof(Instance)),
                        instances.data());
    }
    if (!mesh.empty())
    {
        glBindBuffer(GL_ARRAY_BUFFER, mesh_buffer_);
        mesh_capacity_ = std::max(mesh_capacity_, mesh.size());
        glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(mesh_capacity_ * sizeof(MeshVertex)),
                     nullptr, GL_STREAM_DRAW);
        glBufferSubData(GL_ARRAY_BUFFER, 0,
                        static_cast<GLsizeiptr>(mesh.size() * sizeof(MeshVertex)), mesh.data());
    }

    glViewport(0, 0, surface_width, surface_height);
    glEnable(GL_BLEND);
    glBlendFuncSeparate(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_CULL_FACE);
    for (GLuint program : {program_, mesh_program_})
    {
        glUseProgram(program);
        glUniform4f(0, viewport.scale, viewport.offset_x, viewport.offset_y, 0.0f);
        glUniform2f(1, static_cast<float>(surface_width), static_cast<float>(surface_height));
    }
    glUseProgram(program_);
    glUniform1i(2, 0);
    // Font atlases on units 1..4 for the whole frame; unit 0 changes per run.
    const GLint font_units[kFontSlots] = {1, 2, 3, 4, 5, 6};
    glUniform1iv(3, static_cast<GLsizei>(kFontSlots), font_units);
    for (std::uint32_t slot = 0; slot < font_count_; ++slot)
    {
        glActiveTexture(GL_TEXTURE1 + slot);
        glBindTexture(GL_TEXTURE_2D, font_textures_[slot]);
    }
    glActiveTexture(GL_TEXTURE0);

    GLuint bound_texture = 0;
    bool scissor = false;
    bool mesh_bound = false;
    std::size_t active[2] = {std::size_t(-1), std::size_t(-1)};
    glBindVertexArray(vao_);
    for (const Run &run : list.runs())
    {
        if (run.count == 0)
            continue;
        if (run.mesh != mesh_bound)
        {
            mesh_bound = run.mesh;
            glUseProgram(mesh_bound ? mesh_program_ : program_);
            glBindVertexArray(mesh_bound ? mesh_vao_ : vao_);
        }
        if (active[run.mesh] != run.effects)
        {
            active[run.mesh] = run.effects;
            const auto &e = list.effects(run.effects);
            glUniform4f(9, e.cx, e.cy, std::cos(e.yaw), std::sin(e.yaw));
            glUniform3f(10, std::cos(e.pitch), std::sin(e.pitch), e.inverse_distance);
            glUniform4f(11, e.mask.x, e.mask.y, e.mask.w, e.mask.h);
            glUniform2f(12, !e.masked ? 0.0f : 1.0f + static_cast<float>(e.reveal), e.progress);
        }
        if (run.texture != 0 && run.texture != bound_texture)
        {
            glBindTexture(GL_TEXTURE_2D, run.texture);
            bound_texture = run.texture;
        }
        if (run.clipped)
        {
            const float x0 = std::floor(run.clip.x * viewport.scale + viewport.offset_x);
            const float y0 = std::floor(run.clip.y * viewport.scale + viewport.offset_y);
            const float x1 =
                std::ceil((run.clip.x + run.clip.w) * viewport.scale + viewport.offset_x);
            const float y1 =
                std::ceil((run.clip.y + run.clip.h) * viewport.scale + viewport.offset_y);
            if (!scissor)
                glEnable(GL_SCISSOR_TEST);
            scissor = true;
            glScissor(static_cast<GLint>(x0), surface_height - static_cast<GLint>(y1),
                      static_cast<GLsizei>(std::max(0.0f, x1 - x0)),
                      static_cast<GLsizei>(std::max(0.0f, y1 - y0)));
        }
        else if (scissor)
        {
            glDisable(GL_SCISSOR_TEST);
            scissor = false;
        }
        if (run.mesh)
            glDrawArrays(GL_TRIANGLES, static_cast<GLint>(run.first),
                         static_cast<GLsizei>(run.count));
        else
            glDrawArraysInstancedBaseInstance(GL_TRIANGLES, 0, 6, static_cast<GLsizei>(run.count),
                                              run.first);
        ++draw_calls_;
    }
    if (scissor)
        glDisable(GL_SCISSOR_TEST);
    glBindVertexArray(0);
}

} // namespace hui::gfx
