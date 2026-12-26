// ps5-homebrew-ui - streaming client starter.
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
    bool online = true, stream = false;
    float buffer = 0;
    int quality = 1;

  public:
    App() : Menu("Streaming client", {"Connect", "Toggle network", "Change bitrate", "Reconnect"})
    {
        caption = "SIMULATED SERVICE";
    }
    void activate(int i, Navigator &nav) override
    {
        if (i == 1)
            online = !online;
        if (i == 2)
        {
            quality = (quality + 1) % 3;
            buffer = 0;
        }
        if (!online)
        {
            stream = false;
            buffer = 0;
            if (i != 1)
                nav.present(Notice("Offline. Enable the network first."));
            return;
        }
        if (i == 0 || i == 3)
        {
            stream = i == 3 || !stream;
            buffer = 0;
        }
    }
    void tick(float dt) override
    {
        if (stream)
            buffer = std::min(1.f, buffer + dt / (1 + quality));
        progress = buffer;
        rows[0] = stream ? "Disconnect" : "Connect";
        rows[1] = online ? "Go offline" : "Go online";
        headline = !online      ? "Connection lost"
                   : !stream    ? "Idle"
                   : buffer < 1 ? "Buffering"
                                : "Live";
        detail = std::to_string((quality + 1) * 4) + " Mbps    /    " +
                 std::to_string(static_cast<int>(buffer * 100)) + "% buffered";
    }
};
} // namespace
int main()
{
    return starter::run<App>();
}
