"""Paints the pictures on Layer 2: the gifts, the winner and the loading screen to
art/, the stage and the arenas to data/ as masks over the picture that the original
builds from its tiles, with the palettes of all of them.

    python tools/art/scene.py
"""
from lib import *                                                   # noqa: F401,F403

BLACK, B, R, M, G, C, Y, W = range(8)           # the Spectrum's colours


class Screen:
    """Pixels with an ink and a paper, from a function (x, y) -> (bit, attribute)."""

    def __init__(self, w, h, get):
        self.w, self.h = w, h
        self.colour = [[0] * w for _ in range(h)]
        self.half = [[None] * w for _ in range(h)]
        bit = [[get(x, y) for x in range(w)] for y in range(h)]
        for y in range(h):
            for x in range(w):
                on, a = bit[y][x]
                ink, paper = colours_of(a)
                self.colour[y][x] = ink if on else paper
        self.bit = bit
        # a pattern of dots is one tone of two colours
        for y in range(h):
            for x in range(w):
                v, near, far = bit[y][x][0], 0, 0
                for a, b in ((1, 0), (-1, 0), (0, 1), (0, -1)):
                    if 0 <= x + a < w and 0 <= y + b < h:
                        near += bit[y + b][x + a][0] != v
                for a, b in ((1, 1), (-1, -1), (1, -1), (-1, 1)):
                    if 0 <= x + a < w and 0 <= y + b < h:
                        far += bit[y + b][x + a][0] == v
                if near >= 3 and far >= 2:
                    self.half[y][x] = colours_of(bit[y][x][1])

    def tone(self, x, y):
        """(colour, 1 or .5): the colour that a pixel has in a drawing with no dots."""
        h = self.half[y][x]
        if not h:
            return self.colour[y][x], 1
        ink, paper = h
        if ink == BLACK:
            return paper, .5
        return ink, .5 if paper == BLACK else .75

    def flat(self):
        """The tones of all pixels: `area` for the light, by colour alone."""
        self.area = [[self.tone(x, y) for x in range(self.w)] for y in range(self.h)]

    def light(self, x, y, reach):
        c = self.area[y][x][0]

        def run(dx, dy):
            n = 0
            while n < reach and 0 <= x + (n + 1) * dx < self.w and 0 <= y + (n + 1) * dy < self.h and self.area[y + (n + 1) * dy][x + (n + 1) * dx][0] == c:
                n += 1
            return n
        return (run(1, 0) - run(-1, 0) + run(0, 1) - run(0, -1) + .7 * (run(1, 1) - run(-1, -1))) / (2.7 * reach)


def tile_picture(place):
    plan, tiles = at('places/' + place), at('tiles/' + place)

    def get(x, y):
        k = x if x < 128 else 255 - x
        t = tiles + 9 * m[plan + (y >> 3) * 16 + (k >> 3)]
        return m[t + 1 + (y & 7)] >> (~k & 7) & 1, m[t]
    return get


def spectrum(first):
    def get(x, y):
        return (first[(y & 0xC0) << 5 | (y & 7) << 8 | (y & 0x38) << 2 | x >> 3] >> (~x & 7) & 1, first[6144 + (y >> 3) * 32 + (x >> 3)])
    return get


class Palette:
    """The colours from `first` on, in named ramps."""

    def __init__(self, first, **ramps):
        self.colours, self.of = [None] * 256, {}
        if first:
            self.colours[:64] = COMMON
            for k, v in RAMP.items():
                self.of['common_' + k] = list(range(v, v + 8))
        i = first
        for name, (n, *stops) in ramps.items():
            self.of[name] = []
            for c in ramp(*stops, n=n):
                if i == CLEAR:
                    i += 1
                self.colours[i] = c
                self.of[name].append(i)
                i += 1
        assert i <= 256, i
        self.colours = [c or (0, 0, 0) for c in self.colours]
        self.colours[CLEAR] = (7, 0, 7)

    def get(self, name, v):
        r = self.of[name]
        return r[max(0, min(len(r) - 1, int(v * len(r))))]


def mask(name, rows, place):
    """Our index XOR the original's pixel, 0x00 or 0xFF: nothing of ours shows without it."""
    get = tile_picture(place)
    path = os.path.join(TOP, 'data')
    os.makedirs(path, exist_ok=True)
    with open(os.path.join(path, name + '.msk'), 'wb') as f:
        f.write(bytes(rows[y][x] ^ (0xFF if get(x, y)[0] else 0) for y in range(192) for x in range(256)))


# --- the arenas -----------------------------------------------------------------

FLOOR = dict(plate=(8, (0, 0, .8), (0, .4, 1.6), (.6, 1.3, 2.8)))
HUES = {R: (6.6, .6, .6), M: (6, 1, 6), G: (0, 6, 1), C: (.6, 6, 6.6), Y: (6.8, 6, .6), W: (6.4, 6.4, 7), B: (1, 2, 7), BLACK: (3, 3, 4)}


def arena_palette(metal, trim, plate):
    ramps = dict(plate=plate, metal=metal, trim=trim)
    for k, c in HUES.items():
        ramps['line%d' % k] = (3, tuple(v * .26 for v in c), tuple(v * .84 for v in c))
    return Palette(64, **ramps)


def floor(p, x, y):
    """A plate of 16 x 16 with a line of light at its edge. x, y: in the play area."""
    hue = m[at('tables/floor') + (x >> 3)] & 7
    a, b = (x - 8) % 16, y % 16
    if a == 0 or b == 0:
        return p.get('line%d' % hue, .99 if a == 0 and b == 0 else .6)
    if a in (1, 15) or b in (1, 15):
        return p.get('line%d' % hue, 0)
    v = .42 - .1 * (b - 8) / 8 + (.16 if a == 2 or b == 2 else 0) - (.18 if a == 14 or b == 14 else 0)
    if (a, b) in ((4, 4), (12, 4), (4, 12), (12, 12)):
        v += .3
    if (a, b) in ((5, 5), (13, 5), (5, 13), (13, 13)):
        v -= .2
    return p.get('plate', v)


def arena(place, p):
    s = Screen(256, 192, tile_picture(place))
    s.flat()
    out = []
    for y in range(192):
        row = []
        for x in range(256):
            if 16 <= x < 240 and 32 <= y:
                row.append(floor(p, x - 16, y - 32))
                continue
            c, half = s.area[y][x]
            v = .55 + .5 * s.light(x, y, 6)
            if half < 1:
                v -= .2
            if c == BLACK:
                row.append(0 if y < 16 and not 72 < x < 184 else p.get('metal', .08 + .1 * s.light(x, y, 4)))
            elif c == W:
                row.append(p.get('trim', v + .15))
            elif c in (G, R, M, B):
                row.append(p.get({G: 'common_green', R: 'common_red', M: 'common_magenta', B: 'common_blue'}[c], v))
            elif c == Y and place == 'arena1':
                row.append(p.get('common_yellow', v))
            else:
                row.append(p.get('metal', v))
        out.append(row)
    return out


# --- the stage ------------------------------------------------------------------

RAILS = (17, 18, 37, 38, 39, 65, 66, 101, 102, 103)


def stage(p):
    s = Screen(256, 192, tile_picture('stage'))
    s.flat()
    out = []
    for y in range(192):
        row = []
        for x in range(256):
            c, half = s.area[y][x]
            turn = s.light(x, y, 3)
            side = x if x < 128 else 255 - x
            if y in RAILS and c == R:           # the program moves these eight colours along the rail
                row.append(p.of['dash'][side & 7])
                continue
            if 104 <= x < 152 and 48 <= y < 104 and (s.bit[y][x][0] or s.half[y][x]):     # and these seven down the arrow
                row.append(p.of['arrow'][(y >> 3) - 6])
                continue
            if c == BLACK:
                row.append(p.get('steel', .02 + .12 * max(0, turn)))
            elif c == C:
                depth = .35 + .5 * y / 192 
                row.append(p.get('floor', depth + .18 * turn - (.2 if half < 1 else 0)))
            elif c == B:
                row.append(p.get('wall', .7 - .3 * (y % 48) / 48 + .3 * turn - (.2 if half < 1 else 0)))
            elif c == G:
                fold = (x if x < 128 else 255 - x) % 7
                row.append(p.get('curtain', .3 + .09 * abs(fold - 3) + .2 * turn + .25 * (1 - y / 192)))
            elif c == R:
                row.append(p.get('rail', .6 + .4 * turn))
            elif c == Y:
                row.append(p.get('lamp', .7 + .4 * turn - (.25 if half < 1 else 0)))
            elif c == W:
                row.append(p.get('steel', .85 + .3 * turn))
            else:
                row.append(p.get('common_magenta', .6 + .4 * turn))
        out.append(row)
    return out


# --- the winner -----------------------------------------------------------------

def winner(name, p):
    i = items['winner/' + name]
    a, c = at('winner/' + name), at('colours/winner_' + name)
    s = Screen(48, 136, lambda x, y: (m[a + y * 6 + (x >> 3)] >> (~x & 7) & 1, m[c + (y >> 3) * 6 + (x >> 3)]))
    s.flat()
    out = []
    for y in range(i['height']):
        row = []
        for x in range(48):
            k, half = s.area[y][x]
            v = .56 + .42 * s.light(x, y, 7) - (.24 if half < 1 else 0)
            desk = y >= 94
            if k == B:
                row.append(p.get('sky', .1 + .75 * y / 110))
            elif k == BLACK:
                row.append(p.get('skin', .03) if not desk else p.get('desk', .04))
            elif k == R:
                row.append(p.get('skin', v) if y < 126 else p.get('common_red', v))
            elif k == C and not desk:
                row.append(p.get('sky', .95))
            else:
                row.append(p.get({C: 'desk', Y: 'gold', M: 'light', W: 'white', G: 'common_green'}[k], v + .05))
        out.append(row)
    return out


# --- the gifts ------------------------------------------------------------------

def gift(name):
    s = Shape(name, holes=False)
    t = tones(s)
    n = items[name]['number']
    seen, todo = set(), [(x, y) for x in range(16) for y in (0, 15)] + [(x, y) for y in range(16) for x in (0, 15)]
    while todo:                                 # the black around it is a hole, but in the plan
        x, y = todo.pop()
        if (x, y) in seen or not (0 <= x < 16 and 0 <= y < 16) or s.kind[y][x] == 2:
            continue
        seen.add((x, y))
        todo += [(x + 1, y), (x - 1, y), (x, y + 1), (x, y - 1)]
    plan = n < 7 or n > 16
    names = {B: 'blue', R: 'red', M: 'magenta', G: 'green', C: 'cyan', Y: 'yellow', W: 'grey', BLACK: 'grey'}
    out = []
    for y in range(16):
        row = []
        for x in range(16):
            if t[y][x] == 'dark':
                row.append(0 if plan or (x, y) not in seen else CLEAR)
                continue
            v = 4.6 + 2.8 * light(t, 16, 16, x, y) - (1.5 if t[y][x] == 'half' else 0)
            row.append(RAMP[names[colours_of(s.cell(x, y))[0]]] + max(2, min(7, int(v))))
        out.append(row)
    return out


# --- the loading screen ---------------------------------------------------------

# where yellow is skin and not sand or light: boxes of x, y, x, y
SKIN = ((88, 34, 148, 118), (84, 118, 108, 192), (132, 118, 148, 164), (146, 95, 200, 192), (14, 104, 36, 134), (196, 170, 232, 184))


def loading():
    data = open(original.FILE, 'rb').read()[original.SCREEN_AT:][:6912]
    p = Palette(0, black=(8, (0, 0, 0), (1.4, 1.2, 1.6)), red=(36, (1, 0, 0), (5.4, 0, 0), (7, 2.6, 1)), gold=(36, (1.4, .5, 0), (5.6, 3.6, .2), (7, 6.6, 2.4)),
                skin=(40, (1.4, .5, .2), (5, 2.6, 1.3), (7, 5.4, 3.6)), cyan=(28, (0, .8, 1.4), (0, 4, 5.4), (4, 7, 7)), green=(20, (0, .8, 0), (0, 4.4, .6), (3.6, 7, 1.6)),
                white=(32, (1, 1, 1.6), (4.6, 4.6, 5.4), (7, 7, 7)), blue=(20, (0, 0, 1.2), (.4, 1, 6), (3, 5, 7)))
    s = Screen(256, 192, spectrum(data))
    s.flat()
    names = {BLACK: 'black', B: 'blue', R: 'red', M: 'red', G: 'green', C: 'cyan', Y: 'gold', W: 'white'}
    out = []
    for y in range(192):
        row = []
        for x in range(256):
            k, half = s.area[y][x]
            n = names[k]
            if n in ('gold', 'white') and any(a <= x < c and b <= y < d for a, b, c, d in SKIN):
                n = 'skin'
            v = .58 + .4 * s.light(x, y, 10) - (.26 if half < 1 else 0)
            if k == BLACK:
                v = .1 + .5 * max(0, s.light(x, y, 6))
            elif n == 'skin' and k == W:
                v += .22
            elif n == 'gold':
                v += .25 * (y / 192 - .5)
            row.append(p.get(n, v))
        out.append(row)
    save('loading/screen', out, p.colours)


def main():
    save_palette = {}
    metal = dict(arena1=(20, (0, .6, 1), (0, 3.4, 4.4), (3.4, 7, 7)), arena2=(20, (1, .5, 0), (4.6, 2.8, 0), (7, 6.4, 2.4)), arena3=(20, (1, 0, .3), (4.4, .3, 1), (7, 3, 3)))
    plate = dict(arena1=(8, (0, 0, .8), (0, .5, 1.8), (.8, 1.6, 3.2)), arena2=(8, (.5, .2, 0), (1.5, .8, .4), (2.8, 1.8, 1)), arena3=(8, (.3, 0, .5), (1, .2, 1.4), (2.2, .8, 2.6)))
    trim = (10, (2, 2, 3), (6, 6, 6.6), (7, 7, 7))
    places = {n: arena_palette(metal[n], trim, plate[n]) for n in metal}
    for n in ('arena1', 'arena2'):
        rows = arena(n, places[n])
        mask(n, rows, n)
        save('places/' + n, rows, places[n].colours)
    save('places/arena3', rows, places['arena3'].colours)
    places['stage'] = Palette(64, floor=(40, (0, 1.6, 2.4), (.4, 4, 5), (4, 7, 7)), wall=(28, (0, 0, 1), (.4, .8, 5), (2, 3.4, 7)), curtain=(28, (0, .8, 0), (0, 3.6, .8), (2.6, 7, 1.4)),
                              dash=(8, (2, 0, 0), (7, 1, 0), (7, 5, 3)), arrow=(7, (0, 1, 2), (0, 2, 3)), rail=(12, (1.6, 0, 0), (7, 1, 0), (7, 4, 2)), lamp=(16, (2, 1, 0), (7, 5, 0), (7, 7, 4)), steel=(24, (0, 0, 0), (3, 3, 4), (7, 7, 7)))
    rows = stage(places['stage'])
    mask('stage', rows, 'stage')
    save('places/stage', rows, places['stage'].colours)
    print('stage: dash from %d, arrow from %d' % (places['stage'].of['dash'][0], places['stage'].of['arrow'][0]))
    places['winner'] = Palette(64, sky=(32, (0, 0, 1), (.4, .4, 4), (3, 2, 7)), skin=(36, (.8, .2, 0), (4.6, 2.2, 1), (7, 5.2, 3.4)), desk=(28, (0, .6, 1), (0, 3.6, 4.6), (4, 7, 7)),
                               gold=(24, (1.6, .8, 0), (6, 4.2, 0), (7, 7, 3)), light=(20, (1.6, 0, 1.6), (5.6, .8, 5.6), (7, 4.6, 7)), white=(20, (2, 2, 3), (5, 5, 6), (7, 7, 7)))
    for n in ('waits', 'wins'):
        save('winner/' + n, winner(n, places['winner']), places['winner'].colours)
    for n in items:
        if n.startswith('gifts/'):
            save(n, gift(n), COMMON + [(0, 0, 0)] * 163 + [(7, 0, 7)] + [(0, 0, 0)] * 28)
    loading()


if __name__ == '__main__':
    main()
