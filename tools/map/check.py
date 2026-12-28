#!/usr/bin/env python3
"""Decodes every item of map.json from the file, by its pieces, to build/map/items/. It stops
when an item is outside the file, when a table leads to something that is not an item, or when
a list does not end where the next thing starts. Then it names the bytes of the file that are
in no item."""
import json
import os
import sys

from PIL import Image

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.join(HERE, '..', '..')
OUT = os.path.join(ROOT, 'build', 'map', 'items')
with open(os.path.join(ROOT, 'original', 'Action Force.dsk'), 'rb') as f:
    DATA = f.read()
with open(os.path.join(HERE, 'map.json')) as f:
    ITEMS = json.load(f)
by = {i['id']: i for i in ITEMS}
cover = bytearray(len(DATA))


def stop(why):
    sys.exit('check: ' + why)


def body(i):
    out = b''
    for p in i['pieces']:
        if p['offset'] + p['length'] > len(DATA):
            stop(i['id'] + ' is outside the file')
        out += DATA[p['offset']:p['offset'] + p['length']]
    return out


def words(b):
    return [b[k] | b[k + 1] << 8 for k in range(0, len(b) - 1, 2)]


def picture(i, b):
    w, h = i['width_bytes'], i['height'] * i.get('count', 1)
    if i['kind'] == 'screen':
        b = b''.join(b[((y & 0xC0) << 5 | (y & 7) << 8 | (y & 0x38) << 2):][:32] for y in range(h))
    if len(b) != w * h:
        stop('%s has %d bytes, not %d' % (i['id'], len(b), w * h))
    im = Image.frombytes('1', (w * 8, h), b)
    path = os.path.join(OUT, i['id'] + '.png')
    os.makedirs(os.path.dirname(path), exist_ok=True)
    im.save(path)


def text(i, b):
    if b.index(0) != len(b) - 1:
        stop(i['id'] + ' does not end with its 0')
    if any(not 0x37 <= c <= 0x5D for c in b[:-1]):
        stop(i['id'] + ' has a code that is no letter')


def the_list(i, b):
    """Entries that each start with their length."""
    out, at = [], 0
    while at < len(b):
        n = b[at] | b[at + 1] << 8
        out.append(b[at + 2:at + 2 + n])
        at += 2 + n
    if at != len(b):
        stop(i['id'] + ' does not end with an entry')
    return out


start = {int(i['address'], 16): i for i in ITEMS if i['address']}
for i in ITEMS:
    b = body(i)
    for p in i['pieces']:
        for k in range(p['offset'], p['offset'] + p['length']):
            cover[k] += 1
    if i['kind'] in ('bitmap', 'font', 'screen'):
        picture(i, b)
    elif i['kind'] == 'text':
        text(i, b)

# the levels: each screen is made of things that are there
things, screens = the_list(by['level/things'], body(by['level/things'])), the_list(by['level/screens'], body(by['level/screens']))


def screen(n, depth=0):
    s = screens[n]
    if len(s) % 3 or depth > 4:
        stop('screen %d is damaged' % n)
    for k in range(0, len(s), 3):
        if s[k] == 0xFF:
            screen(s[k + 1], depth + 1)
        elif s[k] >= len(things) or not things[s[k]]:
            stop('screen %d has thing %d, which is empty' % (n, s[k]))


for n in body(by['level/numbers']):
    if not screens[n]:
        stop('screen %d is empty' % n)
    screen(n)

# the missiles: lists, heads and ways
for lv, a in enumerate(words(body(by['level/missile_lists']))):
    if a not in start or start[a]['id'] != 'level/missiles%d' % (lv + 1):
        stop('the missiles of level %d are not at %04X' % (lv + 1, a))
    w = words(body(start[a]))
    if w[-1]:
        stop('the list of level %d has no end' % (lv + 1))
    for h in w[:-1]:
        if h not in start:
            stop('no missile at %04X' % h)
        way = body(start[h])
        at = way[1] | way[2] << 8                   # it can begin in the middle of its way
        way = next((x for x, y in start.items() if y['id'].startswith('missile/way') and x <= at < x + len(body(y)) - 4), None)
        if way is None or at - way & 1:
            stop('no way at %04X' % at)
        steps = words(body(start[way]))
        if steps[-2] or 0 in steps[:-2]:
            stop('the way at %04X has no end' % way)
        if steps[-1] != 2 * len(steps) - 2:
            stop('the way at %04X goes back %d bytes, not %d' % (way, steps[-1], 2 * len(steps) - 2))
        if any(s > 288 * 22 for s in steps[:-2]):
            stop('the way at %04X leaves the level' % way)

# the name: its rows are on the panel
for a in words(body(by['logo/rows'])):
    if not 0xE2F8 <= a < 0xE2F8 + 6144:
        stop('a row of the name is not on the panel')

print('%d items are right' % len(ITEMS))
if max(cover) > 2:
    stop('three items share a byte')
k, free = 0, []
while k < len(DATA):
    if cover[k]:
        k += 1
        continue
    e = k
    while e < len(DATA) and not cover[e]:
        e += 1
    v = set(DATA[k:e])
    free.append((k, e, 'all %02X' % DATA[k] if len(v) == 1 else ''))
    k = e
print('in no item:')
for a, b, t in free:
    print('  %6d to %6d  %5d bytes  %s' % (a, b - 1, b - a, t))
