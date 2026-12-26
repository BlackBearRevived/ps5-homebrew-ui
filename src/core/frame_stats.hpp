// ps5-homebrew-ui - Frame-time histogram for pacing diagnostics.
// Copyright (C) 2026 BlackBearReloaded
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <span>

namespace hui
{

// CPU wall time between swaps. Upload and file work are nested in the
// stages that called them. The design ID must have static storage.
struct FrameSample
{
    std::uint64_t number = 0;
    const char *design = "";
    std::int64_t total_us = 0;
    std::int64_t maintenance_us = 0;
    std::int64_t input_us = 0;
    std::int64_t ui_us = 0;
    std::int64_t feedback_us = 0;
    std::int64_t render_us = 0;
    std::int64_t capture_us = 0;
    std::int64_t swap_us = 0;
    std::int64_t upload_us = 0;
    std::int64_t file_us = 0;
    std::uint64_t underruns = 0;
    std::int64_t audio_us = 0;   // mix time on the audio thread, excluding output waits
    std::int64_t compose_us = 0; // subset of render_us
    std::size_t draws = 0;
    std::size_t texture_bytes = 0;
    std::int64_t log_submit_us = 0; // subset of maintenance
    std::int64_t log_write_us = 0;  // completed background writes
    std::int64_t music_read_us = 0, music_open_us = 0, music_decode_us = 0;
    bool trigger = false; // set on the triggering sample in each returned window

    int format(char *buffer, std::size_t size) const;
};

// Fixed storage. The default retains the worst hitch per report for compatibility.
class HitchTrace
{
  public:
    static constexpr std::int64_t kThresholdUs = 33333;
    static constexpr std::size_t kCapacity = 8;
    enum class Policy
    {
        worst,
        each
    };
    HitchTrace() = default;
    explicit HitchTrace(Policy policy, std::int64_t threshold_us = kThresholdUs)
        : policy_(policy), threshold_(threshold_us > 0 ? threshold_us : kThresholdUs)
    {
    }
    std::size_t dropped() const
    {
        return dropped_;
    }
    void add(const FrameSample &frame);
    // Preserve incomplete windows across reports. Flush a partial trace
    // only on shutdown. Each call consumes one window. The returned view
    // lasts until the next add().
    std::span<const FrameSample> take(bool flush = false);

  private:
    static constexpr std::size_t kContext = 2;
    std::array<FrameSample, kContext> previous_{};
    struct Window
    {
        std::array<FrameSample, 2 * kContext + 1> samples{};
        std::size_t count = 0;
        std::size_t remaining = 0;
        std::int64_t peak = 0;
    };
    std::array<Window, kCapacity> windows_{};
    Policy policy_ = Policy::worst;
    std::int64_t threshold_ = kThresholdUs;
    std::size_t history_ = 0;
    std::size_t count_ = 0;
    std::size_t head_ = 0;
    std::size_t dropped_ = 0;
};

// Accumulates frame times and formats a one-line summary for the app log.
// Bucket upper edges (ms): 8.4 | 17.5 | 25 | 34 | 50 | 100 | above. At 60 Hz
// a healthy frame lands in bucket 1; anything later is a visible hitch.
class FrameStats
{
  public:
    static constexpr std::size_t kBuckets = 7;

    void add(double milliseconds);
    void reset();

    std::uint64_t count() const
    {
        return count_;
    }
    double mean_ms() const;
    double max_ms() const
    {
        return max_ms_;
    }
    const std::array<std::uint64_t, kBuckets> &buckets() const
    {
        return buckets_;
    }

    // "frames=600 mean=16.67ms max=17.10ms hist=0,598,2,0,0,0,0"; returns the
    // snprintf result.
    int format(char *buffer, std::size_t size) const;

    static std::size_t bucket_for(double milliseconds);

  private:
    std::array<std::uint64_t, kBuckets> buckets_{};
    std::uint64_t count_ = 0;
    double total_ms_ = 0.0;
    double max_ms_ = 0.0;
};

} // namespace hui
