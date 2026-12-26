// ps5-homebrew-ui - DualSense profiles, pointer motion, scrolling and tactile feedback.
// Copyright (C) 2026 BlackBearReloaded
// SPDX-License-Identifier: GPL-3.0-or-later

#include "core/dualsense.hpp"
#include <algorithm>
#include <cmath>
namespace hui
{
const std::array<ControllerProfile, 3> &controller_profiles()
{
    static const auto profiles = []
    {
        std::array<ControllerProfile, 3> a{{{"Standard", {}}, {"Precision", {}}, {"Quick", {}}}};
        auto &fine = a[1].settings;
        fine.sensitivity = .65f;
        fine.stick_deadzone = .23f;
        fine.repeat_delay_us = 450000;
        fine.repeat_interval_us = 165000;
        auto &fast = a[2].settings;
        fast.sensitivity = 1.35f;
        fast.stick_deadzone = .12f;
        fast.repeat_delay_us = 250000;
        fast.repeat_interval_us = 75000;
        return a;
    }();
    return profiles;
}
void PadPointer::update(const InputFrame &i, float dt, bool aim)
{
    if (i.focus_lost || i.intercepted || !i.connected)
        return;
    dt = std::clamp(dt, 0.f, .05f);
    if (i.finger.down)
    {
        x = i.finger.x;
        y = i.finger.y;
    }
    else if (aim && i.motion)
    {
        if (std::abs(i.yaw) > .035f)
            x -= i.yaw * gain * dt;
        if (std::abs(i.pitch) > .035f)
            y -= i.pitch * gain * dt;
    }
    else
    {
        x += i.stick2_x * dt;
        y += i.stick2_y * dt;
    }
    x = std::clamp(x, 0.f, 1.f);
    y = std::clamp(y, 0.f, 1.f);
}
float MomentumScroll::update(const InputFrame &i, float dt, bool reduced)
{
    if (!i.connected || i.intercepted || i.focus_lost ||
        (i.nav != Direction::none && !i.nav_from_stick))
    {
        reset();
        return 0;
    }
    dt = std::clamp(dt, 0.f, .05f);
    if (dt <= 0)
        return 0;
    if (i.scroll != 0 || i.finger.down)
    {
        float distance = i.scroll * 16;
        velocity_ = reduced ? 0.f : std::clamp(distance / dt, -32.f, 32.f);
        return distance;
    }
    float target = i.stick_y * std::abs(i.stick_y) * 24;
    velocity_ = reduced
                    ? target
                    : std::lerp(velocity_, target, 1 - std::exp(-(target == 0 ? 7.f : 12.f) * dt));
    if (std::abs(velocity_) < .01f)
        velocity_ = 0;
    return velocity_ * dt;
}
void PatternPlayer::play(Haptic pattern, float gain)
{
    if (pattern == Haptic::none || pattern < effect_)
        return;
    effect_ = pattern;
    gain_ = std::clamp(gain, 0.f, 1.f);
    elapsed_ = 0;
}
float PatternPlayer::tick(float dt)
{
    float t = elapsed_;
    elapsed_ += std::max(0.f, dt);
    switch (effect_)
    {
    case Haptic::detent:
        if (t < .025f)
            return .21f * gain_;
        break;
    case Haptic::boundary:
        if (t < .065f)
            return .36f * gain_;
        break;
    case Haptic::success:
        if (t < .16f)
            return (t < .045f ? .32f : t < .085f ? 0.f : .65f) * gain_;
        break;
    case Haptic::error:
        if (t < .24f)
            return (t < .09f || t > .14f ? .76f : 0.f) * gain_;
        break;
    default:
        break;
    }
    stop();
    return 0;
}
} // namespace hui
