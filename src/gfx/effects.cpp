// ps5-homebrew-ui - Path tessellation and particle simulation.
// Copyright (C) 2026 BlackBearReloaded
// SPDX-License-Identifier: GPL-3.0-or-later

#include "gfx/effects.hpp"
#include "gfx/triangulate.hpp"
#include <algorithm>
#include <cmath>

namespace hui::gfx
{
void Path::move_to(float x, float y)
{
    contours_.push_back({{x, y}, {}, false});
}

void Path::line_to(float x, float y)
{
    if (contours_.empty() || contours_.back().closed)
        return move_to(x, y);
    auto &c = contours_.back();
    if (c.xy[c.xy.size() - 2] == x && c.xy.back() == y)
        return;
    c.indices.clear();
    c.xy.insert(c.xy.end(), {x, y});
}

void Path::quadratic_to(float cx, float cy, float x, float y)
{
    if (contours_.empty() || contours_.back().closed)
        return move_to(x, y);
    const auto &v = contours_.back().xy;
    cubic_to((v[v.size() - 2] + 2 * cx) / 3, (v.back() + 2 * cy) / 3, (x + 2 * cx) / 3,
             (y + 2 * cy) / 3, x, y);
}

void Path::cubic_to(float ax, float ay, float bx, float by, float x, float y)
{
    if (contours_.empty() || contours_.back().closed)
        return move_to(x, y);
    const auto &v = contours_.back().xy;
    const float sx = v[v.size() - 2], sy = v.back();
    // Bound linear interpolation error using the largest second difference.
    const float curvature = std::max(std::hypot(sx - 2 * ax + bx, sy - 2 * ay + by),
                                     std::hypot(ax - 2 * bx + x, ay - 2 * by + y));
    if (!std::isfinite(curvature))
        return;
    const int steps = static_cast<int>(std::clamp(std::ceil(std::sqrt(3 * curvature)), 1.f, 128.f));
    for (int i = 1; i <= steps; ++i)
    {
        const float t = static_cast<float>(i) / static_cast<float>(steps), u = 1 - t;
        line_to(u * u * u * sx + 3 * u * u * t * ax + 3 * u * t * t * bx + t * t * t * x,
                u * u * u * sy + 3 * u * u * t * ay + 3 * u * t * t * by + t * t * t * y);
    }
}

void Path::close()
{
    if (contours_.empty())
        return;
    auto &c = contours_.back();
    auto &v = c.xy;
    if (v.size() > 2 && v[0] == v[v.size() - 2] && v[1] == v.back())
    {
        v.resize(v.size() - 2);
        c.indices.clear();
    }
    c.closed = true;
}

void Path::fill(DrawList &list, Color color) const
{
    for (const auto &c : contours_)
    {
        if (c.xy.size() < 6)
            continue;
        if (c.indices.empty() &&
            !triangulate(c.xy.data(), static_cast<int>(c.xy.size() / 2), c.indices))
        {
            c.indices.clear();
            continue;
        }
        list.indexed_triangles(c.xy, c.indices, color);
    }
}

void Path::stroke(DrawList &list, float width, Color color) const
{
    if (width <= 0)
        return;
    for (const auto &c : contours_)
    {
        const auto &v = c.xy;
        for (std::size_t i = 2; i < v.size(); i += 2)
            list.line(v[i - 2], v[i - 1], v[i], v[i + 1], width, color);
        if (c.closed && v.size() > 4)
            list.line(v[v.size() - 2], v.back(), v[0], v[1], width, color);
    }
}

void ParticleEmitter::reset(std::uint32_t seed)
{
    count_ = 0;
    seed_ = seed;
    remainder_ = 0;
}
float ParticleEmitter::random()
{
    seed_ = seed_ * 1664525u + 1013904223u;
    return static_cast<float>(seed_ >> 8) / 16777216.f;
}
void ParticleEmitter::burst(float x, float y, unsigned count, Quality quality)
{
    if (!(style.lifetime > 0))
        return;
    while (count && count_ < budget(quality).particles)
    {
        const float a = style.angle + (random() - 0.5f) * style.spread;
        const float speed = style.speed * (0.5f + random() * 0.5f);
        particles_[count_++] = {x, y, speed * std::cos(a), speed * std::sin(a), 0};
        --count;
    }
}
void ParticleEmitter::update(float dt, float x, float y, Quality quality, bool reduced)
{
    const unsigned limit = budget(quality).particles;
    if (reduced || !limit || !(style.lifetime > 0))
        return reset(seed_);
    count_ = std::min(count_, limit);
    if (!(dt > 0) || !std::isfinite(dt))
        return;
    for (unsigned i = 0; i < count_;)
    {
        auto &p = particles_[i];
        p.age += dt;
        if (p.age >= style.lifetime)
        {
            p = particles_[--count_];
            continue;
        }
        p.x += dt * p.vx;
        p.y += dt * (p.vy + 0.5f * dt * style.gravity);
        p.vy += dt * style.gravity;
        ++i;
    }
    const float total =
        std::min(static_cast<float>(limit), remainder_ + dt * std::max(0.f, style.rate));
    const auto n = static_cast<unsigned>(total);
    remainder_ = total - static_cast<float>(n);
    burst(x, y, n, quality);
}
void ParticleEmitter::draw(DrawList &list) const
{
    if (!(style.lifetime > 0 && style.radius > 0))
        return;
    for (unsigned i = 0; i < std::min(count_, budget(list.quality).particles); ++i)
    {
        const auto &p = particles_[i];
        const float t = std::min(1.f, p.age / style.lifetime);
        list.circle(p.x, p.y, style.radius * (1 - 0.7f * t), mix(style.start, style.end, t));
    }
}
} // namespace hui::gfx
