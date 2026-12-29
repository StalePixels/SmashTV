"""Paints everything that moves, to art/. Each picture has the 16 colours of one
slice of the palette of the sprites, and number 3 of each slice is the hole.

    python tools/art/sprites.py
"""
from lib import *                                                   # noqa: F401,F403

# in a slice: 0 black, 1 the dark edge, 2 4 5 6, 7 to 10 and 11 to 14 three ramps, 15 the brightest
PLACES = ((2, 4, 5, 6), (7, 8, 9, 10), (11, 12, 13, 14))

STEEL = ((1, 1, 2), (3, 3, 4), (6, 6, 7))
WHITE = ((2, 2, 3), (5, 5, 6), (7, 7, 7))
GOLD = ((2, 1, 0), (6, 4, 0), (7, 7, 2))
SKIN = ((2, .8, .4), (5, 3, 1.6), (7, 5.4, 3.6))
GREEN = ((0, 1.4, 0), (0, 4, .6), (3, 7, 1.4))
OLIVE = ((1, 1.2, 0), (3, 3.4, .6), (5, 6, 2))
RED = ((1.6, 0, 0), (5, 0, 0), (7, 3, 1.6))
CYAN = ((0, 1.4, 2), (0, 4, 5), (3, 7, 7))
BLUE = ((0, 0, 1.6), (.6, 1.6, 5), (3, 5, 7))
PINK = ((1.4, 0, 1.4), (5, .6, 5), (7, 4, 7))
BONE = ((2, 1.6, 1), (5, 4.4, 3.4), (7, 7, 5.6))

# a slice: its three materials
SLICES = [
    ('hero', WHITE, GOLD, GREEN), ('field', CYAN, STEEL, RED), ('ring', GOLD, GREEN, BONE), ('gunship', PINK, GOLD, WHITE),
    ('box', CYAN, GOLD, STEEL), ('box2', GREEN, GOLD, RED), ('droid', RED, GOLD, STEEL), ('people', SKIN, BLUE, BONE),
    ('eye', CYAN, GREEN, WHITE), ('mutoid', CYAN, SKIN, GREEN), ('head', SKIN, PINK, STEEL), ('host', RED, SKIN, WHITE),
    ('scarface', CYAN, STEEL, GOLD), ('skull', BONE, BLUE, PINK), ('small', GOLD, CYAN, WHITE), ('blast', RED, GOLD, WHITE)]
NUMBER = {s[0]: n for n, s in enumerate(SLICES)}

# which slice, and which of its materials each ink of the original is: 1 blue ... 7 white
KINDS = [
    (('hero/up', 'hero/down', 'hero/right', 'hero/dead'), 'hero', {7: 0, 6: 1, 4: 2, 0: 0}),
    (('hero/shield', 'hero/saw', 'room/exit'), 'field', {0: 0, 6: 1, 7: 1, 5: 0, 2: 2}),
    (('foe/ring', 'foe/beetle'), 'ring', {6: 0, 4: 1, 7: 2, 0: 2}),
    (('foe/gunship', 'foe/mine'), 'gunship', {3: 0, 6: 1, 7: 2, 0: 2}),
    (('prize/triple', 'prize/bomb', 'prize/spray', 'prize/saws'), 'box', {5: 0, 6: 1, 7: 2, 0: 2}),
    (('prize/shield', 'prize/cash', 'prize/life'), 'box2', {4: 0, 6: 1, 2: 2, 0: 1}),
    (('prize/gift',), 'gunship', {3: 0, 6: 1, 7: 2, 0: 2}),
    (('prize/gold',), 'box', {5: 0, 6: 1, 7: 2, 0: 2}),
    (('foe/ball', 'foe/droid'), 'droid', {2: 0, 6: 1, 7: 2, 0: 2}),
    (('foe/fat', 'foe/runner'), 'people', {6: 0, 7: 2, 0: 1}),
    (('foe/worm',), 'skull', {7: 0, 0: 0}),
    (('foe/eye',), 'eye', {5: 0, 4: 1, 7: 2, 0: 2}),
    (('foe/tank',), 'mutoid', {4: 2, 6: 1, 7: 1, 5: 0, 0: 0}),
    (('mutoid/head', 'mutoid/hurt'), 'head', {6: 0, 3: 1, 7: 0, 2: 1, 0: 2}),
    (('mutoid',), 'mutoid', {5: 0, 7: 0, 6: 1, 4: 2, 2: 2, 0: 0}),
    (('host/head', 'host/hurt'), 'host', {6: 1, 2: 0, 7: 2, 0: 2}),
    (('host',), 'host', {2: 0, 6: 1, 7: 2, 5: 2, 0: 2}),
    (('scarface',), 'scarface', {5: 0, 7: 1, 6: 2, 3: 2, 4: 2, 0: 1}),
    (('skull',), 'skull', {7: 0, 5: 1, 0: 0}),
    (('cobra/fire',), 'blast', {2: 0, 0: 0}),
    (('cobra',), 'skull', {3: 2, 6: 0, 0: 2}),
    (('small',), 'small', {6: 0, 5: 1, 7: 2, 0: 2}),
    (('blast',), 'blast', {2: 0, 7: 2, 6: 1, 0: 0}),
    (('stage/girl',), 'people', {7: 0}), (('stage',), 'hero', {7: 1}),
]


def palette():
    out = []
    for name, *materials in SLICES:
        s = [(0, 0, 0)] * 16
        dark = [min(c[0][k] for c in materials) * .5 for k in range(3)]
        s[1] = tuple(dark)
        s[3] = (7, 0, 7)
        for place, stops in zip(PLACES, materials):
            for i, c in zip(place, ramp(*stops, n=4)):
                s[i] = c
        s[15] = (7, 7, 7)
        out += s
    return out


def kind_of(name):
    for names, slice_, inks in KINDS:
        if name.startswith(names):
            return slice_, inks
    raise SystemExit('no colours for ' + name)


def paint(name, solid=()):
    s = Shape(name, holes=not name.startswith('stage'))
    slice_, inks = kind_of(name)
    base = 16 * NUMBER[slice_]
    if name.startswith('stage'):
        outline(s)
    t = tones(s)
    part = name.split('/')[0]
    out = []
    for y in range(s.h):
        row = []
        for x in range(s.w):
            k = t[y][x]
            if k == 'hole':
                row.append(base if (x, y) in solid else CLEAR)
                continue
            ink = colours_of(s.cell(x, y))[0]
            place = PLACES[dress(name, y) if part == 'stage' else inks.get(ink, 0)]
            if k == 'dark' and name.startswith(('foe/ball', 'foe/worm')):
                row.append(base + 1)        # its shadow
                continue
            if (part == 'prize' or name.startswith('foe/ball')) and ink == 0:
                row.append(base)
                continue
            if k == 'dark':
                row.append(base + dark(s, t, x, y, place))
                continue
            v = 2.15 + 1.75 * light(t, s.w, s.h, x, y) - (.9 if k == 'half' else 0)
            if y > s.h * .7:
                v -= .3
            if name.startswith('blast/') and 'splinter' not in name:
                row.append(base + fire(s, x, y))
                continue
            v = max(0, min(3.99, v))
            row.append(base + (15 if v > 3.4 and ink == 7 else place[int(v)]))
        if part == 'scarface':
            row = [base + 1 if v == base else v for v in row]
            for x in range(s.w):                # its eyes: number 0 of the slice, which the program changes
                if (name, x >> 3, y >> 3) in EYES and s.kind[y][x] < 2:
                    row[x] = base
        out.append(row)
    return out


EYES = {('scarface/helmet0', 2, 2), ('scarface/brow', 0, 2)}


def dress(name, y):
    """The people of the stage: the player's helmet, suit and legs; hair, skin and a
    swimsuit."""
    if 'girl' in name:
        return 2 if y < 9 else 1 if y in (10, 11, 12, 15, 16) else 0
    return 0 if y < 9 else 1 if y < 16 else 2


def dark(s, t, x, y, place):
    """A dark pixel: the edge, a line inside, or a large dark area with a little light."""
    n = sum(s.get(x + a, y + b) == 2 for a, b in ((1, 0), (-1, 0), (0, 1), (0, -1)))
    if n >= 2:
        return 1
    wide = all(s.get(x + a, y + b) == 1 for a, b in ((1, 0), (-1, 0), (0, 1), (0, -1)))
    if wide:
        return place[0] if light(t, s.w, s.h, x, y, ('dark',), 2) > .1 else 1
    if n == 0 and s.get(x, y + 1) == 1 and s.get(x, y - 1) == 0:
        return place[0]
    return 0 if n == 0 else 1


def fire(s, x, y):
    """Hot in the middle."""
    d = ((x - 11.5) ** 2 + (y - 11.5) ** 2) ** .5
    v = 13 - d * 1.15 + ((x * 7 + y * 13) % 5 - 2) * .5
    order = (1, 2, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15)
    return order[max(3, min(13, int(v)))]


def outline(s):
    """The people of the stage are lines with nothing around them: a dark edge, and
    what the lines close in is dark too."""
    seen, todo = set(), [(x, y) for x in range(-1, s.w + 1) for y in (-1, s.h)] + [(x, y) for y in range(s.h) for x in (-1, s.w)]
    while todo:
        x, y = todo.pop()
        if (x, y) in seen or not (-1 <= x <= s.w and -1 <= y <= s.h) or s.get(x, y) == 2:
            continue
        seen.add((x, y))
        todo += [(x + 1, y), (x - 1, y), (x, y + 1), (x, y - 1)]
    for x, y in seen:
        if 0 <= x < s.w and 0 <= y < s.h and not any(s.get(x + a, y + b) == 2 for a, b in ((1, 0), (-1, 0), (0, 1), (0, -1))):
            s.kind[y][x] = 0


def closed():
    """The holes of each part of a boss that are inside the whole of it. The original
    draws these parts with no holes, so they are black."""
    big = {i['number']: i['id'] for i in items.values() if i['kind'] == 'bitmap' and i.get('width_bytes') == 3 and 'number' in i and not i['id'].startswith('stage')}
    out = {}
    for i in items.values():
        if i['kind'] != 'crowd' or i['id'] == 'boss/room15':
            continue
        a, whole, parts = int(i['address'], 16) + 3, {}, []
        for k in range(i['count']):
            x, y, flags, n, script = m[a + 5 * k:a + 5 * k + 5]
            if script != 0xFF:
                continue
            s = Shape(big[n])
            parts.append((big[n], x * 8, y * 8, flags & 0x81))
            for py in range(24):
                for px in range(24):
                    whole[x * 8 + (23 - px if flags & 0x81 else px), y * 8 + py] = s.kind[py][px]
        seen, todo = set(), [(x, y) for x in range(40, 256) for y in (40, 200)]
        while todo:
            p = todo.pop()
            if p in seen or whole.get(p) or not (40 <= p[0] < 256 and 40 <= p[1] <= 200):
                continue
            seen.add(p)
            todo += [(p[0] + 1, p[1]), (p[0] - 1, p[1]), (p[0], p[1] + 1), (p[0], p[1] - 1)]
        for name, x, y, mirror in parts:
            out.setdefault(name, set()).update(
                (px, py) for py in range(24) for px in range(24) if (x + (23 - px if mirror else px), y + py) not in seen)
    return out


def main():
    solid = closed()
    p = palette()
    for i in items.values():
        part = i['id'].split('/')[0]
        if i['kind'] == 'bitmap' and part in ('hero', 'foe', 'room', 'prize', 'mutoid', 'scarface', 'skull', 'host', 'cobra', 'blast', 'small', 'stage'):
            save(i['id'], paint(i['id'], solid.get(i['id'], ())), p)


if __name__ == '__main__':
    main()
