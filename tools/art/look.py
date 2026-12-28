"""The colours of the game, and what all painting programs share.

A colour is three digits, red, green and blue, 0 to 7. The cells of a level are drawn by the
tilemap: a cell has the 15 colours of one group, and colour 0 of a group shows the sky."""
import os
import sys

from PIL import Image

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.join(HERE, '..', '..')
sys.path.insert(0, os.path.join(ROOT, 'tools', 'map'))
from orig import Memory                                                      # noqa: E402

mem = Memory()
m = mem.m
CLEAR = 227

STEEL, WALL, LEAF, EARTH, WATER, WOOD, MARK, ARMY, WHITE, TANK, TOWER, HOUSE, SPARK, DECK, _, SIGN = range(16)

# Colours 1 to 15 of each group.
GROUPS = {
    STEEL: '001 112 223 334 445 556 667 210 321 431 542 540 762 200 777',
    WALL:  '001 111 321 432 543 653 664 775 777 012 124 246 467 333 555',
    LEAF:  '010 011 020 030 131 241 252 463 674 100 210 321 431 542 653',
    EARTH: '100 210 211 321 431 542 653 764 775 020 131 241 352 333 444',
    WATER: '001 002 003 013 014 025 036 147 257 367 577 777 023 034 145',
    WOOD:  '100 210 211 321 421 431 532 542 643 653 754 000 111 432 222',
    MARK:  '100 200 400 600 720 740 760 774 777 001 113 235 333 555 420',
    ARMY:  '000 010 110 120 130 231 241 351 462 573 111 222 333 555 740',
    WHITE: '001 112 222 333 444 555 666 776 777 400 610 740 760 246 135',
    TANK:  '100 200 300 410 510 620 731 743 765 001 111 222 333 760 540',
    TOWER: '001 012 113 124 235 346 456 567 667 777 222 333 110 540 620',
    HOUSE: '001 011 112 122 123 233 234 345 456 760 762 540 321 210 432',
    SPARK: '003 015 027 047 157 267 477 577 677 777 407 527 637 747 767',
    DECK:  '000 111 112 222 223 333 334 444 555 666 540 760 762 321 432',
    SIGN:  '000 111 333 444 555 666 777 200 400 600 720 740 760 772 013',
}
# The second set of characters, for the levels in the north.
NORTH = {
    WALL:  '001 111 311 421 531 641 652 763 775 011 122 234 456 333 555',
    EARTH: '100 200 210 310 420 530 640 652 763 020 030 141 252 346 777',
    WATER: '001 002 012 013 024 035 046 156 266 377 577 777 023 034 145',
    TANK:  '001 002 003 104 205 306 416 527 647 101 211 322 333 707 505',
    LEAF:  '010 011 020 030 040 141 251 362 573 100 210 321 431 542 653',
}


def rgb(t):
    return tuple(int(c) * 255 // 7 for c in t)


def table(groups):
    """A palette of 256 colours for the tilemap."""
    out = [(0, 0, 0)] * 256
    for g, t in groups.items():
        for i, c in enumerate(t.split()):
            out[16 * g + 1 + i] = rgb(c)
    out[CLEAR] = (255, 0, 255)
    return out


CELLS = [table(GROUPS), table({**GROUPS, **NORTH})]


def bits(a, wide, high, screen=False):
    """The original's pixels: rows of 0 and 1."""
    out = []
    for y in range(high):
        r = a + ((y & 0xC0) << 5 | (y & 7) << 8 | (y & 0x38) << 2 if screen else y * wide)
        out.append([m[r + x // 8] >> (7 - x % 8) & 1 for x in range(wide * 8)])
    return out


def save(name, rows, colours):
    """rows: lists of indexes. The PNG has the palette, and 227 is clear."""
    im = Image.new('P', (len(rows[0]), len(rows)))
    im.putpalette([v for c in colours for v in c])
    im.putdata([v for r in rows for v in r])
    path = os.path.join(ROOT, 'art', name + '.png')
    os.makedirs(os.path.dirname(path), exist_ok=True)
    im.save(path)
