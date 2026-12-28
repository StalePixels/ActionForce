#!/bin/sh
# run.sh: the numbers of the rules against those of the original, on this computer.
root=$(cd "$(dirname "$0")/../.." && pwd); out="$root/build/test"; mkdir -p "$out"
python3 "$root/tools/map/orig.py" "$out/memory.bin" || exit 1
cc -O2 -fsanitize=address,undefined -DHOST -I"$root/src" -o "$out/rules" "$root/test/rules/rules.c" \
    "$root/src/rules/rules.c" "$root/src/rules/level.c" "$root/src/rules/state.c" || exit 1
"$out/rules" "$out/memory.bin"
