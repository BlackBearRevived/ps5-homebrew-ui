// ps5-homebrew-ui - Application entry point.
// Copyright (C) 2026 BlackBearReloaded
// SPDX-License-Identifier: GPL-3.0-or-later
//
// Opens the display, controller and audio, then runs the shell every frame:
// read input, update, play the sounds it asked for, draw, present. Lifecycle
// markers and frame pacing are logged for hardware runs.

#include "app/shell.hpp"
#include "app/tour.hpp"
#include "audio/cues.hpp"
#include "audio/mixer.hpp"
#include "audio/music.hpp"
#include "core/frame_stats.hpp"
#include "core/frame_log.hpp"
#include "core/input.hpp"
#include "core/save_file.hpp"
#include "core/settings.hpp"
#include "core/version.hpp"
#include "demo/catalog.hpp"
#include "gfx/canvas.hpp"
#include "gfx/artwork_upload.hpp"
#include "gfx/renderer.hpp"
#include "platform/ps5/audio_out.hpp"
#include "platform/ps5/display_egl.hpp"
#include "platform/ps5/pad.hpp"
#include "platform/ps5/system.hpp"
#include "ui/fonts.hpp"
#include "core/localization.hpp"

#include <cstring>
#include <GL/glcorearb.h>

#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <memory>
#include <span>
#include <string>
#include <vector>

extern "C" void hui_heap_stats(std::size_t *live_bytes, std::size_t *peak_bytes,
                               std::size_t *blocks, std::size_t *failures);

extern "C" int sceSystemServiceParamGetInt(int, int *);
namespace
{

constexpr const char *kAssets = "/app0/assets";
// Settings live in the title's own save area.
constexpr const char *kDataRoot = "/download0/hui";
// Development output (the tour's pictures and report, the log). A title's
// sandbox has no /data, so it lives in the title's own storage. While the
// title runs, a PC can *read* the folder over FTP as
// /mnt/sandbox/<TITLE_ID>_000/download0/hui/dev, but cannot write there.
constexpr const char *kDevRoot = "/download0/hui/dev";
// Requests therefore come in through the install folder, which a PC can
// write: /data/homebrew/<TITLE_ID>/dev/request.txt is /app0/dev/request.txt
// here. One line: "tour <design id|all> <token>" or "quit - <token>". A
// request is honoured once per token (the last one is remembered in kDevRoot).
constexpr const char *kRequestPath = "/app0/dev/request.txt";
// How long a finished tour stays up so the PC can copy its evidence (the
// storage is unmounted when the title closes) before the app closes itself.
constexpr double kCollectSeconds = 240.0;
// Quarter of a quarter: the title's storage is small and a tour takes
// hundreds of pictures. Enough to compare layout and colour with the PC's.
constexpr int kCaptureWidth = 480;
constexpr int kCaptureHeight = 270;

void log_heap(hui::FrameLog::Report &report, std::uint64_t frames)
{
    std::size_t live = 0;
    std::size_t peak = 0;
    std::size_t blocks = 0;
    std::size_t failures = 0;
    hui_heap_stats(&live, &peak, &blocks, &failures);
    report.append("[HUI] heap frames=%llu live=%zu peak=%zu blocks=%zu failures=%zu",
                  static_cast<unsigned long long>(frames), live, peak, blocks, failures);
}

// Opens at *resolution (an index into Settings::kResolutions), falling back
// to 1080p; *resolution reports the mode that opened.
bool open_display(hui::ps5::Display &display, int *resolution)
{
    using hui::Settings;
    const Settings::Resolution &mode = Settings::kResolutions[*resolution];
    if (display.open(mode.width, mode.height))
    {
        hui::sys::log("[HUI] display mode %dx%d", display.width(), display.height());
        return true;
    }
    if (*resolution == 0)
        return false;
    hui::sys::log("[HUI] display mode %s failed, using 1080p", mode.label);
    *resolution = 0;
    return display.open(Settings::kResolutions[0].width, Settings::kResolutions[0].height);
}

bool load_font(hui::gfx::Renderer &renderer, const char *name, hui::gfx::Font *font,
               hui::ui::FontRef *ref)
{
    std::string data;
    const std::string path = std::string(kAssets) + "/fonts/" + name;
    if (!hui::save::read_file(path, &data) || !font->load(data))
    {
        hui::sys::log("[HUI] font %s failed: %s", name, font->error().c_str());
        return false;
    }
    if (std::string_view(name) == "inter-regular.huifont")
        font->discover_system_fonts(hui::i18n::current().language());
    ref->font = font;
    ref->texture = renderer.batch().create_font_texture(*font);
    return true;
}

// The frame as drawn, bottom row first, as a 24-bit BMP (tour pictures).
bool save_picture(const std::string &path, int width, int height)
{
    std::vector<unsigned char> pixels(static_cast<std::size_t>(width) * height * 4);
    glReadPixels(0, 0, width, height, GL_RGBA, GL_UNSIGNED_BYTE, pixels.data());
    const std::uint32_t row = (static_cast<std::uint32_t>(width) * 3 + 3) & ~3u;
    const std::uint32_t size = 54 + row * static_cast<std::uint32_t>(height);
    unsigned char header[54] = {'B', 'M'};
    const auto put = [&](int at, std::uint32_t value)
    {
        for (int i = 0; i < 4; ++i)
            header[at + i] = static_cast<unsigned char>(value >> (8 * i));
    };
    put(2, size);
    put(10, 54);
    put(14, 40);
    put(18, static_cast<std::uint32_t>(width));
    put(22, static_cast<std::uint32_t>(height));
    header[26] = 1;
    header[28] = 24;
    put(34, size - 54);
    std::FILE *file = std::fopen(path.c_str(), "wb");
    if (file == nullptr)
        return false;
    bool ok = std::fwrite(header, 1, sizeof(header), file) == sizeof(header);
    std::vector<unsigned char> line(row);
    for (int y = 0; ok && y < height; ++y)
    {
        const unsigned char *in = pixels.data() + static_cast<std::size_t>(y) * width * 4;
        for (int x = 0; x < width; ++x)
        {
            line[static_cast<std::size_t>(x) * 3 + 0] = in[x * 4 + 2];
            line[static_cast<std::size_t>(x) * 3 + 1] = in[x * 4 + 1];
            line[static_cast<std::size_t>(x) * 3 + 2] = in[x * 4 + 0];
        }
        ok = std::fwrite(line.data(), 1, line.size(), file) == line.size();
    }
    return std::fclose(file) == 0 && ok;
}

} // namespace

int main()
{
    const auto launch_started = hui::sys::monotonic_us();
    using namespace hui;
    sys::log("[HUI] entry");
    sys::log("[HUI] storage dir=%d", save::ensure_directory(kDataRoot) ? 1 : 0);

    // The display opens at the saved resolution (1080p if that fails).
    const Settings saved = app::Shell::load_settings(kDataRoot);
    int resolution = ps5::Display::supports_display_modes() ? saved.resolution : 0;
    ps5::Display display;
    if (!open_display(display, &resolution))
    {
        sys::log("[HUI] fatal: display open failed");
        sys::park();
    }

    gfx::Renderer renderer;
    int language_code = 1;
    if (sceSystemServiceParamGetInt(1, &language_code) == 0)
        i18n::current().set_system(i18n::ps5_language(language_code));
    i18n::current().select(saved.language);
    auto active_language = i18n::current().language();
    gfx::Font regular;

    gfx::Font semibold;
    gfx::Font display_font;
    gfx::Font mono;
    gfx::Font pixel;
    gfx::Font hand;
    gfx::Font serif;
    ui::Fonts fonts;
    if (!renderer.init() ||
        !load_font(renderer, "inter-regular.huifont", &regular, &fonts.regular) ||
        !load_font(renderer, "inter-semibold.huifont", &semibold, &fonts.semibold) ||
        !load_font(renderer, "montserrat-medium.huifont", &display_font, &fonts.display) ||
        !load_font(renderer, "dejavu-sans-mono.huifont", &mono, &fonts.mono) ||
        !load_font(renderer, "press-start-2p.huifont", &pixel, &fonts.pixel) ||
        !load_font(renderer, "patrick-hand.huifont", &hand, &fonts.hand) ||
        !load_font(renderer, "dejavu-serif.huifont", &serif, &fonts.serif))
    {
        sys::log("[HUI] fatal: renderer init failed");
        sys::park();
    }
    demo::Catalog catalog;
    const std::int64_t art_start = sys::monotonic_us();
    if (!catalog.build_covers(renderer, fonts))
        sys::log("[HUI] cover art failed; designs draw without it");
    sys::log("[HUI] cover art %zu covers in %lld ms", catalog.size(),
             static_cast<long long>((sys::monotonic_us() - art_start) / 1000));

    ps5::Pad pad;
    pad.open();
    InputTracker tracker;
    std::array<ps5::Pad, 3> guests;
    std::array<InputTracker, 3> guest_inputs;
    std::array<int, 3> guest_users{-1, -1, -1};
    unsigned profile = 0;
    PatternPlayer patterns;
    audio::Mixer mixer;
    // The music stream attaches to the mixer before the audio thread starts.
    audio::MusicPlayer music;
    const int tracks = music.init(mixer, std::string(kAssets) + "/audio/music",
                                  static_cast<std::uint64_t>(sys::monotonic_us()));
    sys::log("[HUI] music songs=%d primed_frames=%zu", tracks, music.buffered());
    audio::MusicPlayer::Stats music_totals;
    ps5::AudioOut audio_out;
    audio_out.start(mixer);
    audio::SoundBank sounds;
    const auto bank = sounds.load(std::string(kAssets) + "/audio/sfx");
    sys::log("[HUI] sounds files=%d rejected=%d", bank.files, bank.rejected);
    for (const std::string &error : bank.errors)
        sys::log("[HUI] sound rejected %s", error.c_str());

    std::int64_t upload_us = 0;
    std::int64_t max_strip_us = 0;
    std::size_t strips = 0, upload_failures = 0;
    gfx::ArtworkCache artwork(
        [&](const gfx::ArtworkCache::Pixels &pixels, std::uint32_t texture, int first, int rows)
        {
            const auto start = sys::monotonic_us();
            texture = gfx::upload_artwork_rows(renderer.batch(), pixels, texture, first, rows);
            const auto elapsed = sys::monotonic_us() - start;
            upload_us += elapsed;
            if (elapsed > max_strip_us)
                max_strip_us = elapsed;
            ++strips;
            if (!texture)
                ++upload_failures;
            return texture;
        },
        [](std::uint32_t handle) { glDeleteTextures(1, &handle); }, gfx::kArtworkStripBytes,
        {.max_dimension = 1920});
    for (auto *face : {&semibold, &display_font, &mono, &pixel, &hand, &serif})
        face->add_fallback(&regular, fonts.regular.texture);
    app::Shell shell(fonts, catalog, kDataRoot, renderer.glass_texture(), &artwork,
                     "/app0/assets/artwork");
    const std::string version = release_version(read_content_version("/app0/sce_sys/param.json"));
    shell.set_version(version);
    sys::log("[HUI] version %s designs=%zu", version.empty() ? "unknown" : version.c_str(),
             shell.concept_count());

    // A tour request turns this launch into an unattended validation run:
    // every design is shown with scripted input, pictures and a report are
    // written to kDevRoot, and the app closes itself a while later.
    std::unique_ptr<app::Tour> tour;
    save::ensure_directory(kDevRoot);
    const std::string handled_path = std::string(kDevRoot) + "/handled.txt";
    const std::string report_path = std::string(kDevRoot) + "/tour/report.txt";
    bool quit_requested = false;
    const auto poll_request = [&]()
    {
        std::string request;
        if (!save::read_file(kRequestPath, &request, 256))
            return;
        char verb[16] = {};
        char argument[64] = {};
        char token[64] = {};
        if (std::sscanf(request.c_str(), "%15s %63s %63s", verb, argument, token) != 3)
            return;
        std::string handled;
        save::read_file(handled_path, &handled, 128);
        if (handled == token)
            return; // this request was honoured by an earlier launch (or frame)
        save::write_atomic(handled_path, token);
        if (std::strcmp(verb, "quit") == 0)
        {
            quit_requested = true;
        }
        else if (std::strcmp(verb, "tour") == 0 && !tour)
        {
            save::ensure_directory(std::string(kDevRoot) + "/tour");
            std::remove(report_path.c_str()); // a new report must not be taken for an old one
            const bool all = std::strcmp(argument, "all") == 0;
            tour = std::make_unique<app::Tour>(shell, all ? std::string() : std::string(argument));
            sys::log("[HUI] tour requested: %s token=%s", argument, token);
        }
    };
    poll_request();
    double collect_wait = -1.0; // seconds a finished tour has waited to be collected

    auto diagnostics = std::make_unique<FrameLog>(sys::monotonic_us,
                                                  [](const char *line) { sys::log("%s", line); });
    if (!diagnostics->active())
        sys::log("[HUI] diagnostic worker unavailable");
    std::int64_t submit_us = 0, submit_total = 0, write_total = 0;
    std::int64_t previous = sys::monotonic_us();
    std::uint64_t frames = 0;
    FrameStats stats;
    HitchTrace hitches(HitchTrace::Policy::each);
    save::profile_io(sys::monotonic_us);
    std::size_t reported_drops = 0;
    const auto log_hitches = [&](bool flush)
    {
        do
        {
            const auto window = hitches.take(flush);
            if (window.empty())
                break;
            const auto start = sys::monotonic_us();
            FrameLog::Report report;
            if (hitches.dropped() != reported_drops)
                report.append("[HUI] hitch windows dropped=%zu",
                              hitches.dropped() - reported_drops);
            report.append("[HUI] hitch window first=%llu count=%zu",
                          static_cast<unsigned long long>(window.front().number), window.size());
            for (const auto &sample : window)
            {
                char line[512];
                sample.format(line, sizeof(line));
                report.append("[HUI] %s", line);
            }
            if (diagnostics->submit(report))
                reported_drops = hitches.dropped();
            submit_us += sys::monotonic_us() - start;
        } while (flush);
    };
    // The FPS readout averages over half a second so the number is readable.
    double fps_seconds = 0.0;
    int fps_frames = 0;
    PadSample samples[64];
    gfx::Canvas capture;
    std::int64_t last_frame_start = sys::monotonic_us();
    for (;;)
    {
        const std::int64_t now = sys::monotonic_us();
        upload_us = 0;
        // Animation time is start-to-start (one full frame), not the gap
        // between the previous swap returning and this frame beginning.
        float dt = frames == 0 ? 1.0f / 60.0f : static_cast<float>(now - last_frame_start) / 1e6f;
        last_frame_start = now;
        if (dt > 0.05f)
            dt = 0.05f; // a hitch must not teleport the animations
        const std::size_t count = pad.read(samples);
        InputFrame input = tracker.update(std::span<const PadSample>(samples, count),
                                          static_cast<std::uint64_t>(now));
        if (tour)
            input = tour->step(dt);
        else
        {
            input.profile = profile;
            input.players[0] = {input.connected, input.pressed, input.nav, pad.user()};
            if (frames % 60 == 0)
                pad.discover(guests);
            for (std::size_t j = 0; j < guests.size(); ++j)
            {
                auto &p = guests[j];
                if (guest_users[j] != p.user())
                {
                    guest_users[j] = p.user();
                    guest_inputs[j] = {};
                }
                if (!p.is_open())
                    continue;
                auto options = guest_inputs[j].settings();
                options.swap_confirm = shell.settings().swap_confirm;
                guest_inputs[j].set_settings(options);
                const auto n = p.read(samples);
                const auto guest = guest_inputs[j].update({samples, n}, now);
                input.players[j + 1] = {guest.connected && !guest.intercepted, guest.pressed,
                                        guest.nav, p.user()};
            }
        }

        const auto input_done = sys::monotonic_us();
        shell.update(input, dt);
        const auto ui_done = sys::monotonic_us();
        if (shell.take_settings_changed())
        {
            const Settings &settings = shell.settings();
            if (active_language != i18n::current().language())
            {
                active_language = i18n::current().language();
                regular.discover_system_fonts(active_language);
            }
            mixer.set_bus_gain(audio::Bus::music, Settings::gain(settings.music_volume));
            mixer.set_bus_gain(audio::Bus::sfx, Settings::gain(settings.sfx_volume));
            mixer.set_bus_gain(audio::Bus::ui, Settings::gain(settings.ui_volume));
            InputSettings input_settings = tracker.settings();
            input_settings.swap_confirm = settings.swap_confirm;
            tracker.set_settings(input_settings);
        }
        const app::Feedback &feedback = shell.feedback();
        for (const audio::CueEvent &event : feedback.cues)
        {
            sounds.play(mixer, event.set == audio::SoundSet::count ? shell.sound_set() : event.set,
                        event);
            if (event.cue == audio::Cue::complete || event.cue == audio::Cue::welcome)
                music.duck();
        }
        if (feedback.next_profile)
        {
            profile = (profile + 1) % controller_profiles().size();
            auto options = controller_profiles()[profile].settings;
            options.swap_confirm = shell.settings().swap_confirm;
            tracker.set_settings(options);
        }
        pad.tick(dt);
        if (!shell.settings().haptics || !input.connected || input.intercepted ||
            input.focus_lost || tour)
        {
            pad.silence();
            patterns.stop();
        }
        else
        {
            pad.resistance(feedback.resistance);
            patterns.play(feedback.pattern, feedback.pattern_gain);
            const float pulse = patterns.tick(dt);
            if (pulse > 0)
                pad.rumble(pulse, dt);
            else if (feedback.rumble_strength > 0)
                pad.rumble(feedback.rumble_strength, feedback.rumble_seconds);
        }
        if (shell.settings().light_bar)
        {
            const gfx::Color accent = shell.accent();
            pad.set_light_bar(static_cast<std::uint8_t>(accent.r * 255.0f),
                              static_cast<std::uint8_t>(accent.g * 255.0f),
                              static_cast<std::uint8_t>(accent.b * 255.0f));
        }
        music.pump(dt);
        const auto &music_work = music.stats();
        music_totals.read_us += music_work.read_us;
        music_totals.open_us += music_work.open_us;
        music_totals.decode_us += music_work.decode_us;
        music_totals.starts += music_work.starts;
        music_totals.prefetched += music_work.prefetched;
        music_totals.skipped += music_work.skipped;
        const auto feedback_done = sys::monotonic_us();

        shell.telemetry().active_cues = mixer.active_cues();
        shell.telemetry().haptic = patterns.active();
        shell.compose(renderer);
        const auto composed = sys::monotonic_us();
        glBindFramebuffer(GL_FRAMEBUFFER, 0);
        glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT);
        renderer.present(0, display.width(), display.height());
        const auto render_done = sys::monotonic_us();
        auto swap_start = render_done;
        if (tour && !tour->capture().empty())
        {
            // The picture is the same frame drawn once more into a small
            // off-screen target: reading the display surface back is slow, and
            // a quarter-size picture is enough to compare with the PC render.
            if (capture.texture() == 0)
                capture.create(kCaptureWidth, kCaptureHeight, 1);
            capture.bind();
            glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
            glClear(GL_COLOR_BUFFER_BIT);
            renderer.present(capture.framebuffer(), kCaptureWidth, kCaptureHeight);
            glBindFramebuffer(GL_FRAMEBUFFER, capture.framebuffer());
            const std::string path = std::string(kDevRoot) + "/tour/" + tour->capture() + ".bmp";
            const bool ok = save_picture(path, kCaptureWidth, kCaptureHeight);
            glBindFramebuffer(GL_FRAMEBUFFER, 0);
            sys::log("[HUI] tour picture %s ok=%d", tour->capture().c_str(), ok ? 1 : 0);
            tour->capture_done();
            last_frame_start = sys::monotonic_us(); // saving is slow; the frame was not
            swap_start = last_frame_start;
        }
        if (!display.swap())
        {
            sys::log("[HUI] fatal: swap failed frame=%llu error=%s",
                     static_cast<unsigned long long>(frames),
                     ps5::egl_error_name(display.last_error()));
            sys::park();
        }
        ++frames;
        const std::int64_t presented = sys::monotonic_us();
        const auto mix_us = audio_out.take_mix_us();
        const auto file_us = save::take_io_us();
        const auto write_us = diagnostics->take_write_us();
        write_total += write_us;
        submit_total += submit_us;
        upload_us += renderer.batch().take_font_upload_us();
        const float frame_ms = static_cast<float>(presented - previous) / 1000.0f;
        app::Telemetry &telemetry = shell.telemetry();
        telemetry.artwork_peak_bytes = artwork.peak_bytes();
        if (frames == 1)
        {
            telemetry.first_present_ms = static_cast<float>(presented - launch_started) / 1000.0f;
            const bool hidden = sys::hide_splash_screen();
            const auto ready_log = sys::monotonic_us();
            FrameLog::Report report;
            report.append("[HUI] first-swap ok shapes=%zu draws=%zu", renderer.last_instances(),
                          renderer.last_draw_calls());
            report.append("[HUI] ready splash_hidden=%d", hidden ? 1 : 0);
            log_heap(report, frames);
            diagnostics->submit(report);
            submit_us += sys::monotonic_us() - ready_log;
        }
        else
        {
            stats.add(static_cast<double>(frame_ms));
            hitches.add({.number = frames,
                         .design = shell.concept_at(shell.current()).info().id,
                         .total_us = presented - previous,
                         .maintenance_us = now - previous,
                         .input_us = input_done - now,
                         .ui_us = ui_done - input_done,
                         .feedback_us = feedback_done - ui_done,
                         .render_us = render_done - feedback_done,
                         .capture_us = swap_start - render_done,
                         .swap_us = presented - swap_start,
                         .upload_us = upload_us,
                         .file_us = file_us,
                         .underruns = mixer.stream_underruns(),
                         .audio_us = mix_us,
                         .compose_us = composed - feedback_done,
                         .draws = renderer.last_draw_calls(),
                         .texture_bytes = artwork.bytes(),
                         .log_submit_us = submit_us,
                         .log_write_us = write_us,
                         .music_read_us = music_work.read_us,
                         .music_open_us = music_work.open_us,
                         .music_decode_us = music_work.decode_us});
            submit_us = 0;
            telemetry.push(frame_ms);
            if (tour)
                tour->record_frame(frame_ms, renderer.last_draw_calls(), renderer.last_instances());
        }
        previous = presented;
        telemetry.draw_calls = renderer.last_draw_calls();
        telemetry.instances = renderer.last_instances();
        telemetry.voices = mixer.active_voices();
        fps_seconds += static_cast<double>(frame_ms) / 1000.0;
        ++fps_frames;
        if (fps_seconds >= 0.5)
        {
            telemetry.fps = static_cast<float>(fps_frames / fps_seconds);
            telemetry.average_ms = static_cast<float>(fps_seconds * 1000.0 / fps_frames);
            fps_seconds = 0.0;
            fps_frames = 0;
        }

        if (tour && tour->finished())
        {
            std::string report;
            for (const std::string &line : tour->report())
            {
                sys::log("[HUI] %s", line.c_str());
                report += line + "\n";
            }
            save::write_atomic(report_path, report);
            sys::log("[HUI] tour finished designs=%zu", tour->report().size());
            // The storage is unmounted when the title closes, so the app stays
            // up for a while: the PC copies the evidence, then the app closes.
            tour.reset();
            collect_wait = 0.0;
        }
        if (collect_wait >= 0.0)
            collect_wait += static_cast<double>(frame_ms) / 1000.0;
        if (frames % 60 == 0)
        {
            log_hitches(false);
            poll_request();
            if (quit_requested || collect_wait > kCollectSeconds)
            {
                log_hitches(true);
                audio_out.stop();
                music.stop();
                diagnostics->finish();
                sys::log("[HUI] closing: %s",
                         quit_requested ? "quit requested" : "tour evidence window over");
                for (auto &guest : guests)
                    guest.close();
                pad.close();
                sys::quit();
            }
        }
        if (stats.count() == 600)
        {
            const auto start = sys::monotonic_us();
            FrameLog::Report report;
            char summary[160];
            stats.format(summary, sizeof(summary));
            report.append("[HUI] %s draws=%zu shapes=%zu", summary, renderer.last_draw_calls(),
                          renderer.last_instances());
            report.append("[HUI] audio grains=%llu errors=%llu voices=%d music=%s underruns=%llu",
                          static_cast<unsigned long long>(audio_out.grains()),
                          static_cast<unsigned long long>(audio_out.errors()),
                          mixer.active_voices(), music.current().c_str(),
                          static_cast<unsigned long long>(mixer.stream_underruns()));
            report.append("[HUI] music read_us=%lld open_us=%lld decode_us=%lld starts=%u "
                          "prefetched=%u skipped=%u",
                          static_cast<long long>(music_totals.read_us),
                          static_cast<long long>(music_totals.open_us),
                          static_cast<long long>(music_totals.decode_us), music_totals.starts,
                          music_totals.prefetched, music_totals.skipped);
            music_totals = {};
            stats.reset();
            if (frames % 3600 < 600)
                log_heap(report, frames);
            report.append("[HUI] diagnostics log_submit=%lld log_write=%lld dropped_reports=%zu",
                          static_cast<long long>(submit_total), static_cast<long long>(write_total),
                          diagnostics->dropped());
            submit_total = write_total = 0;
            report.append("[HUI] artwork strips=%zu max_strip_us=%lld failures=%zu", strips,
                          static_cast<long long>(max_strip_us), upload_failures);
            strips = upload_failures = 0;
            max_strip_us = 0;
            diagnostics->submit(report);
            submit_us += sys::monotonic_us() - start;
        }
    }
}
