// ps5-homebrew-ui - file manager starter.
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
    std::string path;

  public:
    App(std::string folder = "") : Menu("File manager", {}), path(std::move(folder))
    {
        caption = "READ ONLY   /   PACKAGED ASSETS";
        if (path.empty())
            set_rows({"Fonts", "Audio"});
        else if (path == "Fonts")
            set_rows({"inter-regular.huifont", "inter-semibold.huifont", "dejavu-serif.huifont"});
        else
            set_rows({"sfx", "music"});
    }
    void activate(int i, Navigator &nav) override
    {
        if (path.empty())
            nav.push(App(rows[i]));
        else
            nav.present(Notice(headline + "   /   " + detail));
    }
    void tick(float) override
    {
        if (headline == rows[focus()])
            return;
        headline = rows[focus()];
        std::string name = path.empty() ? (focus() == 0 ? "fonts" : "audio")
                                        : (path == "Fonts" ? "fonts/" : "audio/") + headline;
        std::error_code error;
        const auto file = std::filesystem::path(HUI_ASSETS) / name;
        if (std::filesystem::is_directory(file, error))
        {
            int count = 0;
            for (auto it = std::filesystem::directory_iterator(file, error);
                 !error && it != std::filesystem::directory_iterator{}; it.increment(error))
                ++count;
            detail = std::to_string(count) + " entries";
        }
        else
            detail = std::to_string(std::filesystem::file_size(file, error) / 1024) + " KiB";
        if (error)
            detail = "Unavailable";
    }
    void paint(Canvas &c) const override
    {
        c.list.rounded_rect({862, 592, 168, 56}, 14, theme.accent);
        c.list.rounded_rect({862, 614, 300, 164}, 16, theme.focus);
    }
};
} // namespace
int main()
{
    return starter::run<App>();
}
