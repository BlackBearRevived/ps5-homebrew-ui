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
void QueueEditor::set_queue(std::vector<QueueEntry> q)
{
    queue_ = std::move(q);
    marked_.clear();
    undo_.clear();
    moving_ = can_undo_ = false;
    rebuild();
}
void QueueEditor::rebuild()
{
    std::vector<RowData> rows;
    for (auto &item : queue_)
        rows.push_back({item.id, item.title, marked_.contains(item.id) ? "Marked" : "",
                        to_string(marked_.size()) + " marked"});
    populate(std::move(rows), moving_ ? "Move selection" : "Queue",
             moving_ ? "Up / Down to move. Confirm to drop. Back to undo."
                     : "Right to mark. Confirm to lift. Triangle to undo.");
}
bool QueueEditor::undo()
{
    if (!can_undo_)
        return false;
    queue_ = std::move(undo_);
    moving_ = can_undo_ = false;
    rebuild();
    auto it = std::ranges::find(queue_, old_focus_, &QueueEntry::id);
    if (it != queue_.end())
        select(static_cast<int>(it - queue_.begin()));
    return true;
}
Event QueueEditor::action(Action a, Feedback &)
{
    if (a == Action::north || (moving_ && a == Action::back))
        return undo() ? Event::changed : Event::refused;
    if (focus() < 0)
        return Event::none;
    const auto id = selected_id();
    if (a == Action::right && !moving_)
    {
        if (!marked_.erase(id))
            marked_.insert(id);
    }
    else if (a == Action::confirm)
    {
        moving_ = !moving_;
        if (moving_)
        {
            if (!marked_.contains(id))
                marked_ = {id};
            old_focus_ = id;
            undo_ = queue_;
            can_undo_ = true;
        }
    }
    else if (moving_ && (a == Action::up || a == Action::down))
    {
        const int n = static_cast<int>(queue_.size()), step = a == Action::down ? 1 : -1;
        bool changed = false;
        for (int i = step == 1 ? n - 2 : 1; i >= 0 && i < n && i + step >= 0 && i + step < n;
             i -= step)
        {
            if (marked_.contains(queue_[i].id) && !marked_.contains(queue_[i + step].id))
            {
                std::swap(queue_[i], queue_[i + step]);
                changed = true;
            }
        }
        if (!changed)
            return Event::refused;
    }
    else
        return Event::none;
    rebuild();
    return Event::changed;
}
void ConflictDialog::open(std::string incoming, std::string existing, std::string suggested)
{
    dismiss_prompt();
    apply_all = false;
    edited_ = false;
    new_name = std::move(suggested);
    std::string detail = "Incoming   " + incoming + "\nExisting   " + existing;
    populate({{"skip", "Skip", "", detail},
              {"replace", "Replace", "", detail},
              {"both", "Keep both", "", detail},
              {"rename", "Rename", new_name, detail}},
             "File conflict", "Triangle  /  Apply to all: Off");
    select(0);
}
void ConflictDialog::search(std::string name)
{
    edited_ = false;
    if (name.empty() || name == "." || name == ".." ||
        name.find_first_of("/\\") != std::string::npos)
    {
        heading_ = "Invalid name";
        return;
    }
    edited_ = true;
    new_name = std::move(name);
    rows_[3].value = new_name;
    populate(rows_, "File conflict", "Confirm rename    Right  /  Edit again");
}
Event ConflictDialog::action(Action a, Feedback &f)
{
    if (a == Action::north)
    {
        apply_all = !apply_all;
        hint_ = apply_all ? "Triangle  /  Apply to all: On" : "Triangle  /  Apply to all: Off";
        return Event::changed;
    }
    if (focus() == 3 &&
        (a == Action::right || (a == Action::confirm && (!edited_ || new_name.empty()))))
    {
        edit(f, new_name);
        return Event::changed;
    }
    return Event::none;
}
void SaveSlotBrowser::set_slots(std::vector<SaveSlot> slots)
{
    slots_ = std::move(slots);
    if (std::ranges::find(slots_, comparison, &SaveSlot::id) == slots_.end())
        comparison.clear();
    rebuild();
}
void SaveSlotBrowser::rebuild()
{
    auto other = std::ranges::find(slots_, comparison, &SaveSlot::id);
    std::vector<RowData> rows;
    for (auto &s : slots_)
    {
        std::string info = s.timestamp + "   " + s.playtime;
        if (other != slots_.end() && other->id != s.id)
            info +=
                "\nCompare   " + other->title + "\n" + other->timestamp + "   " + other->playtime;
        rows.push_back({s.id, s.title, s.id == comparison ? "Pinned" : s.playtime, info});
    }
    populate(std::move(rows), "Save slots",
             "Triangle  /  Pin for comparison     Confirm  /  Select");
}
Event SaveSlotBrowser::action(Action a, Feedback &)
{
    if (a != Action::north || focus() < 0)
        return Event::none;
    comparison = selected_id() == comparison ? "" : selected_id();
    rebuild();
    return Event::changed;
}
void SaveSlotBrowser::preview(Canvas &c, Rect b) const
{
    auto other = std::ranges::find(slots_, comparison, &SaveSlot::id);
    const float side = std::min(b.h, (b.w - 18) * .5f);
    auto thumb = [&](const SaveSlot &s, float x)
    {
        Rect box{x, b.y, side, side};
        if (s.texture)
            c.list.image(s.texture, box, gfx::kCanvasUv, gfx::Color::rgb(0xffffff),
                         style.theme.radius);
        else
            c.list.rounded_rect(box, style.theme.radius, style.theme.surface_high);
    };
    thumb(slots_[focus()], b.x);
    if (other != slots_.end() && other->id != selected_id())
        thumb(*other, b.x + side + 18);
}
void PartyLobby::set_players(std::vector<Player> players, int capacity, std::string local)
{
    players_ = std::move(players);
    local_ = std::move(local);
    request = Request::none;
    std::vector<RowData> rows;
    int ready = 0;
    for (auto &p : players_)
    {
        if (p.ready)
            ++ready;
        rows.push_back({p.id, p.name, p.ready ? "Ready" : "Waiting",
                        (p.ping < 0 ? "Offline" : to_string(p.ping) + " ms") +
                            (p.id == local_ ? "   /   You" : std::string{}),
                        p.id != local_});
    }
    for (int i = static_cast<int>(rows.size()); i < capacity; ++i)
        rows.push_back({"", "Open slot", "Invite", "Choose a player to invite"});
    populate(std::move(rows), to_string(ready) + " of " + to_string(players_.size()) + " ready",
             "Confirm your own readiness or invite from an empty slot.");
}
Event PartyLobby::action(Action a, Feedback &)
{
    if (a != Action::confirm)
        return Event::none;
    request =
        focus() >= static_cast<int>(players_.size()) ? Request::invite : Request::toggle_ready;
    return Event::activated;
}
void PartyLobby::preview(Canvas &c, Rect b) const
{
    if (focus() >= static_cast<int>(players_.size()))
        return;
    const auto &p = players_[focus()];
    const float s = std::min({b.h, b.w, 180.f});
    if (p.avatar)
        c.list.image(p.avatar, {b.x, b.y, s, s}, gfx::kCanvasUv, gfx::Color::rgb(0xffffff), s / 2);
    else
    {
        c.list.circle(b.x + s / 2, b.y + s / 2, s / 2, style.theme.primary);
        Painter paint(c.list, c.fonts, style.theme);
        paint.label(std::string_view(p.name).substr(0, text_edit::first_grapheme_bytes(p.name)),
                    b.x + s / 2, b.y + s * .64f, s * .4f, style.theme.on_primary,
                    gfx::Align::center);
    }
}
Equalizer::Equalizer()
{
    rebuild();
}
void Equalizer::set_gains(Gains gains)
{
    gains_ = gains;
    for (auto &g : gains_)
        g = std::clamp(g, -12, 12);
    preset_ = -1;
    rebuild();
}
void Equalizer::rebuild()
{
    constexpr const char *names[] = {"31 Hz", "62 Hz", "125 Hz", "250 Hz", "500 Hz",
                                     "1 kHz", "2 kHz", "4 kHz",  "8 kHz",  "16 kHz"};
    std::vector<RowData> rows;
    for (int i = 0; i < 10; ++i)
        rows.push_back({names[i], names[i], to_string(gains_[i]) + " dB",
                        "Gain   " + to_string(gains_[i]) + " dB"});
    populate(std::move(rows),
             preset_ == 0   ? "Flat"
             : preset_ == 1 ? "Bass"
             : preset_ == 2 ? "Voice"
                            : "Custom",
             "Left / Right  Adjust gain     Triangle  Preset");
}
Event Equalizer::action(Action a, Feedback &)
{
    if (a == Action::north)
    {
        constexpr Gains presets[] = {
            {}, {6, 5, 4, 2, 0, 0, 0, 0, 0, 0}, {-4, -3, -2, 0, 2, 4, 5, 3, 1, 0}};
        preset_ = (preset_ + 1) % 3;
        gains_ = presets[preset_];
    }
    else if (a == Action::left || a == Action::right)
    {
        int &g = gains_[focus()];
        int next = g + (a == Action::right ? 1 : -1);
        if (std::abs(next) > 12)
            return Event::refused;
        g = next;
        preset_ = -1;
    }
    else
        return Event::none;
    rebuild();
    return Event::changed;
}
void Equalizer::preview(Canvas &c, Rect b) const
{
    auto &t = style.theme;
    for (int i = 0; i < 10; ++i)
    {
        float x = b.x + (i + .5f) * b.w / 10, y = b.cy() - gains_[i] * (b.h - 28) / 24;
        c.list.line(x, b.y + 10, x, b.y + b.h - 10, 5, t.surface_high);
        c.list.line(x, b.cy(), x, y, 6, t.accent);
        c.list.circle(x, y, i == focus() ? 14 : 9, i == focus() ? t.focus : t.text);
    }
}
} // namespace hui::ui
