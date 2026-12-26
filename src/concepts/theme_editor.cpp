// ps5-homebrew-ui - Controller-driven visual editor for Theme Lab.
// Copyright (C) 2026 BlackBearReloaded
// SPDX-License-Identifier: GPL-3.0-or-later

#include "concepts/theme_editor.hpp"
#include "ui/glyphs.hpp"
#include "ui/widgets.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>

namespace hui::concepts
{
namespace
{
using gfx::Color;
using gfx::Rect;
constexpr const char *tabs[] = {"Palette", "Type", "Shape", "Effects", "Files"};
constexpr const char *rows[][5] = {
    {"Color", "Red", "Green", "Blue", "Opacity"},
    {"Heading", "Labels", "Text scale", "Tracking", "All caps"},
    {"Radius", "Card radius", "Focus width", "Focus gap"},
    {"Backdrop", "Sound set", "Spring", "Damping"},
    {"Rename / save as", "Import JSON", "Try Deep Ocean", "Reset edits", "Save and export"}};
constexpr int counts[] = {5, 5, 4, 4, 5};
constexpr const char *components[] = {"Button", "Field", "Slider", "Switch",  "Checkbox",
                                      "Radio",  "Chip",  "Tabs",   "List row"};
constexpr const char *states[] = {"Default", "Focus", "Hover", "Disabled", "Error"};
constexpr auto files = 4;
std::string number(float v)
{
    char buffer[32];
    std::snprintf(buffer, sizeof(buffer), "%.2f", static_cast<double>(v));
    std::string s = buffer;
    if (s.ends_with(".00"))
        s.resize(s.size() - 3);
    return s;
}
int wrap(int i, int n)
{
    return (i + n) % n;
}
unsigned channel(float c)
{
    return static_cast<unsigned>(std::round(c * 255));
}
void preview(ui::Painter &paint, const ui::Theme &t, int component, int state, float pulse)
{
    ui::Look look{state == 1 ? 1.f : 0.f, pulse, state == 3};
    Rect box{1052, 513, 528, 90};
    if (component == 3 || component == 4 || component == 5)
        box = {1261, 519, 110, 68};
    if (state == 2)
        paint.halo(box, paint.control_radius(box), 24, t.accent.with_alpha(.65f));
    switch (component)
    {
    case 0:
        paint.button(box, "Continue", ui::ButtonKind::primary, look);
        break;
    case 1:
        paint.field(box, "Player one", state == 1, look);
        break;
    case 2:
        paint.slider(box, .65f, look);
        break;
    case 3:
        paint.toggle(box, 1, look);
        break;
    case 4:
        paint.checkbox(box, 1, look);
        break;
    case 5:
        paint.radio(box, 1, look);
        break;
    case 6:
        paint.chip(box, "Favorites", 1, look);
        break;
    case 7:
    {
        static constexpr const char *labels[] = {"Play", "Watch", "Read"};
        paint.tabs(box, labels, 1, look);
        break;
    }
    default:
        paint.row(box, "Audio", "Stereo", 0, look);
        break;
    }
    if (state == 4)
    {
        paint.stroke(box, paint.control_radius(box), 4, t.danger);
        paint.body("Check this selection", 1316, 655, 25, t.danger, gfx::Align::center);
    }
}
} // namespace
void ThemeEditor::open(ui::ThemePack pack)
{
    dismiss();
    draft_ = original_ = std::move(pack);
    open_ = true;
    tab_ = row_ = color_ = component_ = 0;
    state_ = 1;
    time_ = 0;
    dirty_ = overwrite_ = discard_ = false;
    message_.clear();
    pulse_.snap(0);
}
void ThemeEditor::dismiss()
{
    open_ = false;
    prompt_.dismiss();
}
void ThemeEditor::play(ui::Feedback &feedback, audio::Cue cue) const
{
    feedback.play(cue);
    feedback.cues.back().set = draft_.tokens.sounds;
}
void ThemeEditor::adjust(int direction)
{
    auto &t = draft_.tokens;
    auto step = [&](float &v, float by, float lo, float hi)
    { v = std::clamp(v + static_cast<float>(direction) * by, lo, hi); };
    switch (tab_)
    {
    case 0:
    {
        auto palette = ui::theme_palette();
        if (row_ == 0)
        {
            color_ = wrap(color_ + direction, static_cast<int>(palette.size()));
            return;
        }
        auto &c = t.*palette[color_].member;
        float *channels[] = {&c.r, &c.g, &c.b, &c.a};
        auto &v = *channels[row_ - 1];
        v = static_cast<float>(std::clamp(static_cast<int>(channel(v)) + direction, 0, 255)) / 255;
        break;
    }
    case 1:
        if (row_ < 2)
        {
            auto &role = row_ ? t.label : t.heading;
            role = static_cast<ui::FontRole>(wrap(static_cast<int>(role) + direction,
                                                  static_cast<int>(ui::font_names().size())));
        }
        else if (row_ == 2)
            step(t.text_scale, .05f, .8f, 1.25f);
        else if (row_ == 3)
            step(t.tracking, .25f, 0, 6);
        else
            t.caps = !t.caps;
        break;
    case 2:
        if (row_ == 0)
            step(t.radius, 1, 0, 100);
        if (row_ == 1)
            step(t.radius_card, 1, 0, 64);
        if (row_ == 2)
            step(t.focus_width, .5f, 1, 12);
        if (row_ == 3)
            step(t.focus_gap, .5f, 0, 18);
        break;
    case 3:
        if (row_ == 0)
        {
            auto names = ui::backdrop_names();
            int at = static_cast<int>(std::ranges::find(names, draft_.backdrop) - names.begin());
            ui::set_backdrop(draft_, names[wrap(at + direction, static_cast<int>(names.size()))]);
        }
        else if (row_ == 1)
            t.sounds = t.sounds == audio::SoundSet::glass ? audio::SoundSet::paper
                                                          : audio::SoundSet::glass;
        else if (row_ == 2)
            step(t.omega, 1, 4, 100);
        else
            step(t.damping, .05f, .35f, 1.5f);
        break;
    }
    dirty_ = true;
}
std::string ThemeEditor::value(int row) const
{
    const auto &t = draft_.tokens;
    if (tab_ == 0)
    {
        auto field = ui::theme_palette()[color_];
        if (!row)
            return field.label;
        auto c = t.*field.member;
        float channels[] = {c.r, c.g, c.b, c.a};
        return std::to_string(channel(channels[row - 1]));
    }
    if (tab_ == 1)
    {
        if (row < 2)
            return ui::font_names()[static_cast<unsigned>(row ? t.label : t.heading)];
        if (row == 2)
            return std::to_string(static_cast<int>(std::round(t.text_scale * 100))) + "%";
        if (row == 3)
            return number(t.tracking);
        return t.caps ? "On" : "Off";
    }
    if (tab_ == 2)
    {
        float values[] = {t.radius, t.radius_card, t.focus_width, t.focus_gap};
        return number(values[row]) + " px";
    }
    if (tab_ == 3)
    {
        if (row == 0)
            return draft_.backdrop;
        if (row == 1)
            return audio::sound_set_name(t.sounds);
        return number(row == 2 ? t.omega : t.damping);
    }
    return row == 4 ? "JSON + C++" : "";
}
void ThemeEditor::apply(app::Context &context, app::Feedback &feedback)
{
    if (context.touring)
        return;
    if (!overwrite_ && context.packs.find(draft_.id))
    {
        overwrite_ = true;
        message_ = "Press Save again to replace " + draft_.id;
        return;
    }
    overwrite_ = false;
    message_ = context.packs.save(draft_);
    if (!message_.empty())
    {
        play(feedback, audio::Cue::error);
        return;
    }
    context.settings.theme_id = draft_.id;
    context.settings_changed = true;
    play(feedback, audio::Cue::select);
    dismiss();
}
void ThemeEditor::update(app::Context &context, const InputFrame &in, float dt,
                         app::Feedback &feedback)
{
    time_ += dt;
    auto &t = draft_.tokens;
    if (context.settings.reduced_motion)
        pulse_.snap(0);
    else
        pulse_.update(dt, t.omega, t.damping);
    prompt_.update(dt);
    if (prompt_.is_open())
    {
        if (prompt_.handle(in, feedback) == ui::Event::activated)
        {
            auto candidate = draft_;
            candidate.name = prompt_.text();
            candidate.id = ui::theme_id(candidate.name);
            if (ui::theme_json(candidate).empty())
                message_ = "Choose another name";
            else
            {
                draft_ = std::move(candidate);
                dirty_ = true;
                message_ = "Export as " + draft_.id + ".json";
            }
        }
        return;
    }
    if (!in.pressed && in.nav == Direction::none)
        return;
    if (in.is_pressed(Action::back))
    {
        if (dirty_ && !discard_)
        {
            discard_ = true;
            overwrite_ = false;
            message_ = "Press Back again to discard edits";
            return;
        }
        play(feedback, audio::Cue::back);
        dismiss();
        return;
    }
    discard_ = false;
    message_.clear();
    const bool confirm = in.is_pressed(Action::confirm);
    if (in.is_pressed(Action::menu) || (confirm && tab_ == files && row_ == 4))
    {
        apply(context, feedback);
        return;
    }
    overwrite_ = false;
    if (in.is_pressed(Action::jump_prev) || in.is_pressed(Action::jump_next))
    {
        tab_ = wrap(tab_ + (in.is_pressed(Action::jump_next) ? 1 : -1), std::size(tabs));
        row_ = 0;
    }
    else if (in.is_pressed(Action::west))
        component_ = wrap(component_ + 1, std::size(components));
    else if (in.is_pressed(Action::north))
        state_ = wrap(state_ + 1, std::size(states));
    else if (in.nav == Direction::up || in.nav == Direction::down)
        row_ = wrap(row_ + (in.nav == Direction::down ? 1 : -1), counts[tab_]);
    else if (tab_ == files && confirm)
    {
        if (row_ == 0)
        {
            prompt_.set_title("Name your theme");
            prompt_.style.max_length = 28;
            prompt_.style.reduced_motion = context.settings.reduced_motion;
            prompt_.open(feedback, draft_.name);
            return;
        }
        if (row_ == 3)
        {
            draft_ = original_;
            dirty_ = false;
            message_ = "Original restored";
        }
        else
        {
            const std::string assets(
                context.artwork_root.substr(0, context.artwork_root.rfind('/')));
            const auto path = row_ == 1 ? context.theme_import : assets + "/themes/deep-ocean.json";
            message_ = ui::read_theme_pack(path, draft_);
            if (!message_.empty())
            {
                play(feedback, audio::Cue::error);
                return;
            }
            dirty_ = true;
            message_ = "Preview loaded. Save to install.";
        }
    }
    else if (tab_ != files && (confirm || in.nav == Direction::left || in.nav == Direction::right))
    {
        int direction = in.nav == Direction::left ? -1 : 1;
        if (tab_ == 0 && row_ > 0 && in.nav_repeat)
            direction *= 8;
        adjust(direction);
    }
    else
        return;
    pulse_.snap(1);
    pulse_.target = 0;
    play(feedback, tab_ == 3 && row_ == 1 ? audio::Cue::select : audio::Cue::focus);
}

void ThemeEditor::draw(const app::Context &ctx, app::Frame &frame) const
{
    const auto &f = ctx.fonts;
    auto t = ui::with_legibility(draft_.view(), ctx.settings);
    frame.backdrop = t.backdrop;
    frame.backdrop.time = ctx.settings.reduced_motion ? 0 : time_;
    frame.glass = t.style == ui::SurfaceStyle::glass && !t.solid_surfaces;
    auto &list = frame.overlay;
    const auto ink = Color::rgb(0xf5f6ff), muted = Color::rgb(0xb3bfd4),
               mint = Color::rgb(0x75f4d2);
    const auto panel = Color::rgb(0x101728, .97f), line = Color::rgb(0x33425b);
    const float scale = ctx.settings.large_text ? 1.12f : 1.f;
    auto text = [&](const ui::FontRef &face, std::string_view s, float x, float y, float size,
                    Color color, float width, gfx::Align align = gfx::Align::left)
    {
        float em = size * scale;
        ui::text(list, face, face.font->fit(s, em, width), x, y, em, color, align);
    };
    list.gradient_rect({0, 0, 1920, 250}, 0, Color::rgb(0x060e1d, .95f), Color::rgb(0x060e1d, 0));
    text(f.semibold, "THEME LAB    /    EDITOR", 96, 80, 20, mint, 580);
    text(f.display, draft_.name, 93, 153, 54, ink, 1000);
    text(f.regular, "Based on " + std::string(draft_.tokens.name), 1824, 106, 24, ink, 650,
         gfx::Align::right);
    text(f.mono, draft_.id + ".json", 1824, 149, 20, muted, 650, gfx::Align::right);
    const auto current = draft_.tokens.*ui::theme_palette()[color_].member;
    list.bordered_rect({96, 200, 636, 722}, 30, panel, 1, line);
    for (int i = 0; i < 5; ++i)
    {
        float x = 174 + 120.f * i;
        text(f.semibold, tabs[i], x, 265, 21, i == tab_ ? mint : muted, 115, gfx::Align::center);
        if (i == tab_)
            list.rounded_rect({x - 42, 285, 84, 4}, 2, mint);
    }
    list.line(126, 292, 702, 292, 1, line);
    for (int i = 0; i < counts[tab_]; ++i)
    {
        const bool selected = i == row_;
        float y = 320 + 87.f * i;
        if (selected)
            list.bordered_rect({122, y, 584, 74}, 16, Color::rgb(0x16353d), 2, mint);
        text(f.semibold, rows[tab_][i], 148, y + 46, 24, selected ? ink : muted,
             tab_ == files ? 329 : 245);
        text(f.regular, value(i), tab_ == files ? 680 : 643, y + 46, 24, selected ? mint : ink,
             tab_ == files ? 200 : 224, gfx::Align::right);
        if (tab_ != files)
        {
            for (float sign : {-1.f, 1.f})
            {
                const float cx = sign < 0 ? 412 : 675;
                for (float side : {-1.f, 1.f})
                    list.line(cx - sign * 4, y + 37 + side * 8, cx + sign * 4, y + 37, 2.5f,
                              selected ? mint : muted);
            }
        }
        if (tab_ == 0 && i > 0)
        {
            float v[] = {current.r, current.g, current.b, current.a};
            Color track[] = {Color::rgb(0xff8888), Color::rgb(0x8af1a2), Color::rgb(0x80adff), ink};
            list.rounded_rect({148, y + 58, 216, 4}, 2, line);
            if (v[i - 1] > 0)
                list.rounded_rect({148, y + 58, 216 * v[i - 1], 4}, 2, track[i - 1]);
        }
    }
    list.line(126, 769, 702, 769, 1, line);
    if (tab_ == 0)
    {
        list.rounded_rect({145, 801, 94, 84}, 16, Color::rgb(0x555f6b));
        list.rounded_rect({145, 801, 94, 84}, 16, current);
        text(f.mono, ui::color_hex(current), 267, 841, 28, ink, 404);
        text(f.regular, "Hold left or right for larger steps", 267, 875, 19, muted, 421);
    }
    else
    {
        const char *tips[] = {"", "Heading and label faces", "Control and panel geometry",
                              "Change a value to test the spring",
                              "Save installs the pack and writes both files"};
        text(f.semibold, tips[tab_], 146, 827, 22, mint, 540);
        std::string tip = tab_ == files
                              ? (row_ == 1 ? ctx.theme_import : "themes/" + draft_.id + ".json")
                          : tab_ == 3 ? "Sound changes play a sample"
                                      : "Preview includes accessibility settings";
        text(f.regular, tip, 146, 871, 21, muted, 545);
    }
    // Keep the tools legible even when the selected theme has poor contrast.
    list.bordered_rect({808, 200, 1016, 88}, 24, panel, 1, line);
    text(f.semibold, "LIVE PREVIEW", 847, 254, 19, mint, 240);
    text(f.semibold, components[component_], 1316, 254, 25, ink, 374, gfx::Align::center);
    text(f.semibold, states[state_], 1784, 254, 24, state_ == 4 ? Color::rgb(0xff9999) : mint, 237,
         gfx::Align::right);
    ui::Painter paint(list, f, t, frame.glass_texture);
    paint.panel({865, 347, 902, 365});
    paint.heading(paint.font(t.heading).font->fit("Sample heading", 37 * t.text_scale, 758), 1316,
                  431, 37 * t.text_scale, t.text, gfx::Align::center);
    paint.body("Your changes appear here", 1316, 476, 23 * t.text_scale, t.text,
               gfx::Align::center);
    auto hover = t;
    if (state_ == 2)
    {
        hover.primary = gfx::mix(t.primary, t.light, .2f);
        hover.surface_high = gfx::mix(t.surface_high, t.light, .18f);
    }
    ui::Painter sample(list, f, hover, frame.glass_texture);
    preview(sample, hover, component_, state_, tween::clamp01(pulse_.value));
    // A separate spring sample also shows overshoot on widgets without a press animation.
    if (tab_ == 3)
    {
        list.rounded_rect({1046, 676, 540, 18}, 9, panel);
        list.line(1426, 678, 1426, 692, 2, muted);
        list.circle(1426 - 350 * pulse_.value, 685, 7, mint);
    }
    list.bordered_rect({808, 767, 1016, 155}, 24, panel, 1, line);
    const auto surface = gfx::mix(t.page, t.surface, t.surface.a);
    float ratios[] = {ui::text_contrast(t.text, surface),
                      ui::text_contrast(t.on_primary, gfx::mix(surface, t.primary, t.primary.a)),
                      ui::text_contrast(t.focus, surface)};
    const char *labels[] = {"Body text", "Primary label", "Focus ring"};
    for (int i = 0; i < 3; ++i)
    {
        const float x = 853 + 322.f * i;
        bool low = ratios[i] < (i == 2 ? 3.f : 4.5f);
        text(f.semibold, labels[i], x, 822, 22, muted, 282);
        text(f.semibold, number(ratios[i]) + " : 1" + (low ? "   LOW" : ""), x, 878, 28,
             low ? Color::rgb(0xffad72) : mint, 289);
        if (i)
            list.line(x - 30, 804, x - 30, 886, 1, line);
    }
    list.rounded_rect({0, 957, 1920, 123}, 0, panel);
    if (!message_.empty())
        text(f.semibold, message_, 960, 1030, 27, ink, 1728, gfx::Align::center);
    else
    {
        const ui::Hint hints[] = {{ui::Button::l2, "Page", ui::Button::r2},
                                  {ui::Button::dpad, "Edit"},
                                  {ui::Button::confirm, "Select"},
                                  {ui::Button::square, "Component"},
                                  {ui::Button::triangle, "State"},
                                  {ui::Button::options, "Save"},
                                  {ui::Button::back, "Back"}};
        ui::HintLayout layout;
        layout.size = 36 * scale;
        layout.text_size = 23 * scale;
        layout.cy = 1015;
        float w = ui::measure_hints(f, hints, std::size(hints), layout);
        ui::draw_hints(list, f, ui::GlyphStyle::dark(ctx.settings.swap_confirm), hints,
                       std::size(hints), 960 - w / 2, false, layout);
    }
    if (prompt_.visible())
    {
        ui::Canvas canvas{list, f, frame.glass_texture, time_};
        prompt_.draw(canvas);
    }
}
} // namespace hui::concepts
