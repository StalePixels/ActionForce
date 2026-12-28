#!/bin/sh
# stage.sh NAME "STEPS" SECONDS TIME ...: runs the NEX with the steps of stage.lua, and
# saves a picture at each TIME to build/test/NAME.png.
# PINESY_HARNESS is the folder of pinesy-harness, PINESY_HARNESS_IMAGES a folder for the copies
# of the SD card, FORCE_BUILD the build: release (the default) or debug. With FORCE_DISK=no the
# card does not have the original.
: "${PINESY_HARNESS:?the folder of pinesy-harness}" "${PINESY_HARNESS_IMAGES:?a folder for the copies of the SD card}"
root=$(cd "$(dirname "$0")/../.." && pwd); build=${FORCE_BUILD:-release}; name=$1; steps=$2; seconds=$3; shift 3
mkdir -p "$root/build/test"; scn="$root/build/test/$name.scn"
# the harness takes no name with a space
[ -f "$root/build/test/disk.dsk" ] || cp "$root/original/Action Force.dsk" "$root/build/test/disk.dsk"
cat > "$scn" <<EOF
put $root/build/$build/ActionForce.nex /force/ActionForce.nex
$([ "$FORCE_DISK" = no ] || echo "put $root/build/test/disk.dsk /force/disk.dsk")
autostart .cd "/force"
$([ "$FORCE_DISK" = no ] || echo 'autostart MOVE "disk.dsk" TO "Action Force.dsk"')
autostart .nexload ActionForce.nex
no-network
mame -nothrottle
snap $*
seconds $seconds
timeout 900
EOF
FORCE_MAP="$root/build/$build/tmp/ActionForce.map" FORCE_STAGE="$steps" FORCE_FILM="$root/build/test/$name.film" PINESY_HARNESS_PROBE="$root/test/next/stage.lua" \
PINESY_HARNESS_RUNS="$root/build/test/runs" python3 "$PINESY_HARNESS/run.py" "$scn" > "$root/build/test/$name.log" 2>&1
grep '^exit\|FAIL\|rror' "$root/build/test/$name.log"
run="$root/build/test/runs/$name/latest"
grep 'harness: stage' "$run/mame.log" | sed 's/harness: //' > "$root/build/test/$name.txt"
cp "$run/montage.png" "$root/build/test/$name.png" 2>/dev/null
[ -L "$run/sd.img" ] && rm -f "$(readlink "$run/sd.img")"
exit 0
