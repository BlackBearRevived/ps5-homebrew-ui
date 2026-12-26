// ps5-homebrew-ui - Frame-time histogram tests.
// Copyright (C) 2026 BlackBearReloaded
// SPDX-License-Identifier: GPL-3.0-or-later

#include "core/frame_stats.hpp"
#include "core/frame_log.hpp"

#include <gtest/gtest.h>

#include <string>
#include <atomic>
#include <thread>
#include <vector>
#include <chrono>

namespace
{

TEST(HitchTrace, KeepsWorstFrameAndNeighboursAcrossReportBoundary)
{
    hui::HitchTrace trace;
    for (unsigned i = 1; i <= 10; ++i)
        trace.add({.number = i, .total_us = i == 4 ? 40000 : 16667});
    trace.add({.number = 11, .design = "library", .total_us = 82320, .upload_us = 5210});
    trace.add({.number = 12, .total_us = 38000});
    EXPECT_TRUE(trace.take().empty());
    trace.add({.number = 13, .total_us = 16667});
    const auto window = trace.take();
    ASSERT_EQ(window.size(), 5u);
    for (unsigned i = 0; i < window.size(); ++i)
        EXPECT_EQ(window[i].number, i + 9);
    char line[360];
    const int length = window[2].format(line, sizeof(line));
    ASSERT_GT(length, 0);
    EXPECT_LT(length, 360);
    EXPECT_NE(std::string(line).find("frame=11 design=library us=82320"), std::string::npos);
    EXPECT_NE(std::string(line).find("upload=5210"), std::string::npos);
    EXPECT_TRUE(trace.take().empty());
    trace.add({.number = 14, .total_us = 35000});
    const auto final = trace.take(true);
    ASSERT_EQ(final.size(), 3u);
    EXPECT_EQ(final.front().number, 12u);
    EXPECT_EQ(final.back().number, 14u);
}

TEST(HitchTrace, NoSpuriousFramesAtStartupOrBelowThreshold)
{
    hui::HitchTrace trace;
    trace.add({.number = 2, .total_us = hui::HitchTrace::kThresholdUs - 1});
    EXPECT_TRUE(trace.take(true).empty());
    trace.add({.number = 3, .total_us = hui::HitchTrace::kThresholdUs});
    EXPECT_EQ(trace.take(true).size(), 2u);
    EXPECT_TRUE(trace.take(true).empty());
}

TEST(HitchTrace, CapturesOverlappingWindowsAndFlushesPartialTail)
{
    hui::HitchTrace trace(hui::HitchTrace::Policy::each, 20000);
    for (unsigned i = 1; i <= 6; ++i)
        trace.add({.number = i,
                   .total_us = i == 3 || i == 4 || i == 6 ? 22000 : 12000,
                   .audio_us = 420,
                   .compose_us = 175,
                   .draws = 7,
                   .texture_bytes = 128});
    for (unsigned i = 1; i <= 2; ++i)
    {
        const auto span = trace.take();
        ASSERT_EQ(span.size(), 5u);
        for (unsigned j = 0; j < span.size(); ++j)
            EXPECT_EQ(span[j].trigger, j == 2);
        EXPECT_EQ(span.front().number, i);
        EXPECT_EQ(span.back().number, i + 4);
        char report[512];
        span[2].format(report, sizeof(report));
        EXPECT_NE(std::string(report).find("audio=420 compose=175 draws=7 texture_bytes=128"),
                  std::string::npos);
    }
    EXPECT_TRUE(trace.take().empty());
    EXPECT_EQ(trace.take(true).size(), 3u);
}

TEST(HitchTrace, OverloadRetainsNewestWindowsAndCountsDroppedOnes)
{
    hui::HitchTrace trace(hui::HitchTrace::Policy::each);
    for (unsigned i = 0; i < hui::HitchTrace::kCapacity + 5; ++i)
        trace.add({.number = i, .total_us = 40000});
    EXPECT_EQ(trace.dropped(), 5u);
    for (unsigned i = 0; i < hui::HitchTrace::kCapacity; ++i)
    {
        auto window = trace.take(true);
        ASSERT_GE(window.size(), 3u);
        EXPECT_EQ(window[2].number, i + 5);
    }
    EXPECT_TRUE(trace.take(true).empty());
}

TEST(HitchTrace, ReportingOverheadDoesNotRetriggerButWorkerTimeNeverMasksHitches)
{
    hui::HitchTrace trace(hui::HitchTrace::Policy::each);
    trace.add({.number = 1141, .total_us = 50078, .maintenance_us = 45870, .log_submit_us = 45800});
    EXPECT_TRUE(trace.take(true).empty());
    trace.add({.number = 1142,
               .total_us = 40000,
               .maintenance_us = 1500,
               .log_submit_us = 1000,
               .log_write_us = 46000,
               .music_read_us = 91601,
               .music_open_us = 640,
               .music_decode_us = 372});
    const auto window = trace.take(true);
    ASSERT_EQ(window.size(), 2u);
    EXPECT_FALSE(window[0].trigger);
    EXPECT_EQ(window[0].total_us, 50078);
    EXPECT_TRUE(window[1].trigger);
    char line[384];
    window[1].format(line, sizeof(line));
    EXPECT_NE(std::string(line).find("log_submit=1000 log_write=46000"), std::string::npos);
    EXPECT_NE(std::string(line).find("music_read=91601 music_open=640 music_decode=372"),
              std::string::npos);
}

TEST(FrameLog, SlowSinkDoesNotBlockSubmissionsAndShutdownDrainsWholeReports)
{
    using namespace std::chrono_literals;
    static std::atomic<bool> blocked, release;
    static std::vector<std::string> lines;
    lines.clear();
    blocked = false;
    release = false;
    hui::FrameLog log(
        []() -> std::int64_t
        {
            static std::int64_t tick = 0;
            return tick += 45000;
        },
        [](const char *line)
        {
            blocked = true;
            const auto limit = std::chrono::steady_clock::now() + 2s;
            while (!release && std::chrono::steady_clock::now() < limit)
                std::this_thread::sleep_for(1ms);
            lines.emplace_back(line);
        });
    ASSERT_TRUE(log.active());
    hui::FrameLog::Report report;
    report.append("start %d", 1);
    report.append("end");
    ASSERT_TRUE(log.submit(report));
    const auto deadline = std::chrono::steady_clock::now() + 2s;
    while (!blocked && std::chrono::steady_clock::now() < deadline)
        std::this_thread::sleep_for(1ms);
    EXPECT_TRUE(blocked);
    std::size_t accepted = 1;
    for (int i = 0; i < 32; ++i)
        if (log.submit(report))
            ++accepted;
    EXPECT_GT(log.dropped(), 0u);
    EXPECT_EQ(accepted + log.dropped(), 33u);
    EXPECT_EQ(log.take_write_us(), 0);
    release = true;
    log.finish();
    EXPECT_EQ(log.take_write_us(), 45000 * static_cast<std::int64_t>(accepted));
    EXPECT_EQ(log.take_write_us(), 0);
    ASSERT_EQ(lines.size(), accepted * 2);
    for (std::size_t i = 0; i < lines.size(); i += 2)
    {
        EXPECT_EQ(lines[i], "start 1");
        EXPECT_EQ(lines[i + 1], "end");
    }
}

TEST(FrameStats, BucketsMatchPacingEdges)
{
    EXPECT_EQ(hui::FrameStats::bucket_for(0.0), 0u);
    EXPECT_EQ(hui::FrameStats::bucket_for(8.3), 0u);
    EXPECT_EQ(hui::FrameStats::bucket_for(16.67), 1u);
    EXPECT_EQ(hui::FrameStats::bucket_for(17.5), 2u);
    EXPECT_EQ(hui::FrameStats::bucket_for(33.3), 3u);
    EXPECT_EQ(hui::FrameStats::bucket_for(49.9), 4u);
    EXPECT_EQ(hui::FrameStats::bucket_for(99.0), 5u);
    EXPECT_EQ(hui::FrameStats::bucket_for(250.0), 6u);
}

TEST(FrameStats, AccumulatesMeanMaxAndHistogram)
{
    hui::FrameStats stats;
    for (int frame = 0; frame < 598; ++frame)
        stats.add(16.67);
    stats.add(33.3);
    stats.add(-1.0);
    EXPECT_EQ(stats.count(), 600u);
    EXPECT_DOUBLE_EQ(stats.max_ms(), 33.3);
    EXPECT_EQ(stats.buckets()[0], 1u);
    EXPECT_EQ(stats.buckets()[1], 598u);
    EXPECT_EQ(stats.buckets()[3], 1u);
    EXPECT_NEAR(stats.mean_ms(), (598 * 16.67 + 33.3) / 600.0, 1e-9);
}

TEST(FrameStats, FormatsOneLineSummaryAndResets)
{
    hui::FrameStats stats;
    stats.add(16.0);
    stats.add(18.0);
    char line[160];
    ASSERT_GT(stats.format(line, sizeof(line)), 0);
    EXPECT_EQ(std::string(line), "frames=2 mean=17.00ms max=18.00ms hist=0,1,1,0,0,0,0");
    stats.reset();
    EXPECT_EQ(stats.count(), 0u);
    EXPECT_DOUBLE_EQ(stats.mean_ms(), 0.0);
}

} // namespace
