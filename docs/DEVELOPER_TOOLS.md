# Desktop preview, inspector and navigation

## Run the showcase

On Linux or WSL with WSLg, use the normal host build dependencies plus
X11, GLX, Linux input headers and an OpenGL 4.5 driver. For example on Ubuntu:

```sh
sudo apt install make clang ninja-build ccache python3 git libx11-dev libgl-dev libglx-dev libgl1-mesa-dri linux-libc-dev
make preview
make preview DESIGN=library
make preview THEME=cinema
make preview DESIGN=layout THEME=cinema
HUI_INSPECT=1 make preview DESIGN=layout
HUI_OFFLINE=1 make preview DESIGN=transfers
```

The preview uses the showcase shell, its real input tracker and OpenGL
renderer. It opens Component Library by default. Use a [design ID](DESIGNS.md)
or `layout` for the Component Library's focus demo. Invalid names fail at
startup. Resize the window to check letterboxing, scaling and safe margins
on the 1920 × 1080 virtual canvas. Settings, screenshots and [theme packs](THEME_PACKS.md)
live in `build/preview-data`, away from console saves.

| Keyboard | Controller or action |
|---|---|
| Arrows | D-pad |
| Enter / Backspace | Cross / Circle, respecting the confirm swap |
| X / Y | Square / Triangle |
| Q / E | L1 / R1, previous or next design |
| A / D | L2 / R2, page or design-specific action |
| Z / C | L3 / R3 |
| Space / Tab | Options / touchpad click |
| F1 / F2 | Toggle inspector / move inspector to the other side |
| F3 | Cycle the built-in theme and re-enter the current design |
| F4 | Toggle simulated connectivity |
| F5 / F6 | Toggle large text / reduced motion |
| F12 | Save the current window to `build/preview-data/preview.png` |
| Esc | Close the window |

Use `THEME` with the Component Library, Theme Lab, Home, Cinema Library
or Transfers. Designs with their own art direction retain it. In Transfers,
F4 fails active jobs. Reconnect and retry a failed job to resume it.
The simulation does not touch your network interfaces.

The preview looks for a Linux joystick at `/dev/input/js0` once a second.
Use `HUI_GAMEPAD=/dev/input/js1 make preview` to select another. Both
sticks, triggers and buttons use the device's Linux axis and button maps.
The device must be visible to Linux. Keyboard input works without one.
The desktop mixer and haptic timeline advance silently for diagnostics.
Verify sound output, rumble and hardware performance on the console.

## Read the inspector

Press F1 on desktop or click both sticks together in the showcase.
Try the Layout demo, move among the cards, then open the modal.

- Yellow marks focus. Mint lines go to the immediate destinations and the
  numbered tags identify focus IDs. Red boxes mark unreachable enabled
  controls. The inspector walks the active `FocusGroup` from its current
  focus using directional overrides, wrap, scope and remembered entries.
  It does not activate items or change focus.
- Mint borders outline reported controls. Blue outlines show larger drawing
  primitives. Purple marks intersected clips. Positions use layout bounds
  before shader effects such as perspective or rotation.
- Orange warnings indicate text extending beyond its clip or the viewport.
  Intentional scrolling and animated transitions can also produce these.
  Missing glyphs appear in red after checking the font and fallback faces.
- The overlay shows the input owner, active modal, draw calls, active mixer
  cue names, haptic pattern, rumble and trigger resistance. Texture memory
  estimates cover the artwork cache, cover textures and font atlases.
  Frame history shows the latest 100 samples with a 60 Hz reference line.

For your own app include `ui/inspector.hpp`. Keep an `Inspector` instance,
call `begin(screenName)`, then assign `list.trace = &inspector` after
`list.clear()`. Record the UI. Call `inspector.geometry(list)` and draw
the diagnostics into a separate untraced overlay, as in
[the starter loop](../examples/common/starter.hpp). The trace is borrowed
until the next clear. Dialogs, focus groups, standard painter controls and
the navigator report their state. For custom navigation, report `owner`,
`control` and `destination` explicitly. The inspector cannot infer routes
from unrelated drawing primitives.

## Screen and modal ownership

In **Component Library → Layout**, press **Triangle** (Y on desktop) to
open Navigator. Choose a game, then Launch options and Review launch.
The inspector shows the active screen and both nested dialogs in turn.
Press Back repeatedly to check that each previous selection returns.
Confirm demo closes both dialogs without starting a game.

Include `ui/navigator.hpp` and derive screens from `hui::ui::Screen`.
Implement `name()` and `draw(Canvas &)`. Override `handle`, `update`,
`focus` and `restore` as needed. Keep the navigator across frames.

```cpp
hui::ui::Navigator navigator;
navigator.push(LibraryScreen{});
navigator.push(DetailsScreen{game_id});
navigator.present(SettingsDialog{});
navigator.pop();  // returns focus to DetailsScreen
```

Call `navigator.handle(input, feedback)`, `navigator.update(dt)` and
`navigator.draw(canvas)` each frame. Only the top entry handles input and
updates. The current screen and its stacked modals draw in order.
Returning false from a handler lets Back pop the top entry. The root stays
in place. A modal consumes unhandled input and blocks ordinary pushes.
Nested dialogs use `present`. Pop restores the saved focus ID via the
uncovered screen's `restore` callback. Screen objects are moved into the
stack. See the [game launcher](../examples/game_launcher/main.cpp) for a
detail screen, a modal and a return to the original selection.

## Application starters

Each directory is its own CMake project. Keep the sibling `examples/common`
folder when copying one. Its desktop window, platform hooks and frame loop
are the only shared example code. The projects link the installed `hui::ui`
target and have no dependency on the showcase.

```sh
sudo apt install cmake pkg-config libopengl-dev xvfb xauth
cmake -S . -B build/sdk -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build/sdk
cmake --install build/sdk --prefix "$PWD/build/install"
cmake -S examples/game_launcher -B build/launcher -G Ninja -DCMAKE_PREFIX_PATH="$PWD/build/install"
cmake --build build/launcher
build/launcher/game_launcher
```

| Project | Starting flow |
|---|---|
| [media_player](../examples/media_player/main.cpp) | Simulated playlist, playback clock, seeking and waveform |
| [file_manager](../examples/file_manager/main.cpp) | Read-only browsing of installed font and audio samples with file sizes and directory counts |
| [game_launcher](../examples/game_launcher/main.cpp) | Game selection, details and a simulated launch confirmation |
| [streaming_client](../examples/streaming_client/main.cpp) | Connection loss, reconnect, bitrate and simulated buffering |
| [settings_utility](../examples/settings_utility/main.cpp) | Session preferences, volume, captions, motion and reset |
| [multiplayer_lobby](../examples/multiplayer_lobby/main.cpp) | Simulated local guests, ready checks and match-start gating |
| [game_hud](../examples/game_hud/main.cpp) | Training controls, ammo, health, score and animated reticle |

Use arrows and Enter to interact, Backspace to return and F1 to inspect.
The sample state and simulated services are intended for replacement by
your application. To exercise every project in a virtual display:

```sh
LIBGL_ALWAYS_SOFTWARE=1 xvfb-run -a bash tools/test-starters.sh "$PWD/build/install"
HUI_PREVIEW_SMOKE=1 xvfb-run -a make preview DESIGN=layout THEME=cinema
```
