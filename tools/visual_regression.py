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


def check(output, reference=REFERENCE, update=False):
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
    parser.add_argument("--update", action="store_true", help="replace references after review")
    args = parser.parse_args()
    try:
        sys.exit(0 if check(args.output, update=args.update) else 1)
    except (OSError, ValueError) as error:
        sys.exit(str(error))
