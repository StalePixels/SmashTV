"""What the painters share: the original's pixels, light, ramps, and PNGs."""
import json
import os
import sys

from PIL import Image

HERE = os.path.dirname(os.path.abspath(__file__))
TOP = os.path.join(HERE, '..', '..')
sys.dont_write_bytecode = True
sys.path.insert(0, os.path.join(TOP, 'tools', 'map'))
import original                                                     # noqa: E402

CLEAR = 227
m = original.memory()
items = {i['id']: i for i in json.load(open(os.path.join(TOP, 'tools', 'map', 'map.json')))}


def at(name):
    return int(items[name]['address'], 16)


def rgb(c):
    """Three levels of 0 to 7 as the Next shows them."""
    return tuple(max(0, min(7, round(v))) * 255 // 7 for v in c)


def ramp(*stops, n):
    """n colours through the stops."""
    out = []
    for i in range(n):
        t = i * (len(stops) - 1) / max(1, n - 1)
        k = min(int(t), len(stops) - 2)
        out.append(tuple(a + (b - a) * (t - k) for a, b in zip(stops[k], stops[k + 1])))
    return out


def colours_of(attribute):
    """(ink, paper) of an attribute: 0 to 7."""
    return attribute & 7, attribute >> 3 & 7


class Shape:
    """A picture of the original: `kind[y][x]` is 0 for a hole, 1 for dark, 2 for
    ink. `cell` gives the attribute at a pixel."""

    def __init__(self, name, holes=True, attributes=None):
        i = items[name]
        self.w, self.h = 8 * i['width_bytes'], i['height']
        a, n = at(name), i['width_bytes']
        table = at('tables/holes')
        self.kind = []
        for y in range(self.h):
            row = []
            for x in range(self.w):
                b = m[a + y * n + (x >> 3)]
                bit = 0x80 >> (x & 7)
                row.append(2 if b & bit else 0 if holes and m[table + b] & bit else 1)
            self.kind.append(row)
        c = attributes or 'colours/' + name.replace('/', '_')
        self.attr = [m[at(c) + k] for k in range(items[c]['pieces'][0]['length'])] if c in items else None

    def get(self, x, y):
        return self.kind[y][x] if 0 <= x < self.w and 0 <= y < self.h else 0

    def cell(self, x, y):
        return self.attr[(y >> 3) * (self.w >> 3) + (x >> 3)] if self.attr else 7

    def dots(self, x, y):
        """A pixel in a pattern of single dots: half a tone in the original."""
        v = self.get(x, y) == 2
        near = [(self.get(x + a, y + b) == 2) != v for a, b in ((1, 0), (-1, 0), (0, 1), (0, -1)) if 0 <= x + a < self.w and 0 <= y + b < self.h]
        far = [(self.get(x + a, y + b) == 2) == v for a, b in ((1, 1), (-1, -1), (1, -1), (-1, 1)) if 0 <= x + a < self.w and 0 <= y + b < self.h]
        return len(near) > 1 and sum(near) >= len(near) - 1 and sum(far) >= max(1, len(far) - 2)


def tones(s):
    """'hole', 'dark', 'ink' or 'half' for each pixel: a pattern of dots is one plain
    tone, and a single dark dot in it too."""
    out = [[('hole', 'dark', 'ink')[k] for k in row] for row in s.kind]
    dotted = {(x, y) for y in range(s.h) for x in range(s.w) if s.dots(x, y)}
    dotted = {(x, y) for x, y in dotted if sum((x + a, y + b) in dotted for a in (-1, 0, 1) for b in (-1, 0, 1)) > 3}
    for _ in range(2):                      # the edge of the pattern, and dots that are missing in it
        dotted |= {(x, y) for y in range(s.h) for x in range(s.w)
                   if s.kind[y][x] and sum((x + a, y + b) in dotted for a, b in ((1, 0), (-1, 0), (0, 1), (0, -1))) >= 3}
    for x, y in dotted:
        out[y][x] = 'half'
    return out


def light(t, w, h, x, y, solid=('ink', 'half'), reach=3):
    """-1 to 1: how much the surface turns to the light at the top left. The surface
    is round towards the edges of each area."""
    def on(a, b):
        return 0 <= a < w and 0 <= b < h and t[b][a] in solid

    def run(dx, dy):
        n = 0
        while n < reach and on(x + (n + 1) * dx, y + (n + 1) * dy):
            n += 1
        return n
    v = (run(1, 0) - run(-1, 0)) + (run(0, 1) - run(0, -1)) + .7 * (run(1, 1) - run(-1, -1))
    return v / (2.7 * reach)


def save(name, rows, palette):
    """rows of indexes to art/<name>.png."""
    path = os.path.join(TOP, 'art', name + '.png')
    os.makedirs(os.path.dirname(path), exist_ok=True)
    im = Image.new('P', (len(rows[0]), len(rows)))
    im.putpalette([v for c in palette for v in rgb(c)])
    im.putdata([v for row in rows for v in row])
    im.save(path)


# the colours 0 to 63 of every place on Layer 2: src/view/view.h has their names
COMMON = (ramp((0, 0, 0), (7, 7, 7), n=8) + ramp((0, 0, 1), (0, 1, 5), (2, 5, 7), n=8) + ramp((1, 0, 0), (6, 0, 0), (7, 4, 2), n=8)
          + ramp((1.6, .6, 0), (6, 4, 0), (7, 7, 3), n=8) + ramp((0, 1, 0), (0, 5, 1), (4, 7, 3), n=8) + ramp((0, 1, 1.5), (0, 5, 6), (4, 7, 7), n=8)
          + ramp((1, 0, 1), (5, 0, 5), (7, 4, 7), n=8) + ramp((1.6, .6, .3), (5, 2.6, 1.4), (7, 5.4, 4), n=8))
RAMP = dict(grey=0, blue=8, red=16, yellow=24, green=32, cyan=40, magenta=48, skin=56)
