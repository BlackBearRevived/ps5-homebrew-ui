# DualSense input and feedback

Open **Widget library** from Homebrew UI Lab. From Lists, press L2 to reach
Tools, then press Square four times for Gamepad tester.

![Gamepad tester](media/designs/components-tools-controller.jpg)

| Where | Try this | Button or stick alternative |
| --- | --- | --- |
| Component Library | Swipe left to advance or right to go back one page. Lift between swipes. | R2 / L2 |
| Gamepad tester | Touch the pad or hold L2 and tilt to move the dot. L3 recentres it. | Right stick |
| Gamepad tester | Hold R2 to feel resistance while the button fills. Triangle previews error feedback. | Confirm previews success |
| Gamepad tester | R3 cycles Standard, Precision and Quick for this session. | Standard is the default |
| Virtual log | Drag a finger vertically or vary the left stick deflection. Release to coast. | D-pad Up / Down, Confirm to resume following |
| World Atlas | Hold R3 and tilt to move between nearby countries. Confirm selects. | D-pad or directory |
| Image viewer | Zoom with Confirm, then hold R3 and tilt to pan a cropped image. | Left stick |
| Keyboard | Hold R3 and tilt to focus a key, then Confirm to type. | D-pad and Confirm |
| Party lobby | Sign in up to three additional local users. Each can press Confirm to change their own readiness. | With one controller the sample lobby offers simulated guests |

The shell reserves the touchpad **click** for its info panel. The tester and
Tools keyboard reserve the triggers while active. R3 motion aiming needs a
motion-capable pad. Merely moving a pointer never confirms a key or an action.

## Integrating a controller

Include `core/dualsense.hpp`. Keep one `hui::InputTracker` per player.
Send each tracker its own chronological batch of `PadSample` records and a
monotonic time in microseconds. An empty batch is different from a disconnected
sample. On platforms without touch or motion leave the corresponding fields at
their defaults. Touch coordinates run from 0 to 1 from the top left. The PS5
adapter maps the standard 1920 by 1080 touch surface and ignores multiple
simultaneous contacts. Pitch and yaw use radians per second.

```cpp
hui::InputTracker tracker;
auto settings = hui::controller_profiles()[1].settings;
settings.stick_deadzone = 0.20f;
settings.sensitivity = 0.8f;
settings.repeat_delay_us = 420000;
settings.repeat_interval_us = 120000;
auto &map = settings.bindings;
std::swap(map[static_cast<unsigned>(hui::Action::west)],
          map[static_cast<unsigned>(hui::Action::north)]);
tracker.set_settings(settings);
```

The mapping applies after the Confirm/Back swap. Map to `Action::count` to
disable a binding. Controls already held during a mapping change must be
released before they fire again. Update any custom glyph hints to match your
bindings. Presets adjust analog sensitivity, radial deadzone and navigation
repeat timing. Store custom settings in the consuming app to persist them.

Use `frame.swipe` for one page step per contact. A horizontal swipe needs
more than 24% of the surface width in under 550 ms. Vertical movement locks
the contact to scrolling. `frame.scroll` is measured in touch surface heights.
Keep a `PadPointer` and a `MomentumScroll` on the focused view.

```cpp
pointer.update(frame, dt, frame.is_held(hui::Action::r3));
float rows = scroll.update(frame, dt, reduced_motion);
```

The pointer returns normalised `x` and `y`. The scroll result is a signed
fractional row delta. Accumulate fractions and suppress digital
`nav_from_stick` steps on the same axis. Reset scrolling on view changes.
Reduced motion removes inertia. The showcase routes guest inputs separately
through `frame.players` and leaves global navigation with the primary player.
Slot zero is the primary user. A signed-out guest releases only their own slot.

## Output and recovery

Use `feedback.haptic(hui::Haptic::detent)`, `boundary`, `success` or `error`.
The native app runs these timed envelopes on the compatible vibration motors.
Higher-priority patterns can interrupt lighter ones. Existing one-shot
`rumble` calls remain available. No audio waveform haptics are required.

Set a HoldButton's action to `Action::jump_next` and glyph to `Button::r2`
for R2 resistance. Forward the trigger to the component instead of using it
for page navigation. Feedback is cleared each frame. The app sends zero
resistance when the hold ends. A rejected trigger effect leaves the button
usable. The showcase Haptics setting disables both vibration and resistance.

On input loss the shell preserves the active design and its focus. A
disconnect shows a reconnect message. System interception suppresses input
without covering the system's own overlay. Lift existing contacts, release
held buttons and centre the stick to resume. Hosts should clear output on
focus loss, disconnect and shutdown, as in [the native loop](../src/main.cpp).

## Console validation

- Check gyro direction and drift at rest, touch travel at all four corners,
  and a slow vertical drag followed by a horizontal swipe after lifting.
- Compare a slider tick, a list boundary, Confirm and Triangle on the tester.
  Release R2 halfway, then repeat with Haptics disabled.
- Disconnect during a hold. Verify the same screen returns, no action
  completes on reconnect and the trigger releases. Repeat with the system overlay.
- Sign in a second user, toggle their readiness, disconnect them and verify
  the primary controller keeps focus. Check that a replacement guest starts fresh.
- Check frame pacing and feedback on hardware. Host tests use simulated
  service responses and cannot validate physical forces or sensor calibration.
