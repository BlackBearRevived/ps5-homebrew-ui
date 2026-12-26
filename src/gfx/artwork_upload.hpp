// ps5-homebrew-ui - OpenGL strip uploads for the asynchronous artwork cache.
// Copyright (C) 2026 BlackBearReloaded
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "gfx/artwork_cache.hpp"
#include "gfx/gl_batch.hpp"

namespace hui::gfx
{
inline constexpr std::size_t kArtworkStripBytes = 512u << 10;

// The cache owns any existing handle and releases it on failure. Only the
// first strip allocates storage. Small textures use one populated allocation.
inline std::uint32_t upload_artwork_rows(GlBatch &batch, const ArtworkCache::Pixels &pixels,
                                         std::uint32_t texture, int first, int rows)
{
    const bool allocate = texture == 0;
    if (allocate)
        texture = batch.create_texture(pixels.width, pixels.height,
                                       rows == pixels.height ? pixels.rgba.data() : nullptr);
    if (texture && rows != pixels.height)
    {
        glBindTexture(GL_TEXTURE_2D, texture);
        glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
        glTexSubImage2D(GL_TEXTURE_2D, 0, 0, first, pixels.width, rows, GL_RGBA, GL_UNSIGNED_BYTE,
                        pixels.rgba.data() + static_cast<std::size_t>(first) * pixels.width * 4);
    }
    if (glGetError() != GL_NO_ERROR)
    {
        if (allocate && texture)
            glDeleteTextures(1, &texture);
        return 0;
    }
    return texture;
}
} // namespace hui::gfx
