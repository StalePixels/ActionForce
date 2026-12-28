#!/bin/sh
# run.sh: the tune of the original on an emulated Spectrum, and that of the NEX on the Next.
: "${PINESY:?the Pinesy program}" "${SPECTRUM_ROMS:?a ROM folder with the spectrum set}"
: "${PINESY_HARNESS:?the folder of pinesy-harness}" "${PINESY_HARNESS_IMAGES:?a folder for the copies of the SD card}"
here=$(cd "$(dirname "$0")" && pwd); root=$(cd "$here/../.." && pwd); out="$root/build/test"; build=${FORCE_BUILD:-release}
mkdir -p "$out"; [ -f "$out/disk.dsk" ] || cp "$root/original/Action Force.dsk" "$out/disk.dsk"
python3 - "$root" << 'PY' || exit 1
import os, sys
sys.path.insert(0, os.path.join(sys.argv[1], 'tools', 'map'))
from orig import Memory
m = Memory().m
# a small program at FC00: the interrupt table of the original, its routine for the tune, and the tune
code = bytes.fromhex('f3cd16cef32156a822fefdfbcd00a818fe')
m[0xFC00:0xFC00 + len(code)] = code
m[0x62FD:0x62FF] = b'\x00\xfc'
head = bytearray(27)
head[0], head[23], head[24], head[25] = 0x3F, 0xFD, 0x62, 1
open(os.path.join(sys.argv[1], 'build', 'test', 'tune.sna'), 'wb').write(head + m[0x4000:])
PY
tmp=$(mktemp -d)
FORCE_MAP= FORCE_KEYS= FORCE_EDGES="$out/tune.orig" SDL_VIDEODRIVER=dummy timeout -k 2 100 "$PINESY" -- spectrum -rompath "$SPECTRUM_ROMS" \
    -dump "$out/tune.sna" -video none -sound none -nothrottle -noplugins -seconds_to_run 120 -autoboot_delay 0 \
    -autoboot_script "$here/notes.lua" -cfg_directory "$tmp" -nvram_directory "$tmp" -snapshot_directory "$tmp" -skip_gameinfo > "$out/tune.orig.log" 2>&1 &
cat > "$out/tune.scn" <<EOF
put $root/build/$build/ActionForce.nex /force/ActionForce.nex
put $out/disk.dsk /force/disk.dsk
autostart .cd "/force"
autostart MOVE "disk.dsk" TO "Action Force.dsk"
autostart .nexload ActionForce.nex
no-network
mame -nothrottle
seconds 150
timeout 100
EOF
FORCE_MAP="$root/build/$build/tmp/ActionForce.map" FORCE_EDGES="$out/tune.next" FORCE_KEYS="0:13 0:16.5 0:18 0:19.5 0:21" \
    PINESY_HARNESS_PROBE="$here/notes.lua" PINESY_HARNESS_RUNS="$out/runs" python3 "$PINESY_HARNESS/run.py" "$out/tune.scn" > "$out/tune.log" 2>&1
wait; rm -r "$tmp"; [ -L "$out/runs/tune/latest/sd.img" ] && rm -f "$(readlink "$out/runs/tune/latest/sd.img")"
python3 "$here/tune.py" "$out/tune.orig" "$out/tune.next"
