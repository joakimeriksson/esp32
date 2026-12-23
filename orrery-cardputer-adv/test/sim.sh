#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# The built firmware in esp32sim (https://github.com/joakimeriksson/esp32sim), played from its web page:
#   test/sim.sh PATH/TO/esp32sim [PORT]          then open http://127.0.0.1:PORT/run.html and press "enable audio"
# LAN=ADDRESS (one of this computer's) also serves it there, to that /24 only: anyone on it can then play it.
# esp32sim needs its cardputer-adv board (main since 2026-12-17), the mask ROM (tools/fetch-demo-assets.sh --no-linux)
# and cargo build --release.
set -euo pipefail
[ $# -ge 1 ] || { sed -n '3,6p' "$0"; exit 2; }
sim=$(cd "$1" && pwd); port=${2:-8791}; b=$(cd "$(dirname "$0")/../build" && pwd)
bin=${ESP32SIM_BIN:-$sim/target/release/esp32sim}
rom=$sim/web/wasm/fw/esp32s3_rev0_rom.elf
[ -f "$sim/esp32s3/src/board/cardputer_adv.rs" ] || { echo "$sim has no cardputer-adv board: update it"; exit 1; }
[ -x "$bin" ] || { echo "no $bin: cargo build --release"; exit 1; }
[ -f "$rom" ] || { echo "no $rom: tools/fetch-demo-assets.sh --no-linux"; exit 1; }
web=$(mktemp -d); trap 'rm -rf "$web"; [ -z "${lan:-}" ] || kill "$lan"' EXIT
cp -Rc "$sim/web/." "$web" 2>/dev/null || cp -R "$sim/web/." "$web"      # esp32sim's page, with ORRERY's instructions
cp "$(dirname "$0")/orrery-help.js" "$web"
sed 's#<script src="gpiotrace.js"></script>#&<script src="orrery-help.js"></script>#' "$sim/web/run.html" > "$web/run.html"
echo "http://127.0.0.1:$port/run.html"
[ -z "${LAN:-}" ] || { python3 "$(dirname "$0")/lan.py" "$LAN" "$port" & lan=$!; echo "http://$LAN:$port/run.html"; }
"$bin" --board cardputer-adv --boot rom --rom "$rom" --flash-mb 8 --console usb --realtime --web "$port" --web-dir "$web" \
    --bootloader "$b/bootloader/bootloader.bin" --ptable "$b/partition_table/partition-table.bin" --app "$b/orrery_cardputer_adv.bin"
