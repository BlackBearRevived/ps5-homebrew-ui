// ps5-homebrew-ui - Bounded asynchronous diagnostic output.
// Copyright (C) 2026 BlackBearReloaded
// SPDX-License-Identifier: GPL-3.0-or-later

#include "core/frame_log.hpp"

#include <cstdarg>

namespace hui
{
void FrameLog::Report::append(const char *format, ...)
{
    if (count >= std::size(lines))
        return;
    va_list args;
    va_start(args, format);
    std::vsnprintf(lines[count], sizeof(lines[0]), format, args);
    va_end(args);
    ++count;
}

FrameLog::FrameLog(Clock clock, Sink sink) : clock_(clock), sink_(sink)
{
    started_ = pthread_create(
                   &worker_, nullptr,
                   [](void *self) -> void *
                   {
                       static_cast<FrameLog *>(self)->run();
                       return nullptr;
                   },
                   this) == 0;
}

FrameLog::~FrameLog()
{
    finish();
}

bool FrameLog::submit(const Report &report)
{
    {
        const std::lock_guard lock(mutex_);
        if (!started_ || stopping_ || count_ == queue_.size() ||
            report.count > std::size(report.lines))
        {
            ++dropped_;
            return false;
        }
        queue_[(head_ + count_) % queue_.size()] = report;
        ++count_;
    }
    wake_.notify_one();
    return true;
}

void FrameLog::finish()
{
    if (!started_)
        return;
    {
        const std::lock_guard lock(mutex_);
        stopping_ = true;
    }
    wake_.notify_one();
    pthread_join(worker_, nullptr);
    started_ = false;
}

void FrameLog::run()
{
    for (;;)
    {
        Report report;
        {
            std::unique_lock lock(mutex_);
            wake_.wait(lock, [&] { return stopping_ || count_; });
            if (!count_)
                return;
            report = queue_[head_];
            head_ = (head_ + 1) % queue_.size();
            --count_;
        }
        const auto start = clock_();
        for (std::size_t i = 0; i < report.count; ++i)
            sink_(report.lines[i]);
        write_us_.fetch_add(clock_() - start, std::memory_order_relaxed);
    }
}
} // namespace hui
