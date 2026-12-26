#!/usr/bin/env bash
# ps5-homebrew-ui - Render focused, disabled, and modal states for visual review.
# Copyright (C) 2026 BlackBearReloaded
# SPDX-License-Identifier: GPL-3.0-or-later

set -euo pipefail
root=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)
output=${1:-"$root/build/visual-matrix"}
export HUI_CAPTURE_FILTER=matrix-
mkdir -p "$output"
# A previous run must never supply a missing frame.
scratch=$(mktemp -d "$output/.render-XXXXXX")
trap 'rm -rf -- "$scratch"' EXIT
for mode in normal reduced-motion; do
    if [[ $mode == reduced-motion ]]; then
        export HUI_REDUCED_MOTION=1
    else
        unset HUI_REDUCED_MOTION
    fi
    bash "$root/tools/host-snapshots.sh" "$scratch/$mode" components 1280 720
    mkdir -p "$output/$mode"
    cp "$scratch/$mode/"*.png "$output/$mode/"
done
unset HUI_REDUCED_MOTION HUI_CAPTURE_FILTER
export EGL_PLATFORM=surfaceless LIBGL_ALWAYS_SOFTWARE=1 GALLIUM_DRIVER=llvmpipe
snapshot=("$root/build/host-snapshots/hui_snapshots" "$root/assets")
mkdir -p "$scratch/quality" "$output/quality"
HUI_EXERCISE=1 "${snapshot[@]}" "$scratch/quality" components 1280 720
HUI_LOCALE_CARD=1 "${snapshot[@]}" "$scratch/quality" components 1280 720
for size in 1024x768 1920x1080 2560x1440 3840x2160; do
    HUI_CALIBRATION=1 "${snapshot[@]}" "$scratch/quality" components "${size%x*}" "${size#*x}"
    mv "$scratch/quality/calibration.png" "$scratch/quality/$size.png"
done
cp "$scratch/quality/"*.png "$output/quality/"
python3 "$root/tools/visual_regression.py" "$scratch" --quality || {
    if [[ -d $scratch/diff ]]; then
        cp -r "$scratch/diff" "$output/"
    fi
    exit 1
}
