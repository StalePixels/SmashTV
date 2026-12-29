"""Runs the original's code on a Z80, on this computer.

Needs the Python package z80 and the original in original/. ROM48 in the shell can
name a 48K ROM, for the parts that read it. Nothing of the original is in this file.
"""
import os

import z80

TOP = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..')
FILE = os.path.join(TOP, 'original', 'Smash TV (Erbe).tzx')
SCREEN_AT, CODE_AT, CODE_SIZE, FIRST = 519, 7462, 40192, 0x6300
STOP = 0x5B80


def memory():
    """The memory of the game after the load."""
    data, mem = open(FILE, 'rb').read(), bytearray(65536)
    mem[FIRST:FIRST + CODE_SIZE] = data[CODE_AT:CODE_AT + CODE_SIZE]
    mem[0x4000:0x5B00] = data[SCREEN_AT:SCREEN_AT + 6912]
    if os.environ.get('ROM48'):
        mem[:0x4000] = open(os.environ['ROM48'], 'rb').read()
    else:
        mem[0x386E] = 0xFF                  # by this byte the game knows a 48K machine
    return mem


class Original:
    def __init__(self):
        self.z = z80.Z80Machine()
        self.z.set_memory_block(0, bytes(memory()))
        self.mem = self.z.memory
        self.keys = {}                      # high byte of the port: keys that are down
        self.z.set_input_callback(self.read)
        self.outs = []
        self.z.set_output_callback(lambda port, v: None)
        self.hooks, self.time = {}, 0
        self.z.sp = 0x5C8C
        self.start_tables()

    def read(self, port):
        if port & 1:
            return 0
        v = 0xFF
        for row in range(8):
            if not port >> 8 + row & 1:
                v &= ~self.keys.get(row, 0)
        return v & 0xFF

    def start_tables(self):
        """What the start at 0xE980 does before its first screen."""
        m = self.mem
        for at, first, n, size in ((0x5C00, 0x88DE, 6, 9), (0x5B00, 0x8914, 0x6F, 81)):
            for i in range(n):
                m[at + 2 * i:at + 2 * i + 2] = (first + size * i).to_bytes(2, 'little')

    def hook(self, at, what):
        """Runs what(z) in place of the code at an address. It returns the next PC; None is a RET."""
        self.hooks[at] = what
        self.z.set_breakpoint(at)

    def ret(self):
        z = self.z
        to = self.mem[z.sp] | self.mem[z.sp + 1] << 8
        z.sp = z.sp + 2 & 0xFFFF
        return to

    def run(self, until=STOP, limit=40_000_000):
        """Runs to an address. Returns the T-states."""
        z, t = self.z, 0
        if z.pc == until:                   # one instruction, to get past it
            z.clear_breakpoint(until)
            z.ticks_to_stop = 1
            z.run()
            t += 1 - z.ticks_to_stop
        z.set_breakpoint(until)
        while z.pc != until:
            if z.pc in self.hooks and z.pc != until:
                to = self.hooks[z.pc](z)
                z.pc = self.ret() if to is None else to
                continue
            z.ticks_to_stop = 60000
            z.run()
            t += 60000 - z.ticks_to_stop
            if t > limit:
                raise RuntimeError('no end: at %04x' % z.pc)
        if until not in self.hooks:
            z.clear_breakpoint(until)
        self.time += t
        return t

    def call(self, at, **reg):
        """Calls a routine. Returns the T-states."""
        z = self.z
        for k, v in reg.items():
            setattr(z, k, v)
        z.sp = z.sp - 2 & 0xFFFF
        self.mem[z.sp:z.sp + 2] = STOP.to_bytes(2, 'little')
        z.pc = at
        return self.run()

    def screen(self, name):
        """Writes the Spectrum's screen as a PNG."""
        from PIL import Image
        m, im = self.mem, Image.new('RGB', (256, 192))
        px = im.load()
        for y in range(192):
            for x in range(256):
                on = m[0x4000 | (y & 0xC0) << 5 | (y & 7) << 8 | (y & 0x38) << 2 | x >> 3] >> (~x & 7) & 1
                a = m[0x5800 + (y >> 3) * 32 + (x >> 3)]
                c, h = (a if on else a >> 3) & 7, 255 if a & 64 else 205
                px[x, y] = (h * (c >> 1 & 1), h * (c >> 2 & 1), h * (c & 1))
        im.save(name)
