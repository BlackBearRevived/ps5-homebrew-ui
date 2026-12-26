// ps5-homebrew-ui - Coverage for navigator, diagnostics and preview services.
// Copyright (C) 2026 BlackBearReloaded
// SPDX-License-Identifier: GPL-3.0-or-later

#include "concept_fixture.hpp"
#include "app/shell.hpp"
#include "concepts/components/page.hpp"
#include "audio/mixer.hpp"
#include "ui/components/focus_group.hpp"
#include "ui/navigator.hpp"

namespace
{
using namespace hui;
using namespace hui::ui;
struct TestScreen : Screen
{
    explicit TestScreen(int &value) : value_(value)
    {
    }
    std::string_view name() const override
    {
        return "Test";
    }
    void draw(Canvas &) const override
    {
    }
    int focus() const override
    {
        return value_;
    }
    void restore(int id) override
    {
        value_ = id;
    }
    bool handle(Navigator &nav, const InputFrame &input, Feedback &) override
    {
        if (input.is_pressed(Action::confirm))
        {
            nav.pop();
            ++value_;
        }
        return false;
    }
    int &value_;
};

TEST(NavigationStack, RetainsFocusAndDoesNotSendBackTwice)
{
    Navigator nav;
    int first = 5, second = 3, dialog = 0, child = 0;
    Feedback fx;
    EXPECT_FALSE(nav.pop());
    EXPECT_TRUE(nav.push(TestScreen(first)));
    EXPECT_TRUE(nav.push(TestScreen(second)));
    first = 8;
    nav.present(TestScreen(dialog));
    second = 9;
    EXPECT_FALSE(nav.push(TestScreen(child)));
    nav.present(TestScreen(child));
    EXPECT_EQ(nav.size(), 4u);
    InputFrame input;
    input.pressed = action_bit(Action::confirm) | action_bit(Action::back);
    EXPECT_TRUE(nav.handle(input, fx));
    EXPECT_EQ(child, 1);
    EXPECT_EQ(dialog, 0);
    EXPECT_EQ(nav.size(), 3u);
    input.pressed = action_bit(Action::back);
    EXPECT_TRUE(nav.handle(input, fx));
    EXPECT_FALSE(nav.modal());
    EXPECT_EQ(second, 3);
    EXPECT_TRUE(nav.handle(input, fx));
    EXPECT_EQ(first, 5);
    EXPECT_FALSE(nav.handle(input, fx));
    EXPECT_EQ(nav.size(), 1u);
}

class DeveloperTools : public hui::testing::ConceptFixture
{
};
TEST_F(DeveloperTools, ConsoleNavigatorRoutesThroughNestedModals)
{
    auto page = concepts::gallery::make_layout_page(context_);
    page->restyle(*find_theme("cinema"), false);
    page->enter();
    Inspector trace;
    Canvas canvas{frame_.scene, fonts_};
    auto step = [&](InputFrame input, const char *owner, bool modal)
    {
        page->update(input, 0.016f, feedback_);
        canvas.list.clear();
        trace.begin("Layout");
        canvas.list.trace = &trace;
        page->draw(canvas);
        EXPECT_EQ(trace.input_owner, owner);
        EXPECT_EQ(trace.modal, modal);
    };
    step(press(Action::north), "Game library", false);
    step(nav(Direction::down), "Game library", false);
    step(press(Action::confirm), "Game details", false);
    step(press(Action::confirm), "Launch options", true);
    step(press(Action::confirm), "Confirm launch", true);
    step(press(Action::back), "Launch options", true);
    step(press(Action::back), "Game details", false);
    step(press(Action::back), "Game library", false);
    step(press(Action::back), "Layout", false);
    EXPECT_FALSE(page->owns_triggers());
}
TEST_F(DeveloperTools, FocusRoutesIncludeOverridesAndSkipDisabledControls)
{
    FocusGroup group;
    group.add({1, {10, 10, 50, 50}});
    group.add({2, {80, 10, 50, 50}});
    group.add({3, {150, 10, 50, 50}});
    group.set_enabled(3, false);
    group.set_neighbour(1, Direction::right, kNeighbourNone);
    group.set_focus(1);
    Inspector trace;
    Canvas canvas{frame_.scene, fonts_};
    canvas.list.trace = &trace;
    trace.begin("menu");
    group.draw(canvas);
    EXPECT_EQ(trace.unreachable, 1u);
    EXPECT_EQ(group.focus(), 1);
    group.set_neighbour(1, Direction::right, 2);
    trace.begin("menu");
    group.draw(canvas);
    EXPECT_EQ(trace.unreachable, 0u);
    EXPECT_EQ(group.neighbour(Direction::right), 2);
}
TEST_F(DeveloperTools, TraceIsScopedAndDetectsClippedAndMissingText)
{
    Inspector trace;
    trace.begin("screen");
    auto &list = frame_.scene;
    list.trace = &trace;
    list.push_clip({100, 100, 8, 12});
    text(list, fonts_.regular, "Long string \xf4\x8f\xbf\xbf", 100, 120, 24, {});
    EXPECT_EQ(trace.overflow, 1u);
    EXPECT_EQ(trace.missing_glyphs, 1u);
    list.pop_clip();
    int a = 0, b = 1;
    Navigator nav;
    nav.push(TestScreen(a));
    nav.present(TestScreen(b));
    Canvas canvas{list, fonts_};
    nav.draw(canvas);
    EXPECT_TRUE(trace.modal);
    EXPECT_EQ(trace.input_owner, "Test");
    list.clear();
    EXPECT_EQ(list.trace, nullptr);
}

TEST_F(DeveloperTools, PreviewResolvesDesignAndThemeAndRejectsInvalidIDs)
{
    app::Shell shell(fonts_, catalog_, "", 0);
    EXPECT_TRUE(shell.preview("library", "cinema"));
    EXPECT_STREQ(shell.concept_at(shell.current()).info().id, "library");
    EXPECT_EQ(shell.settings().theme_id, "cinema");
    EXPECT_FALSE(shell.preview("invalid", "cinema"));
    EXPECT_FALSE(shell.preview("components", "invalid"));
    shell.set_offline(true);
    EXPECT_TRUE(shell.offline());
    EXPECT_TRUE(shell.preview("transfers", ""));
    shell.toggle_inspector();
    shell.update(idle(), 0.01f);
    shell.rehearse();
    EXPECT_TRUE(shell.preview("components", "acrylic"));
    shell.preview_layout(true, true);
    shell.update(idle(), 0.01f);
    shell.rehearse();
    EXPECT_TRUE(shell.settings().large_text);
    EXPECT_TRUE(shell.settings().reduced_motion);
}
TEST(InspectorAudio, ActiveCueMaskClearsWhenVoicesFinish)
{
    audio::Mixer mixer;
    audio::SoundBank bank;
    std::int16_t buffer[2048]{};
    bank.play(mixer, audio::SoundSet::glass, {audio::Cue::focus});
    mixer.render(buffer, 64);
    EXPECT_NE(mixer.active_cues(), 0u);
    for (int i = 0; i < 100; ++i)
        mixer.render(buffer, 1024);
    EXPECT_EQ(mixer.active_cues(), 0u);
}
} // namespace
