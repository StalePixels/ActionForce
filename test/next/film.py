#!/usr/bin/env python3
"""Reads a film of stage.lua, the pixels that the screen showed in each frame, and says how the
picture moved: film.py FILM HERTZ. For each frame it finds the step of the level, from a strip of
the ground, and if the window is the same as in the frame before."""
import struct
import sys

X = 48 + 24                             # the window in pixels of the machine
frames, raw = [], open(sys.argv[1], 'rb').read()
at = 0
while at < len(raw):
    t, wide, n = struct.unpack_from('<dII', raw, at)
    at += 16
    frames.append((t, wide, raw[at:at + n]))
    at += n
high = len(frames[0][2]) // 4 // frames[0][1]
Y = (high - 192) // 2 + 40              # there are fewer lines at 60 Hz
hertz = (len(frames) - 1) / (frames[-1][0] - frames[0][0])


def row(f, y, x, n):
    """n pixels of the machine: the screen has two for each."""
    t, wide, px = f
    k = wide // 360
    a = 4 * (y * wide + x * k)
    return [px[a + 4 * k * i:a + 4 * k * i + 3] for i in range(n)]


same, steps = [], []
for n, (a, b) in enumerate(zip(frames, frames[1:]), 1):
    if all(row(a, Y + y, X, 208) == row(b, Y + y, X, 208) for y in range(88)):
        same.append(n)
    best = None
    for d in range(-4, 5):
        bad = 0
        for y in (68, 71, 74, 77):
            p, q = row(a, Y + y, X + 8, 190), row(b, Y + y, X + 8, 190)
            bad += sum(p[i + d] != q[i] for i in range(4, 186))
        if best is None or bad < best[0]:
            best = (bad, d)
    steps.append(best[1])
print('the screen has %d lines' % high)
print('%d frames at %.1f Hz. %d show the same picture as the one before: %s' % (len(frames), hertz, len(same), same))
print('the level moves by', steps)
sys.exit(bool(same))
