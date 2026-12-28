#!/bin/sh
# Paints everything, and makes the palettes and the masks. Run it from the folder of the game.
set -e
for p in cells screens figures skies; do python3 tools/art/$p.py; done
tools/masks.py palette loading art/loading/screen.png
for s in panel letters faces; do tools/masks.py palette $s art/faces/all.png; done
tools/masks.py palette cells0 art/cells0/low.png
tools/masks.py palette cells1 art/cells1/low.png
tools/masks.py palette figures art/man/fly0.png
tools/masks.py make
tools/masks.py check
