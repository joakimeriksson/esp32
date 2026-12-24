#!/bin/bash
# Back up the whole 8 MB flash of a Cardputer ADV, then install ORRERY. Nothing is written unless the backup is complete.
#   ./install.sh                     back up, then install what `idf.py build` made in build/
#   ./install.sh restore BACKUP.bin  put a backup back
# macOS; the port is the only /dev/cu.usbmodem*, or PORT=/dev/... on Linux.
set -euo pipefail
B=$(cd "$(dirname "$0")" && pwd)/build; APP=$B/orrery_cardputer_adv.bin
W=$HOME/cardputer-backup; mkdir -p "$W"
die() { echo "STOPPED: $*" >&2; exit 1; }
port() {
  [ -z "${PORT:-}" ] || { echo "$PORT"; return; }
  local p=() i
  for i in 1 2 3 4 5 6 7 8 9 10; do
    p=(); for f in /dev/cu.usbmodem*; do [ -e "$f" ] && p+=("$f"); done
    [ ${#p[@]} -gt 0 ] && break; sleep 1
  done
  [ ${#p[@]} -gt 0 ] || die "no board found. Unplug it, hold G0, plug it in, then run this again."
  [ ${#p[@]} -eq 1 ] || die "several USB boards found (${p[*]}). Leave only the Cardputer plugged in."
  echo "${p[0]}"
}
size() { wc -c < "$1" | tr -d ' '; }
if [ "${1:-}" = restore ]; then
  [ -f "${2:-}" ] && [ "$(size "$2")" = 8388608 ] || die "give a complete 8 MB backup file"
else
  for f in "$B/bootloader/bootloader.bin" "$B/partition_table/partition-table.bin" "$APP"; do [ -f "$f" ] || die "$f is missing: build first (README.md)"; done
fi
[ -x "$W/venv/bin/python" ] || python3 -m venv "$W/venv"
"$W/venv/bin/python" -c 'import esptool' 2>/dev/null || "$W/venv/bin/pip" install -q 'esptool>=4.8,<5'
T=("$W/venv/bin/python" -m esptool --chip esp32s3)
if [ "${1:-}" = restore ]; then
  P=$(port); "${T[@]}" --port "$P" write_flash --flash_mode keep --flash_freq keep --flash_size keep 0x0 "$2"
  echo "Restored $2"; exit
fi
P=$(port); BK=$W/before-orrery-$(date +%Y%m%d-%H%M%S).bin
echo "== Backing up $P to $BK (a few minutes)"
"${T[@]}" --port "$P" read_flash 0 0x800000 "$BK.part"
[ "$(size "$BK.part")" = 8388608 ] || die "the backup is incomplete; the board was not changed"
mv "$BK.part" "$BK"; sleep 3; P=$(port)
echo "== Installing ORRERY"
"${T[@]}" --port "$P" write_flash --flash_mode keep --flash_freq keep --flash_size keep --erase-all \
  0x0 "$B/bootloader/bootloader.bin" 0x8000 "$B/partition_table/partition-table.bin" 0x10000 "$APP"
echo "Done. If the screen stays dark, unplug the board, switch it off and on."
echo "To go back: bash $0 restore $BK"
