"""The original's memory, from the disk image, with the place of each byte in the file.

The loader of the disk is a Speedlock for the +3. It reads three files with sectors of 512
bytes, as the table in sector 9 of track 3 says, and moves the second one up by 0x400. The
data is plain.

    python3 tools/map/orig.py OUT           writes 65536 bytes, as at the start of the game
"""
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
DISK = os.path.join(HERE, '..', '..', 'original', 'Action Force.dsk')
AT = {1: 0x4000, 2: 0x6200, 3: 0xC000}


def disk():
    with open(DISK, 'rb') as f:
        return f.read()


def sectors(d):
    """{(track, id): (offset, length)}"""
    out, at = {}, 256
    for t in range(d[0x30]):
        size = d[0x34 + t] * 256
        if not size:
            continue
        p = at + 256
        for i in range(d[at + 0x15]):
            s = d[at + 0x18 + 8 * i:at + 0x20 + 8 * i]
            n = s[6] | s[7] << 8
            out[t, s[2]] = (p, n)
            p += n
        at += size
    return out


def files(d):
    """{number: [(offset, length), ...]}, neighbours joined"""
    sec = sectors(d)
    table = d[sec[3, 9][0]:][:12]
    out = {}
    for i in range(3):
        n, t, s, count = table[4 * i:4 * i + 4]
        p = out[n] = []
        for _ in range(count):
            o, length = sec[t, s]
            if p and sum(p[-1]) == o:
                p[-1] = (p[-1][0], p[-1][1] + length)
            else:
                p.append((o, length))
            s += 1
            if s == 10:
                s, t = 1, t + 1
    return out


class Memory:
    def __init__(self):
        self.disk = d = disk()
        self.m = bytearray(65536)
        self.at = [None] * 65536            # the offset in the file of each address
        self.files = files(d)
        for n, pieces in self.files.items():
            a = AT[n]
            for o, length in pieces:
                self.m[a:a + length] = d[o:o + length]
                self.at[a:a + length] = range(o, o + length)
                a += length

    def word(self, a):
        return self.m[a] | self.m[a + 1] << 8

    def pieces(self, a, length):
        out = []
        for i in range(a, a + length):
            o = self.at[i]
            if o is None:
                raise SystemExit('%04x is not in the file' % i)
            if out and sum(out[-1]) == o:
                out[-1][1] += 1
            else:
                out.append([o, 1])
        return out


if __name__ == '__main__':
    with open(sys.argv[1], 'wb') as f:
        f.write(Memory().m)
