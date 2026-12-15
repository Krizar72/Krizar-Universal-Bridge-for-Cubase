#!/bin/bash
# SPDX-License-Identifier: AGPL-3.0-only
set -euo pipefail
cd "$(dirname "$0")"
[[ $(/usr/sbin/sysctl -n hw.optional.arm64) == 1 ]] || { echo "Apple silicon required / Serve un Mac Apple silicon"; exit 1; }
/usr/bin/arch -x86_64 /usr/bin/true || { echo "Rosetta required / Serve Rosetta"; exit 1; }
target="$HOME/Library/Audio/Plug-Ins/VST3"
mkdir -p "$target"
for f in "Krizar Bridge FX.vst3" "Krizar Bridge Instrument.vst3"; do
    if [[ -e "$target/$f" || -L "$target/$f" ]]; then
        echo "Move the existing copy first / Sposta prima la copia esistente $target/$f"
        exit 1
    fi
    /usr/bin/codesign --verify --deep "$f"
done
for f in "Krizar Bridge FX.vst3" "Krizar Bridge Instrument.vst3"; do
    /usr/bin/ditto "$f" "$target/$f"
    /usr/bin/codesign --verify --deep --strict "$target/$f"
done
echo "Installed / Installati in $target"
