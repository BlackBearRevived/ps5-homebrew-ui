// ps5-homebrew-ui - Controller tools for homebrew applications.
// Copyright (C) 2026 BlackBearReloaded
// SPDX-License-Identifier: GPL-3.0-or-later

#include "ui/components/tools.hpp"
#include "ui/components/overlay.hpp"
#include "core/text_edit.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
namespace hui::ui
{
using gfx::Rect;
using std::to_string;
namespace
{
Event report(const ComponentStyle &s, Feedback &f, Event e)
{
    play_cue(f, s,
             e == Event::activated   ? s.sounds.activate
             : e == Event::cancelled ? s.sounds.cancel
             : e == Event::refused   ? s.sounds.refuse
             : e == Event::changed   ? s.sounds.change
                                     : s.sounds.move);
    return e;
}
} // namespace
Event GamepadTester::handle(const InputFrame &i, Feedback &f)
{
    pad_ = i;
    if (i.focus_lost || i.intercepted)
    {
        hold_.reset();
        rumble_ = 0;
        return Event::none;
    }
    hold_.style.action = Action::jump_next;
    if (i.is_pressed(Action::r3))
        f.next_profile = true;
    if (i.is_pressed(Action::north))
        f.haptic(Haptic::error, style.sounds.rumble);
    if (i.is_pressed(Action::l3))
        pointer_ = {};
    if (hold_.handle(i, f) == Event::activated)
    {
        f.haptic(Haptic::success, style.sounds.rumble);
        return Event::activated;
    }
    if (i.is_pressed(Action::confirm))
    {
        rumble_ = .22f;
        f.haptic(Haptic::success, style.sounds.rumble);
        f.rumble(style.sounds.rumble * .45f, rumble_);
        return report(style, f, Event::activated);
    }
    return i.is_pressed(Action::back) ? report(style, f, Event::cancelled) : Event::none;
}
void GamepadTester::update(float dt)
{
    pointer_.update(pad_, dt, pad_.trigger_l > .15f);
    static_cast<ComponentStyle &>(hold_.style) = style;
    hold_.label = "Hold R2";
    hold_.style.glyph = Button::r2;
    hold_.style.on_page = false;
    hold_.set_bounds({bounds_.cx() - 148, bounds_.y + bounds_.h * .55f, 296, 68});
    hold_.update(dt);
    rumble_ = std::max(0.f, rumble_ - dt);
}
void GamepadTester::draw(Canvas &c) const
{
    auto b = bounds_;
    auto &t = style.theme;
    Painter p(c.list, c.fonts, t, c.glass);
    p.panel(b);
    c.list.push_clip(b);
    p.label(pad_.connected ? "Controller connected" : "No controller", b.x + 36, b.y + 52, 28,
            t.text);
    const auto &profiles = controller_profiles();
    const std::string profile =
        std::string("R3   /   ") + profiles[pad_.profile % profiles.size()].name;
    p.body(profile, b.x + b.w - 36, b.y + 52, 24, t.text, gfx::Align::right);
    const Rect field{b.cx() - 148, b.y + b.h * .18f, 296, b.h * .33f};
    p.body(pad_.motion ? "Touch / L2 gyro / stick" : "Touch / right stick", b.cx(), field.y - 18,
           22, t.text, gfx::Align::center);
    c.list.rounded_rect(field, t.radius, t.surface_high);
    c.list.ring(field.cx(), field.cy(), 36, 3, t.outline);
    c.list.circle(field.x + 14 + (field.w - 28) * pointer_.x,
                  field.y + 14 + (field.h - 28) * pointer_.y, 12, t.accent);
    hold_.draw(c);
    const float r = std::min(.16f * b.h, .1f * b.w);
    for (int i = 0; i < 2; ++i)
    {
        const float x = b.x + b.w * (i ? .74f : .26f), y = b.y + b.h * .38f;
        c.list.circle(x, y, r, t.surface_high);
        c.list.ring(x, y, r, 3, t.outline);
        const float dx = i ? pad_.stick2_x : pad_.stick_x, dy = i ? pad_.stick2_y : pad_.stick_y;
        c.list.circle(x + r * dx, y + r * dy, r * .19f, t.accent);
        char label[64];
        std::snprintf(label, sizeof(label), "%s   %+.2f   %+.2f", i ? "R" : "L", dx, dy);
        p.body(label, x, y + r + 36, 24, t.text, gfx::Align::center);
        float trigger = i ? pad_.trigger_r : pad_.trigger_l;
        p.body(i ? "R2" : "L2", x - b.w * .16f, b.y + b.h * .68f, 24, t.text);
        p.progress({x - b.w * .16f + 58, b.y + b.h * .68f - 16, b.w * .32f - 58, 16}, trigger);
    }
    constexpr const char *names[] = {"Up", "Down", "Left", "Right", "OK",   "Back", "Tri", "Sq",
                                     "L1", "R1",   "L2",   "R2",    "Menu", "Pad",  "L3",  "R3"};
    for (int j = 0; j < 16; ++j)
    {
        Rect key{b.x + 16 + (j % 8) * (b.w - 32) / 8, b.y + b.h * (.75f + .11f * (j / 8)),
                 (b.w - 32) / 8 - 8, b.h * .09f};
        bool on = pad_.is_held(static_cast<Action>(j)) || pad_.is_pressed(static_cast<Action>(j));
        c.list.rounded_rect(key, t.radius, on ? t.primary : t.surface_high);
        p.body(fit_body(p, names[j], 23, key.w), key.cx(), key.cy() + 8, 23,
               on ? t.on_primary : t.text, gfx::Align::center);
    }
    if (rumble_ > 0)
        c.list.ring(b.cx(), b.cy(), 34, 7, t.accent);
    c.list.pop_clip();
}
VirtualLog::VirtualLog(std::size_t n) : capacity_(std::max<std::size_t>(n, 1))
{
    prompt_.style.allow_empty = true;
    prompt_.style.auto_capital = false;
    prompt_.set_title("Find in log");
    prompt_.keyboard.style.bindings = KeyboardBindings::standard();
}
bool VirtualLog::accepts(const Line &l) const
{
    return l.level >= minimum_ &&
           (query_.empty() || upper(l.text).find(query_) != std::string::npos);
}
void VirtualLog::append(Severity level, std::string s)
{
    if (lines_.size() == capacity_)
    {
        if (!matches_.empty() && matches_.front() == base_)
        {
            matches_.pop_front();
            if (at_)
                --at_;
        }
        ++base_;
        lines_.pop_front();
    }
    lines_.push_back({level, std::move(s)});
    if (accepts(lines_.back()))
        matches_.push_back(base_ + lines_.size() - 1);
    if (follow_ && count())
        at_ = count() - 1;
}
void VirtualLog::filter(Severity minimum, std::string query)
{
    momentum_.reset();
    remainder_ = 0;
    minimum_ = minimum;
    query_ = upper(query);
    matches_.clear();
    for (std::size_t j = 0; j < lines_.size(); ++j)
        if (accepts(lines_[j]))
            matches_.push_back(base_ + j);
    at_ = count() ? count() - 1 : 0;
    follow_ = true;
}
Event VirtualLog::handle(const InputFrame &i, Feedback &f)
{
    input_ = i;
    if (typing() || i.focus_lost || i.is_pressed(Action::north) || i.is_pressed(Action::confirm) ||
        i.is_pressed(Action::back) || (i.nav != Direction::none && !i.nav_from_stick))
    {
        momentum_.reset();
        remainder_ = 0;
        input_ = {};
    }
    if (i.focus_lost)
        return Event::none;
    if (typing())
    {
        if (prompt_.handle(i, f) == Event::activated)
        {
            filter(minimum_, prompt_.text());
            return Event::changed;
        }
        return Event::none;
    }
    if (i.is_pressed(Action::north))
    {
        prompt_.open(f, query_);
        return Event::changed;
    }
    if (i.is_pressed(Action::back))
        return report(style, f, Event::cancelled);
    if (i.is_pressed(Action::confirm))
    {
        follow_ = !follow_;
        if (follow_ && count())
            at_ = count() - 1;
    }
    else if (i.nav_from_stick)
        return Event::none;
    else if (i.nav == Direction::left || i.nav == Direction::right)
        filter(static_cast<Severity>(
                   (static_cast<int>(minimum_) + (i.nav == Direction::right ? 1 : 2)) % 3),
               query_);
    else if (i.nav == Direction::up || i.nav == Direction::down)
    {
        if (i.nav == Direction::up && at_)
            --at_;
        else if (i.nav == Direction::down && at_ + 1 < count())
            ++at_;
        else
            return i.nav_repeat ? Event::refused : report(style, f, Event::refused);
        follow_ = false;
        return report(style, f, Event::moved);
    }
    else
        return Event::none;
    return report(style, f, Event::changed);
}
void VirtualLog::update(float dt)
{
    remainder_ += momentum_.update(input_, dt, style.reduced_motion);
    input_ = {};
    int steps = static_cast<int>(remainder_);
    remainder_ -= steps;
    if (steps && count())
    {
        auto next = static_cast<std::size_t>(std::clamp(static_cast<long long>(at_) + steps, 0LL,
                                                        static_cast<long long>(count() - 1)));
        if (next != at_)
            follow_ = false;
        else
            momentum_.reset();
        at_ = next;
    }
    static_cast<ComponentStyle &>(prompt_.style) = style;
    prompt_.update(dt);
}
void VirtualLog::draw(Canvas &c) const
{
    auto b = bounds_;
    auto &t = style.theme;
    Painter p(c.list, c.fonts, t, c.glass);
    p.panel(b);
    c.list.push_clip(b);
    const char *levels[] = {"Info", "Warning", "Error"};
    std::string header = std::string(follow_ ? "Live" : "Paused") + "   /   " +
                         levels[static_cast<int>(minimum_)] + "+   /   " + to_string(count()) +
                         " matches   " + query_;
    p.label(fit_label(p, header, 28, b.w - 64), b.x + 32, b.y + 52, 28, t.text);
    const float size = 24 * t.text_scale, h = size * 1.9f;
    const auto visible = static_cast<std::size_t>(std::max(1.f, (b.h - 94) / h));
    std::size_t start = at_ >= visible ? at_ + 1 - visible : 0;
    for (std::size_t j = start; j < count() && j - start < visible; ++j)
    {
        const auto &line = lines_[matches_[j] - base_];
        float y = b.y + 82 + (j - start) * h;
        if (j == at_)
            c.list.rounded_rect({b.x + 16, y, b.w - 32, h}, t.radius, t.surface_high);
        auto color = line.level == Severity::error     ? t.danger
                     : line.level == Severity::warning ? t.warning
                                                       : t.accent;
        c.list.circle(b.x + 40, y + h / 2, 7, color);
        p.body(fit_body(p, levels[static_cast<int>(line.level)], size, 200), b.x + 62, y + h * .68f,
               size, t.text);
        const auto &mono = p.font(FontRole::mono);
        text(c.list, mono, mono.font->fit(line.text, size, b.w - 300), b.x + 270, y + h * .68f,
             size, t.text);
    }
    c.list.pop_clip();
}
void RichTextView::set_document(std::vector<RichRun> runs)
{
    runs_ = std::move(runs);
    links_.clear();
    positions_.clear();
    limit_ = 0;
    scroll_.snap(0);
    link_ = -1;
    for (std::size_t j = 0; j < runs_.size(); ++j)
        if (!runs_[j].link.empty())
            links_.push_back(j);
    if (!links_.empty())
        link_ = 0;
}
std::string RichTextView::target() const
{
    return link_ < 0 ? "" : runs_[links_[link_]].link;
}
Event RichTextView::handle(const InputFrame &i, Feedback &f)
{
    if (i.is_pressed(Action::back))
        return report(style, f, Event::cancelled);
    if (i.is_pressed(Action::confirm) && link_ >= 0)
        return report(style, f, Event::activated);
    if ((i.nav == Direction::right || i.nav == Direction::left) && !links_.empty())
    {
        int n = static_cast<int>(links_.size());
        link_ = (link_ + (i.nav == Direction::right ? 1 : n - 1)) % n;
        if (positions_.size() == runs_.size())
            scroll_.target = std::clamp(positions_[links_[link_]] - 40, 0.f, limit_);
    }
    else if (i.nav == Direction::up || i.nav == Direction::down)
        scroll_.target =
            std::clamp(scroll_.target + (i.nav == Direction::up ? -90 : 90), 0.f, limit_);
    else
        return Event::none;
    return report(style, f, Event::moved);
}
void RichTextView::update(float dt)
{
    if (style.reduced_motion)
        scroll_.snap(scroll_.target);
    else
        scroll_.update(dt, style.omega());
}
void RichTextView::draw(Canvas &c) const
{
    const auto &t = style.theme;
    Painter p(c.list, c.fonts, t, c.glass);
    p.panel(bounds_);
    auto b = bounds_.inset(32);
    if (b.w <= 0 || b.h <= 0)
        return;
    c.list.push_clip(b);
    const float size = 29 * t.text_scale, h = size * 1.65f;
    float x = 0, y = 0;
    positions_.resize(runs_.size());
    for (std::size_t j = 0; j < runs_.size(); ++j)
    {
        const auto &r = runs_[j];
        const auto &font = p.font(r.face);
        const bool active = link_ >= 0 && links_[link_] == j;
        auto place = [&](float width)
        {
            if (x > 0 && x + width > b.w)
            {
                x = 0;
                y += h;
            }
        };
        positions_[j] = y;
        if (r.icon)
        {
            place(h);
            c.list.image(r.icon, {b.x + x, b.y + y - scroll_.value, size, size}, gfx::kCanvasUv,
                         gfx::Color::rgb(0xffffff), 6);
            x += h;
        }
        std::string_view s = r.text;
        while (!s.empty())
        {
            if (s.front() == '\n')
            {
                x = 0;
                y += h;
                s.remove_prefix(1);
                continue;
            }
            auto end = s.find_first_of(" \n");
            if (end == s.npos)
                end = s.size();
            else if (s[end] == ' ')
                ++end;
            auto word = s.substr(0, end);
            s.remove_prefix(end);
            place(font.measure(word, size));
            while (!word.empty())
            {
                std::size_t len = word.size();
                if (font.measure(word, size) > b.w)
                {
                    len = 0;
                    while (len < word.size())
                    {
                        auto next = len + text_edit::first_grapheme_bytes(word.substr(len));
                        if (len && font.measure(word.substr(0, next), size) > b.w)
                            break;
                        len = next;
                    }
                }
                auto token = word.substr(0, len);
                float w = font.measure(token, size);
                place(w);
                float left = b.x + x, top = b.y + y - scroll_.value;
                if (top + h > b.y && top < b.y + b.h)
                {
                    if (active || r.face == FontRole::mono)
                        c.list.rounded_rect({left, top, w, h}, 0,
                                            active ? t.primary : t.surface_high);
                    text(c.list, font, token, left, top + size * 1.2f, size,
                         active ? t.on_primary : t.text);
                    if (!r.link.empty())
                        c.list.line(left, top + h - 3, left + w, top + h - 3, 2,
                                    active ? t.on_primary : t.accent);
                }
                x += w;
                word.remove_prefix(len);
            }
        }
    }
    limit_ = std::max(0.f, y + h - b.h);
    c.list.pop_clip();
}
} // namespace hui::ui
