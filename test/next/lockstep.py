"""The rules in the NEX against the same C code on this computer: each pass that the
Next played, again from the same state and keys. It finds faults of the compiler.

    python test/next/lockstep.py record FOLDER [ROOM] [SECONDS]     plays, needs the emulator
    python test/next/lockstep.py check FOLDER                       compares, needs clang
"""
import ctypes as C
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
sys.path.insert(0, os.path.join(HERE, '..', 'rules'))
sys.dont_write_bytecode = True

THINGS = 572
FROM = 1700


def record(folder, room, seconds):
    import play
    os.makedirs(folder, exist_ok=True)
    print(play.run(folder, seconds, STATES=os.path.join(os.path.abspath(folder), 'states'), KEYS='1000:SPACE 1150:3 1290:SPACE 1500:SPACE',
                   BOT=1, FROM=FROM, ROOM=room, SEED=room)[-200:])


def check(folder):
    import rules
    from world import World
    lib, size = rules.build(), C.sizeof(World)
    data, n = open(os.path.join(folder, 'states'), 'rb').read(), size + THINGS + 2
    ours = rules.Ours(lib, rules.original.memory())
    passes = bad = 0
    room = None
    for k in range(n, len(data) - n + 1, n):
        a, b = data[k - n:k], data[k:k + n]
        before, after = World.from_buffer_copy(a), World.from_buffer_copy(b)
        if (before.tick + 1) & 255 != after.tick or before.room in (8, 21, 22) and after.alive == 0:
            room = None
            continue                            # a new game, or the end of a boss: more than one tick
        if before.room != room:
            lib.room_enter(before.room)         # the exits are not in the state
            room = before.room
        C.memmove(C.addressof(ours.world), a, size)
        C.memmove(ours.things, a[size:], THINGS)
        ours.keys.value, ours.event.value = b[size + THINGS], 0
        lib.rules_pass()
        passes += 1
        what = [f[0] for f in World._fields_ if bytes(b[getattr(World, f[0]).offset:][:getattr(World, f[0]).size])
                != bytes(ours.world)[getattr(World, f[0]).offset:][:getattr(World, f[0]).size] and f[0] != 'best']
        if bytes(ours.things) != b[size:size + THINGS]:
            what.append('things')
        if what and not after.dead and not ours.event.value & 1:
            bad += 1
            if bad < 5:
                print('pass', k // n, 'room', before.room, 'differs:', what)
    print('%s: %d passes compared, %d differ' % (folder, passes, bad))
    return bad


if __name__ == '__main__':
    if sys.argv[1] == 'record':
        record(sys.argv[2], int(sys.argv[3]) if len(sys.argv) > 3 else 3, sys.argv[4] if len(sys.argv) > 4 else '50')
    else:
        sys.exit(bool(check(sys.argv[2])))
