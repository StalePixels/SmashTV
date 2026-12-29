"""Every thing in the original, found through its own tables. Writes tools/map/map.json
and gfx/pictures.json.

    python tools/map/items.py
"""
import json
import os

import dis
import original

m = original.memory()
CODE_AT, FIRST = original.CODE_AT, original.FIRST


def word(a):
    return m[a] | m[a + 1] << 8


HERO = ('up', 'up_right', 'right', 'down_right', 'down')
# the 111 pictures of 24 x 24 at 0x8914, by number
BIG = ['hero/%s%d' % (d, n) for d in HERO for n in (0, 1)] + [
    'room/exit', 'foe/ring', 'foe/gunship', 'foe/mine0', 'foe/mine1', 'prize/triple', 'prize/shield', 'prize/bomb', 'prize/spray', 'prize/saws',
    'prize/gift', 'prize/gold', 'prize/cash', 'mutoid/shoulder', 'mutoid/arm', 'mutoid/wheel', 'mutoid/base', 'mutoid/chest', 'mutoid/head0'] + [
    'blast/%d' % n for n in range(6)] + ['hero/dead0', 'hero/dead1'] + ['foe/ball%d' % n for n in range(4)] + [
    'scarface/side0', 'scarface/side1', 'scarface/side2', 'scarface/top0', 'scarface/helmet0', 'scarface/helmet1', 'scarface/helmet2',
    'scarface/chin0', 'scarface/top1', 'scarface/brow', 'scarface/eye', 'scarface/mouth', 'scarface/chin1'] + [
    'hero/shield0', 'hero/shield1', 'hero/shield2', 'mutoid/head1', 'hero/saw', 'foe/droid0', 'foe/droid1', 'foe/droid2', 'foe/eye0', 'foe/eye1',
    'mutoid/head2', 'mutoid/hurt', 'cobra/head0', 'cobra/head1', 'cobra/body', 'skull/side0', 'skull/side1', 'skull/side2', 'skull/top',
    'skull/face', 'skull/jaw', 'host/shoulder', 'host/arm', 'host/head0', 'host/chest', 'host/head1', 'host/head2', 'host/hurt', 'unused/skull',
    'blast/end0', 'foe/fat0', 'foe/fat1', 'foe/fat2', 'foe/fat3', 'cobra/head2', 'cobra/head3', 'foe/worm0', 'foe/worm1', 'foe/worm2',
    'foe/worm3', 'foe/tank0', 'foe/tank1', 'foe/tank2', 'cobra/fire', 'foe/beetle', 'blast/end1', 'blast/end2', 'blast/end3', 'foe/runner0',
    'foe/runner1', 'foe/runner2', 'blast/end4', 'blast/end5', 'prize/life', 'unused/ape0', 'unused/ape1', 'blast/splinter']
SMALL = ['small/shot', 'small/spray1', 'small/spray2', 'small/spray3', 'small/shell', 'small/drop']
GIFTS = ['empty', 'frame0', 'frame1', 'cash', 'thing4', 'thing5', 'thing6', 'car', 'mower', 'video', 'meat', 'toaster', 'money', 'console', 'case',
         'helmet', 'plane', 'logo0', 'logo1', 'logo2', 'black']
STAGE = ['walk%d' % n for n in range(8)] + ['girl0', 'girl1', 'cheer0', 'cheer1', 'wave']
TEXTS = [(0x6300, 'ending'), (0x639D, 'won'), (0x63AD, 'blank'), (0x63BC, 'plan_frame0'), (0x63CC, 'plan_blank'), (0x63D5, 'plan1'), (0x63E2, 'plan2'),
         (0x63EF, 'plan3'), (0x63FC, 'title_frame'), (0x640C, 'title'), (0x64DD, 'keys'), (0x652B, 'game_over'), (0x654C, 'high_score'),
         (0x7CDC, 'total'), (0x7F9A, 'key_names'), (0xEA0C, 'hit_a_key'), (0xCEA6, 'best'), (0xF477, 'tune_credit')]
CONTROL = {0xF6: 2, 0xF8: 1, 0xF9: 3, 0xFA: 2}      # the bytes after a control byte of a text

items = []


def item(name, kind, at, size, by, **more):
    items.append(dict(id=name, kind=kind, pieces=[dict(file=1, offset=CODE_AT + at - FIRST, length=size)], address='0x%04X' % at, used_by=by, **more))


def text_end(a):
    while m[a] != 0xFF:
        a += 1 + (CONTROL.get(m[a], 0) or (1 if 0xCD <= m[a] < 0xE6 else 0))
    return a + 1


def script_end(a, moves):
    """A script ends after a goto, or a byte that ends the thing."""
    while True:
        c = m[a]
        a += 1
        if c == 0x80:
            a += 1
        elif c == 0x7F:
            a += 2
        elif c == 0x7E:
            return a + 2
        elif not moves and c in (0x7D, 0x79):
            return a
        elif moves and not 0x73 <= c <= 0x80:
            a += 1


looks, ways, foes = {}, {}, {}


def look(a, who):
    if a >> 8 != 0xFF:
        looks.setdefault(a, who)


def rooms():
    seen, lists = {}, []
    for r in range(29):
        at = word(0x6717 + 2 * r)
        assert at == 0x6751 + 14 * r
        plan, name, first, waves, prizes = [word(at + 2 * i) for i in range(5)]
        item('rooms/room%02x' % r, 'room', at, 14, 'the table at 0x6717')
        assert plan in (0x7656, 0x7674) and prizes in (0xB498, 0xB49E)
        assert all(e == 0xFF or e < 29 for e in m[at + 10:at + 14])
        if name not in seen:
            seen[name] = 1
            item('texts/room%02x' % r, 'text', name, text_end(name) - name, 'room %02x' % r)
        if waves not in seen:
            seen[waves] = 1
            a = waves
            while m[a] != 0xFF:
                if m[a] == 0xFE:
                    a += 1
                    continue
                foes[word(a + 3)] = 1
                assert m[a + 2] < 7
                a += 5
            lists.append((waves, a + 1, r))
        if first:
            crowd('boss/room%02x' % r, first, 'room %02x' % r)
    for at, end, r in lists:            # an empty list is the last byte of another one
        if not any(b < at and e >= end for b, e, _ in lists):
            item('waves/room%02x' % r, 'wave', at, end - at, 'room %02x' % r)
    item('rooms/table', 'table', 0x6717, 58, 'the entry of a room')


def crowd(name, at, by):
    n = m[at]
    item(name, 'crowd', at, 3 + 5 * n, by, count=n)
    if word(at + 1):
        ways.setdefault(word(at + 1), name)
    for i in range(n):
        look(word(at + 6 + 5 * i), name)


def main():
    rooms()
    crowd('boss/second', 0xBF8C, 'room 16, after its first foes')
    crowd('boss/arena3', 0xC046, 'room 16 in arena 3')
    for a, n in TEXTS:
        size = 25 if n == 'tune_credit' else 0x1F if n == 'key_names' else text_end(a) - a
        item('texts/' + n, 'text', a, size, 'the screens')
    a = 0x6706
    item('texts/arena3', 'text', a, text_end(a) - a, 'room 16 in arena 3')
    for i, f in enumerate(sorted(foes)):
        item('foes/kind%x' % i, 'foe', f, 10, 'the waves')
        look(word(f + 4), 'foes/kind%x' % i)
        ways.setdefault(word(f + 6), 'foes/kind%x' % i)
    for a, n in ((0xE7A3, 'spray'), (0xE7AB, 'shot'), (0xE7B7, 'blast'), (0xE7BE, 'end'), (0xE7CB, 'hurt'), (0xE7FC, 'hurt3'), (0xE863, 'exit')):
        looks[a] = n
    for a, n, k in ((0xBC9E, 'ways1', 5), (0xBCA8, 'ways3', 15), (0xBCC6, 'ways16', 15)):
        item('ways/' + n, 'pointers', a, 2 * k + (2 if n == 'ways16' else 0), 'shots')
        for i in range(k):
            ways.setdefault(word(a + 2 * i), n)
    for i in range(8):
        ways.setdefault(word(0xBD81 + 4 * i), 'saws')
    item('ways/saws', 'pointers', 0xBD7F, 32, 'the saws: x, y, a way')
    names = {}
    for kind, table in (('look', looks), ('way', ways)):
        for a in sorted(table):
            who = table[a].split('/')[-1]
            names[who, kind] = n = names.get((who, kind), 0) + 1
            end = script_end(a, kind == 'way')
            inside = [b for b in table if b < a and script_end(b, kind == 'way') >= end]
            if not inside:
                item('%ss/%s%d' % (kind, who, n), kind, a, end - a, table[a])
    for i, n in enumerate(BIG):
        item(n, 'bitmap', 0x8914 + 81 * i, 72, 'the table at 0x5B00, number 0x%02X' % i, width_bytes=3, height=24, number=i)
        item('colours/' + n.replace('/', '_'), 'attributes', 0x8914 + 81 * i + 72, 9, n)
    for i, n in enumerate(SMALL):
        item(n, 'bitmap', 0x88DE + 9 * i, 8, 'the table at 0x5C00, number %d' % i, width_bytes=1, height=8, number=i)
        item('colours/' + n.replace('/', '_'), 'attributes', 0x88DE + 9 * i + 8, 1, n)
    for i, n in enumerate(GIFTS):
        item('gifts/' + n, 'bitmap', 0x6C7B + 32 * i, 32, 'the plan, the prizes, the stage', width_bytes=2, height=16, number=i)
        item('colours/gifts_' + n, 'attributes', 0x6C27 + 4 * i, 4, 'gifts/' + n)
    for i, n in enumerate(STAGE):
        item('stage/' + n, 'bitmap', 0xD28C + 72 * i, 72, 'the stage', width_bytes=3, height=24, number=i)
    item('text/font', 'font', 0x8706, 472, 'all texts, from the space', width_bytes=1, height=8, count=59)
    item('text/signs', 'font', 0x6BEF, 56, 'the frames of the texts', width_bytes=1, height=8, count=7)
    for n, plan, tiles, count in (('stage', 0xD634, 0xD7B4, 170), ('arena1', 0xDDAE, 0xDF2E, 46), ('arena2', 0xE0CC, 0xE24C, 48)):
        item('places/' + n, 'plan', plan, 384, 'the picture of the ' + n)
        item('tiles/' + n, 'tiles', tiles, 9 * count, 'places/' + n, count=count)
    for n, at, attr in (('waits', 0xAC33, 0xB293), ('wins', 0xAF63, 0xB2F9)):
        item('winner/' + n, 'bitmap', at, 816, 'the screen of the prizes', width_bytes=6, height=136)
        item('colours/winner_' + n, 'attributes', attr, 102, 'winner/' + n)
    for i in range(10):
        a = [0xB4AA, 0xB4CB, 0xB4EF, 0xB512, 0xB536, 0xB557, 0xB579, 0xB59C, 0xB5C0, 0xB5E3][i]
        item('won/%d' % i, 'won', a, text_end(a + 3) - a, 'the screen of the prizes')
    for n, at, size, by in (
            ('floor', 0x73EC, 28, 'the colours of the floor, by columns'), ('plans', 0x7656, 60, 'the plans of the arenas'),
            ('mirror', 0x7D00, 256, 'mirrored bytes'), ('holes', 0x7E00, 256, 'what a byte of a picture lets through'),
            ('keyboard', 0x7C04, 48, 'the keys'), ('keys', 0xCF59, 18, 'the keys of the player'), ('lights', 0xC71E, 76, 'the lights of the title'),
            ('light', 0xC7C0, 14, 'a light'), ('notes', 0xF387, 168, 'the tune'), ('chords', 0xF42F, 72, 'the tune'), ('volumes', 0xF500, 256, 'the tune'),
            ('song', 0xF931, 8, 'the tune'), ('commands', 0xF733, 56, 'the tune: the addresses of its commands'), ('parts', 0xF939, 0xFFFF - 0xF939 + 1, 'the tune and effects that nothing plays'),
            ('prizes', 0xB498, 18, 'the prizes of each arena'), ('rows', 0x7284, 360, 'addresses of rows'), ('rows2', 0x7700, 432, 'addresses of rows'),
            ('rows3', 0xC800, 1088, 'addresses of rows'), ('rows4', 0xCC40, 360, 'addresses of rows')):
        item('tables/' + n, 'table', at, size, by)
    for n, at, size in (('frame', 0x70D2, 13), ('stage', 0x7B15, 4), ('cobra', 0x842F, 6), ('prizes', 0xB35F, 2), ('seed', 0xCE80, 2),
                        ('best', 0xE8FC, 4), ('noise', 0xF22A, 3), ('channel1', 0xF600, 51), ('channel2', 0xF700, 51), ('channel3', 0xF800, 51)):
        item('state/' + n, 'state', at, size, 'the game changes it')
    for n, at, size in (('ret1', 0x712E, 3), ('ret2', 0x7C8C, 1), ('beep1', 0xB772, 2), ('beep2', 0xBA06, 27), ('plan', 0xE492, 22), ('way', 0xE620, 35), ('ret3', 0xEA19, 3)):
        item('unused/' + n, 'unused', at, size, 'nothing')
    code()
    tape()
    out = os.path.join(original.TOP, 'tools', 'map', 'map.json')
    with open(out, 'w') as f:
        f.write('[\n' + ',\n'.join(json.dumps(i) for i in items) + '\n]\n')
    pictures()


def code():
    """The runs of code between the things."""
    own, taken = dis.owners(), set()
    for i in items:
        at = int(i['address'], 16)
        taken.update(range(at, at + i['pieces'][0]['length']))
    a = FIRST
    while a < 65536:
        b = a
        while b < 65536 and b in own and b not in taken:
            b += 1
        if b > a:
            item('code/%04x' % a, 'code', a, b - a, 'the game')
        a = max(b, a + 1)


def tape():
    for n, at, size in (('tape/start', 0, 10), ('tape/about', 10, 264), ('tape/header1', 274, 24), ('tape/basic', 298, 191), ('tape/header2', 489, 24),
                        ('tape/screen_block', 513, 6), ('tape/screen_sum', 7431, 1), ('tape/header3', 7432, 24), ('tape/code_block', 7456, 6),
                        ('tape/code_sum', 47654, 1)):
        items.append(dict(id=n, kind='tape', pieces=[dict(file=1, offset=at, length=size)], used_by='the tape'))
    items.append(dict(id='loading/screen', kind='screen', pieces=[dict(file=1, offset=519, length=6912)], used_by='the loading screen'))


# the pages of the pictures: docs/map.md and AGENTS.md
GROUPS = [('sprites', 64, 10, ['hero', 'foe', 'room', 'prize', 'mutoid', 'scarface', 'skull', 'host', 'cobra', 'blast', 'small', 'stage']),
          ('scene', 74, 3, ['gifts', 'winner'])]


def pictures():
    sets = [dict(name='sprites', first=0, count=256), dict(name='common', first=0, count=64)] + [
        dict(name=n, first=64, count=192) for n in ('arena1', 'arena2', 'arena3', 'stage', 'winner')]
    of = {part: ['sprites'] if g[0] == 'sprites' else ['common', 'winner'] if part == 'winner' else ['common'] for g in GROUPS for part in g[3]}
    out = []
    for i in items:
        part = i['id'].split('/')[0]
        if part not in of:
            continue
        p = dict(id=i['id'], region='game', address=i['address'], sets=of[part])
        p.update(kind=i['kind'], width_bytes=i['width_bytes'], height=i['height'])
        if 'count' in i:
            p['count'] = i['count']
        out.append(p)
    data = [dict(id=i['id'].replace('/', '_'), region='game', address=i['address'], length=i['pieces'][0]['length']) for i in items
            if i['id'].split('/')[0] in ('places', 'tiles', 'tables', 'texts', 'won', 'text') and 'rows' not in i['id'] and 'room' not in i['id']]
    table = dict(regions=[dict(name='game', page=48, first='0x%04X' % FIRST, pieces=[dict(file=1, offset=CODE_AT, length=original.CODE_SIZE)])],
                 groups=[dict(name=n, region='game', page=p, pages=k, pictures=[x for x in parts]) for n, p, k, parts in GROUPS],
                 sets=sets, pictures=out, data=data)
    with open(os.path.join(original.TOP, 'gfx', 'pictures.json'), 'w') as f:
        json.dump(table, f, indent=1)
        f.write('\n')


if __name__ == '__main__':
    main()
