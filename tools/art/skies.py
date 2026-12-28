#!/usr/bin/env python3
"""Draws the skies behind the levels, and writes data/skies.bin. They are all our own.

Each is 256 x 128 pixels and joins with itself from right to left. It has the indexes 144 to
223. The file has the pixels of all skies, 32K each, and then 80 colours of 2 bytes for each."""
import math
import random

from look import *

W, H, FIRST, COUNT = 256, 128, 144, 80
HORIZON = 88


class Noise:
    """Smooth noise that repeats after 256 pixels."""
    def __init__(self, seed):
        r = random.Random(seed)
        self.t = [[r.random() for _ in range(512)] for _ in range(64)]

    def one(self, x, y, fx, fy):
        px, py = x * fx / W, y * fy / H
        i, j = int(px), int(py)
        s, t = px - i, py - j
        s, t = s * s * (3 - 2 * s), t * t * (3 - 2 * t)
        g = self.t
        a = g[j % 64][i % fx] * (1 - s) + g[j % 64][(i + 1) % fx] * s
        b = g[(j + 1) % 64][i % fx] * (1 - s) + g[(j + 1) % 64][(i + 1) % fx] * s
        return a * (1 - t) + b * t

    def __call__(self, x, y, fx, fy, n=4):
        v, k, total = 0, 1.0, 0
        for o in range(n):
            v += k * self.one(x, y, fx << o, fy << o)
            total += k
            k *= 0.5
        return v / total


class Sky:
    def __init__(self):
        self.table = {}
        self.p = [[(0, 0, 0)] * W for _ in range(H)]

    def bytes(self, name):
        def number(c):
            c = tuple(max(0, min(7, int(round(v)))) for v in c)
            if c in ((7, 0, 7), (7, 0, 6)):
                c = (7, 1, 7)
            if c not in self.table:
                self.table[c] = FIRST + len(self.table)
                if len(self.table) > COUNT:
                    raise SystemExit(name + ': more than %d colours' % COUNT)
            return self.table[c]
        data = bytes(number(c) for r in self.p for c in r)
        pal = bytearray()
        for r, g, b in sorted(self.table, key=self.table.get):
            pal += bytes((r << 5 | g << 2 | b >> 1, b & 1))
        im = Image.new('P', (W, H))
        t = [0] * 768
        for c, n in self.table.items():
            t[3 * n:3 * n + 3] = [v * 255 // 7 for v in c]
        im.putpalette(t)
        im.putdata(data)
        path = os.path.join(ROOT, 'build', 'skies')
        os.makedirs(path, exist_ok=True)
        im.save(os.path.join(path, name + '.png'))
        return data, bytes(pal).ljust(2 * COUNT, b'\0')


def col(t):
    return tuple(int(c) for c in t)


def bands(stops, t):
    """Flat steps between colours: one channel changes at a time, at its own row."""
    t = max(0, min(0.9999, t)) * (len(stops) - 1)
    a, b, f = col(stops[int(t)]), col(stops[int(t) + 1]), t - int(t)
    return tuple(a[i] + (b[i] - a[i]) * min(1, max(0, f * 1.5 - 0.16 * i)) for i in range(3))


def ridge(noise, row, fx, high, rough=4):
    """The top of a row of hills, for each x."""
    return [row - high * noise(x, 7, fx, 1, rough) for x in range(W)]


def clouds(s, noise, y0, y1, level, light, mid, low, fx=4, fy=5):
    for y in range(y0, y1):
        for x in range(W):
            fade = min(1, (y - y0) / 10, (y1 - y) / 10)
            v = noise(x, y, fx, fy, 5) * fade
            if v > level:
                up = noise(x, y - 4, fx, fy, 5)
                d = v - up
                s.p[y][x] = col(light if d > 0.035 else mid if d > -0.03 else low)


def sea(s, row, stops, glint, seed):
    r = random.Random(seed)
    for y in range(row, H):
        for x in range(W):
            s.p[y][x] = bands(stops, (y - row) / (H - row))
        for _ in range(10):
            x, n = r.randrange(W), r.randrange(3, 6 + (y - row) // 3)
            if y % 2 == 0:
                for i in range(n):
                    s.p[y][(x + i) % W] = col(glint)


def base(s, stops, end=HORIZON):
    for y in range(H):
        for x in range(W):
            s.p[y][x] = bands(stops, y / end)


def hills(s, tops, colour, edge, to=H, texture=None):
    for x in range(W):
        for y in range(max(0, int(tops[x])), to):
            c = edge if y - tops[x] < 1 else colour
            if texture:
                c = texture(x, y, y - tops[x]) or c
            s.p[y][x] = col(c)


def sun(s, cx, cy, r, stops, glow):
    for y in range(H):
        for x in range(W):
            d = math.hypot(x - cx, y - cy)
            if d < r:
                s.p[y][x] = bands(stops, d / r)
            elif d < r + 3:
                s.p[y][x] = col(glow)


def coast():
    s, n = Sky(), Noise(3)
    base(s, ['136', '147', '257', '367', '577', '677'])
    clouds(s, n, 8, 62, 0.52, '777', '677', '567')
    hills(s, ridge(Noise(5), 86, 3, 16), '356', '467', HORIZON)
    hills(s, ridge(Noise(8), 91, 5, 10), '245', '356', HORIZON)
    sea(s, HORIZON, ['367', '257', '146', '035'], '577', 1)
    return s


def jungle():
    s, n = Sky(), Noise(14)
    base(s, ['246', '356', '467', '576', '675', '774'])
    clouds(s, n, 4, 50, 0.55, '776', '676', '566', 3, 6)
    trees = lambda seed: (lambda x, y, d: None if (x * 7 + y * 3 + seed) % 11 else None)
    hills(s, ridge(Noise(21), 84, 2, 34), '455', '566', texture=trees(1))
    hills(s, ridge(Noise(22), 94, 4, 26, 5), '344', '454')
    hills(s, ridge(Noise(23), 104, 8, 20, 6), '133', '243')
    hills(s, ridge(Noise(24), 116, 10, 14, 6), '022', '132')
    return s


def snow():
    s, n = Sky(), Noise(31)
    base(s, ['124', '135', '246', '357', '567', '777'])
    clouds(s, n, 6, 44, 0.56, '777', '667', '456', 3, 7)
    for seed, row, f, high, lt, dk, rock in ((33, 88, 3, 56, '677', '456', '345'), (34, 100, 5, 40, '777', '346', '234')):
        t = ridge(Noise(seed), row, f, high, 5)

        def ice(x, y, d, t=t, high=high, lt=lt, dk=dk, rock=rock):
            slope = t[(x + 3) % W] - t[(x - 3) % W]
            if d > high * 0.42 + 4 * math.sin(x * 0.7) + 2 * math.sin(x * 1.9):
                return rock
            return lt if slope - 1.2 * math.sin(x * 0.5 + y * 0.35) < 0 else dk
        hills(s, t, lt, lt, texture=ice)
    for y in range(98, H):
        for x in range(W):
            s.p[y][x] = bands(['777', '567', '356'], (y - 98) / 30)
    return s


def works(s, row, colour, lamp, seed):
    """Chimneys, tanks and halls on the horizon."""
    r = random.Random(seed)
    x = 0
    while x < W:
        w, kind = r.randrange(6, 20), r.randrange(4)
        h = r.randrange(6, 14)
        if kind == 0:
            w, h = 3, r.randrange(18, 34)
        for i in range(w):
            top = row - h
            if kind == 1:
                top -= int(3 * math.sqrt(max(0, 1 - ((i - w / 2) / (w / 2)) ** 2)))
            if kind == 2:
                top += i % 6 // 2
            for y in range(top, row):
                if x + i < W:
                    s.p[y][x + i] = col(colour)
        if kind and w > 8:
            for i in range(2, w - 2, 3):
                if r.random() < 0.6 and x + i < W:
                    s.p[row - h + 4][x + i] = col(lamp)
        x += w + r.randrange(0, 5)


def dusk():
    s, n = Sky(), Noise(41)
    base(s, ['013', '114', '215', '325', '534', '744', '763'])
    clouds(s, n, 6, 64, 0.5, '635', '424', '213', 3, 7)
    works(s, HORIZON, '213', '762', 4)
    sea(s, HORIZON, ['533', '324', '213', '012'], '754', 5)
    return s


def desert():
    s, n = Sky(), Noise(52)
    base(s, ['246', '357', '567', '776', '775', '774'])
    sun(s, 176, 40, 11, ['777', '777', '776'], '776')
    clouds(s, n, 10, 50, 0.6, '777', '776', '665', 4, 9)
    hills(s, ridge(Noise(55), 88, 3, 22, 3), '654', '765', texture=lambda x, y, d: '543' if (d + 2 * math.sin(x * 0.2)) % 9 < 2 else None)
    hills(s, ridge(Noise(56), 100, 2, 14, 2), '753', '764')
    hills(s, ridge(Noise(57), 112, 3, 12, 2), '642', '753')
    return s


def furnace():
    s, n = Sky(), Noise(61)
    base(s, ['001', '101', '202', '301', '410', '620', '740'])
    clouds(s, n, 2, 72, 0.47, '411', '201', '101', 3, 6)
    r = random.Random(9)
    for _ in range(26):
        x, y = r.randrange(W), r.randrange(34)
        if sum(s.p[y][x]) < 3:
            s.p[y][x] = (5, 5, 6)
    works(s, HORIZON + 2, '100', '750', 12)
    works(s, HORIZON + 12, '001', '730', 15)
    for y in range(HORIZON + 12, H):
        for x in range(W):
            s.p[y][x] = bands(['001', '101', '100'], (y - HORIZON - 12) / 28)
    return s


if __name__ == '__main__':
    made = [f().bytes(f.__name__) for f in (coast, jungle, snow, dusk, desert, furnace)]
    os.makedirs(os.path.join(ROOT, 'data'), exist_ok=True)
    with open(os.path.join(ROOT, 'data', 'skies.bin'), 'wb') as f:
        for d, _ in made:
            f.write(d)
        for _, p in made:
            f.write(p)
