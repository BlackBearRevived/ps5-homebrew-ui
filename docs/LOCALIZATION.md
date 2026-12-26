# Localization

In the showcase, open **Control Room → Display → Language**. Move left or
right to preview the same result count, sample date and file size in each
language. **System** uses the console language at startup. The saved choice
survives a restart. Older settings default to System.

Open **Components → App flows**. Triangle opens the filter panel. Square opens
the transfer queue. Check that Arabic reverses the positions of Apply and
Clear and that the D-pad moves toward the button you see. Sample names, content,
the gallery shell and most designs remain in English.

## Catalogs

Use the UI thread. Install messages once, then request them when building
labels. A catalog is a map of UTF-8 keys to UTF-8 strings. An app may load it
from its own resources. Installing more entries overrides matching keys.

```cpp
#include "core/localization.hpp"

auto& locale = hui::i18n::current();
locale.set_system(hui::i18n::ps5_language(language_code));
locale.install("en", {{"open", "Open"}, {"files.one", "# file"},
                      {"files.other", "# files"}});
locale.install("es", {{"open", "Abrir"}, {"files.one", "# archivo"},
                      {"files.other", "# archivos"}});
locale.select("es-MX");
auto label = locale.translate("open");
auto total = locale.plural("files", 23);
auto size = locale.file_size(1536);
auto day = locale.date(2026, 12, 25);
```

Use `select("")` to follow the system again. Call `set_system` with a language
tag if your platform already has one. The showcase reads system parameter 1
on PS5 and `HUI_LANGUAGE` on the preview host. Cached labels can watch
`revision()`. Keys fall back through the regional tag, base language, English
and finally the key. Traditional Chinese also recognizes zh-TW and zh-HK.

The shared catalog covers search and filter controls, transfer states and
actions, and keyboard labels in English, Spanish, French, Portuguese, Arabic,
Japanese, Simplified and Traditional Chinese, and Korean. Apps supply their
own translated data, including filter choices and job descriptions.

Integer plural messages use a suffix such as `.one` or `.other`. Arabic also
uses `.zero`, `.two`, `.few` and `.many`. Put `#` where the grouped count
belongs. Formatters use unsigned counts, Gregorian date parts and binary
file sizes rounded to a tenth. These lightweight rules cover the built-in
languages. They do not change the process locale.

## Fonts and rendering

Load a regular baked face first. Before creating its GL texture, call
`regular.discover_system_fonts(locale.language())`. The showcase looks in
`/preinst/common/font` on PS5. On a PC set `HUI_FONT_DIR` to a directory
containing trusted fonts such as NotoSansArabic.ttf, NotoSansJP.ttf,
NotoSansKR.ttf, NotoSansSC.ttf and NotoSansTC.ttf. For other file names,
pass ordered paths to `regular.use_system_fonts(paths, locale.language())`.
Only use fonts you trust. Console fonts stay on the console.

```cpp
auto& batch = renderer.batch();
auto texture = batch.create_font_texture(regular);
bold.add_fallback(&regular, texture);
// Record the frame, including calls that lay out text.
batch.sync_font_texture(texture, regular);
renderer.draw(scene);
```

Keep the regular face alive. Configure it again between frames when the
language changes so shared Han characters use the appropriate typeface.
Rebuild cached draw lists after a change. The system font files are read
lazily. The first use of a script can take time, so consider laying out a
few labels while loading. The shared atlas grows to 4096 rows, with a
4096-entry shaped line cache. A full atlas is recycled at the next frame
boundary. Missing glyphs ultimately use the baked question mark.

Pass logical UTF-8 to the renderer. HarfBuzz shapes system glyphs. Bidirectional
layout handles mixed Arabic, Latin and numbers per line, without explicit
embedding and isolate controls. Use `locale.rtl()` for alignment, placement
and directional navigation in custom widgets.

## Input and testing

Default keyboards follow language changes on update. They include accented
Latin pages, Arabic, Japanese kana and small direct-entry sets of Han
characters and Korean syllables. Chinese conversion and Hangul composition
require an application IME. Calling `set_layouts` keeps your own pages.
`KeyboardLayout::add_row` treats each extended grapheme as one key.

Choose **Pseudo** or use the preview below to expand labels and expose
clipping. Try large text as well.

```sh
HUI_LANGUAGE=en-XA HUI_CAPTURE_FILTER=app-flows-filter \
  bash tools/host-snapshots.sh build/pseudo components 1280 720
```
