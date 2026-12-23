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
python3 "$root/tools/visual_regression.py" "$scratch" || {
    if [[ -d $scratch/diff ]]; then
        cp -r "$scratch/diff" "$output/"
    fi
    exit 1
}
