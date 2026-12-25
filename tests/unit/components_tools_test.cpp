// ps5-homebrew-ui - Controller tools for homebrew applications.
// Copyright (C) 2026 BlackBearReloaded
// SPDX-License-Identifier: GPL-3.0-or-later

#include "component_fixture.hpp"
#include "concepts/components/page.hpp"
#include "ui/components/image_viewer.hpp"
#include "ui/components/tools.hpp"

namespace
{
using namespace hui;
using namespace hui::ui;
using ToolsTest = hui::testing::ComponentFixture;

TEST_F(ToolsTest, GalleryReservesTriggersOnlyDuringTestingAndTyping)
{
    auto page = concepts::gallery::make_tools_page(context_);
    page->restyle(themes().front(), false);
    page->enter();
    EXPECT_FALSE(page->owns_triggers());
    for (int i = 0; i < 4; ++i)
        page->update(press(Action::west), kFrame, feedback_);
    EXPECT_STREQ(page->variant(), "Gamepad tester");
    EXPECT_TRUE(page->owns_triggers());
    page->update(press(Action::west), kFrame, feedback_);
    EXPECT_FALSE(page->owns_triggers());
    page->update(press(Action::north), kFrame, feedback_);
    EXPECT_TRUE(page->owns_triggers());
    page->update(press(Action::back), kFrame, feedback_);
    EXPECT_FALSE(page->owns_triggers());
}

TEST_F(ToolsTest, DeviceRefreshKeepsFocusAndOfflineCannotConnect)
{
    DeviceBrowser b;
    b.set_devices({{"a", "A", 1, true, false}});
    EXPECT_EQ(b.handle(press(Action::confirm), feedback_), Event::activated);
    EXPECT_EQ(b.request, DeviceBrowser::Request::pair);
    b.set_devices({{"b", "B"}, {"a", "A", 5, true, true}});
    EXPECT_EQ(b.selected_id(), "a");
    b.handle(press(Action::confirm), feedback_);
    EXPECT_EQ(b.request, DeviceBrowser::Request::connect);
    b.set_devices({{"b", "B"}});
    EXPECT_EQ(b.handle(press(Action::confirm), feedback_), Event::refused);
    b.set_devices({});
    b.handle(press(Action::north), feedback_);
    EXPECT_EQ(b.request, DeviceBrowser::Request::refresh);
}
TEST_F(ToolsTest, PickerFiltersBookmarksAndMarksAcrossFolders)
{
    FilePicker p;
    p.set_entries({{"txt", "", "hidden.txt"},
                   {"a", "", "A.OGG"},
                   {"d", "", "Folder", true},
                   {"d/b", "d", "B.ogg"}},
                  "", {".ogg"});
    EXPECT_EQ(p.selected_id(), "a");
    p.handle(nav(Direction::right), feedback_);
    p.set_bookmarks({"txt", "d"});
    p.handle(nav(Direction::left), feedback_);
    EXPECT_EQ(p.selected_id(), "d");
    p.handle(press(Action::confirm), feedback_);
    EXPECT_EQ(p.folder(), "d");
    p.handle(nav(Direction::right), feedback_);
    EXPECT_EQ(p.handle(press(Action::north), feedback_), Event::activated);
    EXPECT_EQ(p.selection().size(), 2u);
    p.handle(press(Action::back), feedback_);
    EXPECT_EQ(p.selected_id(), "d");
    p.set_entries({}, "root", {}, true);
    EXPECT_EQ(p.handle(press(Action::north), feedback_), Event::activated);
    EXPECT_TRUE(p.selection().contains("root"));
}
TEST_F(ToolsTest, StorageAndConnectionRequests)
{
    StorageManager s;
    s.set_drives({{"usb", "USB", 0, 0, 0, 0}});
    EXPECT_EQ(s.handle(press(Action::north), feedback_), Event::refused);
    s.set_drives({{"usb", "USB", 100, 20, 40, 10}});
    EXPECT_EQ(s.handle(press(Action::north), feedback_), Event::activated);
    EXPECT_TRUE(s.cleanup_requested);
    ConnectionPanel p;
    using State = ConnectionPanel::State;
    p.set_state("host", State::connecting, 2);
    p.update(2);
    EXPECT_EQ(p.state(), State::timeout);
    EXPECT_EQ(p.handle(press(Action::confirm), feedback_), Event::activated);
    EXPECT_EQ(p.state(), State::reconnecting);
    EXPECT_EQ(p.request, ConnectionPanel::Request::retry);
    p.handle(press(Action::confirm), feedback_);
    EXPECT_EQ(p.request, ConnectionPanel::Request::cancel);
    p.set_state("host", State::connected);
    p.update(90);
    EXPECT_EQ(p.state(), State::connected);
    p.handle(press(Action::confirm), feedback_);
    EXPECT_EQ(p.request, ConnectionPanel::Request::disconnect);
}
TEST_F(ToolsTest, SearchRespectsDisabledCommandsAndBackClearsFilter)
{
    CommandPalette p;
    p.set_commands({{"a", "A", "one"}, {"b", "B", "two", false}});
    p.search("TWO");
    EXPECT_EQ(p.handle(press(Action::confirm), feedback_), Event::refused);
    p.search("missing");
    EXPECT_TRUE(p.selected_id().empty());
    p.handle(press(Action::back), feedback_);
    EXPECT_EQ(p.selected_id(), "a");
    p.handle(press(Action::north), feedback_);
    EXPECT_TRUE(p.typing());
    p.dismiss_prompt();
    EXPECT_FALSE(p.typing());
}
TEST_F(ToolsTest, QueueMovesGroupAndRestoresFocus)
{
    QueueEditor q;
    q.set_queue({{"a", "A"}, {"b", "B"}, {"c", "C"}});
    q.handle(nav(Direction::right), feedback_);
    q.handle(nav(Direction::down), feedback_);
    q.handle(nav(Direction::right), feedback_);
    q.handle(press(Action::confirm), feedback_);
    q.handle(nav(Direction::down), feedback_);
    EXPECT_EQ(q.entries()[0].id, "c");
    EXPECT_EQ(q.selected_id(), "b");
    q.handle(press(Action::confirm), feedback_);
    EXPECT_TRUE(q.undo());
    EXPECT_EQ(q.entries()[0].id, "a");
    EXPECT_EQ(q.focus(), 1);
    EXPECT_FALSE(q.undo());
}
TEST_F(ToolsTest, ConflictsDefaultToSkipAndResetBetweenBatches)
{
    ConflictDialog d;
    d.open("a", "b", "x");
    d.handle(press(Action::north), feedback_);
    EXPECT_TRUE(d.apply_all);
    for (int i = 0; i < 3; ++i)
        d.handle(nav(Direction::down), feedback_);
    d.handle(press(Action::confirm), feedback_);
    EXPECT_TRUE(d.typing());
    d.open("c", "d", "y");
    EXPECT_FALSE(d.typing());
    EXPECT_FALSE(d.apply_all);
    EXPECT_EQ(d.choice(), ConflictDialog::Choice::skip);
}
TEST_F(ToolsTest, PinsClearOnRemovalAndOnlyOpenSlotsInvite)
{
    SaveSlotBrowser s;
    s.set_slots({{"a", "A", "Today", "1h"}});
    s.handle(press(Action::north), feedback_);
    EXPECT_EQ(s.comparison, "a");
    s.set_slots({});
    EXPECT_TRUE(s.comparison.empty());
    PartyLobby p;
    p.set_players({{"me", "A"}}, 2, "me");
    p.handle(press(Action::confirm), feedback_);
    EXPECT_EQ(p.request, PartyLobby::Request::toggle_ready);
    p.handle(nav(Direction::down), feedback_);
    p.handle(press(Action::confirm), feedback_);
    EXPECT_EQ(p.request, PartyLobby::Request::invite);
}
TEST_F(ToolsTest, EqualizerClampsAndResets)
{
    Equalizer e;
    e.set_gains({99, -20});
    EXPECT_EQ(e.gains()[1], -12);
    EXPECT_EQ(e.handle(nav(Direction::right), feedback_), Event::refused);
    e.handle(press(Action::north), feedback_);
    EXPECT_EQ(e.gains(), Equalizer::Gains{});
}
TEST_F(ToolsTest, LogStaysBoundedWhilePaused)
{
    VirtualLog l(100);
    using S = VirtualLog::Severity;
    for (int i = 0; i < 10000; ++i)
        l.append(i % 2 ? S::info : S::error, "Disk");
    EXPECT_EQ(l.count(), 100u);
    l.filter(S::error, "disk");
    EXPECT_EQ(l.count(), 50u);
    l.handle(nav(Direction::up), feedback_);
    for (int i = 0; i < 100; ++i)
        l.append(S::warning, "network");
    EXPECT_FALSE(l.following());
    EXPECT_EQ(l.count(), 0u);
    l.handle(press(Action::confirm), feedback_);
    EXPECT_TRUE(l.following());
}
TEST_F(ToolsTest, RichLinksAndControllerFocus)
{
    RichTextView r;
    r.set_document({{"A", FontRole::regular, "one"}, {"B", FontRole::regular, "two"}});
    r.handle(nav(Direction::right), feedback_);
    EXPECT_EQ(r.target(), "two");
    EXPECT_EQ(r.handle(press(Action::confirm), feedback_), Event::activated);
    GamepadTester g;
    auto i = press(Action::confirm);
    i.focus_lost = true;
    EXPECT_NE(g.handle(i, feedback_), Event::activated);
}
TEST_F(ToolsTest, QRMatchesVersionFourByteModeReference)
{
    QRDisplay q;
    ASSERT_TRUE(q.encode("https://example.org"));
    // FNV-1a over row-major modules from python-qrcode, level L, mask 0, no border.
    std::uint32_t hash = 2166136261u;
    for (int y = 0; y < 33; ++y)
        for (int x = 0; x < 33; ++x)
            hash = (hash ^ q.dark(x, y)) * 16777619u;
    EXPECT_EQ(hash, 0xd2ed60fbu);
    EXPECT_TRUE(q.encode(std::string(78, 'x')));
    EXPECT_FALSE(q.encode(std::string(79, 'x')));
    EXPECT_FALSE(q.dark(0, 0));
}
TEST_F(ToolsTest, RotationSwapsAxesAndKeepsActualSize)
{
    ImageViewer v;
    v.set_bounds({0, 0, 1200, 700});
    v.set_images({{"A", "B", 12, gfx::kFullUv, 2.f, 800}});
    v.rotate_clockwise();
    v.set_mode(ZoomMode::actual, true);
    EXPECT_FLOAT_EQ(v.picture_rect().h, 800);
    EXPECT_FLOAT_EQ(v.picture_rect().w, 400);
    for (int i = 0; i < 3; ++i)
        v.rotate_clockwise();
    EXPECT_EQ(v.images()[0].quarter_turns, 0);
}
TEST_F(ToolsTest, DrawToolsInEveryTheme)
{
    auto draw = [&](auto &&widget)
    {
        widget.set_bounds({96, 236, 1728, 716});
        for (const auto &theme : themes())
        {
            widget.style.theme = theme;
            widget.update(kFrame);
            auto c = canvas();
            widget.draw(c);
            expect_drawn("Tools");
        }
    };
    draw(DeviceBrowser{});
    draw(FilePicker{});
    draw(StorageManager{});
    draw(ConnectionPanel{});
    draw(CommandPalette{});
    draw(QueueEditor{});
    draw(ConflictDialog{});
    draw(PartyLobby{});
    draw(SaveSlotBrowser{});
    draw(Equalizer{});
    draw(GamepadTester{});
    draw(VirtualLog{});
    draw(QRDisplay{});
    draw(RichTextView{});
    DeviceBrowser devices;
    devices.set_devices({{"a", "Studio", 2, true, true}});
    draw(devices);
    FilePicker files;
    files.set_entries({{"a", "", "Music", true}});
    draw(files);
    StorageManager storage;
    storage.set_drives({{"a", "USB", 100, 30, 25, 15}});
    draw(storage);
    ConnectionPanel connection;
    connection.set_state("Studio", ConnectionPanel::State::connecting);
    draw(connection);
    CommandPalette commands;
    commands.set_commands({{"a", "Start", "Play"}});
    draw(commands);
    QueueEditor queue;
    queue.set_queue({{"a", "First"}});
    draw(queue);
    ConflictDialog conflict;
    conflict.open("A", "B", "C");
    draw(conflict);
    PartyLobby party;
    party.set_players({{"a", "Alex"}}, 4, "a");
    draw(party);
    SaveSlotBrowser saves;
    saves.set_slots({{"a", "Start", "Yesterday", "10m", 1}});
    draw(saves);
    VirtualLog log;
    log.append(VirtualLog::Severity::warning, "Disk");
    draw(log);
    QRDisplay qr;
    qr.encode("https://example.org");
    draw(qr);
    RichTextView article;
    article.set_document({{"Example", FontRole::mono, "link", 1}});
    draw(article);
}
} // namespace
