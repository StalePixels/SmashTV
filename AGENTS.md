# SmashTV

A NEX program for the ZX Spectrum Next, written in C for z88dk with zsdcc. It uses
the framework at `lib/gitinit2gameshit` (the `sp_` functions).

## Where to read

- The framework's `README.md`, then `docs/tools.md` and `docs/getting-started.md`.
- One doc per library folder in the framework's `docs/`. Read a folder's doc
  before you call its functions: it gives each function's arguments, the MMU
  slots and registers it changes, the library functions it calls, and where it
  may be linked.

## How this project is built

- `Makefile` is the hand-written build. It includes `banks.mk`.
- `banks.mk` belongs to `sp.py`. Do not edit it; run `sp.py` to change it.
- `src/main.lst` lists the files compiled into main memory. Each bank has
  `src/<bank>/<bank>.lst`. Paths in a `.lst` are relative to the `.lst`.
  A line `@path.lst` takes in another list; `sp.py lib add` writes one for a
  library function with a list of its own (the framework's docs/tools.md).
- `make` builds `build/debug/SmashTV.nex`. `make release` builds `build/release/SmashTV.nex`,
  with zsdcc's slower, deeper register allocator search. Each type builds only
  what changed in its own folder: change type without `make clean`.

## Use sp.py, not hand edits

`sp.py` is `lib/gitinit2gameshit/tools/sp.py`. Run it from this directory.

- `sp.py bank add NAME NUMBER` makes a 16K bank and adds it to `banks.mk`.
  `sp.py bank add NAME PAGE --page` makes an 8K page instead.
- `sp.py bank list` shows main memory and the banks, with their files.
- `sp.py lib add FUNCTION BANK` adds a library function, and every library
  function it calls, to a list. `BANK` is a bank name, a bank number, a page
  name, or `main`. Read its warnings: they quote the doc rules about where the
  function may be linked.
- `sp.py core set VERSION` states the core version the project requires, for
  example 3.03.03. A framework folder that needs a newer core stops the build.
- `sp.py check` compiles every framework file.
- `sp.py size` lists the bytes that each bank and page uses and has free, after
  a build. With a bank or page name, or `main`, it lists what is in it.
- `sp.py trk compile SONG.spm --out FILE` compiles a song for the music player,
  the framework's `tracker` folder (`docs/tracker.md`).

Your own `.c` files go in the `.lst` of the bank, or of main memory, where they
belong. Code in a bank runs at 0xC000; call it from main memory with `sp_far16`
or `sp_far16_ptr`. Code in a page runs at 0xC000 too; call it with `sp_far8` or
`sp_far8_ptr` (see the framework's `docs/mem.md`).

## The original game

The program reads its graphics and data from the original files on the SD card.

**Nothing of the original goes into git, the NEX or a release zip**: no code, no
data, no picture made from it. `.gitignore` covers the original files and the
finished PNGs. Masks and palettes are tracked.

- `game.cfg` has the original files, their size and CRC32, the server, the
  start-up screen's text and colours, and the place of the loading screen.
  `tools/config.py` checks it and writes `src/config.h`.
- A `.z80` file is unpacked to RAM at start-up, from its `page` in `game.cfg` on.
  A place in it is a place in the unpacked memory, in every table, tool and call.
  `tools/originals.py` gives the tools those bytes.
- `src/spooge.h` has the memory plan, the results and the start-up.
- `src/disk/disk.h` is the interface for the game: load a group of pictures and
  its data, load a palette, find a picture, read any bytes of an original file.
- `gfx/pictures.json` has the tables of the pictures and the data.
  `tools/pack.py` writes `src/disk/pics.h` and `src/disk/regions.h` from it.
  `gfx/README.md` describes the tables, the masks and `tools/masks.py`.
- `gfx/own/` has data of our own, for `own_load`. `make` writes the numbers of its files in
  `src/disk/own.h`.
- `spooge.py lib add` of SPO/OGE adds library functions: the original's memory, `own_load`,
  file calls without the ROM, the original's time, a menu before the game and a text reader. SPO/OGE's `docs/library.md` describes
  them, and the tools `dis.py`, `z80.h` and `leaks.py`.
- `spooge.mk` has the build rules for all of these. The `Makefile` includes it.

Do not edit `src/config.h`, `src/disk/pics.h`, `src/disk/regions.h` or `src/disk/own.h`:
`make` writes them. A change to the tables can change the numbers in them.

The pages `boot` (40) and `disk` (41) run at 0xC000. Main memory calls them with
`sp_far8` and `sp_far8_ptr`, and a request or a file name for them is in main
memory. The start-up runs with interrupts off. `src/boot/net.lst` has the
network functions, and `make` leaves it out when no file has an `nbn_path`.

RAM from page 48 up is the game's. `gfx/pictures.json` gives out the pages that
the original's data and pictures use, and `game.cfg` those of a `.z80`.
`src/spooge.h` has the ones below.

## How the game works

`docs/map.md` describes the original: the file, the formats and the rules. `tools/map/` has its tools, `test/README.md` the tests, `tools/art/README.md` the pictures.

| Path | What it is | Where |
|---|---|---|
| `src/main.c` | the start, the loads, the loop of a game | main memory |
| `src/machine.c` | the interrupt, the time, the keys, the windows | main memory |
| `src/sound.c` | the sounds, as samples | main memory |
| `src/text.c` | text on the tilemap, boxes on Layer 2 | main memory |
| `src/rules/state.c` | the state, the random numbers, the original's tables | main memory |
| `src/rules/things.c`, `player.c`, `rooms.c` | the rules | bank `play`, 16 |
| `src/view/` | the arena, the sprites, the end of a boss, the letters | bank `view`, 17 |
| `src/front/front.c`, `src/title/tune.c` | the other screens, the tune of the title | bank `front`, 18 |

`src/game.h` has the interfaces and the page plan. No page has two users.

### Memory

- 0x4000 to 0x4FFF, the screen of the ULA, has the pieces of the original that the rules read. `rules.h` has the addresses. An address in the original's data goes through `orig_at`.
- 0x6000 to 0x7FFF is the tilemap and its tiles.
- MMU0 and MMU1 are windows for data, `win_a` and `win_b`. The ROM is not there then: call `win_end` before any read from the card.
- `data/` has our colours over the stage and the arenas. The `Makefile` puts them at the end of the NEX, and `view_place` reads them. A new or longer file there changes `PLACES` in both.

### Rules

- `src/rules/` changes the state and never draws. It has no hardware in it and compiles for the computer too. `world_t` has its twin in `test/rules/world.py`: change them together. `thing_t` has the bytes of the original in its order.
- The order of the calls of `chance` is part of the rules.
- A comment with the word fault marks a mistake of the original that is here on purpose. Keep it.
- `shown` is what a pass drew. The view reads that and not `things`: a record can be another thing's before the pass ends.
- The blasts at the end of a boss are in the memory of `things`, as in the original, because a new thing keeps bytes of what was there.

### Time

A pass takes `PASS_TICKS`, 3 frames, however much is on the screen, also at the end of a boss. The original slows down with each thing: here nothing does. 3 frames is its speed with some 8 things. `view_pass` makes a list of the sprites for each of these frames, with every thing a part of its way further, and the interrupt sends one in each frame. `sets_wait` starts the next pass one frame after the last one is on the screen, so the rules and the lists have two frames. `late` counts the passes that were not ready: it must not grow during play.

At 60 Hz, `frames_of` gives 6 frames for 5 ticks.

### Picture

- Layer 2 is 256 x 192 and stands still. The store has the arena with nothing on it.
- `sprites.c` cuts each picture into 1 to 4 patterns of 16 colours at the start. `slot` keeps the 128 patterns that were used last in the pattern RAM. A pattern of this pass or of the one that shows is not replaced.
- Every entry of the list is 5 bytes, also a hidden one: with another length, the rest of the list would shift.
- The interrupt sends the lists, when the beam is below the picture. `view_stop` ends that, before anything else changes the sprites.
- With more than 120 sprites, blasts take turns.
- Text is on the tilemap, in front of all. The words come from the original with `text_run`.

### Sound

The copper writes a sample to the DACs on every second line. The interrupt gives it those of the next frame, from the line below the picture on. `sound_start` makes the samples from the times of the original's beeper. Noises wait for each other, a tone takes the place of the last one. The game does not stop for a sound, as the original did.

The noise of a shot and of a blast comes from bytes of the ROM, as in the original.

### z88dk

An index into an array of a 16K bank makes z80asm warn. The sites with `WORKAROUND(z88dk #3217)` go through a pointer. Such a pointer must not be a static inside a function: it is 0 there when the program runs.
