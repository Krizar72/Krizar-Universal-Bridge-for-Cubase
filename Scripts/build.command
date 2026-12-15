#!/bin/bash
# SPDX-License-Identifier: AGPL-3.0-only
set -euo pipefail
cd "$(dirname "$0")/.."
B="${KUB_BUILD_DIR:-$PWD/build}"
CM="${CMAKE:-cmake}"
jobs="${KUB_JOBS:-4}"
command -v "$CM" >/dev/null || { echo "Install CMake 3.22+ first."; exit 1; }
for cpu in x86_64 arm64; do
    agent=OFF
    if [[ $cpu == x86_64 ]]; then agent=ON; fi
    "$CM" -S . -B "$B/$cpu" -DCMAKE_BUILD_TYPE=Release -DCMAKE_OSX_ARCHITECTURES="$cpu" -DKUB_AGENT="$agent" -DKUB_TESTS="${KUB_TESTS:-OFF}" -DFETCHCONTENT_SOURCE_DIR_JUCE="${JUCE_SOURCE_DIR:-}"
    "$CM" --build "$B/$cpu" --config Release -j "$jobs"
done
stage=$(mktemp -d "$B/package.XXXXXXXX")
for flavor in Fx Inst; do
    for bundle in "$B/arm64/KUB${flavor}_artefacts/Release/VST3/"*.vst3; do
        final="$stage/$(basename "$bundle")"
        ditto --norsrc --noextattr "$bundle" "$final"
        mkdir -p "$final/Contents/Helpers"
        helper="$final/Contents/Helpers/KUBHost"
        install -m 755 "$B/x86_64/KUBHost_artefacts/Release/KUBHost" "$helper"
        codesign --force --sign - --timestamp=none "$helper"
        codesign --force --sign - --timestamp=none "$final"
        codesign --verify --deep --strict "$final"
    done
done
cp Scripts/Install.command "$stage/"
echo "Build complete"
echo "$stage"
