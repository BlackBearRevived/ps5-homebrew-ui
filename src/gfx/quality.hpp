// ps5-homebrew-ui - Rendering budgets and adaptive glass.
// Copyright (C) 2026 BlackBearReloaded
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <cmath>
#include <cstdint>

namespace hui::gfx
{
enum class Quality : std::uint8_t
{
    gameplay,
    balanced,
    full
};

struct RenderBudget
{
    int blur_rounds;
    unsigned particles;
    bool displacement;
    bool materials;
};

constexpr RenderBudget budget(Quality quality)
{
    if (quality == Quality::gameplay)
        return {0, 0, false, false};
    if (quality == Quality::balanced)
        return {1, 64, false, true};
    return {2, 256, true, true};
}

// Feed measured work time (ms) once per frame. Use sustained pressure and
// slower recovery so one long upload cannot toggle the blur every frame.
class AdaptiveBlur
{
  public:
    int update(float ms, float target_ms, Quality ceiling = Quality::full)
    {
        const int limit = budget(ceiling).blur_rounds;
        if (rounds_ > limit)
            reset(ceiling);
        if (!(ms > 0 && target_ms > 0 && std::isfinite(ms) && std::isfinite(target_ms)))
            return rounds_;
        pressure_ = ms > target_ms * 1.03f ? pressure_ + 1 : 0;
        spare_ = ms < target_ms * 0.90f ? spare_ + 1 : 0;
        if (pressure_ >= 4 || spare_ >= 45)
        {
            if (pressure_ && rounds_ > 0)
                --rounds_;
            else if (spare_ && rounds_ < limit)
                ++rounds_;
            pressure_ = spare_ = 0;
        }
        return rounds_;
    }
    void reset(Quality quality = Quality::full)
    {
        rounds_ = budget(quality).blur_rounds;
        pressure_ = spare_ = 0;
    }

  private:
    int rounds_ = 2;
    int pressure_ = 0;
    int spare_ = 0;
};
} // namespace hui::gfx
