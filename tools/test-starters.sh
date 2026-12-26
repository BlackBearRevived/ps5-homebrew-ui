#!/usr/bin/env bash
# ps5-homebrew-ui - Build and run each starter outside the showcase.
# Copyright (C) 2026 BlackBearReloaded
# SPDX-License-Identifier: GPL-3.0-or-later

set -euo pipefail
root=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)
prefix=${1:?Pass the installed package prefix}
for app in media_player file_manager game_launcher streaming_client settings_utility multiplayer_lobby game_hud; do
    build="$root/build/starters/$app"
    cmake -S "$root/examples/$app" -B "$build" -G Ninja -DCMAKE_PREFIX_PATH="$prefix"
    cmake --build "$build"
    ctest --test-dir "$build" --output-on-failure
done
