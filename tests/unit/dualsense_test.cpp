// ps5-homebrew-ui - DualSense profiles, pointer motion, scrolling and tactile feedback.
// Copyright (C) 2026 BlackBearReloaded
// SPDX-License-Identifier: GPL-3.0-or-later

#include "component_fixture.hpp"
#include "ui/components/country_picker.hpp"
#include "core/dualsense.hpp"
#include "ui/components/tools.hpp"
#include "app/shell.hpp"
namespace
{
using namespace hui;
using DualSenseTest = hui::testing::ComponentFixture;
TEST(DualSense, SwipeOncePerContactWithVerticalLock)
{
    InputTracker tracker;
    PadSample p;
    p.connected = true;
    auto move = [&](float x, float y)
    {
        p.finger = {x, y, 1, true};
        return tracker.update({&p, 1}, 100);
    };
    EXPECT_EQ(move(.9f, .2f).swipe, Direction::none);
    EXPECT_EQ(move(.5f, .2f).swipe, Direction::left);
    EXPECT_EQ(move(.1f, .2f).swipe, Direction::none);
    p.finger = {};
    tracker.update({&p, 1}, 110);
    move(.1f, .9f);
    EXPECT_GT(move(.1f, .4f).scroll, 0);
    EXPECT_EQ(move(.9f, .4f).swipe, Direction::none);
}
TEST(DualSense, InterceptionBlocksMotionAndStaleContact)
{
    InputTracker tracker;
    PadSample p;
    p.connected = true;
    p.finger = {.9f, .1f, 3, true};
    p.motion = true;
    p.yaw = 1;
    tracker.update({&p, 1}, 0);
    p.buttons = pad_bits::kIntercepted;
    auto lost = tracker.update({&p, 1}, 1);
    EXPECT_TRUE(lost.intercepted);
    EXPECT_FALSE(lost.motion);
    EXPECT_FALSE(lost.finger.down);
    p.buttons = 0;
    p.finger.x = .1f;
    auto back = tracker.update({&p, 1}, 2);
    EXPECT_FALSE(back.finger.down);
    EXPECT_EQ(back.swipe, Direction::none);
}
TEST(DualSense, ProfilesRemapAndSuppressHeldButtons)
{
    InputTracker t;
    PadSample p;
    p.connected = true;
    p.buttons = pad_bits::kCross;
    p.right_x = 230;
    auto normal = t.update({&p, 1}, 0);
    auto fine = controller_profiles()[1].settings;
    std::swap(fine.bindings[4], fine.bindings[5]);
    t.set_settings(fine);
    auto held = t.update({&p, 1}, 10);
    EXPECT_EQ(held.pressed, 0u);
    EXPECT_LT(held.stick2_x, normal.stick2_x);
    p.buttons = 0;
    t.update({&p, 1}, 20);
    p.buttons = pad_bits::kCross;
    EXPECT_TRUE(t.update({&p, 1}, 30).is_pressed(Action::back));
}
TEST(DualSense, CursorSourcesClampAndIgnoreDrift)
{
    PadPointer cursor;
    InputFrame f;
    f.connected = true;
    f.motion = true;
    f.yaw = .01f;
    cursor.update(f, .02f, true);
    EXPECT_FLOAT_EQ(cursor.x, .5f);
    f.yaw = 1;
    cursor.update(f, .02f, true);
    EXPECT_LT(cursor.x, .5f);
    f.finger = {.7f, .4f, 0, true};
    cursor.update(f, .02f, true);
    EXPECT_FLOAT_EQ(cursor.x, .7f);
    f.finger = {};
    f.stick2_x = 1;
    for (int j = 0; j < 50; ++j)
        cursor.update(f, .02f, false);
    EXPECT_FLOAT_EQ(cursor.x, 1.f);
}
TEST(DualSense, InertiaIsOptionalAndStopsOnFocusLoss)
{
    MomentumScroll scroll;
    InputFrame f;
    f.connected = true;
    f.stick_y = 1;
    float step = scroll.update(f, .02f);
    EXPECT_GT(scroll.update(f, .02f), step);
    f.stick_y = 0;
    EXPECT_GT(scroll.update(f, .02f), 0);
    EXPECT_EQ(scroll.update(f, .02f, true), 0);
    f.scroll = -.1f;
    EXPECT_LT(scroll.update(f, .02f), 0);
    f.focus_lost = true;
    EXPECT_EQ(scroll.update(f, .02f), 0);
}
TEST(DualSense, StrongPatternPreemptsDetentAndStops)
{
    PatternPlayer player;
    player.play(Haptic::success);
    float first = player.tick(.05f);
    EXPECT_GT(first, 0);
    player.play(Haptic::detent);
    EXPECT_EQ(player.tick(.05f), 0);
    EXPECT_GT(player.tick(.1f), first);
    EXPECT_EQ(player.tick(.02f), 0);
    player.play(Haptic::error);
    EXPECT_GT(player.tick(.1f), 0);
    player.stop();
    EXPECT_EQ(player.tick(.1f), 0);
}
TEST_F(DualSenseTest, ResistanceIsRenewedOnlyDuringAHold)
{
    ui::GamepadTester pad;
    auto input = press(Action::jump_next);
    pad.handle(input, feedback_);
    EXPECT_GT(feedback_.resistance, 0);
    feedback_.clear();
    input.focus_lost = true;
    pad.handle(input, feedback_);
    EXPECT_EQ(feedback_.resistance, 0);
    feedback_.clear();
    pad.handle(press(Action::r3), feedback_);
    EXPECT_TRUE(feedback_.next_profile);
}
TEST_F(DualSenseTest, DisconnectedScreenIgnoresNavigationUntilReconnect)
{
    app::Shell shell(fonts_, catalog_, ::testing::TempDir() + "hui-dualsense", 0);
    shell.update(idle(), kFrame);
    auto page = shell.current();
    InputFrame lost{};
    lost.focus_lost = true;
    shell.update(lost, kFrame);
    auto next = press(Action::page_next);
    next.connected = false;
    shell.update(next, kFrame);
    EXPECT_EQ(shell.current(), page);
    shell.update(idle(), kFrame);
    EXPECT_EQ(shell.current(), page);
    shell.update(press(Action::page_next), kFrame);
    EXPECT_NE(shell.current(), page);
}
TEST_F(DualSenseTest, MotionOnlyMovesFocusUntilConfirm)
{
    auto aim = press(Action::r3);
    aim.motion = true;
    aim.yaw = -2;
    ui::Keyboard keyboard;
    keyboard.set_focus(0, 0);
    ui::CountryPicker atlas;
    atlas.enter();
    auto before = atlas.focused().code;
    for (int j = 0; j < 12; ++j)
    {
        keyboard.update(.02f);
        atlas.update(.02f);
        keyboard.handle(aim, feedback_);
        atlas.handle(aim, feedback_);
        EXPECT_TRUE(keyboard.typed().empty());
    }
    EXPECT_GT(keyboard.focus_key(), 0);
    EXPECT_NE(atlas.focused().code, before);
    EXPECT_TRUE(atlas.selected_code().empty());
}
TEST(DualSense, ClickCancelsGesturesAndMotionDoesNotDriftOnAnEmptyRead)
{
    InputTracker tracker;
    PadSample sample;
    sample.connected = true;
    sample.motion = true;
    sample.pitch = .6f;
    sample.finger = {.8f, .2f, 1, true};
    tracker.update({&sample, 1}, 0);
    sample.buttons = pad_bits::kTouchpad;
    sample.finger.x = .1f;
    auto frame = tracker.update({&sample, 1}, 1000);
    EXPECT_TRUE(frame.is_pressed(Action::touch));
    EXPECT_EQ(frame.swipe, Direction::none);
    EXPECT_FALSE(frame.finger.down);
    EXPECT_FLOAT_EQ(tracker.update({}, 2000).pitch, 0);
}
TEST_F(DualSenseTest, InterruptingAHoldDiscardsPartialProgress)
{
    ui::HoldButton button;
    button.style.action = Action::jump_next;
    auto held = press(Action::jump_next);
    button.handle(held, feedback_);
    button.update(.5f);
    held.focus_lost = true;
    button.handle(held, feedback_);
    held.focus_lost = false;
    button.handle(held, feedback_);
    button.update(.8f);
    EXPECT_NE(button.handle(held, feedback_), ui::Event::activated);
}
} // namespace
