"""The bosses put together, in build/sheets/bosses.png, to look at."""
from lib import *                                                   # noqa: F401,F403

SCALE = 3
big = {i['number']: n for n, i in items.items() if i['kind'] == 'bitmap' and i.get('width_bytes') == 3 and 'number' in i and not n.startswith('stage')}
sheet = Image.new('RGB', (1260, 420), (20, 24, 90))
left = 0
for name, face in (('boss/room08', 0x1C), ('boss/room16', 0), ('boss/second', 0), ('boss/arena3', 0x4D), ('boss/room15', 0)):
    a, k = at(name) + 3, items[name]['count']
    for i in range(k):
        x, y, flags, n, script = m[a + 5 * i:a + 5 * i + 5]
        if name == 'boss/room15':
            x, y, n = [(8, 8 + i, 0x44) if i < 8 else (8, 14, 0x42), (8, 17, 0x43), (11, 14, 0x58), (11, 17, 0x59)][max(0, i - 8)] if i < 12 else (8, 8, 0x44)
        im = Image.open(os.path.join(TOP, 'art', big[n if script == 0xFF else face] + '.png'))
        pal = im.getpalette()
        if left + (x + 3 - 8) * 8 * SCALE > 1260:
            continue
        for py in range(24):
            for px in range(24):
                v = im.getpixel((23 - px if flags & 0x81 else px, py))
                if v != CLEAR:
                    for b in range(SCALE * SCALE):
                        sheet.putpixel((left + ((x - 8) * 8 + px) * SCALE + b % SCALE, ((y - 7) * 8 + py) * SCALE + b // SCALE), tuple(pal[3 * v:3 * v + 3]))
    left += {'boss/room16': 440, 'boss/second': 340}.get(name, 260) if name != 'boss/arena3' else 200
os.makedirs(os.path.join(TOP, 'build', 'sheets'), exist_ok=True)
sheet.save(os.path.join(TOP, 'build', 'sheets', 'bosses.png'))
