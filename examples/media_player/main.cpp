// ps5-homebrew-ui - media player starter.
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
    bool playing = false;
    int track = 0;
    const char *tracks[3] = {"Harbor lights", "Long shadows", "Night train"};

  public:
    App()
        : Menu("Media player",
               {"Play", "Next track", "Previous track", "Seek +15 seconds", "Restart"})
    {
        caption = "PLAYLIST   /   03";
    }
    void activate(int i, Navigator &) override
    {
        if (i == 0)
            playing = !playing;
        if (i == 1 || i == 2)
        {
            track = (track + (i == 1 ? 1 : 2)) % 3;
            progress = 0;
        }
        if (i == 3)
            progress = std::min(1.f, progress + 15.f / 180);
        if (i == 4)
            progress = 0;
    }
    void tick(float dt) override
    {
        if (playing)
            progress += dt / 180;
        if (progress >= 1)
        {
            track = (track + 1) % 3;
            progress = 0;
        }
        rows[0] = playing ? "Pause" : "Play";
        headline = tracks[track];
        detail = std::string(playing ? "Playing" : "Paused") + "    /    " +
                 std::to_string(static_cast<int>(180 * progress)) + " of 180 seconds";
    }
    void paint(Canvas &c) const override
    {
        Menu::paint(c);
        for (int i = 0; i < 60; ++i)
        {
            float h = 12 + std::abs(std::sin(i * 1.31f + progress * 60)) * 74;
            c.list.rounded_rect({862 + i * 14.f, 640 - h, 8, h}, 4,
                                i < progress * 60 ? theme.accent : theme.text_muted);
        }
    }
};
} // namespace
int main()
{
    return starter::run<App>();
}
