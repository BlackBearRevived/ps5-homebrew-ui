// ps5-homebrew-ui - Controller tools for homebrew applications.
// Copyright (C) 2026 BlackBearReloaded
// SPDX-License-Identifier: GPL-3.0-or-later
//
// ui::DeviceBrowser browser;
// browser.set_devices({{"desk","Studio",4,true,true}});
// browser.set_bounds(area);
// if (browser.handle(input, feedback) == ui::Event::activated)
//     dispatch(browser.request, browser.selected_id());
// browser.update(dt); browser.draw(canvas);

#pragma once
#include "ui/components/input_prompt.hpp"
#include "ui/components/hold_button.hpp"
#include "ui/components/list.hpp"
#include "ui/components/text_view.hpp"
#include <deque>
#include <array>
#include <set>

namespace hui::ui
{
struct ToolStyle : ComponentStyle
{
    float row_height = 88;
    float split = .52f;
};
// The app supplies stable, unique IDs and performs any requested I/O.
class ToolPanel
{
  public:
    virtual ~ToolPanel() = default;
    ToolStyle style;
    void set_active(bool active)
    {
        active_ = active;
        list_.set_active(active && !typing());
    }
    void set_bounds(gfx::Rect r);
    ToolPanel();
    int focus() const
    {
        return list_.focus();
    }
    std::string selected_id() const;
    Event handle(const InputFrame &, Feedback &);
    virtual void update(float dt);
    void draw(Canvas &) const;
    void draw_modal(Canvas &c) const
    {
        prompt_.draw(c);
    }
    bool typing() const
    {
        return prompt_.is_open();
    }
    void dismiss_prompt()
    {
        prompt_.dismiss();
    }

  protected:
    struct RowData
    {
        std::string id, title, value, detail;
        bool disabled = false;
    };
    void populate(std::vector<RowData>, std::string heading, std::string hint);
    void select(int index)
    {
        list_.set_focus(index);
    }
    virtual Event action(Action, Feedback &)
    {
        return Event::none;
    }
    virtual void search(std::string)
    {
    }
    virtual void preview(Canvas &, gfx::Rect) const
    {
    }
    void edit(Feedback &, std::string_view initial);
    std::string heading_, hint_;
    std::vector<RowData> rows_;

  private:
    gfx::Rect bounds_{}, details_{};
    ListView list_;
    InputPrompt prompt_;
    Pulse pulse_;
    float split_ = 0;
    bool active_ = true;
};

struct Device
{
    std::string id, name;
    int latency_ms = -1;
    bool online = false, paired = false;
};
class DeviceBrowser : public ToolPanel
{
  public:
    enum class Request
    {
        none,
        connect,
        pair,
        refresh
    };
    Request request = Request::none;
    void set_devices(std::vector<Device>);

  private:
    Event action(Action, Feedback &) override;
    std::vector<Device> devices_;
};

struct FileEntry
{
    std::string path, parent, name;
    bool directory = false;
};
class FilePicker : public ToolPanel
{
  public:
    void set_entries(std::vector<FileEntry> files, std::string root = {},
                     std::vector<std::string> extensions = {}, bool folders = false);
    void set_bookmarks(std::set<std::string> paths);
    const std::set<std::string> &selection() const
    {
        return marks_;
    }
    const std::string &folder() const
    {
        return path_;
    }

  private:
    void rebuild();
    Event action(Action, Feedback &) override;
    std::vector<FileEntry> files_;
    std::vector<std::string> extensions_;
    std::set<std::string> marks_, bookmarks_;
    std::string root_, path_;
    bool folders_ = false, show_marks_ = false;
};

struct Drive
{
    std::string id, name;
    std::uint64_t capacity, free, apps, media;
};
class StorageManager : public ToolPanel
{
  public:
    void set_drives(std::vector<Drive>);
    bool cleanup_requested = false;

  private:
    Event action(Action, Feedback &) override;
    void preview(Canvas &, gfx::Rect) const override;
    std::vector<Drive> drives_;
};

class ConnectionPanel : public ToolPanel
{
  public:
    enum class State
    {
        waiting,
        connecting,
        connected,
        timeout,
        failed,
        reconnecting
    };
    enum class Request
    {
        none,
        cancel,
        disconnect,
        retry
    };
    Request request = Request::none;
    void set_state(std::string host, State, float timeout_seconds = 15, std::string reason = {});
    State state() const
    {
        return state_;
    }
    void update(float dt) override;

  private:
    State state_ = State::waiting;
    float elapsed_ = 0, limit_ = 0;
    std::string host_;
    Event action(Action, Feedback &) override;
    void preview(Canvas &, gfx::Rect) const override;
};

struct Command
{
    std::string id, label, keywords;
    bool enabled = true;
};
class CommandPalette : public ToolPanel
{
  public:
    void set_commands(std::vector<Command>);
    void search(std::string) override;

  private:
    Event action(Action, Feedback &) override;
    std::vector<Command> commands_;
    std::string query_;
};

struct QueueEntry
{
    std::string id, title;
};
class QueueEditor : public ToolPanel
{
  public:
    void set_queue(std::vector<QueueEntry>);
    const auto &entries() const
    {
        return queue_;
    }
    const auto &marked() const
    {
        return marked_;
    }
    bool undo();

  private:
    Event action(Action, Feedback &) override;
    void rebuild();
    std::vector<QueueEntry> queue_, undo_;
    std::set<std::string> marked_;
    std::string old_focus_;
    bool moving_ = false, can_undo_ = false;
};

class ConflictDialog : public ToolPanel
{
  public:
    enum class Choice
    {
        skip,
        replace,
        keep_both,
        rename
    };
    void open(std::string incoming, std::string existing, std::string suggested);
    Choice choice() const
    {
        return static_cast<Choice>(focus());
    }
    bool apply_all = false;
    std::string new_name;

  private:
    Event action(Action, Feedback &) override;
    void search(std::string name) override;
    bool edited_ = false;
};

struct SaveSlot
{
    std::string id, title, timestamp, playtime;
    std::uint32_t texture = 0;
};
class SaveSlotBrowser : public ToolPanel
{
  public:
    void set_slots(std::vector<SaveSlot>);
    std::string comparison;

  private:
    void rebuild();
    Event action(Action, Feedback &) override;
    void preview(Canvas &, gfx::Rect) const override;
    std::vector<SaveSlot> slots_;
};

struct Player
{
    std::string id, name;
    bool ready = false;
    int ping = -1;
    std::uint32_t avatar = 0;
};
class PartyLobby : public ToolPanel
{
  public:
    void set_players(std::vector<Player>, int capacity, std::string local_id);
    enum class Request
    {
        none,
        invite,
        toggle_ready
    };
    Request request = Request::none;

  private:
    Event action(Action, Feedback &) override;
    void preview(Canvas &, gfx::Rect) const override;
    std::string local_;
    std::vector<Player> players_;
};

class Equalizer : public ToolPanel
{
  public:
    using Gains = std::array<int, 10>;
    Equalizer();
    void set_gains(Gains);
    const Gains &gains() const
    {
        return gains_;
    }

  private:
    Event action(Action, Feedback &) override;
    void preview(Canvas &, gfx::Rect) const override;
    void rebuild();
    Gains gains_{};
    int preset_ = 0;
};

class GamepadTester
{
  public:
    ToolStyle style;
    void set_bounds(gfx::Rect r)
    {
        bounds_ = r;
    }
    Event handle(const InputFrame &, Feedback &);
    void update(float dt);
    void draw(Canvas &) const;

  private:
    gfx::Rect bounds_{};
    InputFrame pad_{};
    PadPointer pointer_;
    HoldButton hold_;
    float rumble_ = 0;
};

class VirtualLog
{
  public:
    enum class Severity
    {
        info,
        warning,
        error
    };
    explicit VirtualLog(std::size_t capacity = 4096);
    ToolStyle style;
    void set_bounds(gfx::Rect r)
    {
        bounds_ = r;
    }
    void append(Severity, std::string);
    void filter(Severity, std::string);
    std::size_t count() const
    {
        return matches_.size();
    }
    bool following() const
    {
        return follow_;
    }
    Event handle(const InputFrame &, Feedback &);
    void update(float dt);
    void draw(Canvas &) const;
    void draw_modal(Canvas &c) const
    {
        prompt_.draw(c);
    }
    bool typing() const
    {
        return prompt_.is_open();
    }
    void dismiss_prompt()
    {
        prompt_.dismiss();
    }

  private:
    struct Line
    {
        Severity level;
        std::string text;
    };
    bool accepts(const Line &) const;
    std::deque<Line> lines_;
    std::deque<std::size_t> matches_;
    std::size_t base_ = 0, at_ = 0, capacity_;
    MomentumScroll momentum_;
    InputFrame input_{};
    float remainder_ = 0;
    Severity minimum_ = Severity::info;
    std::string query_;
    bool follow_ = true;
    gfx::Rect bounds_{};
    InputPrompt prompt_;
};

class QRDisplay
{
  public:
    ToolStyle style;
    void set_bounds(gfx::Rect r)
    {
        bounds_ = r;
    }
    // QR version 4-L, byte mode, up to 78 bytes. Invalid requests clear the code.
    bool encode(std::string_view payload);
    static constexpr int side = 33;
    bool dark(int x, int y) const;
    Event handle(const InputFrame &, Feedback &);
    void update(float)
    {
    }
    void draw(Canvas &) const;

  private:
    gfx::Rect bounds_{};
    std::array<bool, side * side> modules_{};
    std::string payload_;
    bool expanded_ = false;
};

struct RichRun
{
    std::string text;
    FontRole face = FontRole::regular;
    std::string link{};
    std::uint32_t icon = 0;
};
class RichTextView
{
  public:
    ToolStyle style;
    void set_bounds(gfx::Rect r)
    {
        bounds_ = r;
    }
    void set_document(std::vector<RichRun>);
    std::string target() const;
    Event handle(const InputFrame &, Feedback &);
    void update(float dt);
    void draw(Canvas &) const;

  private:
    gfx::Rect bounds_{};
    std::vector<RichRun> runs_;
    std::vector<std::size_t> links_;
    int link_ = -1;
    mutable float limit_ = 0;
    mutable std::vector<float> positions_;
    tween::Spring scroll_;
};
} // namespace hui::ui
