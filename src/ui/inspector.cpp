// ps5-homebrew-ui - Visual focus routes, layout warnings and frame statistics.
// Copyright (C) 2026 BlackBearReloaded
// SPDX-License-Identifier: GPL-3.0-or-later

#include "ui/inspector.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>

namespace hui::ui
{
using gfx::Color;
using gfx::Rect;
void Inspector::begin(std::string_view screen)
{
    boxes_.clear();
    links_.clear();
    unreachable = overflow = missing_glyphs = 0;
    focus_ = -1;
    owner(screen, false);
}
void Inspector::owner(std::string_view name, bool is_modal)
{
    input_owner = name;
    modal = is_modal;
}
void Inspector::control(Rect bounds, int id, bool focused, bool reachable)
{
    if (focused && id >= 0)
        focus_ = id;
    if (!reachable)
        ++unreachable;
    boxes_.push_back({bounds,
                      Color::rgb(!reachable ? 0xff486b
                                 : focused  ? 0xffec76
                                            : 0x4cf6ce),
                      id});
}
void Inspector::destination(Rect from, Rect to, int id)
{
    links_.push_back({from, to, id});
}
void Inspector::clip(Rect bounds)
{
    boxes_.push_back({bounds, Color::rgb(0xcc91ff), -1});
}
void Inspector::text_bounds(Rect r, Rect limit, unsigned missing)
{
    missing_glyphs += missing;
    const bool over = r.x < limit.x - 1 || r.y < limit.y - 1 || r.x + r.w > limit.x + limit.w + 1 ||
                      r.y + r.h > limit.y + limit.h + 1;
    if (over)
        ++overflow;
    if (over || missing)
        boxes_.push_back({r, Color::rgb(missing ? 0xff486b : 0xffaf56), -1});
}
void Inspector::geometry(const gfx::DrawList &list)
{
    for (const auto &i : list.instances())
    {
        const auto shape = static_cast<gfx::Shape>(static_cast<int>(i.params[3]));
        if (shape == gfx::Shape::glyph || shape == gfx::Shape::shadow || i.rect[2] < 28 ||
            i.rect[3] < 22)
            continue;
        boxes_.push_back(
            {{i.rect[0], i.rect[1], i.rect[2], i.rect[3]}, Color::rgb(0x6dbbff, 0.42f), -1});
    }
}
void Inspector::draw(gfx::DrawList &out, const Fonts &fonts, float ms, std::size_t draws,
                     std::size_t bytes, std::uint64_t cues, Haptic pattern,
                     const Feedback &feedback)
{
    const auto mint = Color::rgb(0x64ffcc), white = Color::rgb(0xf3f7ff),
               ink = Color::rgb(0x061122, 0.96f);
    for (const auto &b : boxes_)
    {
        out.bordered_rect(b.rect, 3, white.with_alpha(0), b.id < 0 ? 1.5f : 3.f, b.color);
        if (b.id >= 0)
        {
            out.rounded_rect({b.rect.x, b.rect.y, 72, 28}, 4, ink);
            text(out, fonts.mono, std::to_string(b.id), b.rect.x + 4, b.rect.y + 22, 20, b.color);
        }
    }
    for (const auto &l : links_)
    {
        const float x = l.to.cx(), y = l.to.cy();
        out.line(l.from.cx(), l.from.cy(), x, y, 4, mint);
        out.circle(x, y, 20, mint);
        text(out, fonts.mono, std::to_string(l.id), x, y + 7, 20, ink, gfx::Align::center);
    }
    const float x = left ? 88 : 1290;
    out.rounded_rect({x, 62, 548, 517}, 24, ink);
    const auto line = [&](int row, const std::string &s, Color color) {
        text(out, fonts.mono, fonts.mono.font->fit(s, 22, 492), x + 26, 108 + row * 38.f, 22,
             color);
    };
    line(0, "INSPECTOR   /   " + std::string(modal ? "MODAL" : "SCREEN"), mint);
    line(1, "Input    " + input_owner, white);
    line(2,
         "Focus    " + (focus_ < 0 ? std::string("n/a") : std::to_string(focus_)) +
             "   Unreachable " + std::to_string(unreachable),
         white);
    line(3,
         "Overflow " + std::to_string(overflow) + "   Missing glyphs " +
             std::to_string(missing_glyphs),
         white);
    char stats[96];
    std::snprintf(stats, sizeof(stats), "%zu draws    %.1f MiB textures", draws,
                  static_cast<double>(bytes) / 1048576.);
    line(4, stats, white);
    std::string active;
    for (std::size_t i = 0; i < audio::kCueCount; ++i)
        if (cues & (std::uint64_t{1} << i))
            active += std::string(audio::cue_name(static_cast<audio::Cue>(i))) + " ";
    line(5, "Sound    " + (active.empty() ? std::string("-") : active), white);
    constexpr const char *names[] = {"-", "detent", "boundary", "success", "error"};
    rumble_ = std::max(feedback.rumble_seconds, rumble_ - ms / 1000.f);
    line(6,
         std::string("Haptic   ") +
             (pattern != Haptic::none ? names[static_cast<int>(pattern)]
              : rumble_ > 0           ? "rumble"
                                      : "-") +
             (feedback.resistance > 0 ? "  R2" : ""),
         white);
    line(7, "Purple clips   Orange overflow", Color::rgb(0xd3b9ff));
    line(8, "Mint routes    Red warnings", mint);
    std::snprintf(stats, sizeof(stats), "Frame    %.2f ms     60 Hz target",
                  static_cast<double>(ms));
    line(9, stats, white);
    samples_[head_] = ms;
    head_ = (head_ + 1) % samples_.size();
    for (std::size_t i = 0; i < samples_.size(); ++i)
    {
        const float v = samples_[(head_ + i) % samples_.size()];
        const float h = std::clamp(v * 2.5f, 0.f, 86.f);
        if (h > 0)
            out.rounded_rect({x + 24 + 5 * static_cast<float>(i), 552 - h, 4, h}, 1,
                             v > 17 ? Color::rgb(0xff8a67) : mint);
    }
    out.line(x + 24, 510, x + 524, 510, 1, white);
}
} // namespace hui::ui
