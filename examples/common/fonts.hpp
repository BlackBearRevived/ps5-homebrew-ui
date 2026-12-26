// ps5-homebrew-ui - Load the packaged font set for desktop rendering.
// Copyright (C) 2026 BlackBearReloaded
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once
#include "core/save_file.hpp"
#include "gfx/renderer.hpp"
#include "ui/fonts.hpp"
#include <array>
namespace desktop
{
struct FontSet
{
    hui::ui::Fonts fonts;
    std::array<hui::gfx::Font, 7> faces;
    bool load(hui::gfx::Renderer &renderer, const std::string &assets)
    {
        const char *names[] = {"inter-regular",    "inter-semibold", "montserrat-medium",
                               "dejavu-sans-mono", "press-start-2p", "patrick-hand",
                               "dejavu-serif"};
        hui::ui::FontRef *refs[] = {&fonts.regular, &fonts.semibold, &fonts.display, &fonts.mono,
                                    &fonts.pixel,   &fonts.hand,     &fonts.serif};
        for (std::size_t i = 0; i < faces.size(); ++i)
        {
            std::string bytes;
            if (!hui::save::read_file(assets + "/fonts/" + names[i] + ".huifont", &bytes) ||
                !faces[i].load(bytes))
                return false;
            if (i)
                faces[i].add_fallback(&faces[0], fonts.regular.texture);
            *refs[i] = {&faces[i], renderer.batch().create_font_texture(faces[i])};
        }
        return true;
    }
};
} // namespace desktop
