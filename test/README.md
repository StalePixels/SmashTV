# Tests

They need Python 3.10 or later, with the package `z80` for the first two, clang (or `CC`), and the original in `original/`.

| Test | What it does |
|---|---|
| `rules/rules.py [RUNS] [PASSES] [FIRST]` | plays the original's own code on a Z80 in Python beside `src/rules/` on this computer, with the same rooms and keys. The whole state must be the same after every pass. `ROOM` takes one room for all runs |
| `sound/tune.py [FRAMES]` | the title tune: the registers of the AY after each frame, the original's player against `src/title/tune.c` |
| `next/lockstep.py record FOLDER [ROOM]`, then `check FOLDER` | the rules in the NEX against the same C code on this computer. It finds faults of the compiler |
| `next/sprites.py record FOLDER [ROOM]`, then `check FOLDER` | every thing in the sprite hardware: its tiles, colours, mirror and place, against `art/` |
| `next/play.py FOLDER SECONDS NAME=VALUE ...` | the NEX in an emulator: plays by itself, takes pictures, writes a log. The first lines of `play.lua` list what it can set |

The tests in `next/` need these variables, and name the one that is missing:

| Variable | What |
|---|---|
| `PINESY` | the emulator: MAME's `tbblue`, with `--` before its options when its name has `pinesy` in it |
| `PINESY_HARNESS` | the folder of pinesy-harness, which makes the card images |
| `PINESY_HARNESS_IMAGES` | a folder for card images, outside the project |
| `SMASHTV_NEX` | the NEX. Without it, the release build. The link map is in `tmp/` beside it |

The files of a recording can go to another computer: `record` needs the emulator, `check` does not. After a change in `src/rules/`, run `rules.py` with some 40 runs, then `lockstep.py`. After a change in `src/view/`, run `sprites.py` for rooms 2, 21 and 22, and look for `late` in the log of `play.py`: it must not grow during play. A step of the rules is 3 frames, always: the log has the tick of the rules in each frame.
