#!/usr/bin/env python3
"""Paints the man and the splash. They are sprites with the 15 colours of one group; colour 0
of a group is clear. The palette also has the groups of the cells that become sprites, and the
colours of the panel, for its two sides."""
from look import *
from screens import lit

MAN, SPLASH = 5, 10
MAN_ = '000 001 112 122 233 344 556 777 210 421 642 764 130 241 700'
SPLASH_ = '012 024 036 147 257 367 467 577 677 777 013 025 046 156 001'


def colours():
    p = table({**GROUPS, MAN: MAN_, SPLASH: SPLASH_})
    im = Image.open(os.path.join(ROOT, 'art', 'panel', 'screen.png')).getpalette()
    for i in range(80):
        p[i] = tuple(im[3 * i:3 * i + 3])
    return p


def man(n):
    a = 0xA000 + 72 * n
    b, k = bits(a, 3, 24), bits(a + 0x1F8, 3, 24)
    front, left = n == 3, n > 3
    v = [['w' if b[y][x] else 'k' if not k[y][x] else '.' for x in range(24)] for y in range(24)]
    out = []
    for y in range(24):
        row = []
        for x in range(24):
            c, e = v[y][x], lit(v, x, y)
            if left:                                    # the light comes from the left in every picture
                e = lit(v, x, y)
            u = 23 - x if left else x
            if c == '.':
                row.append(CLEAR)
                continue
            if y < 3:                                   # the rotor
                t = (4, 8, 9, 15)[x & 3] if c == 'w' or 0 < y < 2 else 3     # view.c turns these four
            elif c == 'k':
                t = 1 if y > 3 else 2
            elif front:
                if y < 8:
                    t = 11 if 4 <= y < 6 else 14
                elif y < 13:
                    t = 13 if (x + y) % 5 else 14
                    if y == 12:
                        t = 11
                else:
                    t = 14 if e >= 0 else 13
                if y > 20:
                    t = 3
            else:
                head = 11 if n in (0, 6) else 11
                if y < 7 and u > head:                  # helmet and face
                    t = 14 if y < 5 and u < 17 or y < 4 else 11
                    if y == 4 and u > 14:
                        t = 12
                elif u < 8 and y < 17 or y < 9 and u < 8:       # the engine on his back
                    t = (6, 7, 5)[e]
                elif 7 <= y < 12 and u > 14:            # the arm and the gun
                    t = 5 if u > 18 else 11
                elif y > 19:
                    t = 10 if y == 20 else 3
                else:                                   # his clothes
                    t = 14 if e > 0 or (x * 3 + y * 5) % 7 < 3 else 13
            row.append(16 * MAN + t)
        out.append(row)
    return out


def splash(n):
    b = bits(0xA3F0 + 72 * n, 3, 24)
    word = n == 4 or n == 5
    return [[(16 * SPLASH + (10 if word and y < 9 else (8, 10, 6)[lit(b, x, y)])) if c else CLEAR for x, c in enumerate(r)]
            for y, r in enumerate(b)]


if __name__ == '__main__':
    p = colours()
    for n in range(7):
        save('man/fly%d' % n, man(n), p)
    for n in range(6):
        save('man/splash%d' % n, splash(n), p)
