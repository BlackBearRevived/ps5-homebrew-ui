// ps5-homebrew-ui - Interactive rendering samples for Cover Wheel.
// Copyright (C) 2026 BlackBearReloaded
// SPDX-License-Identifier: GPL-3.0-or-later

#include "concepts/render_lab.hpp"
#include "ui/glyphs.hpp"
#include <algorithm>
#include <cmath>
#include <string>

namespace hui::concepts
{
namespace
{
using gfx::Color;
using gfx::Rect;
constexpr const char *labels[] = {"Material", "Distortion",  "Reveal",
                                  "Motion",   "Perspective", "Quality"};
constexpr const char *choices[][5] = {{"Metal", "Fabric", "Paper", "Holographic", "Translucent"},
                                      {"Off", "Ripple", "Heat", "Refraction"},
                                      {"Circle", "Wipe", "Organic"},
                                      {"Quick", "Standard", "Cinematic", "Reduced"},
                                      {"Flat", "Tilt", "Orbit"},
                                      {"Gameplay", "Balanced", "Full", "Adaptive"}};
constexpr int counts[] = {5, 4, 3, 4, 3, 4};
constexpr Rect panel{1120, 192, 704, 700};
} // namespace

gfx::Quality RenderLab::quality() const
{
    return static_cast<gfx::Quality>(std::min(values_[5], 2));
}

bool RenderLab::reduced(const app::Context &context) const
{
    return context.settings.reduced_motion || values_[3] == 3;
}

void RenderLab::open(int index)
{
    index_ = index;
    time_ = 0;
    group_.reset();
    group_.elements[0] = {{300, 243, 550, 550}, {244, 202, 662, 662}};
    group_.elements[1] = {{750, 693, 122, 122}, {822, 780, 122, 122}};
    blur_.reset(quality());
    rounds_ = gfx::budget(quality()).blur_rounds;
    sparks_.reset();
    sparks_.style.speed = 520;
    sparks_.style.gravity = 60;
    sparks_.style.lifetime = 1.25f;
    emblem_ = {};
    emblem_.move_to(0, -40);
    emblem_.cubic_to(4, -12, 12, -4, 40, 0);
    emblem_.quadratic_to(4, 4, 0, 40);
    emblem_.quadratic_to(-4, 4, -40, 0);
    emblem_.cubic_to(-12, -4, -4, -12, 0, -40);
    emblem_.close();
    replay();
}

void RenderLab::replay()
{
    reveal_ = 0;
    sparks_.burst(575, 518, 135, quality());
}

bool RenderLab::update(const app::Context &context, const InputFrame &input, float dt,
                       app::Feedback &feedback)
{
    if (input.is_pressed(Action::back))
    {
        feedback.play(audio::Cue::back);
        return false;
    }
    if (input.nav == Direction::up || input.nav == Direction::down)
    {
        row_ = (row_ + (input.nav == Direction::up ? 5 : 1)) % 6;
        feedback.play(audio::Cue::focus);
    }
    if (input.nav == Direction::left || input.nav == Direction::right)
    {
        const int n = counts[row_];
        values_[row_] = (values_[row_] + n + (input.nav == Direction::left ? -1 : 1)) % n;
        if (row_ == 2)
            replay();
        if (row_ == 5)
            blur_.reset(quality());
        feedback.play(audio::Cue::tab);
    }
    if (input.is_pressed(Action::jump_prev) || input.is_pressed(Action::jump_next))
    {
        const int n = static_cast<int>(context.catalog.size());
        index_ = (index_ + n + (input.is_pressed(Action::jump_next) ? 1 : -1)) % n;
        replay();
        feedback.play(audio::Cue::tab);
    }
    if (input.is_pressed(Action::confirm))
    {
        group_.set_expanded(!group_.expanded());
        sparks_.burst(575, 518, 160, quality());
        feedback.play(audio::Cue::open);
    }
    if (input.is_pressed(Action::north))
    {
        replay();
        feedback.play(audio::Cue::favorite_on);
    }
    const bool quiet = reduced(context);
    group_.preset = static_cast<ui::MotionPreset>(values_[3]);
    group_.update(dt, quiet);
    if (!quiet)
        time_ += dt;
    reveal_ = std::min(
        1.f, reveal_ + dt / (quiet ? 0.15f : 1.8f * ui::motion_timing(group_.preset).seconds));
    sparks_.update(dt, 575, 518, quality(), quiet);
    // Samples include the wait for vsync. A steady 60 Hz must qualify
    // for recovery, while a missed refresh should count as pressure.
    rounds_ = values_[5] == 3 ? blur_.update(context.telemetry.sample(0), 19.f)
                              : gfx::budget(quality()).blur_rounds;
    return true;
}

void RenderLab::draw(const app::Context &context, app::Frame &frame) const
{
    const auto &item = context.catalog[static_cast<std::size_t>(index_)];
    const auto &fonts = context.fonts;
    const auto white = Color::rgb(0xffffff);
    const auto ink = Color::rgb(0x0b1021);
    const auto accent = gfx::mix(item.accent, white, 0.42f);
    const bool quiet = reduced(context);
    const float clock = quiet ? 0 : time_;
    const bool large = context.settings.large_text;
    auto &scene = frame.scene;
    auto &list = frame.overlay;
    scene.quality = list.quality = quality();
    scene.gradient_rect({0, 0, 1920, 1080}, 0, gfx::mix(ink, item.mid, 0.36f), ink);
    scene.glow({324, 277, 500, 494}, 200, 390, item.accent.with_alpha(0.45f));
    if (rounds_ > 0)
    {
        scene.image(item.cover, {1160, 225, 620, 620}, gfx::kCanvasUv, white.with_alpha(0.54f), 48);
        frame.glass = true;
        frame.blur_rounds = rounds_;
        list.glass(frame.glass_texture, panel, 38, white);
    }
    list.rounded_rect(panel, 38, ink.with_alpha(0.84f));
    list.bordered_rect(panel, 38, white.with_alpha(0), 2, white.with_alpha(0.19f));
    ui::text(list, fonts.semibold, "COVER WHEEL    /    06", 100, 91, 19, accent, gfx::Align::left,
             3);
    ui::text(list, fonts.display, "Render Lab", 96, 163, 62, white);
    ui::text(list, fonts.semibold, item.title, 1820, 119, large ? 40 : 34, white,
             gfx::Align::right);
    const auto draw_pair = [&](Rect card, Rect seal)
    {
        const float yaw = values_[4] == 0 ? 0 : values_[4] == 1 ? -0.32f : 0.54f * std::sin(clock);
        scene.push_perspective(card, quiet ? 0 : yaw, quiet || !values_[4] ? 0 : 0.1f, 1350);
        scene.shadow(card, 38, 36, Color::rgb(0, 0.54f));
        scene.material(card, 38, accent, static_cast<gfx::Material>(values_[0]), clock);
        const Rect art = card.inset(27);
        if (quiet)
            scene.push_opacity(reveal_);
        else
            scene.push_mask(art, static_cast<gfx::Reveal>(values_[2]), reveal_);
        if (!quiet && values_[1])
            scene.displace(item.cover, art, gfx::kCanvasUv,
                           static_cast<gfx::Displacement>(values_[1] - 1), clock, 0.042f, 18);
        else
            scene.image(item.cover, art, gfx::kCanvasUv, white, 18);
        if (quiet)
            scene.pop_opacity();
        else
            scene.pop_effect();
        scene.circle(seal.cx(), seal.cy(), 61, ink);
        scene.ring(seal.cx(), seal.cy(), 56, 2, accent);
        scene.push_transform(1, 0, 0, seal.cx(), seal.cy());
        emblem_.fill(scene, accent);
        emblem_.stroke(scene, 2, white);
        scene.pop_transform();
        scene.pop_effect();
    };
    if (quiet)
    {
        scene.push_opacity(1 - group_.progress());
        draw_pair(group_.elements[0].source, group_.elements[1].source);
        scene.pop_opacity();
        scene.push_opacity(group_.progress());
        draw_pair(group_.elements[0].destination, group_.elements[1].destination);
        scene.pop_opacity();
    }
    else
        draw_pair(group_.bounds(0), group_.bounds(1));
    if (!quiet)
        sparks_.draw(scene);
    ui::text(list, fonts.semibold, "EFFECTS", 1166, 254, 21, accent, gfx::Align::left, 3);
    const std::string passes = std::to_string(rounds_ * 2) + " blur passes";
    ui::text(list, fonts.mono, passes, 1776, 254, large ? 26 : 21, white, gfx::Align::right);
    for (int i = 0; i < 6; ++i)
    {
        const float y = 283 + 84 * static_cast<float>(i);
        const bool focus = i == row_;
        const auto color = focus ? ink : white;
        if (focus)
            list.rounded_rect({1145, y, 654, 76}, 21, accent);
        ui::text(list, fonts.regular, labels[i], 1170, y + 49, large ? 32 : 27, color);
        ui::text(list, fonts.semibold, choices[i][values_[i]], 1744, y + 49, large ? 32 : 27, color,
                 gfx::Align::right);
        if (focus)
        {
            list.line(1765, y + 30, 1773, y + 38, 3, color);
            list.line(1773, y + 38, 1765, y + 46, 3, color);
        }
    }
    const char *note = quiet             ? "Reduced motion uses fades."
                       : values_[5] == 0 ? "Flat finish, no distortion or particles."
                       : values_[5] == 1 ? "Distortion off, up to 64 particles."
                       : values_[5] == 3 ? "Blur adapts to frame time."
                                         : "All effects available.";
    ui::text(list, fonts.regular, note, 1170, 848, large ? 27 : 23, accent);
    const ui::Hint hints[] = {{ui::Button::dpad, "Adjust"},
                              {ui::Button::l2, "Cover", ui::Button::r2},
                              {ui::Button::triangle, "Replay"},
                              {ui::Button::confirm, group_.expanded() ? "Shrink" : "Expand"},
                              {ui::Button::back, "Back"}};
    ui::draw_hints(list, fonts, ui::GlyphStyle::dark(context.settings.swap_confirm), hints, 5, 1824,
                   true);
}
} // namespace hui::concepts
