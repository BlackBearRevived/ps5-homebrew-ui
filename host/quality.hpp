// ps5-homebrew-ui - Deterministic rendering and controller stress scenarios.
// Copyright (C) 2026 BlackBearReloaded
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "app/shell.hpp"
#include "gfx/renderer.hpp"
#include "gfx/artwork_upload.hpp"

#include <algorithm>
#include <vector>

namespace hui::host
{
// Use the showcase backend on a full-size image with a short final strip.
inline bool verify_artwork(gfx::GlBatch &batch)
{
    gfx::ArtworkCache::Pixels pixels{1920, 1080, {}};
    pixels.rgba.resize(1920 * 1080 * 4);
    for (std::size_t i = 0; i < pixels.rgba.size(); ++i)
        pixels.rgba[i] = static_cast<std::uint8_t>((i + i / 7680) % 251);
    GLuint texture = 0;
    constexpr int step = gfx::kArtworkStripBytes / (1920 * 4);
    for (int y = 0; y < pixels.height; y += step)
    {
        const auto next =
            gfx::upload_artwork_rows(batch, pixels, texture, y, std::min(step, pixels.height - y));
        if (!next)
        {
            if (texture)
                glDeleteTextures(1, &texture);
            return false;
        }
        texture = next;
    }
    std::vector<std::uint8_t> actual(pixels.rgba.size());
    glGetTexImage(GL_TEXTURE_2D, 0, GL_RGBA, GL_UNSIGNED_BYTE, actual.data());
    glDeleteTextures(1, &texture);
    return glGetError() == GL_NO_ERROR && actual == pixels.rgba;
}

inline bool card(gfx::Renderer &renderer, ui::FontRef face, bool locale, gfx::DrawList &list)
{
    using gfx::Color;
    list.rounded_rect({0, 0, 1920, 1080}, 0, Color::rgb(0x172038));
    list.bordered_rect({112, 70, 1696, 940}, 0, Color::rgb(0x101828), 8, Color::rgb(0x52e0cc));
    auto label = [&](std::string_view text, float y, float size, unsigned color)
    { list.text(*face.font, face.texture, text, 176, y, size, Color::rgb(color)); };
    if (locale)
    {
        label("Language and text fitting", 180, 54, 0x52e0cc);
        constexpr std::string_view rows[] = {
            "Benachrichtigungseinstellungen und Bildschirmdarstellungsoptionen",
            "إعدادات العرض وإمكانية الوصول", "表示設定とアクセシビリティ", "Mika 山田  /  لاعب 42"};
        float y = 340;
        for (auto row : rows)
        {
            for (std::size_t i = 0; i < row.size();)
                if (!face.font->has_glyph(gfx::next_codepoint(row, &i)))
                    return false;
            auto fitted = face.font->fit(row, 64, 1550);
            if (fitted.empty() || face.font->measure(fitted, 64) > 1551 ||
                (row == rows[0]) != (row != fitted))
                return false;
            label(fitted, y, 64, 0xffffff);
            y += 178;
        }
    }
    else
    {
        label("Display calibration", 200, 64, 0xffffff);
        label("The entire teal frame should survive 5% overscan on each edge.", 300, 40, 0xffffff);
        list.rounded_rect({900, 536, 120, 8}, 0, Color::rgb(0xffffff));
        list.rounded_rect({956, 480, 8, 120}, 0, Color::rgb(0xffffff));
    }
    renderer.batch().sync_font_texture(face.texture, *face.font);
    renderer.begin();
    renderer.draw(list);
    return true;
}

template <typename Render>
bool exercise(app::Shell &shell, gfx::Renderer &renderer, GLuint target, int width, int height,
              Render render)
{
    if (!verify_artwork(renderer.batch()) || !shell.preview("components", "acrylic"))
        return false;
    constexpr float dt = 1.0f / 60;
    InputFrame idle;
    idle.connected = true;
    for (int i = 0; i < 90; ++i)
        shell.update(idle, dt);
    render("accessible");

    InputTracker tracker;
    std::uint64_t time = 0;
    auto step = [&](PadSample pad)
    {
        auto input = tracker.update({&pad, 1}, time += 16667);
        shell.update(input, dt);
        return input;
    };
    const PadSample neutral{.connected = true};
    const PadSample held{.buttons = pad_bits::kDown | pad_bits::kCross, .connected = true};
    for (auto lost : {PadSample{}, PadSample{.buttons = pad_bits::kIntercepted, .connected = true}})
    {
        step(neutral);
        if (!step(lost).focus_lost)
            return false;
        if (!lost.connected)
            render("disconnected");
        for (int i = 0; i < 60; ++i)
        {
            auto resumed = step(held);
            if (resumed.nav != Direction::none || resumed.pressed || resumed.held)
                return false;
        }
        step(neutral);
        if (step({.buttons = pad_bits::kDown, .connected = true}).nav != Direction::down)
            return false;
        step(neutral);
    }
    // Five minutes of simulated input. Rehearse every frame between GPU samples.
    shell.preview_layout(false, false);
    for (int i = 0; i < 18000; ++i)
    {
        auto input = idle;
        if (i % 90 == 0)
            input.pressed = action_bit(Action::menu);
        else if (i % 180 == 45)
            input.pressed = action_bit(Action::jump_next);
        else if (i % 10 == 0)
            input.nav = (i / 90) % 2 ? Direction::up : Direction::down;
        shell.update(input, dt);
        if (i % 300 == 0)
        {
            shell.compose(renderer);
            renderer.present(target, width, height);
            if (!renderer.last_instances() || glGetError() != GL_NO_ERROR)
                return false;
        }
        else
            shell.rehearse();
    }
    render("soak");
    return true;
}
} // namespace hui::host
