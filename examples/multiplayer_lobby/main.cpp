// ps5-homebrew-ui - multiplayer lobby starter.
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
    std::array<bool, 4> ready{};
    int players = 2;

  public:
    App()
        : Menu("Multiplayer lobby", {"Toggle host ready", "Toggle guest ready", "Add guest",
                                     "Remove guest", "Start match"})
    {
        caption = "LOCAL PARTY   /   04";
    }
    void activate(int i, Navigator &nav) override
    {
        if (i == 0)
            ready[0] = !ready[0];
        if (i == 1)
            for (int p = 1; p < players; ++p)
                ready[p] = !ready[p];
        if (i == 2 && players < 4)
            ready[players++] = false;
        if (i == 3 && players > 1)
            --players;
        if (i == 4)
            nav.present(Notice(players > 1 && std::all_of(ready.begin(), ready.begin() + players,
                                                          [](bool b) { return b; })
                                   ? "Match started"
                                   : "Two or more ready players required"));
    }
    void tick(float) override
    {
        headline = std::to_string(players) + " players";
        detail =
            std::to_string(std::count(ready.begin(), ready.begin() + players, true)) + " ready";
    }
    void paint(Canvas &c) const override
    {
        for (int i = 0; i < players; ++i)
        {
            auto x = 950 + i * 190.f;
            c.list.circle(x, 629, 53, ready[i] ? theme.success : theme.surface_high);
            text(c.list, c.fonts.semibold, "P" + std::to_string(i + 1), x, 641, 32, theme.text,
                 gfx::Align::center);
            text(c.list, c.fonts.regular, ready[i] ? "Ready" : "Waiting", x, 743, 25, theme.text,
                 gfx::Align::center);
        }
    }
};
} // namespace
int main()
{
    return starter::run<App>();
}
