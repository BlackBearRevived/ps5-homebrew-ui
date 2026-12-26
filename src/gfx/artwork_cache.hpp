// ps5-homebrew-ui - Bounded, asynchronous artwork loading for a catalog.
// Copyright (C) 2026 BlackBearReloaded
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "gfx/draw_list.hpp"

#include <pthread.h>

#include <condition_variable>
#include <cstddef>
#include <cstdint>
#include <deque>
#include <functional>
#include <mutex>
#include <optional>
#include <span>
#include <string>
#include <unordered_map>
#include <vector>

namespace hui::gfx
{

using ArtworkId = std::uint64_t;

struct ArtworkRequest
{
    ArtworkId id;
    std::string path;
};

enum class ArtworkStatus : std::uint8_t
{
    missing,
    pending,
    ready,
    unavailable,
};

struct ArtworkPalette
{
    Color dominant{}, accent{}, foreground{1, 1, 1, 1};
    bool valid = false;
};
ArtworkPalette extract_palette(std::span<const std::uint8_t> rgba, int width, int height);

struct Artwork
{
    ArtworkStatus status = ArtworkStatus::missing;
    std::uint32_t texture = 0;
    float aspect = 1.0f;
    float brightness = 0.0f;
    ArtworkPalette palette{};
};

struct ArtworkLimits
{
    std::size_t texture_bytes = 24u << 20;
    std::size_t requests = 48;
    int max_dimension = 1024;
};

// Own on the render thread. Decode runs on a single worker. Texture creation
// and deletion only call the supplied backend on the owning thread. Handle
// lifetimes end when pump() or select() evicts an entry, so look up each frame.
class ArtworkCache
{
  public:
    struct Pixels
    {
        int width = 0;
        int height = 0;
        std::vector<std::uint8_t> rgba;
        float brightness = 0.0f;
        ArtworkPalette palette{};
    };

    using Upload = std::function<std::uint32_t(const Pixels &)>;
    // On the first strip the handle is zero. Return a new handle, then the
    // same handle on subsequent strips. Zero signals failure.
    using UploadRows =
        std::function<std::uint32_t(const Pixels &, std::uint32_t, int first, int rows)>;
    using Release = std::function<void(std::uint32_t)>;
    using Decode = std::function<Pixels(const std::string &, int)>;

    ArtworkCache(Upload upload, Release release, ArtworkLimits limits = {}, Decode decode = {});
    ArtworkCache(UploadRows upload, Release release, std::size_t strip_bytes, ArtworkLimits limits,
                 Decode decode = {});
    ~ArtworkCache();
    ArtworkCache(const ArtworkCache &) = delete;
    ArtworkCache &operator=(const ArtworkCache &) = delete;

    // Highest priority first. Changing the path for an ID invalidates it.
    // Jobs outside the window are cancelled, including completions in flight.
    void select(std::span<const ArtworkRequest> requests);
    // Mark only a failed request for another attempt on the next select().
    void retry_unavailable(ArtworkId id);
    void pump(std::size_t uploads = 1);
    Artwork get(ArtworkId id) const;
    std::size_t bytes() const
    {
        return bytes_;
    }
    std::size_t peak_bytes() const
    {
        return peak_bytes_;
    }

  private:
    struct Entry
    {
        Artwork artwork;
        std::string path;
        std::uint64_t ticket = 0;
        std::uint64_t touched = 0;
        std::size_t bytes = 0;
        bool wanted = false;
        std::size_t priority = 0; // smaller is closer to focus
    };

    struct Job
    {
        ArtworkRequest request;
        std::uint64_t ticket;
    };

    struct Completion
    {
        ArtworkId id;
        std::uint64_t ticket;
        Pixels pixels;
    };
    struct Staging
    {
        Completion result;
        std::uint32_t texture = 0;
        int row = 0;
    };
    void cancel_upload();
    void upload_strip();

    static void *worker_entry(void *self);
    void worker();
    void release_entry(const Entry &entry);
    bool make_room(std::size_t bytes, ArtworkId except);

    Upload upload_;
    UploadRows upload_rows_;
    std::size_t strip_bytes_ = 0;
    std::optional<Staging> staging_;
    Release release_;
    Decode decode_;
    ArtworkLimits limits_;
    std::unordered_map<ArtworkId, Entry> entries_;
    std::uint64_t ticket_ = 0;
    std::uint64_t clock_ = 0;
    std::size_t bytes_ = 0;
    std::size_t peak_bytes_ = 0;

    pthread_t thread_{};
    bool started_ = false;
    bool stopping_ = false;
    std::mutex mutex_;
    std::condition_variable wake_;
    std::deque<Job> jobs_;
    std::optional<Job> current_;
    std::optional<Completion> complete_;
};

} // namespace hui::gfx
