#!/usr/bin/env python3
"""Writes tools/map/map.json and gfx/pictures.json: what is where in the original.

Change this file, not those two. check.py reads map.json."""
import json
import os

from orig import Memory

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..')
mem = Memory()
m, word = mem.m, mem.word
items = []

THINGS, SCREENS = word(0xD3DB), word(0xD3DD)
SETS = (0xAE00, 0xB700)


def item(id_, kind, a, length, used_by, **more):
    items.append(dict({'id': id_, 'kind': kind,
                       'pieces': [{'file': 1, 'offset': o, 'length': n} for o, n in mem.pieces(a, length)],
                       'address': '0x%04X' % a}, **more, used_by=used_by))


def list_end(a, n):
    for _ in range(n + 1):
        a += 2 + word(a)
    return a


# --- the screens ---
item('loading/screen', 'screen', 0x4000, 6912, 'the loader', width_bytes=32, height=192)
item('loading/rest', 'bytes', 0x5B00, 256, 'nothing: the end of the last sector')
item('panel/screen', 'screen', 0xE2F8, 6144, 'c213, and c716 for the logo', width_bytes=32, height=192)
item('panel/colours', 'bytes', 0xFAF8, 768, 'c213')

# --- pictures ---
item('text/font', 'font', 0x6F00, 46 * 16, 'c9fc: the code of a character less 0x37', width_bytes=1, height=16, count=46)
item('faces/bitmap', 'screen', 0x7200, 2048, 'c90f: four faces of 5 bytes side by side', width_bytes=32, height=64)
item('faces/colours', 'bytes', 0x7A00, 192, 'c93b')
for n in range(7):
    item('man/fly%d' % n, 'bitmap', 0xA000 + 72 * n, 72, 'c480', width_bytes=3, height=24)
for n in range(7):
    item('man/mask%d' % n, 'bitmap', 0xA1F8 + 72 * n, 72, 'c480: AND, 0x1F8 after the picture', width_bytes=3, height=24)
for n in range(6):
    item('man/splash%d' % n, 'bitmap', 0xA3F0 + 72 * n, 72, 'c8c4', width_bytes=3, height=24)
item('man/no_mask', 'bytes', 0xA3F0 + 432, 576, 'c480: what it takes as masks of the splash')
for n, a in enumerate(SETS):
    for half in (0, 1):
        item('cells%d/%s' % (n, 'low' if not half else 'high'), 'font', a + 1024 * half, 1024, 'd137', width_bytes=1, height=8, count=128)
    item('cells%d/colours' % n, 'bytes', a + 2048, 256, 'd189')

# --- levels ---
used, todo, most = set(), list(m[0xD5B8:0xD5F8]), 0
while todo:                                         # a screen can have others in it
    n = todo.pop()
    if n in used:
        continue
    used.add(n)
    a = list_end(SCREENS, n - 1)
    for k in range(a + 2, a + 2 + word(a), 3):
        if m[k] == 0xFF:
            todo.append(m[k + 1])
        else:
            most = max(most, m[k])
item('level/things', 'list', THINGS, list_end(THINGS, most) - THINGS, 'd336')
item('level/screens', 'list', SCREENS, list_end(SCREENS, max(used)) - SCREENS, 'd328')
item('level/numbers', 'bytes', 0xD5B8, 64, 'd2ae: 8 screens for each level')
item('level/missile_lists', 'words', 0xD783, 16, 'c0d5')
missiles, lists = [], []
for lv in range(8):
    a = first = word(0xD783 + 2 * lv)
    while word(a):
        missiles.append((lv + 1, word(a)))
        a += 2
    lists.append((first, a + 2 - first))
for lv, (a, n) in enumerate(lists):
    item('level/missiles%d' % (lv + 1), 'words', a, n, 'c3cb')
seen = {}
for lv, a in missiles:
    item('missile/head_%04x' % a, 'bytes', a, 11, 'c3e8: level %d' % lv)
    w = word(a + 1)
    if w in seen:
        continue
    seen[w] = 1
    n = 0
    while word(w + n):
        n += 2
    end = w + n + 2                                 # the way starts again so many bytes back
    w = end - word(end)
    item('missile/way_%04x' % a, 'words', w, end + 2 - w, 'c433: places, 0, and the bytes to go back')

# --- tables and texts ---
item('state/variables', 'bytes', 0xD3B7, 0x61, 'the game: score, places, shots')
item('logo/rows', 'words', 0xD418, 38, 'c716: the 19 rows of the logo')
item('logo/steps', 'bytes', 0xD43E, 21 * 18, 'c716: 21 pictures of 18 rows')
texts = [('chart', 0xD5F8), ('options', 0xD605), ('kempston', 0xD616), ('sinclair', 0xD629), ('keyboard', 0xD63C),
         ('cursor', 0xD64F), ('start', 0xD660), ('selected', 0xD670), ('level', 0xD679), ('sel_kempston', 0xD680),
         ('sel_sinclair', 0xD69B), ('sel_keyboard', 0xD6B6), ('sel_cursor', 0xD6D1), ('high_score', 0xD6EC),
         ('initials', 0xD703), ('game_over', 0xD71A), ('fuel_low', 0xD724), ('ammo_low', 0xD72D), ('pause', 0xD736),
         ('present', 0xD73F), ('no_fuel', 0xD75B), ('jeep_lost', 0xD768), ('scroll', 0x7B00)]
for name, a in texts:
    n = m.index(0, a) + 1 - a
    item('text/' + name, 'text', a, n, 'cb31' if a > 0xD000 else 'cc21')
item('state/chart', 'bytes', 0xDD28, 35, 'ca9f: 5 lines of 3 letters, 0 and a score, then the new name and the score')
item('state/keys', 'bytes', 0xDD4B, 30, 'cdc4: the letters of the keyboard')
item('level/solid', 'bytes', 0xDD69, 50, 'c303: what the man cannot fly into')
item('level/targets', 'bytes', 0xDD9B, 18, 'c581: what a shot destroys')
item('level/jeep', 'bytes', 0xDDAD, 7, 'c581: a shot at the jeep')
item('level/deadly', 'bytes', 0xDDB4, 11, 'c346: what kills the man')

# --- code ---
for name, a, b in (('tune_loop', 0xA800, 0xA856), ('tune_irq', 0xA856, 0xA9DD), ('game', 0xC000, 0xD3B7)):
    item('code/' + name, 'code', a, b - a, 'the game')
tune = 0xA9DD
item('sound/tune', 'bytes', tune, 0xABDA - tune, 'a874, a8fc and a964: three voices from aa89, a9e1 and ab7a')
free = [(0x6200, 0x6F00, 'the stack of the loader, and buffers of the game')]
for a, b, why in free:
    item('buffer/low', 'bytes', a, b - a, why)

# --- the loader ---
sec = {}
d = mem.disk


def raw(id_, kind, o, n, used_by):
    items.append({'id': id_, 'kind': kind, 'pieces': [{'file': 1, 'offset': o, 'length': n}], 'address': None, 'used_by': used_by})


raw('disk/header', 'bytes', 0, 256, 'the image')
at = 256
for t in range(40):
    raw('disk/track%02d' % t, 'bytes', at, 256, 'the image: the sectors of a track')
    at += d[0x34 + t] * 256
raw('disk/directory', 'bytes', 5120, 2048, '+3DOS')
raw('disk/basic', 'bytes', 5120 + 2048, 512, '+3DOS: the program that starts the loader')
raw('disk/loader1', 'code', 5120 + 3072, 1536, 'the BASIC program: Speedlock, from 0xE89F')
raw('disk/loader2', 'code', 9984, 4608, 'the same')
o = 14592 + 256 + 8 * 512
raw('disk/table', 'bytes', o, 512, 'the loader: number, track, sector and count of each file')

items.sort(key=lambda i: i['pieces'][0]['offset'])
with open(os.path.join(ROOT, 'tools', 'map', 'map.json'), 'w') as f:
    f.write('[\n' + ',\n'.join(json.dumps(i) for i in items) + '\n]\n')

# --- gfx/pictures.json ---
FIRST = 0x6200
pieces = [{'file': 1, 'offset': o, 'length': n} for o, n in mem.pieces(FIRST, 0x10000 - FIRST)]
by = {i['id']: i for i in items}
pics, group_of = [], {}


def pic(id_, src, sets, **more):
    i = by[src]
    p = {'id': id_, 'region': 'game', 'address': i['address'], 'kind': i['kind']}
    for k in ('width_bytes', 'height', 'count'):
        if k in i:
            p[k] = i[k]
    p.update(more, sets=sets)
    assert int(i['address'], 16) >= FIRST
    pics.append(p)


pic('panel/screen', 'panel/screen', ['panel', 'letters'])
for n in (0, 1):
    for half in ('low', 'high'):
        pic('cells%d/%s' % (n, half), 'cells%d/%s' % (n, half), ['cells%d' % n])
pic('text/font', 'text/font', ['letters'])
pic('faces/all', 'faces/bitmap', ['faces'])
for n in range(7):
    pic('man/fly%d' % n, 'man/fly%d' % n, ['figures'])
for n in range(6):
    pic('man/splash%d' % n, 'man/splash%d' % n, ['figures'])
data = [{'id': n.replace('/', '_'), 'region': 'game', 'address': by[n]['address'], 'length': sum(p['length'] for p in by[n]['pieces'])}
        for n in ('sound/tune', 'logo/rows', 'logo/steps', 'state/chart', 'state/keys', 'panel/colours')]
tables = {
    'regions': [{'name': 'game', 'page': 48, 'first': '0x%04X' % FIRST, 'pieces': pieces}],
    'groups': [{'name': 'game', 'region': 'game', 'page': 53, 'pages': 14,
                'pictures': ['panel', 'cells0', 'cells1', 'text', 'faces', 'man']}],
    'sets': [{'name': 'panel', 'first': 0, 'count': 80}, {'name': 'letters', 'first': 80, 'count': 16},
             {'name': 'faces', 'first': 96, 'count': 48},
             {'name': 'cells0', 'first': 0, 'count': 256}, {'name': 'cells1', 'first': 0, 'count': 256},
             {'name': 'figures', 'first': 0, 'count': 256}],
    'pictures': pics, 'data': data}
with open(os.path.join(ROOT, 'gfx', 'pictures.json'), 'w') as f:
    json.dump(tables, f, indent=1)
    f.write('\n')
print('%d items, %d pictures' % (len(items), len(pics)))
