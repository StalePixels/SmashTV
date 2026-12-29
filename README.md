# Smash T.V. Enhancer

A mod for the ZX Spectrum Next of the Spectrum game Smash T.V., by Probe for Ocean, with 256-colour pictures. The game plays as the original does, but it never slows down in a crowd, and everything moves smoothly. Its start-up is that of [SPO/OGE](https://github.com/StalePixels/SPOOGE).

<img src="docs/screenshots/title.png" width="256" height="192" alt="The loading screen"> <img src="docs/screenshots/mutoid.png" width="256" height="192" alt="Mutoid Man on his tank"> <img src="docs/screenshots/crowd.png" width="256" height="192" alt="Droids and gunships close in on the player">

## Get the game

The game is on SPUN, the Next's package manager: [Smash T.V. Enhancer](https://spun.nextbestnetwork.com/catalogue/4iyuu9). On a Next with SPUN:

```
.spun get 4iyuu9
```

Or download the [zip](https://spun.nextbestnetwork.com/catalogue/4iyuu9/download) and copy its files to a folder on the SD card. The game's page is [www.stalepixels.com/dev/spooge/smash_tv](https://www.stalepixels.com/dev/spooge/smash_tv/).

## Start it

Open `SmashTV.nex` in the NextZXOS Browser. The first run downloads the original tape image through the Next's WiFi and saves it as `Smash TV (Erbe).tzx`, beside the NEX. Later runs need no network. You can also put the file there yourself: the tape by Erbe, 47655 bytes, CRC32 `986FFC66`. The program checks its size and its CRC32 at each start, and never writes over a file that is on the card.

The loading screen stays while its tune plays. A key goes on to the menu.

## Controls

Choose with 1 to 3 in the menu. 4 lets you choose your own keys.

| | Left | Right | Up | Down | Fire |
|---|---|---|---|---|---|
| Kempston | the joystick | | | | |
| Sinclair | 6 | 7 | 9 | 8 | 0 |
| Keyboard | O | P | Q | A | SPACE |

H stops the game, and any key goes on. CAPS SHIFT and SPACE together end it.

## How to play

- You fire the way that you face. Each press is one shot.
- Clear a room, then leave by an exit with a sign.
- Boxes give weapons: shots of three, quick fire, a shield, saws that go around you, a bomb.
- Gifts and cash count at the end of an arena.
- A bomb does nothing to a boss.

## Build

You need Docker, with the image `z88dk/z88dk:latest`, git and Python 3.9 or later. After a clone, get the framework:

```
git submodule update --init
```

`make` builds `build/debug/SmashTV.nex` and `make release` builds `build/release/SmashTV.nex`. The build does not need the original tape. The tools for the pictures do, in `original/`, and they need Pillow.

`AGENTS.md` explains the engine, `docs/map.md` the original, `tools/art/README.md` the pictures, and `test/README.md` the tests.

## Licence

The framework in the program, Git Init to Games Hit, is Copyright (c) 2026 Xalior/Stale Pixels, under the [MIT licence](https://github.com/StalePixels/gitinit2gameshit/blob/main/LICENSE).
