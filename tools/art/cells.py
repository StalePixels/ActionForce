#!/usr/bin/env python3
"""Paints the characters of the levels. The shapes are those of the original: the program
says what each character is made of, and how the light falls on it.

A pixel of the original is sky (cyan), dark (black) or the colour of the character. Light
comes from the upper left."""
from look import *

BASE = (0xAE00, 0xB700)
SKY = CLEAR


class Cell:
    def __init__(self, s, code):
        self.code, self.s = code, s
        a = m[BASE[s] + 2048 + code]
        ink, paper = a & 7, a >> 3 & 7
        self.b = bits(BASE[s] + 8 * code, 1, 8)
        kind = lambda c: 's' if c == 5 else 'd' if c == 0 else 'c'
        self.k = [[kind(ink) if v else kind(paper) for v in r] for r in self.b]
        if kind(ink) == kind(paper):                    # two colours and no dark: a is the ink
            self.k = [['c' if v else 'd' for v in r] for r in self.b]

    def at(self, x, y):
        return self.k[min(7, max(0, y))][min(7, max(0, x))]

    def lit(self, x, y):
        """1 on an edge to the light, -1 on one away from it."""
        k = self.at(x, y)
        up = self.at(x, y - 1) != k and y or self.at(x - 1, y) != k and x
        dn = self.at(x, y + 1) != k and y < 7 or self.at(x + 1, y) != k and x < 7
        return 1 if up and not dn else -1 if dn and not up else 0


def hash2(x, y, n=7):
    return (x * 5 + y * 11 + x * y * 3 + n) % 16


def paint(c, group, colour=None, dark=None, sky=None):
    """colour, dark, sky: a number in the group, or a function of (c, x, y). None: clear."""
    out = []
    for y in range(8):
        row = []
        for x in range(8):
            f = {'c': colour, 'd': dark, 's': sky}[c.k[y][x]]
            v = f(c, x, y) if callable(f) else f
            row.append(SKY if not v else 16 * group + v)
        out.append(row)
    return out


def edge(low, mid, high):
    return lambda c, x, y: (mid, high, low)[c.lit(x, y)]


def tube(ramp, x0=0, wide=8):
    """A round thing that stands: light at a third of its width."""
    return lambda c, x, y: ramp[min(len(ramp) - 1, (x + x0) * len(ramp) // wide)]


# --- materials ---

def brick(c, x, y):
    # rows of bricks of 4 pixels, each a little different
    row, col = y // 4, (x + 4 * (y // 4)) // 8
    return (7, 8, 7, 6)[(row * 3 + col + c.code) % 4] if y % 4 != 3 else 6


def mortar(c, x, y):
    return 5 if (x + y) % 5 else 4


def glass(c, x, y):
    if y < 2:
        return 10
    return 13 if x - y == -1 else 12 if x + y < 7 else 11


def stucco(c, x, y):
    return (7, 7, 8, 7)[hash2(x, y) % 4]


def stucco_dim(c, x, y):
    return 6 if hash2(x, y) % 5 else 5


def bush(c, x, y):
    return (5, 6, 7, 6, 8)[hash2(x, y) % 5] if c.lit(x, y) >= 0 else 5


def bush_low(c, x, y):
    return (3, 4, 5, 4)[hash2(x, y) % 4]


def palm(c, x, y):
    return (5, 7, 3)[c.lit(x, y)]


def trunk(c, x, y):
    return (12, 14, 11)[c.lit(x, y)]


def mix(split, upper, lower):
    return lambda c, x, y: (upper if y < split else lower)(c, x, y)


def water(c, x, y):
    return (5, 6, 5, 4)[(x // 2 + y * 3) % 4]


def foam(c, x, y):
    return 12 if y < 2 else 10


def wood(c, x, y):
    return (7, 9, 5)[c.lit(x, y)] + (hash2(x, y) == 3)


def sand(c, x, y):
    return 9 if y == 1 else 8 if y < 4 else 7


def sand_low(c, x, y):
    return 6 if y < 4 else 5


def steel(c, x, y):
    return (4, 6, 2)[c.lit(x, y)]


def drum(ramp_d, ramp_c):
    return dict(dark=tube(ramp_d), colour=tube(ramp_c))


# --- what each character is ---

def cells(s):
    out = {}

    def put(codes, group, **how):
        for t in codes.split():
            n = int(t, 16)
            out[n] = paint(Cell(s, n), group, **how)

    # everywhere
    put('01', STEEL, dark=1)
    put('d1 d2 d3 d4', MARK, dark=11, colour=lambda c, x, y: 12)
    put('ce cf d0', MARK, colour=lambda c, x, y: 3 if y > 4 else 4, dark=1)
    for n in (0xCE, 0xCF, 0xD0):                        # red numbers on gold
        c = Cell(s, n)
        out[n] = [[16 * MARK + (3 if c.b[y][x] else (8 if y < 2 else 7 if y < 6 else 6)) for x in range(8)] for y in range(8)]
    c = Cell(s, 0xC6)
    out[0xC6] = [[16 * MARK + ((8, 7)[(x + y) & 1] if not c.b[y][x] else 4 + (x + y & 1)) for x in range(8)] for y in range(8)]
    c = Cell(s, 0xC7)
    out[0xC7] = [[16 * MARK + ((6, 5)[(x + y) & 1] if not c.b[y][x] else 3) for x in range(8)] for y in range(8)]
    put('c8', MARK, dark=lambda c, x, y: 13 if c.lit(x, y) < 1 else 14)
    put('c9 ca', MARK, dark=14)
    put('ed', WHITE, colour=lambda c, x, y: 9 if x < 3 else 8 if x < 5 else 7, dark=2)
    put('cd', WHITE, colour=lambda c, x, y: 9 if x < 3 else 8 if x < 5 else 7, dark=lambda c, x, y: 10 if 0 < y < 4 and 0 < x < 7 else 2)
    out[0x29] = paint(Cell(s, 0x29), SIGN, colour=lambda c, x, y: 13 if y < 5 else 12, dark=lambda c, x, y: 2)
    out[0x2A] = paint(Cell(s, 0x2A), ARMY, colour=lambda c, x, y: 10 if y < 5 else 9, dark=lambda c, x, y: 3)
    put('c0 c1 c2 e1 e3', ARMY, colour=lambda c, x, y: 9 if y < 3 else 8, dark=1)
    put('e0 e2', ARMY, colour=13, dark=1)
    put('cc', WHITE, dark=lambda c, x, y: (4, 7, 9, 8, 6, 4, 3, 2)[x])
    put('ec', WHITE, dark=lambda c, x, y: (4, 7, 9, 8, 6, 4, 3, 2)[x], colour=lambda c, x, y: 10)
    put('cb eb', MARK, colour=lambda c, x, y: (8, 7, 7, 6, 6, 5, 4, 3)[y])

    if s == 0:
        # buildings of brick
        put('45 46 47 49 4b', WALL, dark=brick, colour=mortar)
        put('48', WALL, colour=brick, dark=2)
        put('51', WALL, dark=brick, colour=mortar)
        put('52', WALL, colour=brick, dark=5)
        put('44', WALL, colour=lambda c, x, y: 5 if y else 4, dark=glass)
        put('41', WALL, dark=lambda c, x, y: (1, 2, 2, 3)[x] if x < 4 else 2, colour=lambda c, x, y: 4 if x < 6 else 5)
        put('4e 53', WALL, dark=lambda c, x, y: (1, 2, 2, 3, 3, 4, 4, 4)[x], colour=lambda c, x, y: 15)
        put('4f 50', WALL, dark=lambda c, x, y: 3 if y == 0 else 14, colour=lambda c, x, y: 15 if y < 6 else 7)
        put('02 03 04 10', WALL, dark=lambda c, x, y: 6 if c.code != 3 and y == 7 else 3)
        put('21 22', STEEL, dark=lambda c, x, y: 5 if x < 3 else 3)
        put('05', WALL, dark=lambda c, x, y: 1 if (x + y) % 7 else 2, colour=2)
        # towers and fences of steel
        put('06 09 0a 0b 2b 2c 2d 2e 2f 30 31 32', STEEL, dark=lambda c, x, y: 9 if hash2(x, y) == 5 else steel(c, x, y))
        put('0e 0f', STEEL, dark=lambda c, x, y: (2, 3, 4, 5, 4, 3, 3, 2)[x], colour=lambda c, x, y: 7 if y < 4 else 5 if y < 6 else 4)
        put('ab ac ad ae af', STEEL, dark=lambda c, x, y: 5 if c.at(x - 1, y) == 'd' and c.at(x + 1, y) == 'd' and x == 0 else 4 if (x + y) & 1 else 6)
        put('b0 b1 b2 b3 b4 b5', WALL, dark=lambda c, x, y: 2, sky=lambda c, x, y: 11 if y < 4 else 12)
        # the electric fence and the mine
        put('b6 b7 b8 b9', SPARK, colour=10)
        for n in range(0xB6, 0xBA):
            out[n] = spark(Cell(s, n))
        put('ba', STEEL, dark=steel)
        # plants
        put('0c 0d', LEAF, dark=palm)
        put('13 14 15 16 33 35 38 37', LEAF, dark=palm)
        put('34 36 54 5a 18', LEAF, dark=lambda c, x, y: palm(c, x, y) if y < 3 and c.code in (0x34, 0x36) else trunk(c, x, y) if y < 6 or c.code == 0x54 else 5)
        put('57 58 59 77 79 7a 27', LEAF, dark=lambda c, x, y: 6 if c.lit(x, y) > 0 else 4)
        put('11 12', LEAF, colour=bush, dark=lambda c, x, y: 3 if y < 4 else 2)
        put('17 19 1a 55 56 75 76 78', LEAF, colour=bush, dark=lambda c, x, y: 3 if (x * 3 + y) % 5 else 4)
        put('39', LEAF, colour=lambda c, x, y: 8 if c.lit(x, y) < 1 else 9, dark=6)
        put('3a', LEAF, colour=bush, dark=4)
        # the ground
        put('63 64 65 67', EARTH, colour=sand, dark=lambda c, x, y: 11 if y < 2 else 5)
        put('61 62 66 a1 a2 81', EARTH, colour=sand_low, dark=lambda c, x, y: 3 if y < 6 else 2)
        put('4a 4d', EARTH, colour=sand_low, dark=lambda c, x, y: 2 if x < 3 else 3)
        put('95 99', EARTH, colour=sand, dark=lambda c, x, y: 6)
        put('96 97', LEAF, colour=lambda c, x, y: 9 if y < 2 else 8 if y < 5 else 7, dark=lambda c, x, y: 5 if y < 5 else 4)
        put('7b 98', LEAF, colour=lambda c, x, y: 5 if y < 5 else 4, dark=lambda c, x, y: 2 if y < 6 else 1)
        # water
        put('6c 6d 6e 6f', WATER, colour=lambda c, x, y: 10 if c.code in (0x6C, 0x6E) else 11, dark=water)
        for n in range(0x6C, 0x74):
            out[n] = sea(Cell(s, n))
        c = Cell(s, 0x74)
        out[0x74] = [[16 * WATER + (1 if y < 3 else 2 if not c.b[y][x] else 4) for x in range(8)] for y in range(8)]
        put('f2 f4', WHITE, colour=lambda c, x, y: 7 if y < 3 else 5, dark=2)
        put('f3', WHITE, colour=lambda c, x, y: 8 if y < 4 else 6, dark=lambda c, x, y: 2 if y in (0, 6) or x in (0, 7) else 13)
        # the wooden fence
        put('8e 8f 90 91 92 94', WOOD, colour=wood, dark=lambda c, x, y: 2 if y else 5)
        # army tanks
        put('68 69 6b 85 86 a4 a5', ARMY, dark=lambda c, x, y: 11 if c.lit(x, y) < 1 else 13)
        put('6a 83 84 88', ARMY, colour=lambda c, x, y: 10 if y < 2 or c.lit(x, y) > 0 else 9, dark=3)
        put('82 87 8a', ARMY, colour=lambda c, x, y: 7 if c.lit(x, y) < 1 else 8, dark=2)
        # the red drums
        put('07 08', TANK, **drum((1, 2, 3, 4), (2, 3, 4, 5, 6, 8, 7, 5)))
        d = Cell(s, 8)
        out[8] = [[16 * TANK + ((6, 6, 7, 9, 8, 7, 5, 3)[x] if not d.b[y][x] else (14 if d.b[y][x] else 6)) for x in range(8)] for y in range(8)]
        put('0c 0d', TANK, dark=lambda c, x, y: (4, 7, 2)[c.lit(x, y)])
        put('c3 c4 c5', STEEL, dark=3, colour=7)
    else:
        put('45 46 47 49 4b', WALL, dark=stucco, colour=lambda c, x, y: 9)
        for n in (0x45, 0x46, 0x47, 0x49, 0x4B):        # snow on yellow walls
            c = Cell(s, n)
            out[n] = [[16 * WALL + (8 if c.b[y][x] else 7 if hash2(x, y) % 4 else 6) for x in range(8)] for y in range(8)]
        put('44', WALL, colour=lambda c, x, y: 9, dark=glass)
        put('41', WALL, dark=lambda c, x, y: (1, 2, 2, 3)[x] if x < 4 else 2, colour=lambda c, x, y: 4 if x < 6 else 5)
        put('53', WALL, dark=lambda c, x, y: (1, 2, 2, 3, 3, 4, 4, 4)[x], colour=5)
        put('4e 4f 50', WALL, dark=3, colour=stucco_dim)
        put('51 52', WALL, dark=5, colour=stucco)
        put('02 03 10', WALL, dark=lambda c, x, y: 9 if c.code != 3 and y == 7 else 3)
        put('21 22 24', STEEL, dark=lambda c, x, y: 3 if x < 5 else 2, colour=7)
        put('05', WALL, dark=lambda c, x, y: 1 if (x + y) % 7 else 2, colour=2)
        # towers with ladders and drums of steel
        put('0a 0b 2f 30 31 32 11 57 69 a9', STEEL, dark=lambda c, x, y: 9 if hash2(x, y) == 5 else steel(c, x, y))
        put('06 09 81', STEEL, colour=lambda c, x, y: 13 if c.code != 9 else 12, dark=2)
        put('0e 0f', STEEL, dark=lambda c, x, y: 2, colour=lambda c, x, y: 15 if y < 2 else 7 if y < 5 else 6)
        for n in (0x2B, 0x2D):
            put('%02x' % n, STEEL, dark=lambda c, x, y: 2 if y % 2 else 3, sky=lambda c, x, y: 5 if x else 4)
        put('2c 2e 25', STEEL, colour=lambda c, x, y: (7, 15, 15, 7, 7, 6, 5, 4)[x], dark=lambda c, x, y: 4)
        put('1c 1d 1e 1f 3c 3d 3e 3f b1 b2 b3 b4 b5', STEEL, dark=lambda c, x, y: 6 if x == 3 else steel(c, x, y))
        put('84 85 86 5d 5e 5f', DECK, dark=lambda c, x, y: (3, 5, 7, 8, 7, 5, 3, 2)[x])
        put('5b 5c', STEEL, dark=steel)
        put('b6 b7 b8 b9 ba', SPARK, colour=10)
        for n in range(0xB6, 0xBA):
            out[n] = spark(Cell(s, n))
        # houses, dark against the sky
        roof = lambda c, x, y: (5, 9, 4)[c.lit(x, y)] if (x + c.code) % 4 else 4
        put('27 89 8a 8b 8c 8d 8e', HOUSE, dark=roof)
        put('68 8f 90', HOUSE, dark=lambda c, x, y: 5 if x % 4 else 3, sky=lambda c, x, y: 11)
        put('9c 9e 7c 7d 7e', HOUSE, dark=lambda c, x, y: 6 if x % 4 else 4)
        put('26 9d 40 bc bd be dc', HOUSE, dark=lambda c, x, y: 4 if x % 4 else 3, colour=lambda c, x, y: 11, sky=lambda c, x, y: 10)
        # the drums, blue here
        put('07', TANK, dark=lambda c, x, y: (1, 1, 2, 2, 3, 3, 3, 4)[x], colour=lambda c, x, y: 4)
        d = Cell(s, 8)
        out[8] = [[16 * TANK + ((5, 6, 7, 8, 9, 7, 6, 4)[x] if not d.b[y][x] else 14) for x in range(8)] for y in range(8)]
        put('0c 0d', TANK, dark=lambda c, x, y: (4, 8, 3)[c.lit(x, y)])
        # the cooling cylinders
        put('61', TOWER, dark=lambda c, x, y: (1, 2, 2, 3, 3, 4, 5, 5)[x], sky=lambda c, x, y: 6 if x > 4 else None)
        put('62', TOWER, dark=lambda c, x, y: (6, 7, 8, 9, 10, 10, 9, 8)[x], colour=lambda c, x, y: 5 if y == 0 else 6)
        d = Cell(s, 0x62)
        out[0x62] = [[16 * TOWER + ((6, 7, 8, 10, 10, 9, 8, 6)[x] if d.b[y][x] == d.b[4][4] else 5 if y else 4) for x in range(8)] for y in range(8)]
        # the ground: snow, earth, grass, and the pier
        put('95 99', EARTH, colour=lambda c, x, y: 15 if y < 6 else 14, dark=lambda c, x, y: 14 if y > 1 else 15)
        put('96 97 63 64', EARTH, colour=lambda c, x, y: 9 if y < 2 else 8 if y < 5 else 7, dark=lambda c, x, y: 6 if y < 5 else 5)
        put('7b 98', EARTH, colour=lambda c, x, y: 6 if y < 4 else 5, dark=lambda c, x, y: 3 if y < 6 else 2)
        put('a1 a2', LEAF, colour=lambda c, x, y: 9 if y < 2 else 8 if y < 5 else 6, dark=lambda c, x, y: 4)
        put('66 67 80 82 a0', DECK, colour=lambda c, x, y: 10 if y < 2 else 7, dark=lambda c, x, y: 3 if y > 1 else 5)
        put('60', SIGN, colour=10, dark=13)
        d = Cell(s, 0x60)
        out[0x60] = [[16 * SIGN + (13 if d.b[y][x] else 2) for x in range(8)] for y in range(8)]
        put('65 6a', WOOD, colour=lambda c, x, y: 5, dark=lambda c, x, y: 1)
        put('ab ac ad ae af 87 88', WOOD, colour=wood, dark=lambda c, x, y: 2 if y else 5)
        for n in range(0x6C, 0x74):
            out[n] = sea(Cell(s, n))
        for n in (0x6B, 0x91):
            d = Cell(s, n)
            out[n] = [[16 * WATER + ((6, 5, 4)[(x + y) % 3] if d.b[y][x] else 11 if y < 5 else 10) for x in range(8)] for y in range(8)]
        for n in (0x70, 0x71, 0x74):
            out[n] = [[16 * WATER + (4 if (x + y) % 5 else 5) for x in range(8)] for y in range(8)]
        # the signs of the plant
        put('14 15 16 17 18 34 35 36 37 38', SIGN, colour=lambda c, x, y: 7 if y < 6 else 6, dark=2)
        put('54 55 56 58 77', SIGN, colour=lambda c, x, y: 10, dark=13)
        for n in (0x54, 0x55, 0x56, 0x58, 0x77):
            d = Cell(s, n)
            out[n] = [[16 * SIGN + (10 if d.b[y][x] else 13) for x in range(8)] for y in range(8)]
        put('a3 a4 a5 a6 a7 a8', STEEL, dark=lambda c, x, y: (4, 7, 3)[c.lit(x, y)])
        put('c3 c4 c5', STEEL, dark=3)
        put('f2 f3 f4', WHITE, colour=7, dark=2)
    jeep_edges(out, s)
    out[0] = [[16 * DECK + 1] * 8] * 8                  # black, for the shutter
    for n in range(256):                                # what no level uses
        if n not in out:
            out[n] = paint(Cell(s, n), STEEL, colour=5, dark=2)
    return out


def jeep_edges(out, s):
    """The jeep is a sprite. The dark around it goes, but for an outline of one pixel."""
    top, low = (0xC0, 0xC1, 0xC2, None), (0xE0, 0xE1, 0xE2, 0xE3)
    dark = lambda x, y: (top if y < 8 else low)[x // 8] is None or Cell(s, (top if y < 8 else low)[x // 8]).k[y % 8][x % 8] == 'd'
    d = [[dark(x, y) for x in range(32)] for y in range(16)]
    todo, seen = [(x, y) for x in range(32) for y in range(16) if (y in (0, 15) or x in (0, 31)) and d[y][x]], set()
    while todo:
        x, y = todo.pop()
        if (x, y) in seen or not (0 <= x < 32 and 0 <= y < 16) or not d[y][x]:
            continue
        seen.add((x, y))
        todo += [(x + 1, y), (x - 1, y), (x, y + 1), (x, y - 1)]
    for x, y in seen:
        n = (top if y < 8 else low)[x // 8]
        if n is None or any(0 <= x + i < 32 and 0 <= y + j < 16 and not d[y + j][x + i] for i in (-1, 0, 1) for j in (-1, 0, 1)):
            continue
        out[n][y % 8][x % 8] = SKY


def spark(c):
    """An arc: white in its middle, violet around it."""
    on = [[c.b[y][x] for x in range(8)] for y in range(8)]
    near = lambda x, y, d: any(0 <= x + i < 8 and on[y][x + i] for i in (-d, d))
    return [[16 * SPARK + 10 if on[y][x] else 16 * SPARK + 13 if near(x, y, 1) else SKY for x in range(8)] for y in range(8)]


def sea(c):
    n = c.code
    deep = {0x6C: 6, 0x6E: 6, 0x6D: 5, 0x6F: 5}.get(n, 4)
    crest = {0x6C: 9, 0x6E: 10, 0x6D: 11, 0x6F: 10, 0x70: 8, 0x71: 9}.get(n, 11)
    out = []
    for y in range(8):
        row = []
        for x in range(8):
            if c.b[y][x]:
                v = 12 if n in (0x72, 0x73) and y < 2 else crest
            else:
                under = c.b[y - 1][x] if y else 0
                v = deep + 2 if under else deep + (y % 4 == 2)
            row.append(16 * WATER + v)
        out.append(row)
    return out


if __name__ == '__main__':
    for s in (0, 1):
        out = cells(s)
        for half, name in enumerate(('low', 'high')):
            rows = [r for n in range(128) for r in out[128 * half + n]]
            save('cells%d/%s' % (s, name), rows, CELLS[s])
