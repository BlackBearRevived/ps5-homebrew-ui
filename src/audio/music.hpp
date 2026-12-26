// ps5-homebrew-ui - Background music: a shuffled playlist of OGG Vorbis songs.
// Copyright (C) 2026 BlackBearReloaded
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "audio/mixer.hpp"
#include "audio/stream_ring.hpp"

#include <pthread.h>
#include <atomic>
#include <condition_variable>
#include <mutex>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

struct stb_vorbis;

namespace hui::audio
{

// One Vorbis file decoded from memory. By default it loops forever (LOOPSTART
// / LOOPLENGTH comments pick the loop, else the whole file); a playlist song
// plays once instead and decode() reports the end by returning short.
class MusicTrack
{
  public:
    ~MusicTrack();

    // Takes the whole file; returns an error, or "" on success. 48 kHz only.
    std::string open(std::string data);
    void set_looping(bool looping)
    {
        looping_ = looping;
    }
    // Decodes stereo frames into out (mono is duplicated). Returns fewer than
    // frames only at the end of a non-looping song or on a broken stream.
    int decode(float *out, int frames);

    unsigned loop_start() const
    {
        return loop_start_;
    }
    unsigned loop_end() const
    {
        return loop_end_;
    }

  private:
    std::string data_;
    stb_vorbis *vorbis_ = nullptr;
    int channels_ = 0;
    bool looping_ = true;
    unsigned position_ = 0; // sample frames decoded so far
    unsigned loop_start_ = 0;
    unsigned loop_end_ = 0; // exclusive
    std::vector<float> scratch_;
};

// Plays every song in the music folder one after another, with a short pause
// between them, then starts over. The order is shuffled once per app launch.
// One loader opens the next track while a decoder keeps the ring about 0.7 s ahead.
// The game thread controls ducking and samples completed worker operations.
class MusicPlayer
{
  public:
    MusicPlayer();
    ~MusicPlayer();
    // Stop the mixer consumer before destroying the player.
    void stop();

    struct Stats
    {
        std::int64_t read_us = 0, open_us = 0, decode_us = 0;
        unsigned starts = 0, prefetched = 0, skipped = 0;
    };

    // Lists the songs in directory (*.ogg, in a shuffled order from seed) and
    // attaches the music stream to the mixer (call before the audio thread
    // starts). Waits for the first buffer or an exhausted playlist. Call once.
    // Returns how many songs were found, including any unplayable entries.
    int init(Mixer &mixer, const std::string &directory, std::uint64_t seed);

    // Lowers the music under a sting for a moment.
    void duck();
    void pump(float dt);
    // Worker totals since the preceding pump. The first sample includes priming.
    const Stats &stats() const
    {
        return stats_;
    }
    std::size_t buffered() const
    {
        return ring_.available();
    }
    std::int64_t read_us() const
    {
        return stats_.read_us;
    }

    // The song playing now (file name without .ogg), or "".
    const std::string &current() const
    {
        const auto index = current_.load(std::memory_order_relaxed);
        return index < playlist_.size() ? playlist_[index] : empty_;
    }
    int songs() const
    {
        return static_cast<int>(playlist_.size());
    }
    // The shuffled play order (file names without .ogg).
    const std::vector<std::string> &playlist() const
    {
        return playlist_;
    }

  private:
    void run();
    void load_ahead();
    bool promote();
    void fill();
    bool prepare();
    void apply_gain(float seconds);

    Mixer *mixer_ = nullptr;
    Stats stats_;
    std::atomic<std::int64_t> read_us_{0}, open_us_{0}, decode_us_{0};
    std::atomic<unsigned> starts_{0}, prefetched_{0}, skipped_{0};
    pthread_t thread_{};
    std::atomic<bool> stopping_{false};
    std::mutex mutex_;
    std::condition_variable ready_;
    bool started_ = false, primed_ = false;
    bool loader_started_ = false;
    std::string directory_;
    std::vector<std::string> playlist_;
    std::size_t next_ = 0; // index in playlist_ of the song after this one
    StreamRing ring_{1u << 16};
    std::unique_ptr<MusicTrack> track_;
    std::unique_ptr<MusicTrack> prepared_;
    std::size_t prepared_index_ = 0;
    std::atomic<std::size_t> current_{static_cast<std::size_t>(-1)};
    std::string empty_;
    int gap_frames_ = 0; // silence still to write before the next song
    int failures_ = 0;   // songs in a row that could not be opened
    float duck_ = 0.0f;  // seconds of ducking left
    std::vector<float> buffer_;
};

} // namespace hui::audio
