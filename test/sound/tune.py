"""The title tune: the registers of the AY after each frame, the original's player
against src/title/tune.c. Needs what test/rules/rules.py needs.

    python test/sound/tune.py [FRAMES]
"""
import ctypes as C
import os
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
TOP = os.path.join(HERE, '..', '..')
sys.path.insert(0, os.path.join(TOP, 'tools', 'map'))
sys.dont_write_bytecode = True
import original                                                     # noqa: E402


def main(frames):
    out = os.path.join(TOP, 'build', 'test', 'tune-%d.dylib' % os.getpid())
    os.makedirs(os.path.dirname(out), exist_ok=True)
    host = '#include "%s"\nuint8_t tune_bytes[0x1D00], ay[11];\n' % os.path.join(TOP, 'src', 'title', 'tune.c')
    subprocess.run([os.environ.get('CC', 'clang'), '-Wall', '-Wextra', '-Werror', '-O1', '-shared', '-fPIC', '-x', 'c', '-o', out, '-'],
                   input=host.encode(), check=True)
    lib = C.CDLL(out)
    os.remove(out)
    o = original.Original()
    C.memmove((C.c_uint8 * 0x1D00).in_dll(lib, 'tune_bytes'), bytes(o.mem[0xE300:0x10000]), 0x1D00)
    ay = (C.c_uint8 * 11).in_dll(lib, 'ay')
    regs, chosen = [0] * 16, [0]

    def write(port, v):
        if port & 0xC002 == 0xC000:
            chosen[0] = v & 15
        elif port & 0xC002 == 0x8000:
            regs[chosen[0]] = v
    o.z.set_output_callback(write)
    o.mem[0xF000] = 1
    lib.tune_start()
    bad = 0
    for n in range(frames + 700):
        if n == frames:
            o.mem[0xF003] = o.mem[0xF004] = 0x20
            lib.tune_fade(0x20)
        o.call(0xF006)
        lib.tune_frame()
        a, b = regs[:11], list(ay)
        if n >= frames + 32 * 15:                   # it has stopped: only silence counts
            a, b = [regs[7] & 0x3F == 0x3F or not any(regs[8:11])], [not any(b[8:11])]
            if n < frames + 32 * 17:
                continue
        if a != b:
            print('frame %d: original %s, ours %s' % (n, a, b))
            bad += 1
            if bad > 5:
                break
    print('%d frames, %d differ' % (n + 1, bad))
    return bad


if __name__ == '__main__':
    sys.exit(bool(main(int(sys.argv[1]) if len(sys.argv) > 1 else 12000)))
