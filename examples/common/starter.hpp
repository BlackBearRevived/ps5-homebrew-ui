// ps5-homebrew-ui - Shared desktop harness for standalone installed-package examples.
// Copyright (C) 2026 BlackBearReloaded
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once
#include "fonts.hpp"
#include "platform/ps5/system.hpp"
#include "ui/components/focus_group.hpp"
#include "ui/inspector.hpp"
#include "ui/navigator.hpp"
#include "desktop.hpp"
#include <cstdarg>

// Platform hooks for a single translation unit starter.
void hui::sys::log(const char *format, ...)
{
    va_list args;
    va_start(args, format);
    std::vfprintf(stderr, format, args);
    va_end(args);
    std::fputc('\n', stderr);
}
std::int64_t hui::sys::monotonic_us()
{
    return std::chrono::duration_cast<std::chrono::microseconds>(
               std::chrono::steady_clock::now().time_since_epoch())
        .count();
}

namespace starter
{
using namespace hui;
using namespace hui::ui;
using gfx::Color;
using gfx::Rect;

class Notice final : public hui::ui::Screen
{
    std::string message_;

  public:
    explicit Notice(std::string message) : message_(std::move(message))
    {
    }
    std::string_view name() const override
    {
        return "Notice";
    }
    bool handle(Navigator &nav, const InputFrame &input, Feedback &) override
    {
        if (input.is_pressed(Action::confirm))
            return nav.pop();
        return false;
    }
    void draw(Canvas &c) const override
    {
        c.list.rounded_rect({0, 0, 1920, 1080}, 0, Color::rgb(0x020715, 0.75f));
        c.list.rounded_rect({420, 400, 1080, 280}, 32, Color::rgb(0x20293e));
        text(c.list, c.fonts.semibold, message_, 960, 521, 36, Color::rgb(0xffffff),
             gfx::Align::center);
        text(c.list, c.fonts.regular, "Confirm or Back to close", 960, 605, 26,
             Color::rgb(0x8ce9d0), gfx::Align::center);
    }
};

class Menu : public hui::ui::Screen
{
  protected:
    const Theme theme = *find_theme("cinema");
    std::string title, caption, headline, detail;
    std::vector<std::string> rows;
    float progress = 0;
    FocusGroup group;
    static Rect cell(int i)
    {
        return {108, 296 + 94.f * i, 620, 78};
    }
    void set_rows(std::vector<std::string> labels)
    {
        rows = std::move(labels);
        group.clear();
        group.style.theme = theme;
        for (std::size_t i = 0; i < rows.size(); ++i)
            group.add({static_cast<int>(i), cell(static_cast<int>(i))});
    }
    virtual void activate(int index, Navigator &nav) = 0;
    virtual void tick(float)
    {
    }
    virtual void paint(Canvas &c) const
    {
        Painter p(c.list, c.fonts, theme);
        p.progress({862, 694, 840, 22}, std::clamp(progress, 0.f, 1.f));
    }

  public:
    Menu(std::string name, std::vector<std::string> items) : title(std::move(name))
    {
        set_rows(std::move(items));
    }
    std::string_view name() const override
    {
        return title;
    }
    int focus() const override
    {
        return group.focus();
    }
    void restore(int id) override
    {
        group.set_focus(id);
    }
    void update(float dt) override
    {
        group.update(dt);
        tick(dt);
    }
    bool handle(Navigator &nav, const InputFrame &input, Feedback &feedback) override
    {
        const Event event = group.handle(input, feedback);
        if (event == Event::activated && focus() >= 0)
            activate(focus(), nav);
        return event != Event::none && event != Event::cancelled;
    }
    void draw(Canvas &c) const override
    {
        auto &l = c.list;
        const auto white = Color::rgb(0xf3f6ff), mint = Color::rgb(0x7cf5cc);
        l.gradient_rect({0, 0, 1920, 1080}, 0, Color::rgb(0x14233e), Color::rgb(0x070e1b));
        text(l, c.fonts.semibold, caption, 110, 116, 23, mint, gfx::Align::left, 3);
        text(l, c.fonts.display, title, 108, 215, 68, white);
        for (std::size_t i = 0; i < rows.size(); ++i)
        {
            auto r = cell(static_cast<int>(i));
            const bool selected = focus() == static_cast<int>(i);
            l.rounded_rect(r, 18, selected ? mint : Color::rgb(0x20304a));
            text(l, c.fonts.semibold, c.fonts.semibold.font->fit(rows[i], 30, 550), r.x + 28,
                 r.y + 50, 30, selected ? Color::rgb(0x08132a) : white);
        }
        group.draw(c);
        l.rounded_rect({792, 296, 1018, 548}, 34, Color::rgb(0x1a2a43));
        text(l, c.fonts.display, c.fonts.display.font->fit(headline, 48, 860), 858, 418, 48, white);
        text(l, c.fonts.regular, c.fonts.regular.font->fit(detail, 30, 860), 862, 488, 30, mint);
        paint(c);
        text(l, c.fonts.regular,
             "Up / Down    Navigate       Enter    Select       Backspace    Back       F1    "
             "Inspect       Esc    Exit",
             110, 988, 25, white);
    }
};

template <class T> int run()
{
    desktop::Window window;
    if (!window.open("UI starter"))
        return 1;
    gfx::Renderer renderer;
    desktop::FontSet faces;
    if (!renderer.init() || !faces.load(renderer, HUI_ASSETS))
        return 1;
    Navigator nav;
    nav.push(T{});
    Inspector inspector;
    bool inspecting = false;
    gfx::DrawList list, overlay;
    const bool smoke = std::getenv("HUI_STARTER_SMOKE") != nullptr;
    int frame = 0;
    while (window.poll())
    {
        if (window.function == 1)
            inspecting = !inspecting;
        if (window.function == 2)
            inspector.left = !inspector.left;
        if (smoke)
        {
            inspecting = true;
            if (frame == 1)
                window.input.nav = Direction::down;
            if (frame == 2)
                window.input.pressed = action_bit(Action::confirm);
            if (frame == 4)
                window.input.pressed = action_bit(Action::back);
        }
        Feedback fx;
        nav.handle(window.input, fx);
        nav.update(window.dt);
        list.clear();
        overlay.clear();
        Canvas c{list, faces.fonts, 0, frame * 0.016f};
        if (inspecting)
        {
            inspector.begin(nav.owner()->name());
            list.trace = &inspector;
        }
        nav.draw(c);
        renderer.begin();
        renderer.draw(list);
        if (inspecting)
        {
            inspector.geometry(list);
            std::size_t bytes = 0;
            for (const auto &f : faces.faces)
                bytes += f.atlas().size();
            inspector.draw(overlay, faces.fonts, window.ms, renderer.last_draw_calls(), bytes, 0,
                           Haptic::none, fx);
            renderer.draw(overlay);
        }
        renderer.present(0, window.width, window.height);
        window.present();
        ++frame;
        if (smoke && frame == 7)
            return glGetError() == GL_NO_ERROR && renderer.last_draw_calls() && nav.size() == 1 ? 0
                                                                                                : 1;
    }
    return 0;
}
} // namespace starter
