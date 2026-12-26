// ps5-homebrew-ui - Controller-driven visual editor for Theme Lab.
// Copyright (C) 2026 BlackBearReloaded
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once
#include "app/concept.hpp"
#include "core/tween.hpp"
#include "ui/components/input_prompt.hpp"

namespace hui::concepts
{
class ThemeEditor
{
  public:
    void open(ui::ThemePack pack);
    void dismiss();
    bool active() const
    {
        return open_;
    }
    void update(app::Context &context, const InputFrame &input, float dt, app::Feedback &feedback);
    void draw(const app::Context &context, app::Frame &frame) const;

  private:
    void adjust(int direction);
    void apply(app::Context &context, app::Feedback &feedback);
    std::string value(int row) const;
    void play(ui::Feedback &feedback, audio::Cue cue) const;
    ui::ThemePack draft_, original_;
    ui::InputPrompt prompt_;
    tween::Bounce pulse_;
    std::string message_;
    int tab_ = 0, row_ = 0, color_ = 0, component_ = 0, state_ = 0;
    bool open_ = false, overwrite_ = false, discard_ = false, dirty_ = false;
    float time_ = 0;
};
} // namespace hui::concepts
