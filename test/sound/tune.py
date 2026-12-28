#!/usr/bin/env python3
"""Compares the notes of the tune, from notes.lua: tune.py ORIGINAL NEXT.

Each voice, and the drums, must have the same notes in the same order. A note may be a frame
longer in the original: it can lose an interrupt while a drum plays."""
import sys


def runs(rows, k):
    out = []
    for r in rows:
        if out and out[-1][0] == r[k]:
            out[-1][1] += 1
        else:
            out.append([r[k], 1])
    return out[1:-1]


rows = []
for p in sys.argv[1:3]:
    # a wave has no meaning while its voice is off
    r = [l.split() for l in open(p)]
    rows.append([(x[0] if x[1] != '0' else '-', x[2] if x[3] != '0' else '-', x[4]) for x in r])
good = True
for k, name in enumerate(('low voice', 'high voice', 'drums')):
    a, b = runs(rows[0], k), runs(rows[1], k)
    # one of them can have a note before the first
    pairs = min((list(zip(a[i:], b[j:]))[1:] for i in range(3) for j in range(3)), key=lambda p: sum(x[0] != y[0] for x, y in p))
    bad = [i for i, (x, y) in enumerate(pairs) if x[0] != y[0] or abs(x[1] - y[1]) > 1]
    print('%s: %d notes, %d different' % (name, len(pairs), len(bad)))
    good &= not bad
sys.exit(not good)
