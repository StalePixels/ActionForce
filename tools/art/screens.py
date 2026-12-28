#!/usr/bin/env python3
"""Paints the loading screen, the panel, the faces and the letters over the original's pixels."""
import math

from look import *


def attrs(a, w=32, h=24):
    """(ink, paper) of each cell; 8 to 15 are bright."""
    return [[(m[a + y * w + x] & 7 | (m[a + y * w + x] >> 3 & 8), m[a + y * w + x] >> 3 & 15) for x in range(w)] for y in range(h)]


def seen(b, at):
    """The colour of each pixel, 0 to 15."""
    return [[at[y // 8][x // 8][0 if v else 1] & 15 if (at[y // 8][x // 8][0 if v else 1] & 7) else 0 for x, v in enumerate(r)] for y, r in enumerate(b)]


class Palette:
    """Colours as they come, from `first` on."""
    def __init__(self, first, count):
        self.first, self.last = first, first + count
        self.table = {}
        self.rgb = [(0, 0, 0)] * 256
        self.rgb[CLEAR] = (255, 0, 255)

    def __call__(self, r, g, b):
        t = tuple(max(0, min(7, int(round(v)))) for v in (r, g, b))
        if t == (7, 0, 7):
            t = (7, 1, 7)
        if t not in self.table:
            n = self.first + len(self.table)
            if n >= CLEAR > self.first:
                n += 1
            if n >= self.last:
                raise SystemExit('more than %d colours' % (self.last - self.first))
            self.table[t] = n
            self.rgb[n] = tuple(v * 255 // 7 for v in t)
        return self.table[t]

    def of(self, digits):
        return self(*(int(c) for c in digits))


def lit(k, x, y):
    """1 on an edge to the light at the upper left, -1 on the other side."""
    v, h, w = k[y][x], len(k), len(k[0])
    at = lambda i, j: k[j][i] if 0 <= i < w and 0 <= j < h else v
    up, dn = at(x, y - 1) != v or at(x - 1, y) != v, at(x, y + 1) != v or at(x + 1, y) != v
    return 1 if up and not dn else -1 if dn and not up else 0


def ramp(stops, t):
    """A colour between the stops, t from 0 to 1."""
    t = max(0, min(0.9999, t)) * (len(stops) - 1)
    a, b, f = stops[int(t)], stops[int(t) + 1], t - int(t)
    return [int(a[i]) * (1 - f) + int(b[i]) * f for i in range(3)]


# --- the loading screen ---

def loading():
    p = Palette(0, 256)
    b = bits(0x4000, 32, 192, True)
    k = seen(b, attrs(0x5800))
    out = [[p(0, 0, 0)] * 256 for _ in range(192)]
    inside = lambda x, y: 56 <= x < 200 and 32 <= y < 168
    # the men and the posts stay black shapes: what hangs together with a black pixel of them
    solid = set()
    todo = [(86, 90), (114, 96), (127, 102), (139, 104), (148, 103), (90, 78), (118, 88), (132, 95), (141, 101), (100, 80)]
    todo = [q for q in todo if k[q[1]][q[0]] == 0]
    while todo:
        x, y = todo.pop()
        if (x, y) in solid or not (80 <= x < 151 and 75 <= y < 108) or k[y][x]:
            continue
        solid.add((x, y))
        todo += [(x + i, y + j) for i in (-1, 0, 1) for j in (-1, 0, 1)]
    for y in range(32, 168):
        for x in range(56, 200):
            if k[y][x] == 0 and (64 <= x < 70 and y >= 80 or 114 <= x < 119 and y >= 125 or 163 <= x < 166 and y >= 148 or y >= 164):
                solid.add((x, y))
    around = [(i, j, math.exp(-(i * i + j * j) / 3.0)) for i in range(-3, 4) for j in range(-3, 4)]
    SKY = ['102', '201', '400', '510', '620', '730', '742']
    CLOUD = ['001', '101', '201', '301', '410']
    SEA = ['621', '411', '301', '201', '101']
    for y in range(32, 168):
        for x in range(56, 200):
            v = k[y][x]
            if (x, y) in solid:
                out[y][x] = p(0, 0, 0)
                continue
            if 70 <= x < 72 and y >= 80:                # the light on the post
                out[y][x] = p.of('763' if x == 71 else '740')
                continue
            if y >= 151:                                # the sea
                t = (y - 151) / 17
                out[y][x] = p(*ramp(['774', '762', '741', '630'], t)) if v & 7 == 6 else p(*ramp(SEA, t))
                continue
            dark = gold = pink = all_ = 0.0
            for i, j, w in around:
                if inside(x + i, y + j) and y + j < 151 and (x + i, y + j) not in solid:
                    c = k[y + j][x + i] & 7
                    all_ += w
                    dark += w * (c == 0)
                    gold += w * (c in (6, 7))
                    pink += w * (c == 3)
            dark, gold, pink = dark / all_, gold / all_, pink / all_
            t = (y - 32) / 120
            sky = ramp(SKY, t)
            cloud = ramp(CLOUD, t * 0.8)
            r = math.hypot(x - 138.5, y - 88.5) / 34
            sun = ramp(['777', '775', '773', '762', '751'], r)
            rose = ramp(['735', '746', '757', '767'], (y - 100) / 50)
            c = [sky[i] * (1 - dark - gold - pink) + cloud[i] * dark + sun[i] * gold + rose[i] * pink for i in range(3)]
            # a few levels only, so that the forms have edges
            out[y][x] = p(*c)
    # the frame
    for y in range(29, 171):
        for x in range(53, 203):
            if not inside(x, y) and k[y][x]:
                out[y][x] = p.of('256' if x < 55 or y < 31 else '134')
    # the name
    for y in range(4, 24):
        for x in range(256):
            v = k[y][x]
            if not v:
                continue
            if x >= 184:
                c = {2: '710', 7: '777', 5: '147'}[v & 7]
                c = ramp({'710': ['731', '710', '500'], '777': ['777', '666', '555'], '147': ['257', '136', '014']}[c], (y - 4) % 8 / 7)
                out[y][x] = p(*c)
            elif y > 18 and v == 7 or y > 20:
                out[y][x] = p.of('112' if (x + y) & 1 else '223')
            else:
                out[y][x] = p(*ramp(['777', '567', '346', '234', '677', '777', '556'], (y - 5) / 15))
    # the words
    for y in range(174, 192):
        for x in range(256):
            if k[y][x]:
                out[y][x] = p(*ramp(['776', '763', '741'], (y - 176) % 8 / 6))
    save('loading/screen', out, p.rgb)
    return p


# --- the panel ---

STEEL_ = ['233', '344', '455', '566', '677']


def panel():
    p = Palette(0, 80)
    b = bits(0xE2F8, 32, 192, True)
    at = attrs(0xFAF8)
    k = seen(b, at)
    out = [[p(0, 0, 0)] * 256 for _ in range(192)]
    for y in range(192):
        for x in range(256):
            v, e = k[y][x], lit(k, x, y)
            c = v & 7
            if 144 <= y < 168 and 32 <= x < 224 and v:      # the name
                if c == 1:
                    s = '013' if (x + y) & 1 else '012'
                elif x >= 184:
                    s = {2: '710', 5: '257', 7: '777'}.get(c, '777')
                    if e < 0:
                        s = {'710': '500', '257': '136', '777': '556'}[s]
                else:
                    s = ''.join(str(int(round(q))) for q in ramp(['777', '567', '346', '456', '677', '777'], (y - 149) / 16))
                out[y][x] = p.of(s)
                continue
            if not v and 144 <= y < 168 and 32 <= x < 224:
                out[y][x] = p.of('000')                     # the name also stands on the title, on this colour
                continue
            if not v:
                near = any(0 <= x + i < 256 and 0 <= y + j < 192 and k[y + j][x + i] for i, j in ((1, 0), (-1, 0), (0, 1), (0, -1)))
                s = '000' if 24 <= x < 232 and 40 <= y < 128 else '011' if near else '122' if (y + x // 2) % 4 == 0 else '112'
                if y < 5 or y > 171 or (y < 24 and (x < 30 or x > 228)):
                    s = '011' if near else '000'
                out[y][x] = p.of(s)
                continue
            if c == 4:                                       # the steel of the machine
                s = ('244', '355', '233')[e] if v & 8 else ('133', '244', '122')[e]
                if v & 8 and (y % 8 == 0) and not e:
                    s = '355'
            elif c == 7:
                s = ('566', '777', '445')[e] if v & 8 else ('445', '556', '334')[e]
            elif c == 6:
                s = ('751', '774', '530')[e] if v & 8 else ('530', '741', '310')[e]
            elif c == 1:
                s = '013' if y % 2 else '014'
            elif c == 2:
                s = ('710', '742', '500')[e] if v & 8 else ('500', '710', '300')[e]
            else:
                s = ('257', '477', '136')[e]
            out[y][x] = p.of(s)
    # the score stands on blue glass
    for y in range(8, 24):
        for x in range(160, 224):
            if k[y][x] == 9 or k[y][x] == 1:
                out[y][x] = p.of('012' if y % 2 else '013')
    save('panel/screen', out, p.rgb)
    return p


# --- letters: rows from light to dark ---

LETTER = ['777', '777', '776', '775', '774', '773', '762', '751', '740', '730', '720', '620', '510', '410']


def letters(panel_rgb):
    p = list(panel_rgb)
    for i, c in enumerate(LETTER):
        p[80 + i] = rgb(c)
    p[94], p[95] = rgb('000'), rgb('124')
    b = bits(0x6F00, 1, 46 * 16)
    out = []
    for y, r in enumerate(b):
        up = b[y - 1] if y % 16 else [0] * 8
        out.append([80 + max(0, min(13, y % 16 - 1)) if v else 95 if up[x] or (x and r[x - 1]) else CLEAR for x, v in enumerate(r)])
    save('text/font', out, p)
    return p


# --- the faces of the level's start ---

def faces(base):
    p = Palette(96, 48)
    b = bits(0x7200, 32, 64, True)
    at = attrs(0x7A00, 32, 6) + [[(7, 0)] * 32] * 2
    k = seen(b, at)
    out = [[CLEAR] * 256 for _ in range(64)]
    for y in range(48):
        for x in range(160):
            v, e = k[y][x], lit(k, x, y)
            c, who, u = v & 7, x // 40, x % 40
            if u in (0, 39) or y in (0, 47):                 # the frame of the picture
                s = '344' if u == 0 or y == 0 else '122'
            elif not v:                                      # a dark takes the tone of what is around it
                near = [k[y + j][x + i] & 7 for i in range(-2, 3) for j in range(-2, 3)
                        if 0 < u + i < 39 and 0 < y + j < 47 and k[y + j][x + i]]
                most = max(set(near), key=near.count) if near else 0
                if who == 0 and 6 < u < 33:
                    s = '112' if len(near) > 9 else '001'
                elif len(near) > 8:
                    s = {4: '020', 6: '310', 5: '012', 7: '112' if y < 14 or who == 2 else '421', 2: '300'}.get(most, '001')
                else:
                    s = '010' if y > 32 and who in (1, 3) else '001'
            elif c == 6:
                s = {0: ('531', '642', '421'), 1: ('642', '753', '421'), 2: ('653', '764', '432'), 3: ('653', '764', '432')}[who][e] if v & 8 else \
                    ('431', '542', '321')[e]
                if who == 2 and y >= 31:
                    s = ('740', '762', '530')[e]
            elif c == 4:
                s = ('241', '352', '131')[e] if v & 8 else ('131', '241', '120')[e]
            elif c == 5:
                s = ('135', '246', '124')[e] if v & 8 else ('124', '135', '013')[e]
            elif c == 7:
                s = ('764', '775', '653')[e] if who == 3 and y > 15 and v & 8 else ('653', '764', '542')[e] if who == 3 and 14 < y < 32 else \
                    ('556', '777', '445')[e] if v & 8 else ('344', '455', '233')[e]
            elif c == 2:
                s = ('610', '720', '400')[e]
            else:
                s = '556'
            out[y][x] = p.of(s)
    t = list(base)
    for i in range(96, 144):
        t[i] = p.rgb[i]
    save('faces/all', out, t)
    return t


if __name__ == '__main__':
    print('loading', len(loading().table), 'colours')
    p = panel()
    print('panel', len(p.table), 'colours')
    t = letters(p.rgb)
    t = faces(t)
    # one palette for all that Layer 2 shows with the panel
    for n in ('panel/screen', 'text/font', 'faces/all'):
        f = os.path.join(ROOT, 'art', n + '.png')
        im = Image.open(f)
        im.putpalette([v for c in t for v in c])
        im.save(f)
