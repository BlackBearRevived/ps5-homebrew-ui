// ps5-homebrew-ui - Interactive rendering samples for Cover Wheel.
// Copyright (C) 2026 BlackBearReloaded
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once
#include "app/concept.hpp"
#include "gfx/effects.hpp"
#include "ui/components/transition.hpp"

namespace hui::concepts
{
class RenderLab
{
  public:
    void open(int index);
    bool update(const app::Context &context, const InputFrame &input, float dt,
                app::Feedback &feedback);
    void draw(const app::Context &context, app::Frame &frame) const;

  private:
    bool reduced(const app::Context &context) const;
    void replay();
    gfx::Quality quality() const;
    int index_ = 0, row_ = 0;
    std::array<int, 6> values_{3, 1, 0, 1, 1, 3};
    float time_ = 0, reveal_ = 0;
    gfx::AdaptiveBlur blur_;
    int rounds_ = 2;
    ui::SharedElementGroup<2> group_;
    gfx::ParticleEmitter sparks_;
    gfx::Path emblem_;
};
} // namespace hui::concepts
