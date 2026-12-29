"""Pictures of the game: python test/next/play.py FOLDER SECONDS NAME=VALUE ...

FOLDER gets the snapshots of MAME, 720 x 288: show them at twice their height. The
names are those at the top of play.lua. machine.py has the variables that it needs."""
import ctypes
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
sys.path.insert(0, os.path.join(HERE, '..', 'rules'))
sys.dont_write_bytecode = True
import machine                                                      # noqa: E402
import world                                                        # noqa: E402


def run(folder, seconds, **values):
    folder = os.path.abspath(folder)
    os.makedirs(folder, exist_ok=True)
    os.environ['SMASHTV_SNAPS'] = folder
    extra = values.pop('EXTRA', '').split()              # options for MAME
    values.setdefault('LOG', os.path.join(folder, 'log.txt'))
    return machine.run(os.path.join(HERE, 'play.lua'), seconds, extra=extra, FIELDS=' '.join('%s=%d' % (n, getattr(world.World, n).offset) for n, *_ in world.World._fields_), WORLD=ctypes.sizeof(world.World), **values)


if __name__ == '__main__':
    print(run(sys.argv[1], sys.argv[2], **dict(v.split('=', 1) for v in sys.argv[3:])))
