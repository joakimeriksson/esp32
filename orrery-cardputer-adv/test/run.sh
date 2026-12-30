#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# Checks the port on the computer (cc and python3): the keyboard's map, the module behind it, every page as a PNG in test/out.
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p test/out/o
flags="-O1 -g -std=gnu11 -fwrapv -fno-strict-aliasing -include components/orrery/orrery_port.h -Icomponents/orrery -Iorrery -Iorrery/dock -Iorrery/engines -w"
pids=()
for f in components/orrery/orrery_module.c orrery/module/{band,seq}.c orrery/{core,effects,instruments}/*.c \
         orrery/engines/{ens,arp,em,mp}_engine.c main/gfx.c main/keymap.c main/saver.c test/pages.c; do
    case $f in orrery/engines/hb_echo.c) continue ;; esac
    cc $flags -c "$f" -o "test/out/o/$(echo "$f" | tr / _).o" & pids+=($!)
done
for p in "${pids[@]}"; do wait "$p"; done
cc test/out/o/*.o -lm -o test/out/pages
./test/out/pages
python3 - <<'P'
import glob, struct, zlib
for f in glob.glob('test/out/*.ppm'):                          # PNGs, three times the size
    d = open(f, 'rb').read(); d = d[len(b'P6 240 135 255\n'):]
    rows = b''
    for y in range(135):
        r = b''.join(d[(y * 240 + x) * 3:(y * 240 + x) * 3 + 3] * 3 for x in range(240))
        rows += (b'\0' + r) * 3
    c = lambda t, b: struct.pack('>I', len(b)) + t + b + struct.pack('>I', zlib.crc32(t + b))
    open(f[:-3] + 'png', 'wb').write(b'\x89PNG\r\n\x1a\n' + c(b'IHDR', struct.pack('>IIBBBBB', 720, 405, 8, 2, 0, 0, 0)) + c(b'IDAT', zlib.compress(rows)) + c(b'IEND', b''))
P
