#!/bin/bash
# SPDX-License-Identifier: AGPL-3.0-only
set -euo pipefail
cd "$(dirname "$0")/.."
B="${KUB_BUILD_DIR:-$PWD/build}"
D="${1:?Supply the absolute package directory printed by build.command}"
T="$B/arm64/Verify_artefacts/Release/Verify"
fixture="$B/x86_64/KUBFixture_artefacts/Release/VST3/KUBFixture.vst3"
[[ -d "$fixture" ]] || { echo "Use KUB_TESTS=ON when building"; exit 1; }
scratch=$(mktemp -d "$B/test.XXXXXXXX")
trap 'rm -rf "$scratch"' EXIT
vst="$scratch/Library/Audio/Plug-Ins/VST3/KUBFixture.vst3"
ditto --noextattr --norsrc "$fixture" "$vst"
codesign -fs - "$vst"
for rate in 44100 48000 96000; do
    HOME="$scratch" CFFIXED_USER_HOME="$scratch" "$T" "$D/Krizar Bridge Instrument.vst3" U/KUBFixture.vst3 "$rate" 512
done
HOME="$scratch" CFFIXED_USER_HOME="$scratch" "$T" "$D/Krizar Bridge Instrument.vst3" U/KUBFixture.vst3 48000 4096 offline
shift
for key in "$@"; do
    "$T" "$D/Krizar Bridge FX.vst3" "$key" 48000 512
done
