// ps5-homebrew-ui - The shell's frame composition (the part that needs the renderer).
// Copyright (C) 2026 BlackBearReloaded
// SPDX-License-Identifier: GPL-3.0-or-later

#include "app/shell.hpp"

#include "gfx/renderer.hpp"

namespace hui::app
{

namespace
{
// How far a design slides while it is switched in or out.
constexpr float kSlide = 90.0f;
} // namespace

void Shell::compose(gfx::Renderer &renderer)
{
    renderer.begin();
    if (concepts_.empty())
        return;
    Frame &now = frames_[0];
    if (transition_.running)
    {
        // The old design fades and slides away while the new one arrives
        // from the other side; their backdrops cross-fade underneath.
        const float t = transition_.progress();
        const float out = 1.0f - tween::smoothstep(t * 1.7f);
        const float in = tween::smoothstep((t - 0.2f) / 0.8f);
        const float slide = settings_.reduced_motion ? 0.0f : kSlide;
        const float move = tween::quint_out(t);
        const float direction = static_cast<float>(direction_);
        Frame &old = frames_[1];
        record(old, *concepts_[previous_], out, -direction * slide * move,
               settings_.reduced_motion ? 1.0f : 1.0f - 0.03f * move);
        record(now, *concepts_[current_], in, direction * slide * (1.0f - move),
               settings_.reduced_motion ? 1.0f : 0.97f + 0.03f * move);
        if (fonts_.regular.font)
            renderer.batch().sync_font_texture(fonts_.regular.texture, *fonts_.regular.font);
        renderer.backdrop(old.backdrop);
        renderer.backdrop(now.backdrop, tween::smoothstep(t));
        renderer.draw(old.scene);
        renderer.draw(old.overlay);
        renderer.draw(now.scene);
        if (now.glass)
            renderer.glass(now.blur_rounds);
        renderer.draw(now.overlay);
        renderer.backdrop(old.post, 1.0f - t);
        renderer.backdrop(now.post, t);
    }
    else
    {
        record(now, *concepts_[current_], 1.0f, 0.0f, 1.0f);
        if (fonts_.regular.font)
            renderer.batch().sync_font_texture(fonts_.regular.texture, *fonts_.regular.font);
        renderer.backdrop(now.backdrop);
        renderer.draw(now.scene);
        if (now.glass)
            renderer.glass(now.blur_rounds);
        renderer.draw(now.overlay);
        renderer.backdrop(now.post);
    }

    chrome_.clear();
    draw_chrome();
    if (inspecting_)
    {
        inspector_.geometry(now.scene);
        inspector_.geometry(now.overlay);
        if (info_open_)
            inspector_.owner("Design info", true);
        std::size_t bytes = context_.artwork ? context_.artwork->bytes() : 0;
        bytes +=
            context_.catalog.size() * demo::Catalog::kCoverSize * demo::Catalog::kCoverSize * 4;
        for (auto face : {fonts_.regular, fonts_.semibold, fonts_.display, fonts_.mono, fonts_.hand,
                          fonts_.pixel, fonts_.serif})
            if (face.font)
                bytes += face.font->atlas().size();
        inspector_.draw(chrome_, fonts_, telemetry_.sample(0), telemetry_.draw_calls, bytes,
                        telemetry_.active_cues, telemetry_.haptic, feedback_);
    }
    if (info_show_.value > 0.01f)
        renderer.glass(); // the info panel frosts whatever the design drew
    if (fonts_.regular.font)
        renderer.batch().sync_font_texture(fonts_.regular.texture, *fonts_.regular.font);
    renderer.draw(chrome_);
}

} // namespace hui::app
