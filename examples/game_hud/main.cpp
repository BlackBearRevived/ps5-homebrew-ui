// ps5-homebrew-ui - game hud starter.
// Copyright (C) 2026 BlackBearReloaded
// SPDX-License-Identifier: GPL-3.0-or-later

#include <cmath>
#include <filesystem>
#include "../common/starter.hpp"

namespace
{
using namespace starter;
class App final : public Menu
{
    int hp = 100, ammo = 12, score = 0;
    float pulse = 0;

  public:
    App() : Menu("Game HUD", {"Fire", "Take damage", "Reload", "Heal", "Restart"})
    {
        caption = "COMBAT   /   TRAINING";
    }
    void activate(int i, Navigator &) override
    {
        if (i == 4)
        {
            hp = 100;
            ammo = 12;
            score = 0;
            return;
        }
        if (!hp)
            return;
        if (i == 0 && ammo)
        {
            --ammo;
            score += 50;
            pulse = 1;
        }
        if (i == 1)
            hp = std::max(0, hp - 20);
        if (i == 2)
            ammo = 12;
        if (i == 3)
            hp = std::min(100, hp + 20);
    }
    void tick(float dt) override
    {
        pulse = std::max(0.f, pulse - 4 * dt);
        progress = hp / 100.f;
        headline = hp ? "Score   " + std::to_string(score) : "Knocked out";
        detail = "HP   " + std::to_string(hp) + "    /    Ammo   " + std::to_string(ammo);
    }
    void paint(Canvas &c) const override
    {
        Menu::paint(c);
        for (int i = 0; i < 12; ++i)
            c.list.rounded_rect({862 + i * 34.f, 566, 24, 58}, 5,
                                i < ammo ? theme.accent : theme.surface_high);
        c.list.ring(1480, 600, 36 + pulse * 14, 4, theme.text);
        c.list.circle(1480, 600, 4, theme.danger);
    }
};
} // namespace
int main()
{
    return starter::run<App>();
}
