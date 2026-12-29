"""Plays the original and this game side by side, with the same rooms and keys, and
compares their state after each pass.

    python test/rules/rules.py [RUNS] [PASSES] [FIRST]

Needs the Python package z80, the original in original/, and clang or gcc as CC. ROOM in the shell takes one room for all runs.
"""
import ctypes as C
import faulthandler
import os
import random
import subprocess
import sys
import warnings

HERE = os.path.dirname(os.path.abspath(__file__))
TOP = os.path.join(HERE, '..', '..')
sys.path.insert(0, os.path.join(TOP, 'tools', 'map'))
sys.dont_write_bytecode = True
sys.path.insert(0, HERE)
import original                                                     # noqa: E402
from world import WORLD, World                                      # noqa: E402

warnings.simplefilter('ignore', DeprecationWarning)
u8, u16 = C.c_uint8, C.c_uint16
WON = (0xB4AA, 0xB4CB, 0xB4EF, 0xB512, 0xB536, 0xB557, 0xB579, 0xB59C, 0xB5C0, 0xB5E3)
DRAWS = (0x7451, 0x7408, 0x7516, 0x74A2, 0x75EF, 0x759C, 0xE872, 0xD02D, 0x6997, 0x6A9D, 0x6B8F, 0x7C97, 0x7CB7, 0xB7DC, 0xB7CC, 0xB78D)
THINGS, COUNT, SIZE = 0x5C8C, 44, 13


class Thing(C.Structure):
    _pack_ = 1
    _fields_ = [('type', u8), ('x', u8), ('y', u8), ('flags', u8), ('hits', u8), ('look', u16), ('way', u16), ('rest', u8 * 4)]


def build():
    out = os.path.join(TOP, 'build', 'test', 'rules-%d.dylib' % os.getpid())
    os.makedirs(os.path.dirname(out), exist_ok=True)
    src = [os.path.join(TOP, 'src', 'rules', f) for f in ('state.c', 'things.c', 'player.c', 'rooms.c')]
    subprocess.check_call([os.environ.get('CC', 'clang'), '-Wall', '-Wextra', '-Werror', '-O1', '-g', '-fsanitize=undefined', '-fno-sanitize=alignment', '-fpack-struct', '-shared', '-fPIC', '-o', out,
                           os.path.join(HERE, 'host.c')] + src)
    lib = C.CDLL(out)
    os.remove(out)
    return lib


class Ours:
    def __init__(self, lib, mem):
        self.lib = lib
        self.world, self.things = World.in_dll(lib, 'world'), (u8 * (COUNT * SIZE)).in_dll(lib, 'things')
        self.event, self.keys = u8.in_dll(lib, 'event'), u8.in_dll(lib, 'keys')
        for name, at, size in (('have_rooms', 0x6700, 0x200), ('have_ways', 0xBC00, 0x800), ('have_looks', 0xE400, 0x500), ('have_runner', 0x7B00, 0x100)):
            C.memmove((u8 * size).in_dll(lib, name), bytes(mem[at:at + size]), size)
        C.memset(C.addressof(self.world), 0, lib.world_size())

    def copy(self, m):
        """Takes the state of the original."""
        for n, t, at in WORLD:
            if at:
                setattr(self.world, n, m[at] | (m[at + 1] << 8 if t is u16 else 0))
        C.memmove(self.things, bytes(m[THINGS:THINGS + COUNT * SIZE]), COUNT * SIZE)
        self.world.won[:] = [m[a] for a in WON]


def begin():
    """The original in the first pass of a new game."""
    o = original.Original()
    m, z = o.mem, o.z
    for a in DRAWS + (0x70DF, 0xC7E7, 0xBBD8, 0x795F, 0xD016, 0xD023, 0xE44D):
        o.hook(a, lambda z: None)
    o.hook(0xCE18, lambda z: 0xCE2D)
    o.hook(0x7042, lambda z: 0x7050)

    def title(z):
        m[0x5EC8] = 2
        return 0x71F0
    o.hook(0x71C3, title)
    z.pc = 0xE981
    o.run(0x7242)
    o.ended = 0
    m[0xF53A], m[0xF53B] = 0x00, 0x80           # the lines of the floor, which it does not draw here

    def ends(kind):
        def hook(z):
            o.ended = kind
            z.sp = 0x5C8C
            return 0x7242
        return hook
    o.hook(0xB9DE, ends(1))
    o.hook(0xB361, ends(2))
    return o


KEYS = ((5, 1), (5, 2), (1, 1), (2, 1), (7, 1))     # right, left, down, up, fire


def differences(t, o):
    m, w, out = t.mem, o.world, []
    for n, kind, at in WORLD:
        if at:
            a = m[at] | (m[at + 1] << 8 if kind is u16 else 0)
            if a != getattr(w, n):
                out.append('%s: original %x, ours %x' % (n, a, getattr(w, n)))
    a, b = bytes(m[THINGS:THINGS + COUNT * SIZE]), bytes(o.things)
    for i in range(COUNT):
        p, q = a[i * SIZE:(i + 1) * SIZE], b[i * SIZE:(i + 1) * SIZE]
        if not p[0] and not q[0]:                   # an empty place: what a new thing takes over
            p, q = p[1:3] + p[4:5] + p[9:10], q[1:3] + q[4:5] + q[9:10]
        if p != q:
            out.append('thing %d: original %s, ours %s' % (i, p.hex(' '), q.hex(' ')))
    a = [m[a] for a in WON]
    if a != list(w.won):
        out.append('won: original %s, ours %s' % (a, list(w.won)))
    return out


def run(lib, seed, passes, stats):
    r = random.Random(seed)
    t = begin()
    m, o = t.mem, Ours(lib, t.mem)
    room = int(os.environ['ROOM'], 16) if 'ROOM' in os.environ else r.randrange(0x1D)
    m[0x5EF1] = int(room == 0x16 and r.random() < .5)
    if m[0x5EF1]:
        m[0x6889], m[0x688A] = 0x46, 0xC0
    m[0x5EFC] = int(r.random() < .3)
    m[0xCE80], m[0xCE81] = r.randrange(256), r.randrange(256)
    m[0x5EF2] = r.randrange(10)
    m[0x5EE0] = room
    t.call(0x68E7)
    if r.random() < .5:
        m[0x5EE4], m[0x5EE5], m[0x5EEC] = r.choice(((200, 0, 0), (0, 200, 0), (200, 0, 200)))
    o.copy(m)
    # the pointer to the exits is not in world_t: enter the room here too, then take the state again
    lib.room_enter(room)
    o.copy(m)
    way, fire = 0, 0
    god, easy = r.random() < .8, r.random() < .6
    for n in range(passes):
        if r.random() < .15:
            way = r.choice((0, 1, 2, 4, 8, 5, 6, 9, 10, 1, 2, 4, 8, 15))
        if m[0x5EDF] and r.random() < .7:           # to an exit
            x, y = m[0x5ED2], m[0x5ED3]
            way = (4 if y < 15 else 8 if y > 15 else 0) if y != 15 and r.random() < .8 else 1 if seed & 1 else 2
            if seed & 2:
                way = (1 if x < 15 else 2) if x != 15 else 4 if seed & 4 else 8
        if r.random() < .2:
            fire = r.random() < .75
        k = way | 16 * fire
        if god:
            for a, v in ((0x5EF5, 0), (0x5EE4, 99)):
                m[a] = v
            o.world.dead, o.world.shield = 0, 99
        if easy:                                    # foes that die soon, so that rooms and bosses end
            for i in range(32):
                a = i * SIZE
                if m[THINGS + a] == 3 and m[THINGS + a + 4] > 2:
                    m[THINGS + a + 4] = o.things[a + 4] = 2
            if n % 50 == 49:
                m[0x5ED6] = o.world.bomb = 2
            m[0x5EEC] = o.world.spray = 200
            k |= 16
        t.keys = {}
        for i, (row, bit) in enumerate(KEYS):
            if k >> i & 1:
                t.keys[row] = t.keys.get(row, 0) | bit
        o.keys.value, o.event.value = k, 0
        before = bytes(o.things)
        t.z.pc = 0x7242
        t.run(0x7242)
        lib.rules_pass()
        stats['passes'] = stats.get('passes', 0) + 1
        if easy and m[0x5EEF]:
            stats['bosses'] = stats.get('bosses', 0) + 1
        if o.event.value & 4:
            stats['rooms'] = stats.get('rooms', 0) + 1
        if t.ended or o.event.value & 3:
            stats['ends %d' % t.ended] = stats.get('ends %d' % t.ended, 0) + 1
            if t.ended != (o.event.value & 3):
                print('run %d room %02x pass %d: the original ends with %d, ours with %d' % (seed, room, n, t.ended, o.event.value))
                return False
            return True
        d = differences(t, o)
        if d:
            print('run %d room %02x now %02x pass %d keys %02x\n  %s' % (seed, room, m[0x5EE0], n, k, '\n  '.join(d[:8])))
            print('   before:', [before[i * SIZE:(i + 1) * SIZE].hex() for i in range(COUNT) if before[i * SIZE]][:12])
            return False
        for i in range(COUNT):
            key = 'type %d' % o.things[i * SIZE]
            stats[key] = stats.get(key, 0) + 1
    return True


if __name__ == '__main__':
    faulthandler.enable()
    runs, passes, first = [int(v) for v in sys.argv[1:4]] + [20, 300, 0][len(sys.argv) - 1:]
    lib, stats, bad, s = build(), {}, 0, first
    assert C.sizeof(Thing) == SIZE
    for s in range(first, first + runs):
        bad += not run(lib, s, passes, stats)
        if bad >= 3:
            break
    print('runs that differ: %d of %d. Passes compared: %d' % (bad, s + 1 - first, stats.get('passes', 0)))
    print(' '.join('%s:%d' % kv for kv in sorted(stats.items())))
    sys.exit(bool(bad))
