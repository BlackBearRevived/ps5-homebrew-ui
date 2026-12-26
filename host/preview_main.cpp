// ps5-homebrew-ui - Interactive showcase on Linux and WSL.
// Copyright (C) 2026 BlackBearReloaded
// SPDX-License-Identifier: GPL-3.0-or-later

#include "app/shell.hpp"
#include "audio/mixer.hpp"
#include "../examples/common/fonts.hpp"
#include "../examples/common/desktop.hpp"

#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "../third_party/stb/stb_image_write.h"

int main(int argc, char **argv)
{
    if (argc != 5)
        return 2;
    const std::string assets = argv[1], data = argv[2], design = argv[3], theme = argv[4];
    desktop::Window window;
    if (!window.open("Homebrew UI Lab"))
        return 1;
    hui::gfx::Renderer renderer;
    desktop::FontSet set;
    hui::demo::Catalog catalog;
    if (!renderer.init() || !set.load(renderer, assets) ||
        !catalog.build_covers(renderer, set.fonts))
        return 1;
    const std::string art = assets + "/artwork";
    hui::gfx::ArtworkCache cache(
        [&](const auto &p)
        { return renderer.batch().create_texture(p.width, p.height, p.rgba.data()); },
        [](std::uint32_t id) { glDeleteTextures(1, &id); }, {.max_dimension = 1920});
    hui::app::Shell shell(set.fonts, catalog, data, renderer.glass_texture(), &cache, art);
    shell.set_version("desktop");
    if (!shell.preview(design, theme))
    {
        std::fprintf(stderr, "Unknown design '%s' or theme '%s'. See the guide for IDs.\n", argv[3],
                     argv[4]);
        return 2;
    }
    if (std::getenv("HUI_INSPECT"))
        shell.toggle_inspector();
    shell.set_offline(std::getenv("HUI_OFFLINE") != nullptr);
    const auto themes = hui::ui::themes();
    std::size_t selected = 0;
    for (std::size_t i = 0; i < themes.size(); ++i)
        if (theme == themes[i].id)
            selected = i;
    hui::audio::SoundBank bank;
    bank.load(assets + "/audio/sfx");
    hui::audio::Mixer mixer;
    hui::PatternPlayer patterns;
    const bool smoke = std::getenv("HUI_PREVIEW_SMOKE") != nullptr;
    const bool initial_offline = shell.offline();
    const bool initial_large = shell.settings().large_text;
    const bool initial_reduced = shell.settings().reduced_motion;
    std::string title;
    int frame = 0;
    while (window.poll(shell.settings().swap_confirm))
    {
        const auto &settings = shell.settings();
        if (smoke)
        {
            if (frame == 1)
                window.function = 1;
            if (frame == 2)
                window.resize(980, 620);
            if (frame == 3)
                window.function = 3;
            if (frame == 4)
                window.function = 4;
            if (frame == 5)
                window.function = 5;
            if (frame == 6)
                window.function = 6;
        }
        switch (window.function)
        {
        case 1:
            shell.toggle_inspector();
            break;
        case 2:
            shell.move_inspector();
            break;
        case 3:
            selected = (selected + 1) % themes.size();
            shell.preview(shell.concept_at(shell.current()).info().id, themes[selected].id);
            break;
        case 4:
            shell.set_offline(!shell.offline());
            break;
        case 5:
            shell.preview_layout(!settings.large_text, settings.reduced_motion);
            break;
        case 6:
            shell.preview_layout(settings.large_text, !settings.reduced_motion);
            break;
        }
        const auto &info = shell.concept_at(shell.current()).info();
        const std::string next = std::string(info.name) +
                                 "   |   F1 Inspect   F2 Move   F3 Theme: " + settings.theme_id +
                                 "   F4 " + (shell.offline() ? "OFFLINE" : "Online") +
                                 "   F5 Text   F6 Motion   Q/E Designs";
        if (title != next)
        {
            title = next;
            window.title(title.c_str());
        }
        cache.pump();
        shell.update(window.input, window.dt);
        const auto &fx = shell.feedback();
        for (const auto &e : fx.cues)
            bank.play(mixer, e.set == hui::audio::SoundSet::count ? shell.sound_set() : e.set, e);
        // Advance the real mixer silently. No system audio device is required.
        std::array<std::int16_t, 2048> samples{};
        for (int n = static_cast<int>(window.dt * 48000); n > 0; n -= 1024)
            mixer.render(samples.data(), std::min(n, 1024));
        patterns.play(fx.pattern, fx.pattern_gain);
        patterns.tick(window.dt);
        auto &stats = shell.telemetry();
        stats.active_cues = mixer.active_cues();
        stats.voices = mixer.active_voices();
        stats.haptic = patterns.active();
        stats.push(window.ms);
        stats.uptime += window.dt;
        stats.average_ms = frame ? 0.9f * stats.average_ms + 0.1f * window.ms : 16.67f;
        stats.fps = 1000 / std::max(1.f, stats.average_ms);
        stats.artwork_peak_bytes = cache.peak_bytes();
        shell.compose(renderer);
        renderer.present(0, window.width, window.height);
        stats.draw_calls = renderer.last_draw_calls();
        stats.instances = renderer.last_instances();
        if (window.function == 12 || (smoke && frame == 11))
        {
            std::vector<unsigned char> pixels(static_cast<std::size_t>(window.width) *
                                              window.height * 4);
            glReadPixels(0, 0, window.width, window.height, GL_RGBA, GL_UNSIGNED_BYTE,
                         pixels.data());
            stbi_flip_vertically_on_write(1);
            const auto file = data + (smoke ? "/smoke.png" : "/preview.png");
            if (!stbi_write_png(file.c_str(), window.width, window.height, 4, pixels.data(),
                                window.width * 4))
                std::fprintf(stderr, "Cannot write %s\n", file.c_str());
        }
        window.present();
        ++frame;
        if (smoke && frame >= 12)
        {
            if (glGetError() != GL_NO_ERROR || !stats.draw_calls || window.width != 980 ||
                initial_offline == shell.offline() || initial_large == settings.large_text ||
                initial_reduced == settings.reduced_motion ||
                settings.theme_id != themes[selected].id)
                return 1;
            std::printf("Preview OK: %s, %zu draws, %dx%d\n", info.id, stats.draw_calls,
                        window.width, window.height);
            break;
        }
    }
    catalog.release_covers();
    return 0;
}
