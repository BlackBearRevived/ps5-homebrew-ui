// ps5-homebrew-ui - DualSense profiles, pointer motion, scrolling and tactile feedback.
// Copyright (C) 2026 BlackBearReloaded
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once
#include "core/input.hpp"

namespace hui
{
enum class Haptic
{
    none,
    detent,
    boundary,
    success,
    error
};
class PatternPlayer
{
  public:
    void play(Haptic pattern, float gain = 1);
    Haptic active() const
    {
        return effect_;
    }
    float tick(float dt);
    void stop()
    {
        effect_ = Haptic::none;
    }

  private:
    Haptic effect_ = Haptic::none;
    float elapsed_ = 0, gain_ = 0;
};

struct ControllerProfile
{
    const char *name;
    InputSettings settings;
};
const std::array<ControllerProfile, 3> &controller_profiles();

// Normalised cursor. Hold aim for motion, lift a finger to keep its last position.
struct PadPointer
{
    float x = .5f, y = .5f;
    float gain = .45f;
    void update(const InputFrame &, float dt, bool aim);
};
class MomentumScroll
{
  public:
    float update(const InputFrame &, float dt, bool reduced_motion = false);
    void reset()
    {
        velocity_ = 0;
    }

  private:
    float velocity_ = 0;
};
} // namespace hui
