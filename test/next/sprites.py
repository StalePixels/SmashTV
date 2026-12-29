"""Every thing in the sprite hardware: what the rules show in a pass, against the
memory of the sprites and their patterns. A thing is right when all its tiles are
there, with their patterns, colours and mirror, at most a step from its place.

    python test/next/sprites.py record FOLDER [ROOM] [SECONDS]      plays, needs the emulator
    python test/next/sprites.py check FOLDER                        compares, needs Pillow and art/
"""
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
TOP = os.path.join(HERE, '..', '..')
sys.path.insert(0, HERE)
sys.dont_write_bytecode = True
FROM = 1700
ONE = 8 + 176 + 1024 + 16384


def record(folder, room, seconds):
    import play
    os.makedirs(folder, exist_ok=True)
    print(play.run(folder, seconds, SPRITES=os.path.join(os.path.abspath(folder), 'sprites'), KEYS='1000:SPACE 1150:3 1290:SPACE 1500:SPACE',
                   BOT=1, TOUGH=1, FROM=FROM, ROOM=room, SEED=room)[-200:])


def tiles():
    """For each picture: its colours, its tiles as (x, y, pattern)."""
    from PIL import Image
    sys.path.insert(0, os.path.join(TOP, 'tools', 'map'))
    import json
    out = {}
    for i in json.load(open(os.path.join(TOP, 'tools', 'map', 'map.json'))):
        part = i['id'].split('/')[0]
        path = os.path.join(TOP, 'art', i['id'] + '.png')
        if i['kind'] != 'bitmap' or part in ('gifts', 'winner', 'stage', 'unused') or not os.path.exists(path):
            continue
        im = Image.open(path)
        w, h, px = im.width, im.height, im.load()
        used = [(x, y) for y in range(h) for x in range(w) if px[x, y] != 227]
        x0, x1, y0, y1 = min(x for x, _ in used), max(x for x, _ in used), min(y for _, y in used), max(y for _, y in used)
        x0, y0 = x0 if x1 - x0 < 16 else 0, y0 if y1 - y0 < 16 else 0
        found = []
        for ty in (y0, y0 + 16):
            for tx in (x0, x0 + 16):
                v = [px[tx + a, ty + b] if tx + a < w and ty + b < h else 227 for b in range(16) for a in range(16)]
                if any(c != 227 for c in v):
                    v = [3 if c == 227 else c & 15 for c in v]
                    found.append((tx, ty, bytes(v[k] << 4 | v[k + 1] for k in range(0, 256, 2))))
        out[part == 'small', i['number']] = (px[used[0]] >> 4, w, found)
    return out


def check(folder):
    pictures = tiles()
    data = open(os.path.join(folder, 'sprites'), 'rb').read()
    bad, seen, most, blasts = [], 0, 0, 0
    for k in range(0, len(data) - ONE + 1, ONE):
        s = data[k:k + ONE]
        attr, pattern = s[184:1208], s[1208:]
        have = {}
        for n in range(128):
            a = attr[8 * n:8 * n + 8]
            if a[3] & 0x80:
                p = pattern[(a[3] & 63) * 256 + (128 if a[4] & 0x40 else 0):][:128]
                have.setdefault((p, a[2] >> 4, a[2] >> 3 & 1), []).append((a[0] + 256 * (a[2] & 1), a[1]))
        want = [(s[8 + 4 * n:12 + 4 * n]) for n in range(44) if s[8 + 4 * n] != 0xFF]
        if s[0] != 0xFF:
            want.append(bytes((s[0], s[2], s[3], 0x10 | (s[1] >> 7 if not s[4] else 0))))
        count = 0
        for picture, x, y, flags in want:
            small = not flags & 0x10
            colours, w, found = pictures[small, picture]
            mirror = int(bool(flags & 0x81))
            count += len(found)
            places = None
            for tx, ty, p in found:
                at = {(sx - (w - 16 - tx if mirror else tx) - 32, sy - ty - 32) for sx, sy in have.get((p, colours, mirror), [])}
                places = at if places is None else places & at
            x = x - 256 if x > 127 else x
            seen += 1
            if not any(abs(px - 8 * x) <= 32 and abs(py - 8 * y) <= 32 for px, py in places):
                if 0x1D <= picture <= 0x22:
                    blasts += 1                 # these go first when there are too many
                else:
                    bad.append('sample %d: picture %02x at %d,%d flags %02x is not there: %s' % (k // ONE, picture, x, y, flags, sorted(places)[:4]))
        most = max(most, count)
    print('%s: %d samples, %d things, %d sprites at most, %d wrong, %d blasts left out' % (folder, len(data) // ONE, seen, most, len(bad), blasts))
    print('\n'.join(bad[:6]))
    return bad or not seen


if __name__ == '__main__':
    if sys.argv[1] == 'record':
        record(sys.argv[2], int(sys.argv[3]) if len(sys.argv) > 3 else 3, sys.argv[4] if len(sys.argv) > 4 else '50')
    else:
        sys.exit(bool(check(sys.argv[2])))
