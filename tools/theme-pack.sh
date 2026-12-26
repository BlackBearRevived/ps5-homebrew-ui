#!/usr/bin/env bash
# ps5-homebrew-ui - Download or validate a pack and create a matching C++ header.
# Copyright (C) 2026 BlackBearReloaded
# SPDX-License-Identifier: GPL-3.0-or-later

set -euo pipefail
if [[ $# != 2 || -z $2 ]]; then
    echo "usage: bash tools/theme-pack.sh <file.json|https://...> <output directory>" >&2
    exit 2
fi
root=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)
tmp=$(mktemp -d)
trap 'rm -rf -- "$tmp"' EXIT
source=$1
if [[ $source == https://* ]]; then
    curl --fail --silent --show-error --location --proto '=https' --max-time 30 \
        --max-filesize 16384 --output "$tmp/input.json" -- "$source"
    source=$tmp/input.json
fi
cxx=${HOST_CXX:-clang++}
"${HOST_CC:-clang}" -std=c11 -c "$root/src/third_party/utf8proc/utf8proc.c" -o "$tmp/unicode.o"
"$cxx" -std=c++20 -fno-exceptions -fno-rtti -ffunction-sections -fdata-sections \
    -I"$root/src" "$root/tools/theme-pack.cpp" "$root/src/ui/theme_pack.cpp" \
    "$root/src/ui/theme.cpp" "$root/src/core/save_file.cpp" "$root/src/audio/cues.cpp" \
    "$tmp/unicode.o" -Wl,--gc-sections -o "$tmp/pack"
id=$("$tmp/pack" "$source" "$tmp/output")
"$cxx" -std=c++20 -I"$root/src" -fsyntax-only -include "$tmp/output/$id.hpp" -x c++ /dev/null
mkdir -p -- "$2"
for ext in json hpp; do
    if [[ -e "$2/$id.$ext" || -L "$2/$id.$ext" ]]; then
        echo "Choose a new output directory. $id.$ext already exists." >&2
        exit 1
    fi
done
cp -- "$tmp/output/$id.json" "$tmp/output/$id.hpp" "$2/"
printf 'Share %s/%s.json or include %s/%s.hpp\n' "$2" "$id" "$2" "$id"
