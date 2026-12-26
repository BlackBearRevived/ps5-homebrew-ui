// ps5-homebrew-ui - Bounded asynchronous diagnostic output.
// Copyright (C) 2026 BlackBearReloaded
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <pthread.h>

#include <array>
#include <atomic>
#include <condition_variable>
#include <cstdint>
#include <cstdio>
#include <mutex>

namespace hui
{
// One producer. Queue complete windows so overload never splits a report.
// No allocation, formatting or output under the queue lock.
class FrameLog
{
  public:
    struct Report
    {
        char lines[7][384]{};
        std::size_t count = 0;

        void append(const char *format, ...) __attribute__((format(printf, 2, 3)));
    };
    using Clock = std::int64_t (*)();
    using Sink = void (*)(const char *);
    FrameLog(Clock clock, Sink sink);
    ~FrameLog();
    bool submit(const Report &report);
    void finish();
    bool active() const
    {
        return started_;
    }
    std::size_t dropped() const
    {
        return dropped_;
    }
    std::int64_t take_write_us()
    {
        return write_us_.exchange(0, std::memory_order_relaxed);
    }

  private:
    void run();
    Clock clock_;
    Sink sink_;
    std::array<Report, 12> queue_{};
    std::mutex mutex_;
    std::condition_variable wake_;
    std::size_t head_ = 0, count_ = 0, dropped_ = 0;
    std::atomic<std::int64_t> write_us_{0};
    pthread_t worker_{};
    bool started_ = false, stopping_ = false;
};
} // namespace hui
