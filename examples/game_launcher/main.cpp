// ps5-homebrew-ui - game launcher starter.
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
    bool game = false;

  public:
    App(std::string title = "")
        : Menu(title.empty() ? "Game launcher" : title, {}), game(!title.empty())
    {
        caption = game ? "GAME DETAILS" : "LIBRARY   /   LOCAL";
        if (game)
            set_rows({"Launch demo", "Return to library"});
        else
            set_rows({"Summit", "Night drive", "Deep space"});
    }
    void activate(int i, Navigator &nav) override
    {
        if (!game)
            nav.push(App(rows[i]));
        else if (i == 0)
            nav.present(Notice("Launch requested for " + title));
        else
            nav.pop();
    }
    void tick(float) override
    {
        headline = game ? title : rows[focus()];
        const char *genres[] = {"Exploration", "Racing", "Strategy"};
        detail = game ? "Installed   /   Local demo" : genres[focus()];
    }
    void paint(Canvas &c) const override
    {
        for (int i = 0; i < 3; ++i)
        {
            const float x = 862 + i * 282.f;
            c.list.material({x, 568, 254, 184}, 22, theme.accent, static_cast<gfx::Material>(i + 1),
                            c.time);
            if (!game && focus() == i)
                c.list.bordered_rect({x - 6, 562, 266, 196}, 26, theme.page.with_alpha(0), 4,
                                     theme.text);
        }
    }
};
} // namespace
int main()
{
    return starter::run<App>();
}
