# Theme packs

A pack is a UTF-8 JSON file with a built-in theme as its starting point.
Change a few values and all the other tokens keep the base theme's defaults.
The [Deep Ocean sample](../assets/themes/deep-ocean.json) works as a template.

## Try it in Homebrew UI Lab

1. Open **Theme Lab** from Home or browse to design 20 with L1 / R1.
2. Choose a base with L2 / R2. Press **Triangle** to edit a copy.
3. Press **L2** once to reach **Files**. Select **Try Deep Ocean**, then
   choose **Palette** with R2 to adjust it.
4. Press **Options** to save, export and apply. Home, Theme Lab and the
   Component Library can now use the saved theme. The selection survives
   a restart.

| Controller | Inside the editor |
| --- | --- |
| L2 / R2 | Cycle Palette, Type, Shape, Effects and Files |
| Up / Down | Choose a row |
| Left / Right | Edit a value. Hold for faster color changes |
| Confirm | Advance the selected value or perform the selected file action |
| Square | Cycle button, field, slider, switch, checkbox, radio, chip, tabs and list row |
| Triangle | Cycle default, focus, hover, disabled and error previews |
| Options | Save as JSON and C++, then select the new theme |
| Back | Leave. Press twice to discard changes |

The editor stays readable even if your text and background match. The ratios
below the preview use the page color and composited panel as estimates.
**LOW** flags body or primary button text below 4.5 to 1, or a focus ring
below 3 to 1. Check translucent panels against your actual backdrop too.
Hover uses a highlight and error uses a danger outline with a validation
message. These are previews of those states. Effects plays a sample on sound
changes and shows spring travel around a marked resting point. Reduced motion
freezes the sample and moving backdrop.

**Rename / save as** opens the keyboard. The name determines the new file ID.
If an ID already exists, save a second time to replace it. Choose another
name for a separate copy. Reset restores the theme you opened. Import and
Try Deep Ocean load a new draft, so save edits you want to keep first.

## Share or install a pack

Share the JSON file. It contains no executable code, font files, audio or
shader source. A recipient can use the pack without a compiler. The optional
host helper accepts either a local file or an HTTPS link. It validates the
pack, writes normalized JSON and a C++ definition, and compiles a syntax
check on the header. It leaves existing output files alone.

```sh
# Linux or WSL with Clang, Bash and curl for HTTPS
bash tools/theme-pack.sh assets/themes/deep-ocean.json build/share
bash tools/theme-pack.sh "$THEME_HTTPS_URL" build/download
```

| Location | Use |
| --- | --- |
| PS5 install folder `dev/theme.json` | Put the incoming JSON here while the app is closed. For the development install the full FTP path is `/data/homebrew/PPSA99050/dev/theme.json` |
| PS5 app storage `/download0/hui/themes/` | The showcase writes `<id>.json` and `<id>.hpp` here. While it runs, copy them from the active `/mnt/sandbox/PPSA99050_*/download0/hui/themes/` folder over FTP |
| Host data directory | Put the incoming file at `import.json`. Exports live in `themes/` alongside that file |

On the console, open **Files → Import JSON** to preview the staged pack.
Save to install it. A failed import leaves your current draft intact. The
showcase does not contact a website or publish your work automatically.
The gallery has 16 custom slots plus the built-ins. The loader skips malformed
files. Built-in IDs cannot be replaced.

## Pack format

```json
{
  "name": "Deep Ocean",
  "extends": "acrylic",
  "colors": {
    "primary": "#63E6D4",
    "surface": "#10293C",
    "focus": "#A6FFEF"
  },
  "shape": { "radius": 24, "focusWidth": 4 },
  "motion": { "spring": 18, "damping": 0.85 },
  "backdrop": "ocean",
  "soundSet": "water"
}
```

Only `name` is required. The default base is `acrylic`. Fields and values are
case-sensitive. The maximum file size is 16 KiB. Unknown fields, duplicate
keys and invalid values fail validation. Use a single object with the
following optional overrides.

| Field | Accepted values |
| --- | --- |
| `name` | Nonblank UTF-8 display name up to 96 bytes |
| `id` | Automatically derived if omitted. Up to 40 lowercase ASCII letters, digits or single hyphens, starting with a letter or digit |
| `extends` | One [built-in theme](THEMES.md) ID |
| `colors` | `#RRGGBB` or `#RRGGBBAA` for each color token |
| `shape` | `radius` 0–100, `cardRadius` 0–64, `focusWidth` 1–12, `focusGap` 0–18 |
| `typography` | `heading` and `label` select regular, semibold, display, mono, pixel, hand or serif. `scale` 0.8–1.25, `tracking` 0–6, `caps` true or false |
| `motion` | `spring` 4–100 radians per second, `damping` 0.35–1.5 |
| `backdrop` | inherit, ocean, gradient, aurora, grid, stars, waves, bokeh, phosphor, paper, dots or vista |
| `soundSet` | paper or glass. The example's water alias selects glass and exports as glass |

The ocean preset uses the waves shader with a blue and teal palette. The
other shader choices reuse the base palette. Available color keys are
`primary`, `onPrimary`, `secondary`, `onSecondary`, `surface`, `surfaceHigh`,
`focus`, `text`, `textMuted`, `accent`, `page`, `pageText`, `pageTextMuted`,
`outline`, `shadow`, `light`, `danger`, `success`, `warning` and `actionText`.

## Integrate with a C++ app

```cpp
#include "ui/theme_pack.hpp"

hui::ui::ThemeLibrary library; // keep alive while widgets use its themes
auto warnings = library.load("themes");
hui::ui::ThemePack draft;
auto error = hui::ui::read_theme_pack("import.json", draft);
if (error.empty()) {
    draft.tokens.radius = 18;
    error = library.save(draft);
}
```

Use `library.all()` to browse, `library.find(id)` to select and
`library.edit(index)` to start an independent draft. The free functions
`ui::themes()` and `ui::find_theme()` still expose just the built-ins.
Use `parse_theme_pack(json, draft)` for a string already in memory. Update
the preview with `draft.view()` after each edit. That view borrows the
draft's strings. Call `set_backdrop(draft, name)` to change shader presets.

For in-memory export use `theme_json(draft)` or `theme_cpp(draft)`.
To use a generated definition directly, include `deep-ocean.hpp` and call
`hui_theme_deep_ocean()`. The generated function uses the same built-in
base and needs no JSON file at runtime. Regenerate a header from the JSON
if you change library versions or customize the built-in base.
