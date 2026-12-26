# Performance on the console

A menu that drops frames feels broken however good it looks. The designs here
are built to hold 60 frames per second at 4K with a wide margin, and the tour
measures it (see [CONSOLE_VALIDATION.md](CONSOLE_VALIDATION.md)). This page
says what keeps a UI fast on PS5 through ps5-opengl, and what was measured.

## Diagnosing a slow frame

After the first swap, the showcase uses `HitchTrace::Policy::each` to
record every frame at or above 33,333 µs with up to two frames before and
after it. Search the console log for `[HUI] hitch window` and find the
sample marked `trigger=1`. Consecutive slow frames get overlapping windows.
The fixed queue holds eight windows. The showcase submits at most one
complete window every 60 frames and counts older windows lost to overflow.
A separate worker writes whole reports to the application and debug logs.
Its queue holds 12 pending reports. If full, it drops incoming reports and
counts them in `dropped_reports`. Normal shutdown drains partial windows
and joins the worker.
The default library policy still retains the worst hitch per report.

Each 600-frame summary includes diagnostic timing totals in microseconds.
`log_submit` measures report preparation and submission on the render thread.
`log_write` measures completed background writes and can overlap many frames.
Hitch lines carry the corresponding per-frame values. Only the synchronous
submission portion of maintenance is subtracted for triggering. The histogram,
maximum, FPS and logged frame times retain the full interval between swaps.
This avoids generating another report just because the profiler was busy.

The showcase streams large RGBA artwork in whole rows, up to 512 KiB per
cache pump. A 1920 × 1080 image takes 16 pumps, including allocation on the
first one. Partial textures count against the cache budget and are hidden
until complete. The `artwork` summary gives the strip count, slowest strip
in microseconds and upload failures for each interval. For a hardware check,
watch the opening image load, switch designs and compare `max_strip_us`
with the previous single upload of 32,646 µs. Look for repeating triggers
one frame after a report and check the raw histogram even if no hitch fires.

All timings are CPU wall time
in microseconds, including any waits. To account for the full interval
between swaps, add these fields.

| Field | Work |
| --- | --- |
| `maintenance` | Previous frame's reporting, logging and request polling |
| `input` | Controller samples and tour input |
| `ui` | Shell update, settings and artwork processing |
| `feedback` | Sound cues, controller feedback, music gain updates and counter collection |
| `render` | Composition, draw submission and presentation |
| `capture` | Optional tour screenshot, readback and save |
| `swap` | Display swap, including waiting for presentation |

Additional counters overlap these stages. `compose` measures scene composition
within render. `upload` covers artwork texture creation and dynamic font atlas
updates. `file` totals completed save-layer reads and atomic writes across
threads. `audio` totals completed mixer calls on the audio thread, excluding
output waits. Worker time is charged when the operation finishes and can
exceed the frame interval. GPU execution is not measured. `draws` counts draw
calls and `texture_bytes` is resident artwork memory.
`underruns` is the cumulative audio stream counter.
Compare neighbouring frames to see if the count increased during a stall.

Check `primed_frames` at startup and the `music` line every 600 frames.
`read_us`, `open_us` and `decode_us` measure completed worker file reads,
Vorbis initialization and decoding in microseconds. The first interval
includes priming. `starts` counts tracks promoted to the decoder, `prefetched`
counts successors prepared in advance and `skipped` counts rejected files.
The player can be about 0.7 seconds ahead of what you hear.

Hitch windows sample the same worker counters as `music_read`, `music_open`
and `music_decode` since the last game-thread pump. A long background read
can also appear in `file` without extending the frame. To validate a transition,
check that the track name changes, underruns stay flat and `feedback` no longer
includes a track-sized read. The earlier Toolbox hitch spent 92.45 ms in
feedback, coinciding with a 91.60 ms read.

## Where the time goes

A UI frame has three costs:

1. **Recording** (CPU): the design computes rectangles and appends instances.
   A screen is a few hundred to a few thousand 96-byte instances; this takes
   well under a millisecond.
2. **Submitting** (CPU, driver): one buffer upload and one draw call per run.
   This is the cost to watch: each draw call has a fixed price in the driver.
3. **Shading** (GPU): every instance is a quad whose fragment shader evaluates
   one small signed distance function. Backdrops shade every pixel of the
   screen once; the glass blur shades a 480 x 270 target five times.

## Rules that keep it fast

**Keep runs long.** A run is a stretch of instances that share a clip
rectangle and a texture; each run is one draw call.

- Text does not break a run: the font atlases sit on texture units of their
  own (`GlBatch::create_font_texture` returns a slot handle).
- An *image* starts a run and the next image with another texture starts
  another. Draw images of the same texture together; a grid of 24 different
  covers is 24 runs, which is fine.
- A clip rectangle starts a run. Clip a region (a scrolling list), not each
  row.
- `polygon` uses a second program and always starts a run. Prefer the SDF
  shapes (`triangle` with an angle, `arc`, `line`); they are also the only
  ones with anti-aliased edges.

**One mip level per texture.** Textures with mip chains leave ps5-opengl's
fast path. Every texture the kit creates sets `GL_TEXTURE_MAX_LEVEL` to 0.

**Orphan the instance buffer.** The batch re-specifies its buffer storage
before filling it each frame (`glBufferData(..., nullptr)` then
`glBufferSubData`). Reusing the same storage makes the driver wait for the
GPU to finish reading the previous frame.

**Never read the display surface back.** `glReadPixels` from framebuffer 0 is
a slow CPU path. The tour's pictures are drawn a second time into a small
off-screen target and read from there.

**Glass is cheap, but not free.** A frame that asks for glass replays the
backdrop and the scene into a 480 x 270 target and runs four blur passes.
That is a small fraction of a 4K frame, but ask for it only while a panel
that uses it is visible (`frame.glass = sheet_.value > 0.01f`).

**Backdrops are per-pixel.** At 4K the backdrop shader runs 8.3 million times
per frame. Keep a mode to a few dozen instructions, with constant loop
bounds, and no textures.

**Do nothing slow on the frame.** No file reads, no decoding, no shader
compilation after start-up. The sample covers are rendered once at launch;
fonts are baked offline; sounds are decoded at launch.

**Allocate at start-up.** `DrawList` keeps its vectors between frames, so
recording allocates nothing once the lists have grown. Avoid building many
`std::string`s per frame; format numbers with `snprintf` into a stack buffer.

**Frame time, not frame count.** Animation advances by measured time, clamped
to 50 ms, so a hitch (a system notification, a screenshot) costs one late
frame and no visible jump.

## Start-up

Start-up is not free, and it is paid again every time an app closes its
display and opens it again. Measured in ProsperoLight's launcher (four
programs, four fonts, twenty sounds, 3840 x 2160) on 2026-10-02:

| Step | Time after the launcher began to open |
| --- | --- |
| Display open (EGL, 4K surface) | 0.36 s |
| `Renderer::init`: the four programs | 3.6 s (each about 0.5 s, whatever its size) |
| Four fonts read and uploaded | 3.9 s |
| Sounds, controller, the screens built | 4.0 s |
| First frame presented | 5.8 s (the first `present` alone took 1.75 s) |

The log says how long each program took (`[HUI] program batch2d built in 561
ms`). Drawing every screen once before the first frame did not help: the
first draw costs the same whatever it draws (1.74 s, then 2 to 4 ms for each
further screen). The OpenGL runtime's shader cache did not shorten any of it.
These numbers were taken with an unbuffered log on `/data`, where every line
the runtime prints while compiling costs tens of milliseconds, so part of
each step is log writing; how much is not yet measured.

What follows from it:

- **Keep the splash picture until the first frame.** The OpenGL runtime hides
  it when the display opens, which leaves the screen black for all of the
  above. The build links with `--wrap=sceSystemServiceHideSplashScreen`,
  `src/runtime/runtime_shims.c` holds the request back, and
  `sys::hide_splash_screen()` (called after the first swap) lets it through.
- **Do not close the display for something short.** Reopening costs the whole
  table again.

## Budget

A 60 Hz frame is 16.67 ms. The app's log prints frame statistics every 600
frames (`[HUI] frames=600 avg=... p99=... max=... draws=... shapes=...`), and
the Pulse Dashboard design plots them live. Turn on "Show performance
overlay" in the Control Room design to see the numbers on any screen.

As a guide for a 4K UI on this renderer:

| Quantity | Comfortable | Look again |
| --- | --- | --- |
| Draw calls per frame | under 60 | over 150 |
| Instances per frame | under 6,000 | over 20,000 |
| Glass captures per frame | 0 or 1 | 2 (the info panel over a design that uses glass) |
| Texture uploads per frame | 0 | any |

## Measured

<!-- BEGIN:measured -->
Measured on a PS5 on 2026-10-02 with `tools/console-tour.py` (build `044d909`,
every design's whole tour, 39,956 frames, about eleven minutes):

- Output 3840 x 2160 at 60 Hz, `"4.6 (Core Profile) Mesa 26.2.0" renderer="PS5 AGC"`.
- **Every design held 60 frames per second**: averages of 16.67 to 16.69 ms and
  no frame over 21.0 ms, including frosted glass, the theme changes and the
  Component Library's 74 draw calls.
- 266 pictures were taken on the console; the twelve compared by eye with the PC
  renders (designs, themes and component pages) match them.
- Audio: no output errors; six stream underruns, all during start-up.
- Heap: about 34 MB live at the end, no failed allocation.
- The app closed itself through the system; no crash report.

| # | Design | Frames | Average | Worst frame | Most draw calls | Most shapes |
| --- | --- | --- | --- | --- | --- | --- |
| 01 | `aurora` | 552 | 16.69 ms | 19.55 ms | 40 | 746 |
| 02 | `paper` | 697 | 16.68 ms | 20.15 ms | 46 | 1,108 |
| 03 | `neon` | 798 | 16.68 ms | 20.25 ms | 10 | 433 |
| 04 | `editorial` | 657 | 16.68 ms | 19.85 ms | 14 | 1,575 |
| 05 | `carousel` | 776 | 16.68 ms | 20.34 ms | 37 | 377 |
| 06 | `radial` | 656 | 16.69 ms | 20.49 ms | 24 | 434 |
| 07 | `hud` | 1,140 | 16.68 ms | 19.94 ms | 17 | 715 |
| 08 | `dashboard` | 756 | 16.68 ms | 19.92 ms | 30 | 1,816 |
| 09 | `player` | 857 | 16.68 ms | 19.52 ms | 16 | 501 |
| 10 | `keyboard` | 750 | 16.68 ms | 19.87 ms | 9 | 610 |
| 11 | `constellation` | 792 | 16.69 ms | 20.00 ms | 9 | 762 |
| 12 | `terminal` | 900 | 16.68 ms | 19.98 ms | 7 | 2,308 |
| 13 | `store` | 922 | 16.68 ms | 20.20 ms | 61 | 842 |
| 14 | `trophies` | 840 | 16.68 ms | 20.41 ms | 21 | 1,784 |
| 15 | `files` | 1,420 | 16.68 ms | 20.31 ms | 17 | 1,484 |
| 16 | `inventory` | 776 | 16.69 ms | 19.42 ms | 11 | 1,257 |
| 17 | `boot` | 1,168 | 16.68 ms | 20.00 ms | 63 | 827 |
| 18 | `settings` | 843 | 16.68 ms | 19.85 ms | 13 | 761 |
| 19 | `themes` | 9,463 | 16.68 ms | 20.76 ms | 11 | 1,198 |
| 20 | `components` | 14,895 | 16.68 ms | 21.02 ms | 74 | 2,438 |
| 21 | `toolbox` | 298 | 16.67 ms | 20.20 ms | 10 | 942 |

"Most draw calls" and "most shapes" are the peaks seen during that design's
tour. A frame over 16.7 ms here is the frame in which a picture was saved.
<!-- END:measured -->

## 4K60 roadmap validation

On 2026-11-26, the PS5 tour presented 20,732 measured frames across Cinema
Library, Transfer Center, Field Journal, and the Component Library. EGL
reported a 3840 × 2160 surface at 60 Hz on the PS5 AGC OpenGL 4.6 backend.
The 2160p60 SDK was built from BlackBearRevived/ps5-opengl commit `e97d4ff`.

| Design | Frames | Mean | p99 (0.5 ms buckets) | Worst |
| --- | ---: | ---: | ---: | ---: |
| Cinema Library | 854 | 16.68 ms | 19.0 ms | 20.41 ms |
| Transfer Center | 464 | 16.68 ms | 19.0 ms | 19.95 ms |
| Field Journal | 248 | 16.68 ms | 19.0 ms | 20.00 ms |
| Component Library | 19,166 | 16.69 ms | 18.0 ms | 82.32 ms |

The app presented its first frame 422.77 ms after entry to `main`. The
artwork cache peaked at 23.97 MiB of uploaded RGBA textures. This counter
covers catalog artwork only. Console captures show the cover expansion and
reversal, restored focus at item 1,000, the filter round trip, the scrim over
bright artwork, and the placeholder for a missing cover. The tour saved 171
captures and the app closed itself. ShadowMount Plus recorded the release of
its runtime layers.

Mean frame times stayed near the earlier tour's 16.67–16.69 ms range. The
Component Library's 82.32 ms frame exceeded the earlier 21.02 ms worst
frame. The log shows a music track change in the same 600-frame interval.
The frame that caused the spike has no separate trace. Audio reported zero
output errors, and the stream underrun counter stayed at 32 from the first
600-frame sample through the end of the tour.
