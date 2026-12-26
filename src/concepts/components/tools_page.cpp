// ps5-homebrew-ui - Controller tools for homebrew applications.
// Copyright (C) 2026 BlackBearReloaded
// SPDX-License-Identifier: GPL-3.0-or-later

#include "concepts/components/page.hpp"
#include "ui/components/tools.hpp"
#include "ui/components/image_viewer.hpp"
#include <tuple>
#include <algorithm>
#include <cmath>
namespace hui::concepts::gallery
{
namespace
{
using namespace hui::ui;
constexpr const char *titles[] = {
    "Device browser",  "File picker", "Storage manager", "Connection panel", "Gamepad tester",
    "Command palette", "Virtual log", "Image viewer",    "Queue editor",     "QR display",
    "Conflict dialog", "Rich text",   "Save slots",      "Party lobby",      "Equalizer"};
constexpr const char *tips[] = {"Choose a host or start pairing.",
                                "Browse folders and mark files.",
                                "Inspect usage by drive.",
                                "Try a timeout and retry.",
                                "L3 centres. Triangle tests error feedback. R3 switches profile.",
                                "Search commands by keyword.",
                                "Scroll by touch or stick. D-pad left / right filters severity.",
                                "Left / right browses. Pan with left stick or hold R3 and tilt.",
                                "Mark tracks and move them together.",
                                "Scan the repository address.",
                                "Compare files before choosing.",
                                "Left / right cycles links.",
                                "Pin a slot to compare saves.",
                                "Toggle readiness or invite.",
                                "Tune the ten frequency bands."};
constexpr const char *shots[] = {
    "tools-devices",  "tools-files",   "tools-storage", "tools-connect", "tools-controller",
    "tools-commands", "tools-log",     "tools-images",  "tools-queue",   "tools-qr",
    "tools-conflict", "tools-article", "tools-saves",   "tools-lobby",   "tools-equalizer"};
constexpr Hint basic[] = {
    {Button::dpad, "Move"}, {Button::confirm, "Use"}, {Button::square, "Next tool"}};
constexpr Hint imageHints[] = {{Button::confirm, "Zoom"},
                               {Button::triangle, "Rotate"},
                               {Button::back, "Reset"},
                               {Button::square, "Next tool"}};
constexpr Hint logHints[] = {
    {Button::confirm, "Follow"}, {Button::triangle, "Find"}, {Button::square, "Next tool"}};
constexpr Hint keys[] = {{Button::confirm, "Type"},
                         {Button::square, "Erase"},
                         {Button::l2, "Shift"},
                         {Button::r2, "Layout"},
                         {Button::back, "Cancel"}};
constexpr Hint padHints[] = {{Button::confirm, "Vibrate"}, {Button::square, "Next tool"}};
class ToolsPage final : public Page
{
    std::tuple<DeviceBrowser, FilePicker, StorageManager, ConnectionPanel, GamepadTester,
               CommandPalette, VirtualLog, ImageViewer, QueueEditor, QRDisplay, ConflictDialog,
               RichTextView, SaveSlotBrowser, PartyLobby, Equalizer>
        tools_;
    std::vector<app::TourStep> tour_;
    std::size_t current_ = 0;
    std::string result_;
    std::vector<Player> players_;
    std::array<int, 4> users_{-1, -1, -1, -1};
    bool local_party_ = false;
    void update_party(const InputFrame &input, Feedback &feedback)
    {
        if (!input.connected || input.intercepted || input.focus_lost)
            return;
        bool changed = false;
        for (unsigned j = 1; j < input.players.size(); ++j)
        {
            const auto &guest = input.players[j];
            const int user = guest.connected ? guest.user : -1;
            if (!local_party_ && user >= 0)
            {
                players_.resize(1);
                local_party_ = true;
            }
            if (users_[j] == user && !(guest.pressed & action_bit(Action::confirm)))
                continue;
            const auto id = "p" + std::to_string(j + 1);
            if (users_[j] != user)
            {
                std::erase_if(players_, [&](const Player &p) { return p.id == id; });
                if (user >= 0)
                    players_.push_back({id, "Player " + std::to_string(j + 1), false, 0});
                users_[j] = user;
                changed = true;
            }
            if (user >= 0 && (guest.pressed & action_bit(Action::confirm)))
            {
                for (auto &player : players_)
                    if (player.id == id)
                        player.ready = !player.ready;
                feedback.play(audio::Cue::toggle);
                changed = true;
            }
        }
        if (changed)
            std::get<PartyLobby>(tools_).set_players(players_, 4, "p1");
    }
    template <class Self, class F> static void visit(Self &self, F f)
    {
        std::size_t i = 0;
        std::apply([&](auto &...tool) { ((i++ == self.current_ ? void(f(tool)) : void()), ...); },
                   self.tools_);
    }
    bool typing() const
    {
        bool open = false;
        visit(*this,
              [&](auto &tool)
              {
                  if constexpr (requires { tool.typing(); })
                      open = tool.typing();
              });
        return open;
    }

  public:
    explicit ToolsPage(app::Context &context)
    {
        auto art = context.catalog.items();
        auto cover = [&](std::size_t i) { return i < art.size() ? art[i].cover : 0u; };
        std::get<DeviceBrowser>(tools_).set_devices({{"desk", "Studio", 4, true, true},
                                                     {"den", "Lounge", 11, true, false},
                                                     {"loft", "Attic", -1, false, false}});
        std::get<FilePicker>(tools_).set_entries({{"/mix", "/", "Mixes", true},
                                                  {"/mix/dawn.ogg", "/mix", "Dawn.ogg"},
                                                  {"/mix/noon.ogg", "/mix", "Noon.ogg"},
                                                  {"/shore.ogg", "/", "Shore.ogg"},
                                                  {"/notes", "/", "Notes.txt"}},
                                                 "/", {".ogg"});
        std::get<FilePicker>(tools_).set_bookmarks({"/mix", "/shore.ogg"});
        constexpr std::uint64_t gb = 1ull << 30;
        std::get<StorageManager>(tools_).set_drives(
            {{"local", "Internal", 800 * gb, 240 * gb, 320 * gb, 160 * gb},
             {"portable", "Portable", 256 * gb, 42 * gb, 0, 142 * gb}});
        std::get<ConnectionPanel>(tools_).set_state("Studio", ConnectionPanel::State::timeout, 5,
                                                    "Host did not answer.");
        std::get<CommandPalette>(tools_).set_commands(
            {{"sound", "Open audio settings", "Volume and music"},
             {"view", "Change theme", "Appearance and display"},
             {"refresh", "Refresh library", "Scan media"},
             {"sync", "Cloud sync", "Offline", false}});
        auto &log = std::get<VirtualLog>(tools_);
        for (int i = 1; i <= 180; ++i)
            log.append(i % 17 == 0  ? VirtualLog::Severity::error
                       : i % 5 == 0 ? VirtualLog::Severity::warning
                                    : VirtualLog::Severity::info,
                       std::to_string(i) + (i % 17 == 0  ? "   Missing artwork"
                                            : i % 5 == 0 ? "   Cache miss"
                                                         : "   Catalog entry loaded"));
        std::vector<ViewerImage> images;
        for (auto &i : art)
            images.push_back({i.title, i.studio, i.cover, gfx::kCanvasUv});
        std::get<ImageViewer>(tools_).set_images(std::move(images));
        std::get<QueueEditor>(tools_).set_queue({{"a", "Amber Coast"},
                                                 {"b", "Golden Tide"},
                                                 {"c", "After Hours"},
                                                 {"d", "Fog Signal"},
                                                 {"e", "Sun Shower"}});
        std::get<QRDisplay>(tools_).encode("https://github.com/BlackBearRevived/ps5-homebrew-ui");
        std::get<ConflictDialog>(tools_).open("Map.png   8 MB   Today",
                                              "Map.png   5 MB   Yesterday", "Map copy.png");
        std::get<RichTextView>(tools_).set_document(
            {{"Field notes\n", FontRole::serif, "", cover(1)},
             {"\nBeyond the inlet, the ", FontRole::regular, ""},
             {"western ridge", FontRole::semibold, "ridge"},
             {" catches the last light. Take a lantern before crossing.\n\n", FontRole::regular,
              ""},
             {"Route 04   /   3.2 km\n", FontRole::mono, ""},
             {"\nLook for the tower by the ", FontRole::regular, ""},
             {"old ferry", FontRole::semibold, "ferry"},
             {" and follow the path inland.", FontRole::regular, ""}});
        std::get<SaveSlotBrowser>(tools_).set_slots(
            {{"a", "At the pier", "Today", "3 h 14 m", cover(2)},
             {"b", "Ridge camp", "Yesterday", "2 h 35 m", cover(3)},
             {"c", "The beacon", "Monday", "1 h 08 m", cover(4)}});
        players_ = {{"p1", "Sunny", false, 2, cover(1)}, {"p2", "River", true, 18, cover(5)}};
        std::get<PartyLobby>(tools_).set_players(players_, 4, "p1");
        std::apply([](auto &...tool) { (tool.set_bounds(kPageArea), ...); }, tools_);
        for (auto shot : shots)
            tour_.push_back({.7f, action_bit(Action::west), Direction::none, shot});
    }
    const char *title() const override
    {
        return "Tools";
    }
    const char *summary() const override
    {
        return result_.empty() ? tips[current_] : result_.c_str();
    }
    const char *variant() const override
    {
        return titles[current_];
    }
    void restyle(const Theme &t, bool reduced) override
    {
        auto apply = [&](auto &tool)
        {
            tool.style.theme = t;
            tool.style.reduced_motion = reduced;
        };
        std::apply([&](auto &...tool) { (apply(tool), ...); }, tools_);
    }
    void enter() override
    {
        visit(*this,
              [](auto &tool)
              {
                  if constexpr (requires { tool.dismiss_prompt(); })
                      tool.dismiss_prompt();
              });
        current_ = 0;
        result_.clear();
    }
    void update(const InputFrame &i, float dt, Feedback &f) override
    {
        if (current_ == 13)
            update_party(i, f);
        if (!typing() && i.is_pressed(Action::west))
        {
            current_ = (current_ + 1) % std::size(titles);
            result_.clear();
            f.play(audio::Cue::tab);
        }
        else
        {
            Event e = Event::none;
            if (current_ == 7 && i.motion && i.is_held(Action::r3) && !i.is_pressed(Action::north))
            {
                auto tilt = i;
                tilt.stick_x = std::abs(i.yaw) > .035f ? std::clamp(-i.yaw, -1.f, 1.f) : 0;
                tilt.stick_y = std::abs(i.pitch) > .035f ? std::clamp(-i.pitch, -1.f, 1.f) : 0;
                e = std::get<ImageViewer>(tools_).handle(tilt, f);
            }
            else if (current_ == 7 && i.is_pressed(Action::north))
            {
                std::get<ImageViewer>(tools_).rotate_clockwise();
                f.play(audio::Cue::tab);
            }
            else
                visit(*this, [&](auto &tool) { e = tool.handle(i, f); });
            if (e != Event::none)
                result_.clear();
            if (e == Event::activated)
            {
                switch (current_)
                {
                case 0:
                {
                    auto request = std::get<DeviceBrowser>(tools_).request;
                    result_ = request == DeviceBrowser::Request::refresh ? "Discovery refreshed"
                              : request == DeviceBrowser::Request::pair  ? "Pairing requested"
                                                                         : "Connection requested";
                    break;
                }
                case 1:
                    result_ = std::to_string(std::get<FilePicker>(tools_).selection().size()) +
                              " selected";
                    break;
                case 2:
                    result_ = std::get<StorageManager>(tools_).cleanup_requested
                                  ? "Cleanup review requested"
                                  : "Drive selected";
                    break;
                case 3:
                {
                    auto &v = std::get<ConnectionPanel>(tools_);
                    if (v.request != ConnectionPanel::Request::retry)
                        v.set_state("Studio", ConnectionPanel::State::failed, 5, "Cancelled");
                    break;
                }
                case 5:
                    result_ = "Command selected: " + std::get<CommandPalette>(tools_).selected_id();
                    break;
                case 10:
                    result_ = "Preview: " + std::get<ConflictDialog>(tools_).selected_id();
                    break;
                case 11:
                    result_ = "Link selected: " + std::get<RichTextView>(tools_).target();
                    break;
                case 12:
                    result_ = "Save selected";
                    break;
                case 13:
                {
                    auto &lobby = std::get<PartyLobby>(tools_);
                    if (lobby.request == PartyLobby::Request::toggle_ready)
                        players_[0].ready = !players_[0].ready;
                    else if (local_party_)
                        result_ = "Sign in another controller to join";
                    else
                        players_.push_back(
                            {"guest" + std::to_string(players_.size()), "Guest", false, 12});
                    lobby.set_players(players_, 4, "p1");
                    break;
                }
                default:
                    break;
                }
            }
        }
        visit(*this, [&](auto &tool) { tool.update(dt); });
    }
    void draw(Canvas &c) const override
    {
        visit(*this, [&](auto &tool) { tool.draw(c); });
    }
    void draw_modal(Canvas &c) const override
    {
        visit(*this,
              [&](auto &tool)
              {
                  if constexpr (requires { tool.draw_modal(c); })
                      tool.draw_modal(c);
              });
    }
    bool owns_triggers() const override
    {
        return current_ == 4 || typing();
    }
    std::span<const Hint> hints() const override
    {
        if (typing())
            return keys;
        if (current_ == 4)
            return padHints;
        if (current_ == 7)
            return imageHints;
        if (current_ == 6)
            return logHints;
        return basic;
    }
    std::span<const app::TourStep> tour() const override
    {
        return tour_;
    }
};
} // namespace
std::unique_ptr<Page> make_tools_page(app::Context &c)
{
    return std::make_unique<ToolsPage>(c);
}
} // namespace hui::concepts::gallery
