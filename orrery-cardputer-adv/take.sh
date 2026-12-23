#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# Copies ORRERY's sources (orrery-fm1) and the module interface (fm1-dock's hb_module.h) into orrery/ and applies
# orrery.patch: the engines' tanh divides in 32 bits (the numerator fits), as sounding, without the 64-bit library call.
#   ./take.sh PATH/TO/orrery-fm1 PATH/TO/fm1-dock
set -euo pipefail
[ $# = 2 ] || { echo "usage: $0 ORRERY_FM1 FM1_DOCK"; exit 2; }
src=$(cd "$1" && pwd); dock=$(cd "$2" && pwd); out=$(cd "$(dirname "$0")" && pwd)/orrery
[ -f "$src/module/orrery.c" ] && [ -f "$dock/firmware/dock/hb_module.h" ] || { echo "not those repositories"; exit 1; }
for d in core effects engines instruments module; do
    mkdir -p "$out/$d"
    find "$out/$d" -maxdepth 1 -name '*.[ch]' -delete
    cp "$src/$d"/*.[ch] "$out/$d/"
done
rm -f "$out/module/string.h"                    # for a target without a C library; this one has it
patch -d "$out" -p1 --forward --no-backup-if-mismatch < "$(dirname "$out")/orrery.patch"
mkdir -p "$out/dock" "$out/LICENSES"
cp "$dock/firmware/dock/hb_module.h" "$out/dock/"
cp "$src/LICENSING.md" "$out/"; cp "$src/LICENSES/"* "$out/LICENSES/"
{ echo "orrery-fm1 $(git -C "$src" rev-parse HEAD)"; echo "fm1-dock $(git -C "$dock" rev-parse HEAD) (firmware/dock/hb_module.h)"; } > "$out/UPSTREAM"
cat "$out/UPSTREAM"
