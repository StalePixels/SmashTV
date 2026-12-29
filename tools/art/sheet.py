"""Sheets to look at, in build/: the original beside ours, on the colour of the floor.

    python tools/art/sheet.py GROUP [SCALE]
"""
import glob
from lib import *                                                   # noqa: F401,F403


def main(group, scale=4):
    names = [n for n, i in items.items() if n.split('/')[0] == group and i['kind'] == 'bitmap']
    floor = (20, 24, 90)
    w = max(8 * items[n]['width_bytes'] for n in names)
    h = max(items[n]['height'] for n in names)
    across = max(1, 1500 // ((2 * w + 6) * scale))
    sheet = Image.new('RGB', (across * (2 * w + 6) * scale, -(-len(names) // across) * (h + 3) * scale), (60, 60, 60))
    for k, n in enumerate(names):
        s = Shape(n, holes=group not in ('stage', 'winner', 'gifts'))
        one = Image.new('RGB', (2 * s.w + 2, s.h), floor)
        ours = Image.open(os.path.join(TOP, 'art', n + '.png'))
        pal = ours.getpalette()
        for y in range(s.h):
            for x in range(s.w):
                ink = colours_of(s.cell(x, y))[0]
                if s.kind[y][x]:
                    one.putpixel((x, y), tuple(255 * (ink >> b & 1) for b in (1, 2, 0)) if s.kind[y][x] == 2 else (0, 0, 0))
                v = ours.getpixel((x, y))
                if v != CLEAR:
                    one.putpixel((s.w + 2 + x, y), tuple(pal[3 * v:3 * v + 3]))
        sheet.paste(one.resize((one.width * scale, one.height * scale), 0), (k % across * (2 * w + 6) * scale, k // across * (h + 3) * scale))
    os.makedirs(os.path.join(TOP, 'build', 'sheets'), exist_ok=True)
    sheet.save(os.path.join(TOP, 'build', 'sheets', group + '.png'))


if __name__ == '__main__':
    main(sys.argv[1], int(sys.argv[2]) if len(sys.argv) > 2 else 4)
