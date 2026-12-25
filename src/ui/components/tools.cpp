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
ToolPanel::ToolPanel()
{
    prompt_.style.allow_empty = true;
    prompt_.style.auto_capital = false;
}
void ToolPanel::set_bounds(Rect r)
{
    split_ = style.split;
    bounds_ = r;
    const float split = r.w * std::clamp(style.split, .3f, .7f);
    list_.style.panel = true;
    list_.style.entrance_step = 0;
    list_.style.row_height = style.row_height;
    list_.set_bounds({r.x, r.y, split - 12, r.h});
    details_ = {r.x + split + 12, r.y, r.w - split - 12, r.h};
}
std::string ToolPanel::selected_id() const
{
    return focus() < 0 ? std::string{} : rows_[focus()].id;
}
void ToolPanel::populate(std::vector<RowData> rows, std::string heading, std::string hint)
{
    const auto chosen = selected_id();
    const int old = focus();
    heading_ = std::move(heading);
    hint_ = std::move(hint);
    rows_ = std::move(rows);
    std::vector<ListItem> items;
    int at = std::clamp(old, 0, std::max(0, static_cast<int>(rows_.size()) - 1));
    for (const auto &r : rows_)
    {
        if (!chosen.empty() && chosen == r.id)
            at = static_cast<int>(items.size());
        ListItem item{};
        item.title = r.title;
        item.value = r.value;
        item.disabled = r.disabled;
        items.push_back(std::move(item));
    }
    list_.set_items(std::move(items));
    if (!rows_.empty())
        select(at);
}
void ToolPanel::edit(Feedback &f, std::string_view initial)
{
    prompt_.set_title(heading_);
    prompt_.keyboard.style.bindings = KeyboardBindings::standard();
    prompt_.open(f, initial);
}
Event ToolPanel::handle(const InputFrame &i, Feedback &f)
{
    if (typing())
    {
        const auto e = prompt_.handle(i, f);
        if (e == Event::activated)
        {
            search(prompt_.text());
            return Event::changed;
        }
        return e == Event::cancelled ? Event::changed : Event::none;
    }
    for (auto a : {Action::back, Action::north, Action::west, Action::confirm, Action::left,
                   Action::right, Action::up, Action::down})
    {
        const Direction direction = a == Action::up      ? Direction::up
                                    : a == Action::down  ? Direction::down
                                    : a == Action::left  ? Direction::left
                                    : a == Action::right ? Direction::right
                                                         : Direction::none;
        if (direction == Direction::none ? !i.is_pressed(a) : i.nav != direction)
            continue;
        Event e = Event::none;
        if (a == Action::confirm && (focus() < 0 || rows_[focus()].disabled))
            e = Event::refused;
        else
            e = action(a, f);
        if (e == Event::none)
            break;
        if (e == Event::refused)
            return refuse(f, style, i, pulse_);
        if (!typing())
            play_cue(f, style,
                     e == Event::activated ? style.sounds.activate
                     : e == Event::moved   ? style.sounds.move
                                           : style.sounds.change);
        return e;
    }
    return list_.handle(i, f);
}
void ToolPanel::update(float dt)
{
    static_cast<ComponentStyle &>(list_.style) = style;
    static_cast<ComponentStyle &>(prompt_.style) = style;
    if (split_ != style.split || list_.style.row_height != style.row_height)
        set_bounds(bounds_);
    list_.set_active(active_ && !typing());
    list_.update(dt);
    prompt_.update(dt);
    pulse_.update(dt);
}
void ToolPanel::draw(Canvas &c) const
{
    if (bounds_.w < 200 || bounds_.h < 150)
        return;
    const auto &t = style.theme;
    Painter p(c.list, c.fonts, t, c.glass);
    list_.draw(c);
    p.panel(details_);
    auto b = details_.inset(32);
    const float size = 26 * t.text_scale;
    float y = b.y + size;
    auto line = [&](std::string_view s, float sz, gfx::Color ink)
    {
        p.body(fit_body(p, s, sz, b.w), b.x, y, sz, ink);
        y += size * 1.48f;
    };
    c.list.push_clip(details_);
    line(heading_, size, t.text_muted);
    y += 18;
    if (focus() >= 0)
    {
        const auto &r = rows_[focus()];
        p.label(fit_label(p, r.title, size * 1.25f, b.w), b.x, y, size * 1.25f, t.text);
        y += size * 1.8f;
        for (const auto &part : wrap_body(p, r.detail, size, b.w, 5))
        {
            if (y > b.y + b.h - 2 * size)
                break;
            line(part, size, t.text);
        }
    }
    else
        line("No matching entries", size, t.text);
    const float bottom = b.y + b.h - size * 2.8f;
    if (focus() >= 0 && bottom - y > 48)
        preview(c, {b.x, y, b.w, bottom - y});
    y = bottom + size;
    for (const auto &s : wrap_body(p, hint_, size * .9f, b.w, 2))
        line(s, size * .9f, t.text_muted);
    c.list.pop_clip();
}

void DeviceBrowser::set_devices(std::vector<Device> devices)
{
    devices_ = std::move(devices);
    request = Request::none;
    std::vector<RowData> rows;
    for (auto &d : devices_)
        rows.push_back(
            {d.id, d.name,
             !d.online          ? "Offline"
             : d.latency_ms < 0 ? "Online"
                                : to_string(d.latency_ms) + " ms",
             d.online ? (d.paired ? "Paired and ready to connect" : "Confirm to pair this device")
                      : "Waiting for this device to return",
             !d.online});
    populate(std::move(rows), "Local devices", "Triangle  /  Refresh discovery");
}
Event DeviceBrowser::action(Action a, Feedback &)
{
    if (a == Action::north)
        request = Request::refresh;
    else if (a == Action::confirm)
        request = devices_[focus()].paired ? Request::connect : Request::pair;
    else
        return Event::none;
    return Event::activated;
}
void FilePicker::set_entries(std::vector<FileEntry> files, std::string root,
                             std::vector<std::string> extensions, bool folders)
{
    files_ = std::move(files);
    extensions_ = std::move(extensions);
    root_ = path_ = std::move(root);
    folders_ = folders;
    marks_.clear();
    show_marks_ = false;
    rebuild();
}
void FilePicker::set_bookmarks(std::set<std::string> paths)
{
    bookmarks_ = std::move(paths);
    rebuild();
}
void FilePicker::rebuild()
{
    std::vector<RowData> rows;
    for (const auto &f : files_)
    {
        if (show_marks_ ? !bookmarks_.contains(f.path) : f.parent != path_)
            continue;
        if (!f.directory &&
            (folders_ || (!extensions_.empty() &&
                          !std::ranges::any_of(extensions_, [&](const auto &ext)
                                               { return upper(f.name).ends_with(upper(ext)); }))))
            continue;
        rows.push_back({f.path, f.name,
                        marks_.contains(f.path) ? "Selected"
                        : f.directory           ? "Folder"
                                                : "File",
                        f.path + "\n" + to_string(marks_.size()) + " selected"});
    }
    populate(std::move(rows),
             show_marks_     ? "Bookmarks"
             : path_.empty() ? "Files"
                             : path_,
             "Right  /  Mark     Left  /  Bookmarks     Triangle  /  Choose");
}
Event FilePicker::action(Action a, Feedback &)
{
    if (a == Action::left)
        show_marks_ = !show_marks_;
    else if (a == Action::back)
    {
        if (show_marks_)
            show_marks_ = false;
        else if (path_ != root_)
        {
            const auto prev = path_;
            auto it = std::ranges::find(files_, path_, &FileEntry::path);
            path_ = it == files_.end() ? root_ : it->parent;
            rebuild();
            auto row = std::ranges::find(rows_, prev, &RowData::id);
            if (row != rows_.end())
                select(static_cast<int>(row - rows_.begin()));
            return Event::moved;
        }
        else
            return Event::none;
    }
    else if (a == Action::north)
    {
        if (!marks_.empty())
            return Event::activated;
        if (folders_ && !show_marks_)
        {
            marks_.insert(path_);
            rebuild();
            return Event::activated;
        }
        return Event::refused;
    }
    else if (a == Action::confirm || a == Action::right)
    {
        const auto id = selected_id();
        auto it = std::ranges::find(files_, id, &FileEntry::path);
        if (focus() < 0 || it == files_.end())
            return Event::refused;
        if (a == Action::confirm && it->directory)
        {
            path_ = id;
            show_marks_ = false;
        }
        else if (it->directory != folders_)
            return Event::refused;
        else if (a == Action::confirm)
        {
            marks_ = {id};
            rebuild();
            return Event::activated;
        }
        else if (!marks_.erase(id))
            marks_.insert(id);
    }
    else
        return Event::none;
    rebuild();
    return Event::changed;
}
namespace
{
std::string amount(std::uint64_t bytes)
{
    char out[48];
    std::snprintf(out, sizeof(out), "%.1f GiB", static_cast<double>(bytes) / 1073741824.);
    return out;
}
} // namespace
void StorageManager::set_drives(std::vector<Drive> drives)
{
    drives_ = std::move(drives);
    cleanup_requested = false;
    std::vector<RowData> rows;
    for (const auto &d : drives_)
        rows.push_back({d.id, d.name, amount(d.free),
                        amount(d.free) + " free of " + amount(d.capacity) + "\nApps   " +
                            amount(d.apps) + "\nMedia   " + amount(d.media) + "\nOther   " +
                            amount(d.capacity - std::min(d.capacity, d.free + d.apps + d.media)),
                        !d.capacity});
    populate(std::move(rows), "Storage",
             "Confirm  /  Choose drive     Triangle  /  Review cleanup");
}
Event StorageManager::action(Action a, Feedback &)
{
    if (a != Action::north && a != Action::confirm)
        return Event::none;
    cleanup_requested = a == Action::north;
    return focus() < 0 || !drives_[focus()].capacity ? Event::refused : Event::activated;
}
void StorageManager::preview(Canvas &c, Rect b) const
{
    const auto &d = drives_[focus()];
    if (!d.capacity)
        return;
    const auto &t = style.theme;
    float x = b.x;
    auto segment = [&](std::uint64_t n, gfx::Color ink)
    {
        const float w =
            std::clamp(b.w * float(n) / float(d.capacity), 0.f, std::max(0.f, b.x + b.w - x));
        if (w > 0)
            c.list.rounded_rect({x, b.cy(), w, 26}, 0, ink);
        x += w;
    };
    segment(d.apps, t.accent);
    segment(d.media, t.text_muted);
    segment(d.capacity - std::min(d.capacity, d.free + d.apps + d.media), t.text);
    segment(d.free, t.surface_high);
}
void ConnectionPanel::set_state(std::string host, State state, float timeout, std::string reason)
{
    host_ = std::move(host);
    request = Request::none;
    state_ = state;
    elapsed_ = 0;
    limit_ = timeout;
    constexpr const char *labels[] = {"Waiting",   "Connecting", "Connected",
                                      "Timed out", "Failed",     "Reconnecting"};
    bool retry = state == State::failed || state == State::timeout;
    populate({{"session",
               retry                       ? "Retry"
               : state == State::connected ? "Disconnect"
                                           : "Cancel",
               "", labels[static_cast<int>(state)] + std::string("\n") + reason}},
             host_, "Confirm  /  Request action");
}
Event ConnectionPanel::action(Action a, Feedback &)
{
    if (a != Action::confirm)
        return Event::none;
    if (state_ == State::failed || state_ == State::timeout)
    {
        set_state(host_, State::reconnecting, limit_);
        request = Request::retry;
    }
    else
        request = state_ == State::connected ? Request::disconnect : Request::cancel;
    return Event::activated;
}
void ConnectionPanel::update(float dt)
{
    if (limit_ > 0 &&
        (state_ == State::connecting || state_ == State::waiting || state_ == State::reconnecting))
    {
        elapsed_ += dt;
        if (elapsed_ >= limit_)
            set_state(host_, State::timeout, limit_, "No response from host");
    }
    ToolPanel::update(dt);
}
void ConnectionPanel::preview(Canvas &c, Rect b) const
{
    if (limit_ > 0 &&
        (state_ == State::connecting || state_ == State::waiting || state_ == State::reconnecting))
    {
        Painter p(c.list, c.fonts, style.theme);
        p.progress({b.x, b.cy(), b.w, 14}, elapsed_ / limit_);
        const auto label =
            to_string(static_cast<int>(std::ceil(limit_ - elapsed_))) + " s remaining";
        p.body(fit_body(p, label, 24, b.w), b.x, b.cy() - 12, 24, style.theme.text);
    }
}
void CommandPalette::set_commands(std::vector<Command> commands)
{
    commands_ = std::move(commands);
    search(query_);
}
void CommandPalette::search(std::string query)
{
    query_ = std::move(query);
    std::vector<RowData> rows;
    for (auto &cmd : commands_)
        if (upper(cmd.label + " " + cmd.keywords).find(upper(query_)) != std::string::npos)
            rows.push_back({cmd.id, cmd.label, "", cmd.keywords, !cmd.enabled});
    populate(std::move(rows), query_.empty() ? "Commands" : query_,
             "Triangle  /  Search     Confirm  /  Run");
}
Event CommandPalette::action(Action a, Feedback &f)
{
    if (a == Action::north)
    {
        edit(f, query_);
        return Event::changed;
    }
    if (a == Action::back && !query_.empty())
    {
        search("");
        return Event::changed;
    }
    return Event::none;
}
} // namespace hui::ui
