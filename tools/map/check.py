"""Decodes every item of map.json from the file, to build/map/, and lists the bytes
that are in no item. Needs Pillow.

    python tools/map/check.py
"""
import json
import os
import sys

from PIL import Image

import original

OUT = os.path.join(original.TOP, 'build', 'map')
DATA = open(original.FILE, 'rb').read()


def body(i):
    out = b''
    for p in i['pieces']:
        if p['length'] <= 0 or p['offset'] + p['length'] > len(DATA):
            sys.exit('%s is outside the file' % i['id'])
        out += DATA[p['offset']:p['offset'] + p['length']]
    return out


def bits(data, wide, name, scale=4):
    high = len(data) // wide
    im = Image.new('1', (8 * wide, high))
    im.putdata([data[y * wide + (x >> 3)] >> (~x & 7) & 1 for y in range(high) for x in range(8 * wide)])
    save(im.resize((im.width * scale, im.height * scale)), name)


def save(im, name):
    path = os.path.join(OUT, name + '.png')
    os.makedirs(os.path.dirname(path), exist_ok=True)
    im.save(path)


def main():
    items = json.load(open(os.path.join(original.TOP, 'tools', 'map', 'map.json')))
    by, texts, used, bad = {}, [], bytearray(len(DATA)), 0
    for i in items:
        if i['id'] in by:
            sys.exit('two items are called ' + i['id'])
        by[i['id']] = i
        for p in i['pieces']:
            for n in range(p['offset'], p['offset'] + p['length']):
                if used[n]:
                    print('%s: offset %d is in another item too' % (i['id'], n))
                    bad += 1
                    break
                used[n] = 1
    for i in items:
        d = body(i)
        if i['kind'] in ('bitmap', 'font'):
            bits(d, i['width_bytes'], i['id'])
        elif i['kind'] == 'screen':
            bits(b''.join(d[(y & 0xC0) << 5 | (y & 7) << 8 | (y & 0x38) << 2:][:32] for y in range(192)), 32, i['id'], 2)
        elif i['kind'] == 'plan':
            t = by[i['id'].replace('places', 'tiles')]
            tiles = body(t)
            if max(d) >= t['count']:
                sys.exit(i['id'] + ' has a tile that is not there')
            rows = b''
            for y in range(192):
                half = [tiles[9 * d[(y >> 3) * 16 + x] + 1 + (y & 7)] for x in range(16)]
                rows += bytes(half) + bytes(int('{:08b}'.format(v)[::-1], 2) for v in reversed(half))
            bits(rows, 32, i['id'], 2)
        elif i['kind'] in ('text', 'won'):
            texts.append('%s: %s' % (i['id'], ''.join(chr(c) if 32 <= c < 91 else '<%02X>' % c for c in d)))
            if d[-1] != 0xFF and i['id'] != 'texts/tune_credit':
                sys.exit(i['id'] + ' has no end')
        elif i['kind'] in ('look', 'way'):
            texts.append('%s: %s' % (i['id'], d.hex(' ')))
    with open(os.path.join(OUT, 'texts.txt'), 'w') as f:
        f.write('\n'.join(texts) + '\n')
    a, free = 0, []
    while a < len(DATA):
        b = a
        while b < len(DATA) and not used[b]:
            b += 1
        if b > a:
            what = 'zeros' if not any(DATA[a:b]) else DATA[a:b][:12].hex(' ')
            free.append('  %d:%d, 0x%04X: %s' % (a, b - a, a - original.CODE_AT + original.FIRST, what))
        a = max(b, a + 1)
    print('%d items, %d errors. In no item:' % (len(items), bad))
    print('\n'.join(free))
    return bad


if __name__ == '__main__':
    sys.exit(bool(main()))
