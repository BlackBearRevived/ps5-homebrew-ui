// ps5-homebrew-ui - Rendering and motion regression tests.
// Copyright (C) 2026 BlackBearReloaded
// SPDX-License-Identifier: GPL-3.0-or-later

#include "gfx/artwork_cache.hpp"
#include "gfx/effects.hpp"
#include "ui/components/transition.hpp"
#include "concept_fixture.hpp"
#include "concepts/render_lab.hpp"
#include <gtest/gtest.h>
#include <limits>

namespace
{
using namespace hui::gfx;
using namespace hui::ui;

TEST(Rendering, PaletteRejectsTruncationAndIgnoresTransparentPixels)
{
    const std::uint8_t rgba[] = {255, 255, 255, 255, 255, 255, 255, 230,
                                 0,   0,   255, 255, 255, 0,   0,   0};
    EXPECT_FALSE(extract_palette(rgba, 3, 2).valid);
    EXPECT_FALSE(extract_palette({}, -1, 1).valid);
    EXPECT_FALSE(extract_palette(std::span(rgba).last(4), 1, 1).valid);
    const auto p = extract_palette(rgba, 2, 2);
    EXPECT_TRUE(p.valid);
    EXPECT_FLOAT_EQ(p.dominant.g, 1);
    EXPECT_FLOAT_EQ(p.accent.b, 1);
    EXPECT_FLOAT_EQ(p.accent.r, 0);
    EXPECT_FLOAT_EQ(p.foreground.g, 0);
}

TEST(Rendering, EffectsScopeBothMeshesAndInstancesAndRestoreState)
{
    DrawList list;
    const Rect r{0, 0, 100, 80};
    list.rounded_rect(r, 2, {});
    list.push_transform(2, 0, 0, 5, 10);
    list.push_perspective(r, 0.3f, 0.2f, 500);
    list.rounded_rect(r, 2, {});
    list.push_mask(r, Reveal::organic, 2);
    list.rounded_rect(r, 2, {});
    const float xy[] = {0, 0, 1, 0, 1, 1};
    list.polygon(xy, 3, {});
    list.pop_effect();
    list.polygon(xy, 3, {});
    list.pop_effect();
    list.pop_transform();
    list.rounded_rect(r, 2, {});
    const auto &runs = list.runs();
    ASSERT_EQ(runs.size(), 6u);
    EXPECT_EQ(runs[0].effects, 0u);
    EXPECT_EQ(runs[1].effects, runs[4].effects);
    EXPECT_EQ(runs[2].effects, runs[3].effects);
    EXPECT_EQ(runs[5].effects, 0u);
    const auto &state = list.effects(runs[3].effects);
    EXPECT_TRUE(state.masked);
    EXPECT_FLOAT_EQ(state.progress, 1);
    EXPECT_FLOAT_EQ(state.cx, 105);
    EXPECT_FLOAT_EQ(state.inverse_distance, 0.001f);
    EXPECT_FLOAT_EQ(state.mask.h, 160);
    list.push_mask(r, Reveal::circle, 0);
    list.clear();
    list.circle(3, 3, 2, {});
    EXPECT_EQ(list.runs().front().effects, 0u);
}

TEST(Rendering, QualityFallsBackToPlainGeometryAndPreservesUVs)
{
    DrawList list;
    for (auto q : {Quality::gameplay, Quality::balanced, Quality::full})
    {
        list.clear();
        list.quality = q;
        list.push_opacity(0.5f);
        list.material({0, 0, 20, 20}, 4, {}, Material::metal);
        list.displace(7, {0, 0, 20, 20}, kCanvasUv, Displacement::heat, 1);
        ASSERT_EQ(list.instances().size(), 2u);
        EXPECT_EQ(list.instances()[0].params[3],
                  static_cast<float>(budget(q).materials ? Shape::material : Shape::rounded_rect));
        const auto &image = list.instances()[1];
        EXPECT_EQ(image.params[3],
                  static_cast<float>(budget(q).displacement ? Shape::displacement : Shape::image));
        EXPECT_FLOAT_EQ(image.extra[1], 1);
        EXPECT_FLOAT_EQ(image.extra[3], 0);
        EXPECT_FLOAT_EQ(image.color_top[3], 0.5f);
    }
}

TEST(Rendering, BlurShedsLoadQuicklyAndRecoversSlowly)
{
    AdaptiveBlur blur;
    for (int i = 0; i < 3; ++i)
        EXPECT_EQ(blur.update(20, 16), 2);
    EXPECT_EQ(blur.update(20, 16), 1);
    for (int i = 0; i < 4; ++i)
        blur.update(22, 16);
    EXPECT_EQ(blur.update(0, 16), 0);
    for (int i = 0; i < 44; ++i)
        EXPECT_EQ(blur.update(10, 16), 0);
    EXPECT_EQ(blur.update(10, 16), 1);
    for (int i = 0; i < 90; ++i)
        EXPECT_EQ(blur.update(10, 16, Quality::balanced), 1);
    EXPECT_EQ(blur.update(10, 16, Quality::gameplay), 0);
}

TEST(Rendering, PathCachesIndependentContoursAndStrokesCurves)
{
    Path p;
    DrawList list;
    p.move_to(0, 0);
    p.line_to(10, 0);
    p.line_to(10, 10);
    p.fill(list, {});
    EXPECT_EQ(list.mesh_vertices().size(), 3u);
    list.clear();
    p.line_to(0, 10);
    p.line_to(0, 0);
    p.close();
    p.move_to(20, 0);
    p.quadratic_to(25, -8, 30, 0);
    p.cubic_to(30, 10, 20, 10, 20, 0);
    p.close();
    p.fill(list, {});
    EXPECT_GT(list.mesh_vertices().size(), 12u);
    p.stroke(list, 2, {});
    EXPECT_GT(list.instances().size(), 8u);
}

TEST(Rendering, ParticlesAreBoundedRepeatableAndRespectReducedMotion)
{
    ParticleEmitter emitter;
    emitter.burst(0, 0, std::numeric_limits<unsigned>::max(), Quality::balanced);
    EXPECT_EQ(emitter.size(), 64u);
    emitter.update(2, 0, 0);
    EXPECT_EQ(emitter.size(), 0u);
    emitter.style.rate = 8;
    emitter.update(0.125f, 5, 6);
    EXPECT_EQ(emitter.size(), 1u);
    emitter.update(0.1f, 0, 0, Quality::full, true);
    EXPECT_EQ(emitter.size(), 0u);
    DrawList list;
    for (int i = 0; i < 2; ++i)
    {
        emitter.reset(5);
        emitter.style.rate = 0;
        emitter.burst(3, 3, 1);
        emitter.update(0.2f, 0, 0);
        emitter.draw(list);
    }
    ASSERT_EQ(list.instances().size(), 2u);
    EXPECT_EQ(list.instances()[0].rect[0], list.instances()[1].rect[0]);
}

TEST(Rendering, GroupReversesWithoutRestartingAndPresetsHonorReducedMotion)
{
    SharedElementGroup<2> group;
    group.elements[0].destination.x = 10;
    group.elements[1].destination.y = 20;
    group.set_expanded(true);
    group.update(0.08f);
    const float p = group.progress();
    EXPECT_GT(p, 0);
    EXPECT_LT(p, 1);
    EXPECT_FLOAT_EQ(group.bounds(0).x * 2, group.bounds(1).y);
    group.set_expanded(false);
    EXPECT_EQ(group.progress(), p);
    group.update(0.016f, true);
    EXPECT_EQ(group.bounds(0).x, 0);
    TransitionStyle style;
    style.apply(MotionPreset::cinematic, true);
    EXPECT_TRUE(style.reduced_motion);
    EXPECT_FLOAT_EQ(style.distance, 0);
    style.apply(MotionPreset::quick);
    EXPECT_FALSE(style.reduced_motion);
    EXPECT_LT(style.duration, motion_timing(MotionPreset::standard).seconds);
}

class RenderLabTest : public hui::testing::ConceptFixture
{
};
TEST_F(RenderLabTest, EachSettingRecordsAndGameplaySkipsGlass)
{
    hui::concepts::RenderLab lab;
    lab.open(0);
    hui::InputFrame input;
    for (int count : {5, 4, 3, 4, 3, 4})
    {
        input.nav = hui::Direction::right;
        for (int j = 0; j < count; ++j)
        {
            ASSERT_TRUE(lab.update(context_, input, 0.016f, feedback_));
            frame_.reset();
            lab.draw(context_, frame_);
            EXPECT_EQ(frame_.glass, frame_.scene.quality != Quality::gameplay);
            EXPECT_FALSE(frame_.scene.empty());
        }
        input.nav = hui::Direction::down;
        lab.update(context_, input, 0.016f, feedback_);
    }
}
} // namespace
