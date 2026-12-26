# Homebrew tools

In the Component Library, press L2 from Lists to open Tools. Square advances
through the examples. Options changes theme. L2 and R2 control the keyboard
while typing and register as inputs in the controller tester. Press Square
to leave the tester. The examples use local fixtures.
See [tools_page.cpp](../../src/concepts/components/tools_page.cpp) for the data
and event handling, including the [ImageViewer](media.md#imageviewer) example.

Include `ui/components/tools.hpp` or the component umbrella. Keep each widget
alive across frames. Give each record a stable, unique, nonempty ID. Use the
same UI thread for input, model updates and drawing. The host owns textures,
device discovery, networking, file access, command dispatch and audio processing.

```cpp
ui::CommandPalette commands;
commands.style.theme = theme;
commands.set_bounds({96, 236, 1728, 716});
commands.set_commands({{"settings", "Settings", "audio video"}});

// Each frame, while the palette owns input
if (commands.handle(input, feedback) == ui::Event::activated)
    run_command(commands.selected_id());
commands.update(dt);
commands.draw(canvas);
commands.draw_modal(canvas); // above other content
```

The two-column tools share `ToolPanel`. Up and Down move focus. Read
`selected_id()` and any request only on `Event::activated`. Handle
`Event::cancelled` to leave. The panel preserves focus by ID on refresh.
`style.split` controls the list fraction (0.3 to 0.7), and
`style.row_height` defaults to 88. All tools accept a theme, reduced motion
and component sounds. Only forward input to the focused widget. For search
and rename, forward input while `typing()`, draw the keyboard with
`draw_modal`, and call `dismiss_prompt()` when leaving the page.

## DeviceBrowser

Browse saved and discovered hosts with latency, availability and pairing status.
Pass the merged records to `set_devices`. Confirm requests `pair` or `connect`
on an online row. Triangle requests `refresh` even with an empty list.
Check `request` before using the ID. A negative latency means unknown.

## FilePicker

Choose files or folders from a supplied tree with bookmarks and multiple selection.
Pass paths, parent paths, display names and directory flags to `set_entries`.
Use dotted suffixes such as `{".png", ".jpg"}` for case-insensitive filtering.
The last parameter selects folder mode. Left switches to the paths supplied
to `set_bookmarks`. Confirm enters a folder or returns one file. Right toggles
a mark, Triangle submits the marked set or the current folder in folder mode.
Read `selection()`. Back returns to the parent. Replacing the tree clears marks.

## StorageManager

Compare drive capacity, free space and space used by apps, media and other data.
Supply byte counts to `set_drives`. Confirm chooses a drive. Triangle sets
`cleanup_requested` so the app can show a review step. Zero capacity disables
the row. No files are removed.

## ConnectionPanel

Show a connection attempt, countdown, retry or disconnect action.
Call `set_state(host, state, seconds, reason)` on transitions. Waiting,
connecting and reconnecting time out in `update` unless seconds is nonpositive.
Confirm on failure or timeout enters reconnecting. Read `request` for
`retry`, `cancel` or `disconnect`. The host performs the request
and supplies the outcome.

## GamepadTester

Inspect both sticks, trigger levels and logical button states in the input frame.
Confirm requests the success pattern. Triangle tests the error pattern. Hold
R2 to try adaptive resistance. Use touch, the right stick or L2 and tilt
to move the pointer. L3 centres it and R3 cycles the active profile.
See the [DualSense guide](../DUALSENSE.md). The app must route feedback
to its controller backend. Buttons intercepted by a shell or page for navigation
are unavailable to the tester.

## CommandPalette

Search command labels and keywords and activate a command by ID.
Supply records with `set_commands`. Triangle opens the keyboard. Use
`search(query)` to filter directly. Back clears a filter before leaving.
Disabled commands remain visible and refuse activation.

## VirtualLog

Follow a bounded stream with minimum severity and substring filters.
Construct with a line capacity (default 4096). Use `append(level, text)`
and `filter(minimum, query)`. Oldest lines expire first. Only visible matches
are drawn. Up or Down pauses following, Confirm toggles it, Left or Right
cycles severity and Triangle opens search. Draw the modal as for the palette.

## QueueEditor

Reorder marked queue items together and undo the last move.
Use `set_queue` to load a new queue. Right toggles a mark. Confirm lifts the
marked items or the current item. Move with Up and Down, then Confirm to drop.
Back during a move cancels it. Triangle or `undo()` restores the previous
order and focus. Read `entries()` after changes.

## QRDisplay

Display a scannable pairing value or short URL with a four-module quiet zone.
`encode(payload)` accepts 1 to 78 bytes in QR version 4, byte mode, correction
level L. Invalid input clears the old code and returns false. Confirm toggles
the caption and maximises the code. Back restores the caption before leaving.
The monochrome code stays independent of the theme.

## ConflictDialog

Compare incoming and existing descriptions and choose Skip, Replace, Keep both or Rename.
Call `open(incoming, existing, suggested)` for a new batch. Skip is the default.
Triangle toggles `apply_all`. Confirm on Rename opens an editor. Confirm again
to accept the new name or press Right to edit it. Check `choice()` and
`new_name` on activation. The host validates names and resolves collisions.

## RichTextView

Read wrapped text with mixed fonts, inline texture icons, code and selectable links.
Pass runs to `set_document`. Use `FontRole::mono` for code and newline characters
for paragraph breaks. Up and Down scroll, Left and Right select links and
Confirm returns the selected `target()` through the activation flow.

## SaveSlotBrowser

Browse save thumbnails, timestamps and play times and compare two slots.
Call `set_slots` with display-ready strings and optional canvas textures.
Triangle pins or unpins the current ID in `comparison`. Move to a second
slot to compare. Removing the pinned slot clears the comparison.

## PartyLobby

Show players, avatars, latency, readiness and invitation slots.
Pass the roster, capacity and local player ID to `set_players`.
Confirm on the local row requests `toggle_ready`. Open slots request
`invite`. Other players are read-only. Refresh from the authoritative roster.

## Equalizer

Adjust ten frequency bands from 31 Hz to 16 kHz with a live gain display.
Left and Right adjust one dB at a time within ±12 dB. Triangle cycles Flat,
Bass and Voice presets. Use `set_gains` to load custom values. On
`Event::changed`, send `gains()` to the host audio engine.
