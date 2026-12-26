// ps5-homebrew-ui - Shareable theme packs and runtime gallery.
// Copyright (C) 2026 BlackBearReloaded
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once
#include "ui/theme.hpp"

#include <array>
#include <string>
#include <vector>

namespace hui::ui
{
// An editable copy of a built-in theme. The pointers in tokens still describe
// the base. view() borrows the pack's own identity until the next edit.
struct ThemePack
{
    std::string id, name;
    Theme tokens{};
    std::string backdrop = "inherit";
    Theme view() const;
};

struct PaletteEntry
{
    const char *key;
    const char *label;
    gfx::Color Theme::*member;
};
std::span<const PaletteEntry> theme_palette();
std::span<const char *const> backdrop_names();
std::span<const char *const> font_names();
std::string color_hex(gfx::Color color);
std::string theme_id(std::string_view name);
bool set_backdrop(ThemePack &pack, std::string_view name);

// Empty means success. Invalid input leaves the destination untouched.
std::string parse_theme_pack(std::string_view json, ThemePack &destination);
std::string theme_json(const ThemePack &pack);
std::string theme_cpp(const ThemePack &pack);
std::string read_theme_pack(const std::string &path, ThemePack &destination);

class ThemeLibrary
{
  public:
    ThemeLibrary();
    ThemeLibrary(const ThemeLibrary &) = delete;
    ThemeLibrary &operator=(const ThemeLibrary &) = delete;
    std::span<const Theme> all() const
    {
        return gallery_;
    }
    const Theme *find(std::string_view id) const;
    ThemePack edit(std::size_t index) const;
    // Load saved packs on startup. Built-in themes are never overwritten.
    std::vector<std::string> load(const std::string &directory);
    std::string save(const ThemePack &pack);

  private:
    struct Slot
    {
        char id[41]{};
        char name[97]{};
        const char *base = nullptr;
        std::string backdrop;
    };
    std::array<Slot, 16> slots_{};
    std::vector<Theme> gallery_;
    std::string directory_;
    std::string install(const ThemePack &pack, bool persist);
};
} // namespace hui::ui
