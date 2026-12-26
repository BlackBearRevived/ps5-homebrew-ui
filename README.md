<div align="center">

# ps5-homebrew-ui

**Console-grade user interfaces for PS5 homebrew, drawn with OpenGL.**

[![Build](https://github.com/BlackBearRevived/ps5-homebrew-ui/actions/workflows/tooling.yml/badge.svg?branch=main)](https://github.com/BlackBearRevived/ps5-homebrew-ui/actions/workflows/tooling.yml)

A small rendering, motion and sound kit, a themeable widget set, and one
native app that holds a gallery of complete, working UI designs.
Homebrew UI Lab opens with a playable settings preview against a drifting indigo
particle field. Reduced Motion holds the background still. Press **L2** or **R2**
to try a theme, **Square** to adjust the preview, or **Browse themes** to open
Theme Lab with that look. **Widget library** opens the Component Library.
The **Developer guide** shows the repository address and points to the examples and `AGENTS.md`.
Press **L1** or **R1** to browse all designs. From any design, open the touchpad
info panel and choose **Home** to return.

<img src="docs/media/switcher.webp" width="860" alt="L1 and R1 cycling through every design in the app">

<!-- BEGIN:counts -->
**26 designs** &middot; **34 themes** &middot; **120 reusable components**
<!-- END:counts -->
&middot; **67 sound effects** in two sets &middot; **one OpenGL 4.6 shader** behind all of it

[Designs](docs/DESIGNS.md) &middot;
[Themes](docs/THEMES.md) &middot;
[Components](docs/COMPONENTS.md) &middot;
[The craft](docs/CRAFT.md) &middot;
[Kit reference](docs/KIT.md) &middot;
[Desktop preview and starters](docs/DEVELOPER_TOOLS.md) &middot;
[Build a design](docs/BUILDING_A_DESIGN.md) &middot;
[For AI agents](AGENTS.md)

</div>

## Why this exists

Most homebrew looks like a tool: a list, a cursor, default fonts. It does not
have to. The difference between that and something that feels like the
console's own software is a few dozen small decisions about motion, sound,
depth and focus, made the same way everywhere.

This repository writes those decisions down, gives you code that implements
them, and proves the point with finished screens you can run, read and take
apart. It is meant as a reference for people and for coding agents: enough
documentation to learn the craft, enough working code to copy from.

## What is in the box

| | |
| --- | --- |
| **A renderer** | One instanced signed-distance-field shader draws every shape, glyph and image, anti-aliased at any size, at 4K in a handful of draw calls. Procedural animated backdrops. Real frosted glass. |
| **Motion** | Springs for everything that moves, easing curves, staggered entrances, a focus highlight that glides. Frame-rate independent, interruptible. |
| **Sound** | A 32-voice mixer on its own thread, a vocabulary of 42 cues, two complete sets of recorded effects, stereo placement, pitch that carries meaning, music with ducking, controller rumble. |
| **Type and glyphs** | Six baked distance-field fonts, sharp at any size. Every DualSense button drawn from shapes, in any colour scheme. |
| **Widgets and themes** | Buttons, switches, sliders, tabs, fields, chips, lists and dialogs in the built-in design languages, from frosted glass to neo-brutalism to 8-bit. |
| **Components** | A library of reusable pieces that own their focus, motion and sound: lists, grids, carousels, tabs, menus, dialogs, sheets, toasts, forms, progress, badges, counters and more. Each is restyled by any theme, tuned through a style struct and extended through slots. |
| **Designs** | Complete screens, each in one file: a home screen, a library, a storefront, a HUD with a pause menu, a radial menu, an on-screen keyboard, a settings screen that really works, and more. |
| **A tour** | The app can drive itself. The same scripted run renders every picture in these docs on a PC, runs the unit tests, and validates a build on the console. |
| **A PS5 build** | Native build and packaging based on [PS5 Native App Boilerplate `7d3b975`](https://github.com/BlackBearRevived/ps5-native-app-boilerplate/tree/7d3b97577f7d2e05c150e01300f3d399f5a647c7), with [PS5 OpenGL SDK 1.0.3](https://github.com/BlackBearRevived/ps5-opengl/releases/tag/v1.0.3). Every downloaded dependency is pinned in [`deps.json`](deps.json) ([details](docs/DEPENDENCIES.md)). |

## Try the interactive tools

Use **L1 / R1** to find each design in Homebrew UI Lab. Select a screenshot to open its guide.
These captures come from the desktop renderer, so the inspector timings reflect the host PC.

<table>
<tr>
<td width="50%" valign="top"><a href="docs/THEME_PACKS.md"><img src="docs/media/preview/theme-editor.jpg" alt="Acrylic palette editor with a live button preview and three contrast ratios"></a><br><b>Theme Lab editor</b><br><sub>In Theme Lab (20), press Triangle. Adjust the primary color and watch the button and contrast ratios change together.</sub></td>
<td width="50%" valign="top"><a href="docs/RENDERING.md"><img src="docs/media/preview/render-lab.jpg" alt="Neon Harbor cover tilted inside a holographic frame beside the Render Lab effects menu"></a><br><b>Render Lab</b><br><sub>In Cover Wheel (06), press Square. Pick a material, then press Triangle to replay the reveal.</sub></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="docs/DUALSENSE.md"><img src="docs/media/designs/components-tools-controller.jpg" alt="Gamepad Tester showing both sticks, touch position, trigger levels and button states"></a><br><b>Gamepad Tester</b><br><sub>In Component Library (21), press L2 from Lists, then Square four times. Hold R2 to feel resistance or press R3 to switch profiles.</sub></td>
<td width="50%" valign="top"><a href="docs/DEVELOPER_TOOLS.md#read-the-inspector"><img src="docs/media/preview/inspector.jpg" alt="Mint lines connect the focused collection to its directional destinations on the Layout page"></a><br><b>Focus inspector</b><br><sub>On Component Library → Layout, click L3 and R3 together to trace D-pad routes. Press Triangle to inspect focus inside the Navigator demo.</sub></td>
</tr>
</table>

## Widget and interaction gallery

These screenshots come from the app's built-in tour. Select a picture to open its design or widget guide.

<table>
<tr>
<td width="50%" valign="top"><a href="docs/components/atlas.md"><img src="docs/media/designs/components-atlas.jpg" alt="Brazil highlighted on the world map, with its country code and region beside it"></a><br><b>World Atlas</b><br><sub>Move the D-pad or left stick toward a country, then press Cross to select it.</sub></td>
<td width="50%" valign="top"><a href="docs/components/atlas.md"><img src="docs/media/designs/components-atlas-regional.jpg" alt="A ring and nameplate mark Saint Helena between South America and Africa"></a><br><b>Regional zoom</b><br><sub>Press Square to zoom in. Small islands keep a marker large enough to see from the sofa.</sub></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="docs/components/atlas.md"><img src="docs/media/designs/components-atlas-directory.jpg" alt="Saint Helena highlighted in the alphabetical country directory"></a><br><b>Country directory</b><br><sub>Browse all 250 countries and territories in an alphabetical list.</sub></td>
<td width="50%" valign="top"><a href="docs/components/atlas.md"><img src="docs/media/designs/components-atlas-search.jpg" alt="Find a country screen with an on-screen keyboard and a name or code field"></a><br><b>Country search</b><br><sub>Use the controller keyboard to find a country by name or two-letter code.</sub></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="docs/DESIGNS.md#library"><img src="docs/media/designs/library-focus-first.jpg" alt="The Cinema Library shelf with Salt Meridian in focus"></a><br><b>Cinema Library focus lighting</b><br><sub>Moving left brings the highlight back onto the first cover.</sub></td>
<td width="50%" valign="top"><a href="docs/DESIGNS.md#library"><img src="docs/media/designs/library-focus-right.jpg" alt="Focus travelling from Salt Meridian toward The Tidal Line on the same shelf"></a><br><b>Moving to the next cover</b><br><sub>The lit edge shows which way focus is travelling as the outline slides between covers.</sub></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="docs/components/notifications.md#activitypill"><img src="docs/media/designs/library-activity-collapsed.jpg" alt="A compact Action needed pill above the Cinema Library shelves"></a><br><b>Activity pill</b><br><sub>A missing cover gets a small status pill while the shelf stays in view.</sub></td>
<td width="50%" valign="top"><a href="docs/components/notifications.md#activitypill"><img src="docs/media/designs/library-cover-activity.jpg" alt="The expanded pill names the unavailable Cedar House cover and offers Retry"></a><br><b>Expanded activity pill</b><br><sub>Open the pill to see which cover needs attention and retry it in place.</sub></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="docs/THEMES.md#screenprint"><img src="docs/media/designs/chapters-ferry.jpg" alt="A red sun behind a navy ferry on warm paper beside the selected Last Ferry chapter"></a><br><b>Screenprint</b><br><sub>Night Signal uses the theme's two inks for both the chapter list and its illustrated posters.</sub></td>
<td width="50%" valign="top"><a href="docs/DESIGNS.md#chapters"><img src="docs/media/designs/chapters-dial.jpg" alt="The Last Ferry poster beside a six-channel radio dial in Night Signal"></a><br><b>Night Signal</b><br><sub>Play the selected chapter by tuning the radio to the requested channel and transmitting.</sub></td>
</tr>
</table>

## The designs

Each one is a different answer to "what should this screen feel like?", with
its own layout, palette, motion and interaction pattern. Click a picture for
its clip, its techniques and its source.

<!-- BEGIN:designs -->
<table>
<tr>
<td width="50%" valign="top"><a href="docs/DESIGNS.md#home"><img src="docs/media/designs/home.jpg" alt="Homebrew UI Lab"></a><br><b>01 &middot; Homebrew UI Lab</b><br><sub>A playable theme and widget library for PS5 homebrew</sub></td>
<td width="50%" valign="top"><a href="docs/DESIGNS.md#aurora"><img src="docs/media/designs/aurora.jpg" alt="Aurora Shelf"></a><br><b>02 &middot; Aurora Shelf</b><br><sub>A console home screen: hero panel, cover shelves, frosted details</sub></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="docs/DESIGNS.md#paper"><img src="docs/media/designs/paper.jpg" alt="Paper Library"></a><br><b>03 &middot; Paper Library</b><br><sub>A game shelf of paper cards that travel when sorted, filtered or picked up</sub></td>
<td width="50%" valign="top"><a href="docs/DESIGNS.md#neon"><img src="docs/media/designs/neon.jpg" alt="Neon Arcade"></a><br><b>04 &middot; Neon Arcade</b><br><sub>A synthwave racer's main menu: neon sign, gliding tube, live previews</sub></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="docs/DESIGNS.md#editorial"><img src="docs/media/designs/editorial.jpg" alt="Editorial"></a><br><b>05 &middot; Editorial</b><br><sub>A magazine's weekly selection: big type on paper, and an article behind every row</sub></td>
<td width="50%" valign="top"><a href="docs/DESIGNS.md#carousel"><img src="docs/media/designs/carousel.jpg" alt="Cover Wheel"></a><br><b>06 &middot; Cover Wheel</b><br><sub>A carousel with weight: scrub it, let it coast, open a cover</sub></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="docs/DESIGNS.md#radial"><img src="docs/media/designs/radial.jpg" alt="Radial Dial"></a><br><b>07 &middot; Radial Dial</b><br><sub>An in-game item wheel: aim with the stick, equip with one press</sub></td>
<td width="50%" valign="top"><a href="docs/DESIGNS.md#hud"><img src="docs/media/designs/hud.jpg" alt="Field HUD"></a><br><b>08 &middot; Field HUD</b><br><sub>An in-game HUD over a moving world, and the pause menu behind Options</sub></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="docs/DESIGNS.md#dashboard"><img src="docs/media/designs/dashboard.jpg" alt="Pulse Dashboard"></a><br><b>09 &middot; Pulse Dashboard</b><br><sub>A bento grid of live data tiles that expand into detail views</sub></td>
<td width="50%" valign="top"><a href="docs/DESIGNS.md#player"><img src="docs/media/designs/player.jpg" alt="Now Playing"></a><br><b>10 &middot; Now Playing</b><br><sub>A music player: breathing artwork, a visualizer, a scrubber and a glass queue</sub></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="docs/DESIGNS.md#keyboard"><img src="docs/media/designs/keyboard.jpg" alt="First Run"></a><br><b>11 &middot; First Run</b><br><sub>A setup wizard: avatar, a name typed on a controller keyboard, a warm welcome</sub></td>
<td width="50%" valign="top"><a href="docs/DESIGNS.md#constellation"><img src="docs/media/designs/constellation.jpg" alt="Constellation"></a><br><b>12 &middot; Constellation</b><br><sub>A skill tree as a star map: free 2D focus, a gliding camera, progression</sub></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="docs/DESIGNS.md#terminal"><img src="docs/media/designs/terminal.jpg" alt="Phosphor"></a><br><b>13 &middot; Phosphor</b><br><sub>A monochrome CRT terminal: character grid, glow, typed text</sub></td>
<td width="50%" valign="top"><a href="docs/DESIGNS.md#store"><img src="docs/media/designs/store.jpg" alt="Storefront"></a><br><b>14 &middot; Storefront</b><br><sub>A shop window: featured banner, product pages, a cart and a checkout</sub></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="docs/DESIGNS.md#trophies"><img src="docs/media/designs/trophies.jpg" alt="Trophy Room"></a><br><b>15 &middot; Trophy Room</b><br><sub>An achievements cabinet: metal medals, counting numbers, an unlock with ceremony</sub></td>
<td width="50%" valign="top"><a href="docs/DESIGNS.md#files"><img src="docs/media/designs/files.jpg" alt="File Browser"></a><br><b>16 &middot; File Browser</b><br><sub>A file manager: aligned columns, folders that keep your place, visible results</sub></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="docs/DESIGNS.md#inventory"><img src="docs/media/designs/inventory.jpg" alt="Satchel"></a><br><b>17 &middot; Satchel</b><br><sub>An inventory you handle: lift, carry, swap, stack and equip, with a comparing tooltip</sub></td>
<td width="50%" valign="top"><a href="docs/DESIGNS.md#boot"><img src="docs/media/designs/boot.jpg" alt="Launch Sequence"></a><br><b>18 &middot; Launch Sequence</b><br><sub>Before the menu: studio splash, title, profiles and an honest loading screen</sub></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="docs/DESIGNS.md#settings"><img src="docs/media/designs/settings.jpg" alt="Control Room"></a><br><b>19 &middot; Control Room</b><br><sub>A settings screen with real controls: sliders, switches, steppers, a dialog</sub></td>
<td width="50%" valign="top"><a href="docs/DESIGNS.md#themes"><img src="docs/media/designs/themes.jpg" alt="Theme Lab"></a><br><b>20 &middot; Theme Lab</b><br><sub>One screen across the built-in themes: L2 and R2 restyle every widget</sub></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="docs/DESIGNS.md#components"><img src="docs/media/designs/components.jpg" alt="Component Library"></a><br><b>21 &middot; Component Library</b><br><sub>Reusable lists, grids, dialogs, forms and indicators, restyled by the built-in themes</sub></td>
<td width="50%" valign="top"><a href="docs/DESIGNS.md#toolbox"><img src="docs/media/designs/toolbox.jpg" alt="Toolbox"></a><br><b>22 &middot; Toolbox</b><br><sub>The kit on one screen: shapes, type, motion, glyphs and every sound</sub></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="docs/DESIGNS.md#library"><img src="docs/media/designs/library.jpg" alt="Cinema Library"></a><br><b>23 &middot; Cinema Library</b><br><sub>A large artwork-led library with reversible details</sub></td>
<td width="50%" valign="top"><a href="docs/DESIGNS.md#transfers"><img src="docs/media/designs/transfers.jpg" alt="Transfer Center"></a><br><b>24 &middot; Transfer Center</b><br><sub>Live progress and recovery in the Broadcast theme</sub></td>
</tr>
<tr>
<td width="50%" valign="top"><a href="docs/DESIGNS.md#journal"><img src="docs/media/designs/journal.jpg" alt="Field Journal"></a><br><b>25 &middot; Field Journal</b><br><sub>An illustrated field reference with long-form typography</sub></td>
<td width="50%" valign="top"><a href="docs/DESIGNS.md#chapters"><img src="docs/media/designs/chapters.jpg" alt="Night Signal"></a><br><b>26 &middot; Night Signal</b><br><sub>A playable coastal chapter select in two inks</sub></td>
</tr>
</table>
<!-- END:designs -->

## The themes

The same working screen in the built-in design languages. Ten are styles in their
own right; twenty are modelled on well-known web frameworks, with colours,
radii, borders and shadows measured from their own component pages. In the
app, open **Theme Lab** and press **L2** / **R2**.

<!-- BEGIN:themes -->
<table>
<tr>
<td width="33%" valign="top"><a href="docs/THEMES.md#acrylic"><img src="docs/media/themes/acrylic.jpg" alt="Acrylic"></a><br><b>01 &middot; Acrylic</b><br><sub>Frosted glass</sub></td>
<td width="33%" valign="top"><a href="docs/THEMES.md#brutal"><img src="docs/media/themes/brutal.jpg" alt="Brutal"></a><br><b>02 &middot; Brutal</b><br><sub>Neo-brutalism</sub></td>
<td width="33%" valign="top"><a href="docs/THEMES.md#clay"><img src="docs/media/themes/clay.jpg" alt="Clay"></a><br><b>03 &middot; Clay</b><br><sub>Neumorphism</sub></td>
</tr>
<tr>
<td width="33%" valign="top"><a href="docs/THEMES.md#tiles"><img src="docs/media/themes/tiles.jpg" alt="Tiles"></a><br><b>04 &middot; Tiles</b><br><sub>Flat</sub></td>
<td width="33%" valign="top"><a href="docs/THEMES.md#gloss"><img src="docs/media/themes/gloss.jpg" alt="Gloss"></a><br><b>05 &middot; Gloss</b><br><sub>Skeuomorphic</sub></td>
<td width="33%" valign="top"><a href="docs/THEMES.md#classic"><img src="docs/media/themes/classic.jpg" alt="Classic"></a><br><b>06 &middot; Classic</b><br><sub>Bevelled desktop</sub></td>
</tr>
<tr>
<td width="33%" valign="top"><a href="docs/THEMES.md#blueprint"><img src="docs/media/themes/blueprint.jpg" alt="Blueprint"></a><br><b>07 &middot; Blueprint</b><br><sub>Wireframe</sub></td>
<td width="33%" valign="top"><a href="docs/THEMES.md#hazard"><img src="docs/media/themes/hazard.jpg" alt="Hazard"></a><br><b>08 &middot; Hazard</b><br><sub>Sci-fi console</sub></td>
<td width="33%" valign="top"><a href="docs/THEMES.md#candy"><img src="docs/media/themes/candy.jpg" alt="Candy"></a><br><b>09 &middot; Candy</b><br><sub>Playful pastel</sub></td>
</tr>
<tr>
<td width="33%" valign="top"><a href="docs/THEMES.md#contrast"><img src="docs/media/themes/contrast.jpg" alt="Contrast"></a><br><b>10 &middot; Contrast</b><br><sub>High contrast</sub></td>
<td width="33%" valign="top"><a href="docs/THEMES.md#pixel"><img src="docs/media/themes/pixel.jpg" alt="Pixel"></a><br><b>11 &middot; Pixel</b><br><sub>8-bit pixel art · after NES.css</sub></td>
<td width="33%" valign="top"><a href="docs/THEMES.md#soft"><img src="docs/media/themes/soft.jpg" alt="Soft"></a><br><b>12 &middot; Soft</b><br><sub>Modern soft · after Mantine</sub></td>
</tr>
<tr>
<td width="33%" valign="top"><a href="docs/THEMES.md#daisy"><img src="docs/media/themes/daisy.jpg" alt="Daisy"></a><br><b>13 &middot; Daisy</b><br><sub>Clean and customisable · after daisyUI</sub></td>
<td width="33%" valign="top"><a href="docs/THEMES.md#pico"><img src="docs/media/themes/pico.jpg" alt="Pico"></a><br><b>14 &middot; Pico</b><br><sub>Minimal and classless · after Pico.css</sub></td>
<td width="33%" valign="top"><a href="docs/THEMES.md#ant"><img src="docs/media/themes/ant.jpg" alt="Enterprise"></a><br><b>15 &middot; Enterprise</b><br><sub>Structured enterprise · after Ant Design</sub></td>
</tr>
<tr>
<td width="33%" valign="top"><a href="docs/THEMES.md#chakra"><img src="docs/media/themes/chakra.jpg" alt="Chakra"></a><br><b>16 &middot; Chakra</b><br><sub>Modern and accessible · after Chakra UI</sub></td>
<td width="33%" valign="top"><a href="docs/THEMES.md#fresh"><img src="docs/media/themes/fresh.jpg" alt="Fresh"></a><br><b>17 &middot; Fresh</b><br><sub>Modern flat · after Nuxt UI</sub></td>
<td width="33%" valign="top"><a href="docs/THEMES.md#neutral"><img src="docs/media/themes/neutral.jpg" alt="Neutral"></a><br><b>18 &middot; Neutral</b><br><sub>Neutral modern · after Shoelace</sub></td>
</tr>
<tr>
<td width="33%" valign="top"><a href="docs/THEMES.md#paper"><img src="docs/media/themes/paper.jpg" alt="Material"></a><br><b>19 &middot; Material</b><br><sub>Material Design · after Propeller</sub></td>
<td width="33%" valign="top"><a href="docs/THEMES.md#humane"><img src="docs/media/themes/humane.jpg" alt="Humane"></a><br><b>20 &middot; Humane</b><br><sub>Clean and readable · after Semantic UI</sub></td>
<td width="33%" valign="top"><a href="docs/THEMES.md#standard"><img src="docs/media/themes/standard.jpg" alt="Standard"></a><br><b>21 &middot; Standard</b><br><sub>General purpose · after Bootstrap 5</sub></td>
</tr>
<tr>
<td width="33%" valign="top"><a href="docs/THEMES.md#pill"><img src="docs/media/themes/pill.jpg" alt="Pill"></a><br><b>22 &middot; Pill</b><br><sub>High-contrast dashboard · after Preline UI</sub></td>
<td width="33%" valign="top"><a href="docs/THEMES.md#admin"><img src="docs/media/themes/admin.jpg" alt="Admin"></a><br><b>23 &middot; Admin</b><br><sub>Dark admin · after Flowbite</sub></td>
<td width="33%" valign="top"><a href="docs/THEMES.md#friendly"><img src="docs/media/themes/friendly.jpg" alt="Friendly"></a><br><b>24 &middot; Friendly</b><br><sub>Friendly and soft · after Bulma</sub></td>
</tr>
<tr>
<td width="33%" valign="top"><a href="docs/THEMES.md#crisp"><img src="docs/media/themes/crisp.jpg" alt="Crisp"></a><br><b>25 &middot; Crisp</b><br><sub>Minimal and square · after UIkit</sub></td>
<td width="33%" valign="top"><a href="docs/THEMES.md#layers"><img src="docs/media/themes/layers.jpg" alt="Layers"></a><br><b>26 &middot; Layers</b><br><sub>Material Design · after Materialize</sub></td>
<td width="33%" valign="top"><a href="docs/THEMES.md#utility"><img src="docs/media/themes/utility.jpg" alt="Utility"></a><br><b>27 &middot; Utility</b><br><sub>Utilitarian · after Foundation</sub></td>
</tr>
<tr>
<td width="33%" valign="top"><a href="docs/THEMES.md#sketch"><img src="docs/media/themes/sketch.jpg" alt="Sketch"></a><br><b>28 &middot; Sketch</b><br><sub>Hand-drawn paper · after PaperCSS</sub></td>
<td width="33%" valign="top"><a href="docs/THEMES.md#light"><img src="docs/media/themes/light.jpg" alt="Featherweight"></a><br><b>29 &middot; Featherweight</b><br><sub>Ultra-light · after Milligram</sub></td>
<td width="33%" valign="top"><a href="docs/THEMES.md#code"><img src="docs/media/themes/code.jpg" alt="Code"></a><br><b>30 &middot; Code</b><br><sub>Developer tools · after Primer</sub></td>
</tr>
<tr>
<td width="33%" valign="top"><a href="docs/THEMES.md#cinema"><img src="docs/media/themes/cinema.jpg" alt="Cinema"></a><br><b>31 &middot; Cinema</b><br><sub>Artwork-led entertainment</sub></td>
<td width="33%" valign="top"><a href="docs/THEMES.md#field-journal"><img src="docs/media/themes/field-journal.jpg" alt="Field Journal"></a><br><b>32 &middot; Field Journal</b><br><sub>Printed reference</sub></td>
<td width="33%" valign="top"><a href="docs/THEMES.md#broadcast"><img src="docs/media/themes/broadcast.jpg" alt="Broadcast"></a><br><b>33 &middot; Broadcast</b><br><sub>Live production</sub></td>
</tr>
<tr>
<td width="33%" valign="top"><a href="docs/THEMES.md#screenprint"><img src="docs/media/themes/screenprint.jpg" alt="Screenprint"></a><br><b>34 &middot; Screenprint</b><br><sub>Two-ink poster</sub></td>
</tr>
</table>
<!-- END:themes -->

## Quick start

### Install on PS5

Download `PPSA99050.zip` and `SHA256SUMS` from the
[latest release](https://github.com/BlackBearRevived/ps5-homebrew-ui/releases/latest).
Verify the ZIP in Linux or WSL, then extract it:

```bash
sha256sum --check SHA256SUMS
gh attestation verify PPSA99050.zip -R BlackBearRevived/ps5-homebrew-ui
unzip PPSA99050.zip
```

Copy the extracted `PPSA99050` folder to `/data/homebrew/` on a PS5 configured
for native homebrew and launch **Homebrew UI Lab**.

For a package installer, use `PPSA99050.pkg` and verify it with
`sha256sum -c PPSA99050.pkg.sha256`. The [Build workflow](https://github.com/BlackBearRevived/ps5-homebrew-ui/actions/workflows/tooling.yml)
provides both formats for each new build.

### Build from source

Build on Linux or WSL. See [host requirements](docs/platform/GETTING_STARTED.md)
for the compiler, Ninja, Make, Python, and optional host preview dependencies.

```bash
make deps              # one-time: toolchain pieces and the OpenGL SDK, pinned and verified
make                   # build the PS5 app folder in dist/
make pkg                # build the ZIP and verified PS5 PKG with their checksums
make host-snapshots    # run every design on this PC and write PNGs to build/snapshots
make test              # unit tests (sanitizers on) and tooling tests
```

See [release packaging](docs/platform/RELEASE_ZIP.md) for GitHub Actions,
nightly caching and releases.

| Button | Does |
| --- | --- |
| **L1 / R1** | Previous / next design |
| **Touchpad** | Info panel: what the design demonstrates and where its code is |
| Everything else | Belongs to the design on screen; its hint row says what |

## Use it

- **Learn the craft.** [docs/CRAFT.md](docs/CRAFT.md) is the short version of
  everything here: the rules, the numbers, and a checklist.
- **Build a screen.** [docs/BUILDING_A_DESIGN.md](docs/BUILDING_A_DESIGN.md)
  takes you from an empty file to a design with pictures and tests in an
  afternoon. You iterate on a PC; a full render takes seconds.
- **Assemble from components.** [docs/COMPONENTS.md](docs/COMPONENTS.md): a
  list, a grid, a form or a dialog is a member variable, three calls per
  frame and a style struct.
- **Style standard widgets.** [docs/THEMES.md](docs/THEMES.md): pick one of
  built-in themes or define your own as data.
- **Take the kit.** [docs/ADOPTING.md](docs/ADOPTING.md): which directories to
  copy, and the twenty-line program that draws with them.

## Documentation

| Guide | Covers |
| --- | --- |
| [CRAFT.md](docs/CRAFT.md) | What makes a console UI feel finished: the ten-foot rules, motion, sound, edges, depth, type, and the checklist |
| [DESIGNS.md](docs/DESIGNS.md) | Every design: clip, pictures, techniques, source |
| [Theme packs](docs/THEME_PACKS.md) | Press Triangle in Theme Lab to edit, preview and share JSON themes or export C++ |
| [Rendering and motion](docs/RENDERING.md) | Press Square in Cover Wheel to try Render Lab, compare finishes and change the rendering budget |
| [THEMES.md](docs/THEMES.md) | The widget set, the theme tokens, all built-in themes, adding your own |
| [COMPONENTS.md](docs/COMPONENTS.md) | The component library: the five rules, customising, every component with its knobs, slots, events and cues |
| [COMPONENT_INDEX.md](docs/COMPONENT_INDEX.md) | One table of every component: class, header, what it is for |
| [LOCALIZATION.md](docs/LOCALIZATION.md) | Language selection, translations, font fallback, keyboards and right-to-left layout |
| [KIT.md](docs/KIT.md) | API reference: shapes, text, backdrops, glass, motion, input, feedback |
| [BUILDING_A_DESIGN.md](docs/BUILDING_A_DESIGN.md) | Step by step, with a complete skeleton, the tour, tests and pitfalls |
| [SOUND.md](docs/SOUND.md) | The cue vocabulary, the two sound sets, levels, adding recordings |
| [BACKDROPS.md](docs/BACKDROPS.md) | The procedural backgrounds and post overlays |
| [ARCHITECTURE.md](docs/ARCHITECTURE.md) | The layers, one frame, where every file lives |
| [ADOPTING.md](docs/ADOPTING.md) | Using the kit in your own app |
| [PERFORMANCE.md](docs/PERFORMANCE.md) | What keeps a UI at 60 frames per second on the console, and what was measured |
| [CONSOLE_VALIDATION.md](docs/CONSOLE_VALIDATION.md) | The self-driving tour run and the rules for console work |
| [PULL_REQUEST_BUILDS.md](docs/PULL_REQUEST_BUILDS.md) | An installable build per pull request: its artifact name, its label file, how to get it |
| [docs/platform/](docs/platform/) | Building, packaging, deploying, the runtime shim, troubleshooting |
| [AGENTS.md](AGENTS.md) | For AI coding agents: where to look for what, the rules, how to add things, console facts, pitfalls (`CLAUDE.md` points to it) |

## How it works, in one paragraph

Every frame, the active design computes rectangles in a 1920 x 1080 virtual
canvas and records shapes into a draw list: rounded and cut-corner
rectangles, arcs, lines, shadows, glows, glyphs, images. Clip, transform and
opacity are applied as it records. The renderer uploads the frame's instances
once and draws each run with one instanced call; a fragment shader evaluates
a signed distance function per shape, which is why everything is sharp at 4K
without multisampling. A second full-screen shader paints the animated
backdrop. When a design wants frosted glass, the frame so far is replayed
into a small target and blurred. There is no widget tree, no layout engine
and no second renderer: everything you see is OpenGL.
[ARCHITECTURE.md](docs/ARCHITECTURE.md) has the diagrams.

## Validated on hardware

<!-- BEGIN:validated -->
Validated on a PS5 on 2026-10-02 (build `044d909`): the app's self-driving
tour ran all 21 designs, the 30 themes and every Component Library page at
3840 x 2160. **Every design held 60 frames per second** (16.68 ms average, no
frame over 21.0 ms), a sample of the 266 pictures taken on the console matches
the PC renders, and the app closed itself cleanly. Numbers per design are in
[docs/PERFORMANCE.md](docs/PERFORMANCE.md#measured).

Not verified by a person yet: how the sounds and the rumble feel, and
navigation with a controller in hand (the tour injects its input).
<!-- END:validated -->

## Repository layout

```
src/concepts/     the designs, one file each
src/ui/           fonts, glyphs, motion helpers, themes, widgets
src/ui/components the component library
src/gfx/          draw list, GL batch, backdrops, renderer
src/audio/        mixer, cues, sound bank, music
src/core/         input, springs and easing, settings, save files
src/app/          the shell (L1/R1 switcher), the tour, the design interface
src/platform/     PS5 display, controller, audio output, system services
host/             PC renderer for pictures, clips and tests
assets/           baked fonts, sound effects, music
tests/            unit tests (no console or GPU needed)
tools/            build, snapshots, media, docs, console validation
docs/             the guides; docs/media is generated by the app itself
```

<!-- bbr-footer:start -->
<!-- Generated by ps5-homebrew-dev-protocol/scripts/readme-footer. Edit the template there, not here. -->

## License

Copyright © 2026 BlackBearReloaded. Licensed under GPL-3.0-or-later; see [LICENSE](LICENSE). Third-party components keep their own licenses.

## Disclaimer

- **No affiliation.** This is an independent homebrew project. It is not
  affiliated with, endorsed by, or sponsored by Sony Interactive Entertainment.
  "PlayStation", "PS5" and related marks are trademarks of Sony Interactive
  Entertainment Inc. The web frameworks named in the theme gallery belong to their authors, who do not endorse this project.
- **No proprietary material.** No Sony SDK, firmware, encryption keys or
  decrypted system modules are included.
- **No warranty.** This project is provided "as is", without warranty of any
  kind, to the extent permitted by law. See sections 15 and 16 of the GPL.

- **Use at your own risk.** Running homebrew requires a modified console, which
  may void its warranty, breach the platform's terms of service, or cause data
  loss.
- **Legal use only.** Use it only with hardware, accounts and content you own.
  This project does not support or enable piracy.

## AI assistance

This project was developed with AI assistance from OpenAI and/or Anthropic tools.
<!-- bbr-footer:end -->
