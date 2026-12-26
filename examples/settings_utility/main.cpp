// ps5-homebrew-ui - settings utility starter.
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
    int volume = 50;
    bool captions = true, reduce = false;

  public:
    App()
        : Menu("Settings",
               {"Volume +10", "Volume -10", "Captions", "Reduce motion", "Reset defaults"})
    {
        caption = "PREFERENCES   /   SESSION";
    }
    void activate(int i, Navigator &) override
    {
        if (i < 2)
            volume = std::clamp(volume + (i ? -10 : 10), 0, 100);
        if (i == 2)
            captions = !captions;
        if (i == 3)
            reduce = !reduce;
        if (i == 4)
        {
            volume = 50;
            captions = true;
            reduce = false;
        }
        group.style.reduced_motion = reduce;
    }
    void tick(float) override
    {
        rows[2] = captions ? "Captions   On" : "Captions   Off";
        rows[3] = reduce ? "Reduce motion   On" : "Reduce motion   Off";
        progress = volume / 100.f;
        headline = "Volume   " + std::to_string(volume) + "%";
        detail = reduce ? "Reduced motion" : "Standard motion";
    }
};
} // namespace
int main()
{
    return starter::run<App>();
}
