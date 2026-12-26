// ps5-homebrew-ui - Reusable paths and bounded particle systems.
// Copyright (C) 2026 BlackBearReloaded
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "gfx/draw_list.hpp"
#include <array>

namespace hui::gfx
{
// Build once in local coordinates, then scale and place with push_transform.
// Fill treats each contour as an independent simple polygon.
class Path
{
  public:
    void move_to(float x, float y);
    void line_to(float x, float y);
    void quadratic_to(float cx, float cy, float x, float y);
    void cubic_to(float ax, float ay, float bx, float by, float x, float y);
    void close();
    void fill(DrawList &list, Color color) const;
    void stroke(DrawList &list, float width, Color color) const;

  private:
    struct Contour
    {
        std::vector<float> xy;
        mutable std::vector<std::uint32_t> indices;
        bool closed = false;
    };
    std::vector<Contour> contours_;
};

struct ParticleStyle
{
    float rate = 0; // particles per second, in addition to bursts
    float angle = -1.5707963f, spread = 6.2831853f;
    float speed = 140, gravity = 80, lifetime = 1, radius = 4;
    Color start{1, 1, 1, 1}, end{1, 1, 1, 0};
};

class ParticleEmitter
{
  public:
    ParticleStyle style;
    void reset(std::uint32_t seed = 1);
    void burst(float x, float y, unsigned count, Quality quality = Quality::full);
    void update(float dt, float x, float y, Quality quality = Quality::full, bool reduced = false);
    void draw(DrawList &list) const;
    unsigned size() const
    {
        return count_;
    }

  private:
    struct Particle
    {
        float x, y, vx, vy, age;
    };
    std::array<Particle, budget(Quality::full).particles> particles_{};
    unsigned count_ = 0;
    float remainder_ = 0;
    std::uint32_t seed_ = 1;
    float random();
};
} // namespace hui::gfx
