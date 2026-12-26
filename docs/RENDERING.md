# Rendering and motion

Open **Cover Wheel** (design 06) and press **Square** to enter Render Lab.
Move up or down to pick a setting, then left or right to change it.
L2 and R2 change artwork. Triangle replays the reveal and particle burst.
Confirm expands the cover and badge together. Press it again during the
move to reverse them. Back returns to the wheel.

The [demo](../src/concepts/render_lab.cpp) uses the same draw list and
OpenGL batch as the rest of the kit. Effects are optional. Include
`gfx/effects.hpp`, `gfx/artwork_cache.hpp` and `ui/components/transition.hpp`
for the following examples. Names assume `using namespace hui`.

## Pick a budget

| `gfx::Quality` | Glass passes | Particles per emitter | Materials | Image distortion |
|---|---:|---:|---|---|
| `gameplay` | 0 | 0 | Flat tint | Original image |
| `balanced` | 2 | 64 | Enabled | Original image |
| `full` (default) | 4 | 256 | Enabled | Enabled |

Set `list.quality` before recording. It survives `clear()`. Pass the same
quality to emitter updates and `renderer.glass(quality)`. These settings
limit optional work. They do not change display resolution, text, geometry,
backdrop shaders or the number of items your app submits. Profile on hardware.

For adaptive glass, retain one controller per view. Call it once per frame,
even with the panel hidden. Give it recent work time in milliseconds and
the maximum time the UI and game can spend together.

```cpp
gfx::AdaptiveBlur blur;  // member of the view
// During composition, after queuing the scene
int rounds = blur.update(work_ms, 16.67f, quality);
renderer.glass(rounds);
renderer.draw(overlay);
```

Four consecutive samples above 103% of target remove a blur round. Each
round is one horizontal and one vertical pass. Recovery takes 45 consecutive
samples below 90%. A zero-round capture clears the glass texture to black
and skips replay. For a custom fallback, skip capture and paint a solid
panel as Render Lab does. Its 19 ms threshold accounts for the wait
included in the showcase's swap-to-swap samples at 60 Hz.

## Artwork and surfaces

The artwork worker extracts a palette from a grid of up to 48 × 48 samples.
Read `cache.get(id).palette` when the artwork is ready. For your own tightly
packed RGBA8 pixels call `gfx::extract_palette(bytes, width, height)`.
If `valid` is false keep the placeholder. Otherwise use `dominant` for
ambient light and `accent` for highlights. The black or white `foreground`
is chosen for text on the solid dominant color. Check contrast separately
for text over a photo. [Cinema Library](../src/concepts/library.cpp)
eases the room light toward each newly decoded selection.

```cpp
const gfx::Rect card{300, 240, 500, 500};
const auto art = card.inset(24);
list.push_perspective(card, -0.30f, 0.08f, 1300);
list.material(card, 32, tint, gfx::Material::holographic, seconds);
list.push_mask(art, gfx::Reveal::circle, progress);
list.displace(texture, art, gfx::kCanvasUv, gfx::Displacement::ripple,
              seconds, 0.04f, 16);
list.pop_effect();  // mask
list.pop_effect();  // perspective
```

- Yaw and pitch use radians about the given rectangle's center. Distance
  uses virtual pixels. Keep it greater than the half diagonal for a fully
  visible plane. Projection affects glyphs, shapes, textures and meshes.
  Draw back to front. Scissors and input coordinates remain screen aligned.
- Masks accept `circle`, `wipe` and `organic`. Progress runs from fully
  hidden at 0 to the whole mask rectangle at 1. Mask coordinates are local
  to the plane. Pushes save both states and replace only the requested kind.
  Each state change can start a batch, so group related geometry.
- Finishes include `metal`, `fabric`, `paper`, `holographic` and
  `translucent`. Translucent material uses alpha blending. For frosted
  glass, draw the captured glass first.
- Distortions include `ripple`, `heat` and local `refraction`. Strength is
  a fraction of the UV extent, clamped to ±0.25. Use `gfx::kFullUv` for
  top-first image data and `gfx::kCanvasUv` for an offscreen canvas.
  Sample a resolved texture separate from the current render target.

## Paths and particles

```cpp
gfx::Path leaf;
leaf.move_to(0, 40);
leaf.quadratic_to(0, 0, 60, 0);
leaf.cubic_to(60, 24, 48, 48, 0, 40);
leaf.close();
leaf.fill(list, tint);
leaf.stroke(list, 2, outline);
```

Reuse paths across frames. Bézier curves flatten in local units and fills
cache their triangle indices. Use `push_transform` to position and scale
the result. Each contour fills independently as a simple polygon. Holes,
self-intersections and SVG parsing are outside this API. Close outlines
explicitly. Build at the largest intended size for smooth curves.

```cpp
gfx::ParticleEmitter sparks;  // keep alive between frames
// Configure once
sparks.style.rate = 8;        // continuous particles per second
sparks.style.gravity = 90;    // virtual pixels per second squared
// On activation
if (!reduced) sparks.burst(x, y, 48, quality);
// Every frame
sparks.update(dt, x, y, quality, reduced);
sparks.draw(list);
```

Angles use radians from the positive X axis toward positive Y. Set
`style.rate` to zero for bursts alone. `reset(seed)` clears the bounded
pool and reproduces the same sequence. Reduced motion clears it.

## Coordinate a screen change

```cpp
ui::SharedElementGroup<2> group;  // persisted by the view
group.elements[0] = {thumbnail, hero};
group.elements[1] = {smallBadge, heroBadge};
group.preset = ui::MotionPreset::cinematic;
transition.style.apply(group.preset, reduced); // ordinary ui::Transition
group.set_expanded(showDetails);
group.update(dt, reduced);
```

Choose `quick`, `standard`, `cinematic` or `reduced`. Use `group.bounds(i)`
for each element. All pairs share a reversible spring. For reduced motion
draw both fixed layouts under opacities `1 - group.progress()` and
`group.progress()`. Freeze decorative animation, replace reveals with
fades and skip distortion. The sample respects the player's global setting
even if a different preset is selected.
