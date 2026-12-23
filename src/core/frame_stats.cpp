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
                         " underruns=%" PRIu64,
                         number, design, total_us, maintenance_us, input_us, ui_us, feedback_us,
                         render_us, capture_us, swap_us, upload_us, file_us, underruns);
}

void HitchTrace::add(const FrameSample &frame)
{
    if (frame.total_us >= kThresholdUs && frame.total_us > peak_)
    {
        peak_ = frame.total_us;
        std::copy_n(previous_.begin(), history_, trace_.begin());
        count_ = history_;
        trace_[count_++] = frame;
        remaining_ = kContext;
    }
    else if (remaining_ != 0)
    {
        trace_[count_++] = frame;
        --remaining_;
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
    if (remaining_ && !flush)
        return {};
    const auto count = count_;
    count_ = 0;
    remaining_ = 0;
    peak_ = 0;
    return {trace_.data(), count};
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
