// ps5-homebrew-ui - Shareable theme packs and runtime gallery.
// Copyright (C) 2026 BlackBearReloaded
// SPDX-License-Identifier: GPL-3.0-or-later

#include "core/save_file.hpp"
#include "ui/theme_pack.hpp"
#include <cstdio>

int main(int argc, char **argv)
{
    if (argc != 3)
        return 2;
    hui::ui::ThemePack pack;
    if (auto error = hui::ui::read_theme_pack(argv[1], pack); !error.empty())
    {
        std::fprintf(stderr, "Invalid theme pack (%s)\n", error.c_str());
        return 1;
    }
    hui::ui::ThemeLibrary library;
    library.load(argv[2]);
    if (auto error = library.save(pack); !error.empty())
    {
        std::fprintf(stderr, "Export failed (%s)\n", error.c_str());
        return 1;
    }
    std::puts(pack.id.c_str());
}
