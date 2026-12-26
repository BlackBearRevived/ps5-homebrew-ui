#!/usr/bin/env python3
# ps5-homebrew-ui - Compare host tour captures with reviewed lossless references.
# Copyright (C) 2026 BlackBearReloaded
# SPDX-License-Identifier: GPL-3.0-or-later

import argparse
from pathlib import Path
import sys

from PIL import Image, ImageChops

REFERENCE = Path(__file__).resolve().parents[1] / "tests" / "visual"
MODES = ("normal", "reduced-motion")
THEMES = ("acrylic", "pixel", "sketch", "friendly", "contrast")
STATES = ("focused", "disabled", "modal")
SIZE = (1280, 720)


def changes(expected, actual):
    # Ignore small differences in shader rounding across Mesa versions.
    # A local limit catches a missing glyph even in a nearly identical frame.
    r, g, b = ImageChops.difference(expected, actual).split()
    delta = ImageChops.lighter(ImageChops.lighter(r, g), b)
    mask = delta.point(lambda v: 255 if v > 24 else 0)
    changed = mask.histogram()[255]
    if not changed:
        return 0, None
    # Each cell covers 32 x 30 pixels. The mean mask value is its coverage.
    cells = mask.resize((40, 24), Image.Resampling.BOX)
    if changed > 0.001 * expected.width * expected.height or cells.getextrema()[1] > 16:
        return changed, mask
    return changed, None


def calibration(image, size):
    if image.size != size:
        raise ValueError(f"expected {size}, got {image.size}")
    width, height = size
    scale = width / 1920
    top = (height - 1080 * scale) / 2

    def expect(frame, x, y, color):
        pixel = frame.getpixel((round(x), round(y)))
        if max(abs(a - b) for a, b in zip(pixel, color)) > 12:
            raise ValueError(f"{size} calibration at {(x, y)}: got {pixel}, expected {color}")

    # Crop 5% on every side of the active picture. All four rails must remain.
    safe = image.crop((round(width * .05), round(top + 54 * scale),
                       round(width * .95), round(top + 1026 * scale)))
    teal = (82, 224, 204)
    for x in range(120, 1801, 20):
        for y in (74, 1006):
            expect(safe, (x - 96) * scale, (y - 54) * scale, teal)
    for x in (116, 1804):
        for y in range(80, 1001, 20):
            expect(safe, (x - 96) * scale, (y - 54) * scale, teal)
    expect(image, width / 2, height / 2, (255, 255, 255))
    if top:
        for y in (top / 2, height - top / 2):
            expect(image, width / 2, y, (0, 0, 0))


def check(output, reference=REFERENCE, update=False, quality=False):
    captures = []
    for mode in MODES:
        for theme in THEMES:
            for state in STATES:
                name = f"{theme}-{state}"
                files = list((output / mode).glob(f"??-components-matrix-{name}.png"))
                if len(files) != 1:
                    raise ValueError(f"{mode}/{name}: expected one capture, found {len(files)}")
                with Image.open(files[0]) as image:
                    if image.size != SIZE:
                        raise ValueError(f"{files[0]}: unexpected size {image.size}")
                    captures.append((mode, name, image.convert("RGB")))

    if quality:
        for size in ((1024, 768), (1920, 1080), (2560, 1440), (3840, 2160)):
            with Image.open(output / "quality" / f"{size[0]}x{size[1]}.png") as image:
                calibration(image.convert("RGB"), size)
        for name in ("accessible", "disconnected", "localization", "soak"):
            with Image.open(output / "quality" / f"{name}.png") as image:
                if image.size != SIZE:
                    raise ValueError(f"{name}: unexpected size {image.size}")
                captures.append(("quality", name, image.convert("RGB")))

    failed = 0
    for mode, name, actual in captures:
        path = reference / mode / f"{name}.webp"
        if update:
            path.parent.mkdir(parents=True, exist_ok=True)
            actual.save(path, lossless=True, method=4)
            continue
        with Image.open(path) as image:
            if image.size != SIZE:
                raise ValueError(f"{path}: unexpected reference size {image.size}")
            expected = image.convert("RGB")
        count, mask = changes(expected, actual)
        if mask is not None:
            failed += 1
            print(f"{mode}/{name}: {count} changed pixels", file=sys.stderr)
            folder = output / "diff" / mode
            folder.mkdir(parents=True, exist_ok=True)
            expected.save(folder / f"{name}-expected.png")
            Image.composite(Image.new("RGB", SIZE, "magenta"), actual, mask).save(
                folder / f"{name}-diff.png")
    print(f"{len(captures)} frames {'updated' if update else 'compared'}, {failed} failures")
    return failed == 0


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("output", type=Path)
    parser.add_argument("--quality", action="store_true", help="include extended showcase checks")
    parser.add_argument("--update", action="store_true", help="replace references after review")
    args = parser.parse_args()
    try:
        sys.exit(0 if check(args.output, update=args.update, quality=args.quality) else 1)
    except (OSError, ValueError) as error:
        sys.exit(str(error))
