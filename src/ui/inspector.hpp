// ps5-homebrew-ui - Opt-in frame diagnostics for the UI kit.
// Copyright (C) 2026 BlackBearReloaded
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once
#include "ui/fonts.hpp"
#include "ui/feedback.hpp"
#include <array>
#include <string>

namespace hui::ui
{
class Inspector final : public gfx::DrawTrace
{
  public:
    void begin(std::string_view screen);
    void owner(std::string_view name, bool modal) override;
    void control(gfx::Rect bounds, int id, bool focused, bool reachable) override;
    void destination(gfx::Rect from, gfx::Rect to, int id) override;
    void text_bounds(gfx::Rect bounds, gfx::Rect clip, unsigned missing) override;
    void clip(gfx::Rect bounds) override;
    void geometry(const gfx::DrawList &list);
    void draw(gfx::DrawList &out, const Fonts &fonts, float ms, std::size_t draws,
              std::size_t texture_bytes, std::uint64_t cues, Haptic pattern,
              const Feedback &feedback);
    unsigned unreachable = 0, overflow = 0, missing_glyphs = 0;
    bool modal = false, left = false;
    std::string input_owner;

  private:
    struct Box
    {
        gfx::Rect rect;
        gfx::Color color;
        int id;
    };
    struct Link
    {
        gfx::Rect from, to;
        int id;
    };
    std::vector<Box> boxes_;
    std::vector<Link> links_;
    std::array<float, 100> samples_{};
    std::size_t head_ = 0;
    float rumble_ = 0;
    int focus_ = -1;
};
} // namespace hui::ui
