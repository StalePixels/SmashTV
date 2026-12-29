# The pictures

`all.sh` paints every picture and writes the palettes and the masks. It needs Pillow (`PYTHON` is the Python that has it) and the original in `original/`.

| File | What it does |
|---|---|
| `lib.py` | the original's pixels, the light, the ramps, and the colours 0 to 63 of Layer 2 |
| `sprites.py` | everything that moves |
| `scene.py` | the arenas, the stage, the winner, the gifts, the loading screen |
| `sheet.py GROUP`, `bosses.py` | sheets to look at, in `build/sheets/` |

The PNGs go to `art/`, which git ignores: they have the shapes of the original. Git has the masks and palettes in `gfx/`, and `data/`: the stage and the two arenas, which the original builds from tiles, so `gfx/pictures.json` cannot describe them. A mask in `data/` is our index XOR 0xFF where the original has ink, for 256 x 192 pixels.

## Colours

| Indexes | Palette | What |
|---|---|---|
| 0 to 63 | Layer 2, in every place | 8 ramps of 8: grey, blue, red, yellow, green, cyan, magenta, skin |
| 64 to 255 | Layer 2 | by place. Arena 3 is arena 2 with other colours |
| 16 for each slice | sprites | 0 black, 1 the dark edge, 3 the hole, three ramps of 4, 15 white. `SLICES` in `sprites.py` has the materials. The last slice is for blasts, and `src/view/sparks.c` has its colours for Layer 2 |
| all | Layer 2 | the loading screen |

The letters have their colours in `src/view/letters.c`.

## Rules

- The light comes from the top left. `light` gives a round surface to each area.
- A figure keeps the original's pixels and holes. A pattern of single dots is a tone in the original. It gets a plain colour, never dots.
- The colour of a thing comes from the original's attributes: `KINDS` in `sprites.py`.
- The original draws some parts of the bosses with no holes. Here, the holes inside a boss are black, and those around it stay open.
- The floor is ours: the original draws lines. Its lines keep the original's places and colours.
