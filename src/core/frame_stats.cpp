// ps5-homebrew-ui - Frame-time histogram for pacing diagnostics.
// Copyright (C) 2026 BlackBearReloaded
// SPDX-License-Identifier: GPL-3.0-or-later

#include "core/frame_stats.hpp"

#include <algorithm>
#include <cinttypes>
#include <cstdio>

namespace hui
{

namespace
{

constexpr double kEdges[FrameStats::kBuckets - 1] = {8.4, 17.5, 25.0, 34.0, 50.0, 100.0};

} // namespace

int FrameSample::format(char *buffer, std::size_t size) const
{
    return std::snprintf(buffer, size,
                         "hitch frame=%" PRIu64 " design=%s us=%" PRId64 " maintenance=%" PRId64
                         " input=%" PRId64 " ui=%" PRId64 " feedback=%" PRId64 " render=%" PRId64
                         " capture=%" PRId64 " swap=%" PRId64 " upload=%" PRId64 " file=%" PRId64
                         " underruns=%" PRIu64 " audio=%" PRId64 " compose=%" PRId64
                         " draws=%zu texture_bytes=%zu trigger=%d log_submit=%" PRId64
                         " log_write=%" PRId64 " music_read=%" PRId64 " music_open=%" PRId64
                         " music_decode=%" PRId64,
                         number, design, total_us, maintenance_us, input_us, ui_us, feedback_us,
                         render_us, capture_us, swap_us, upload_us, file_us, underruns, audio_us,
                         compose_us, draws, texture_bytes, trigger, log_submit_us, log_write_us,
                         music_read_us, music_open_us, music_decode_us);
}

void HitchTrace::add(const FrameSample &frame)
{
    // A trigger can also be a trailing frame in an earlier window.
    for (std::size_t i = 0; i < count_; ++i)
    {
        auto &window = windows_[(head_ + i) % kCapacity];
        if (window.remaining)
        {
            window.samples[window.count++] = frame;
            --window.remaining;
        }
    }
    // Keep raw timings in the histogram and context. Only the synchronous
    // reporting cost can feed back into the decision to emit another window.
    const auto cost = frame.total_us - std::clamp(frame.log_submit_us, std::int64_t{0},
                                                  std::max(frame.maintenance_us, std::int64_t{0}));
    if (cost >= threshold_ &&
        (policy_ == Policy::each || count_ == 0 || cost > windows_[head_].peak))
    {
        if (policy_ == Policy::worst)
            count_ = 0;
        if (count_ == kCapacity)
        {
            head_ = (head_ + 1) % kCapacity;
            --count_;
            ++dropped_;
        }
        auto &window = windows_[(head_ + count_++) % kCapacity];
        window.peak = cost;
        std::copy_n(previous_.begin(), history_, window.samples.begin());
        window.count = history_;
        window.samples[window.count++] = frame;
        window.samples[window.count - 1].trigger = true;
        window.remaining = kContext;
    }
    if (history_ == kContext)
    {
        std::move(previous_.begin() + 1, previous_.end(), previous_.begin());
        --history_;
    }
    previous_[history_++] = frame;
}

std::span<const FrameSample> HitchTrace::take(bool flush)
{
    const auto &window = windows_[head_];
    if (!count_ || (window.remaining && !flush))
        return {};
    --count_;
    head_ = (head_ + 1) % kCapacity;
    return {window.samples.data(), window.count};
}

std::size_t FrameStats::bucket_for(double milliseconds)
{
    for (std::size_t index = 0; index < FrameStats::kBuckets - 1; ++index)
    {
        if (milliseconds < kEdges[index])
            return index;
    }
    return FrameStats::kBuckets - 1;
}

void FrameStats::add(double milliseconds)
{
    if (milliseconds < 0.0)
        milliseconds = 0.0;
    ++buckets_[bucket_for(milliseconds)];
    ++count_;
    total_ms_ += milliseconds;
    if (milliseconds > max_ms_)
        max_ms_ = milliseconds;
}

void FrameStats::reset()
{
    *this = FrameStats{};
}

double FrameStats::mean_ms() const
{
    return count_ != 0 ? total_ms_ / static_cast<double>(count_) : 0.0;
}

int FrameStats::format(char *buffer, std::size_t size) const
{
    const auto &b = buckets_;
    return std::snprintf(
        buffer, size, "frames=%llu mean=%.2fms max=%.2fms hist=%llu,%llu,%llu,%llu,%llu,%llu,%llu",
        static_cast<unsigned long long>(count_), mean_ms(), max_ms_,
        static_cast<unsigned long long>(b[0]), static_cast<unsigned long long>(b[1]),
        static_cast<unsigned long long>(b[2]), static_cast<unsigned long long>(b[3]),
        static_cast<unsigned long long>(b[4]), static_cast<unsigned long long>(b[5]),
        static_cast<unsigned long long>(b[6]));
}

} // namespace hui
