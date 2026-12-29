# The original: Smash T.V., Probe / Ocean, the tape by Erbe

The file is `Smash TV (Erbe).tzx`, 47655 bytes, CRC32 `986FFC66`. This page says where each thing is in it, and how the game works. `tools/map/map.json` lists every item with its place in the file. `tools/map/items.py` finds the items through the game's own tables, and `tools/map/check.py` decodes them all.

Numbers with `0x` are hexadecimal. Addresses are those of the running game.

## The tape

Standard blocks only: a BASIC loader, the loading screen (offset 519, 6912 bytes) and the game (offset 7462, 40192 bytes). The game loads to 0x6300 and starts at 0xE980. Nothing is packed, scrambled or moved, so the offset in the file is 7462 + (address - 0x6300).

It is one load for a 48K and a 128K machine. When the byte at 0x386E of the ROM is not 0xFF, the game takes the machine for a 128K: it shows `texts/hit_a_key` over the loading screen and plays the tune until a key is down. It then plays the tune to its end while it gets quieter. The tune is not heard again: its place becomes the picture buffer.

In no item of the map: zeros between the parts, at 0x76B8, 0x7CF4, 0xC7FB, 0xE900, 0xEA1C, 0xF490 and around the channels of the tune at 0xF6FD.

## Pictures

| What | Format |
|---|---|
| Large pictures, 24 x 24 | 111 from 0x8914, 81 bytes each: 24 rows of 3 bytes, then 9 attributes |
| Small pictures, 8 x 8 | 6 from 0x88DE, 9 bytes each: 8 rows, then the attribute |
| Gifts, 16 x 16 | 21 from 0x6C7B, 32 bytes each. Their attributes, 4 each, are at 0x6C27 |
| The stage's people, 24 x 24 | 13 from 0xD28C, 72 bytes each, no attributes |
| The font | 0x8706, 8 bytes a character, from the space to `Z` |
| Signs | 0x6BEF, 7 of 8 bytes: the lights and the hearts of the frames |
| The winner, 48 x 136 | 0xAC33 and 0xAF63, 6 bytes a row. Attributes at 0xB293 and 0xB2F9, 6 to a row of cells. The right half of the screen is the same, mirrored |
| Places | a plan of 24 rows of 16 tiles, the right half mirrored, and tiles of 9 bytes: the attribute, then 8 rows. The stage 0xD634 and 0xD7B4, arena 1 0xDDAE and 0xDF2E, arenas 2 and 3 0xE0CC and 0xE24C |

A set bit is ink. The holes of a picture are not in the data: the table at 0x7E00 has, for each byte, the bits where the background shows. So a pixel is a hole by its byte alone. An attribute of 0 leaves the colour of the floor. A picture drawn as solid has no holes. The mirrored picture comes from the table at 0x7D00.

`tools/map/items.py` has a name for each large picture, in the order of their numbers.

The floor is drawn by the program: a line on every 16 pixels, across and down, and the 28 colours of the columns at 0x73EC. The play area is 28 x 20 cells from column 2, row 4.

## Texts

A text ends with 0xFF. A byte from 0x20 to 0x5A is a character. The others:

| Byte | What |
|---|---|
| 0x5B to 0x8B | go down by byte - 0x73 cells, signed |
| 0x8C to 0xCC | go right by byte - 0xAC cells, signed |
| 0xCD to 0xE5, character | the character byte - 0xCD times downwards, each in the next colour |
| 0xE6 to 0xEC | ink byte - 0xA5, bright |
| 0xED to 0xF3 | the attribute byte - 0xEC |
| 0xF6 | skip 2 bytes |
| 0xF8, n | the attribute n |
| 0xF9, w, h, character | a box of w cells by 2 h rows of cells filled with the character |
| 0xFA, n, character | the character n times to the right, each in the next colour |

A character is 8 x 16: each row of the font shows on every second line, and the lines between are black. The name of a room starts with its column.

## The things

Everything that moves is one of 44 records of 13 bytes at 0x5C8C: 32 for foes, their shots, prizes and blasts, then 12 for the player's shots. The place is in cells of 8 pixels.

| Byte | What |
|---|---|
| 0 | the type: 0 free, 1 a foe's shot or a splinter, 2 a foe that bursts, 3 a foe, 4 a prize, 5 the player's shot, 6 a blast or the sign of an exit, 7 a prize that was taken, 8 a foe that is still coming |
| 1, 2 | x, y |
| 3 | bit 0 mirrored, 1 moves upside down, 2 hunts, 3 fires, 4 large, 5 solid, 6 gone at the edge, 7 drawn mirrored |
| 4 | the hits that it takes, or the passes that it has left |
| 5, 6 | its pictures: a script, or 0xFF and the number of one picture |
| 7, 8 | its movement: a script, or 0 |
| 9 | tens of points |
| 10, 11 | loops left in each script |
| 12 | the number of its boss, or 0 |

A new thing takes the first free record. It keeps bytes 4 and 9 of the last one there when it sets none: a splinter's hits and points are those of what was there before.

### Scripts

A script gives one picture, or one step in x and y, for each pass. These bytes are commands:

| Byte | What |
|---|---|
| 0x7E, address | go to |
| 0x80, n | n loops |
| 0x7F, address | go to while there are loops left |
| 0x7D | the thing is gone |
| 0x79 | a blast |
| 0x7C | movement: turn to the other side |
| 0x77 | pictures: mirror |
| 0x76, 0x73 | pictures: now type 3, now type 2 |
| 0x75, 0x74 | pictures: fire to the left, to the right |

Picture 0xFF shows nothing. A mirrored thing changes the sign of its x, one that moves upside down that of its y. At an edge that it moves against, it turns.

## Rooms

29 rooms. The table at 0x6717 leads to records of 14 bytes: the plan, the name, the foes from the start or 0, the waves, the table of prizes, then the rooms behind the four exits: left, right, up, down. 0xFF is no exit.

A game starts in room 3. Rooms 0 to 10 are arena 1, with its boss in room 8. Arena 2 starts in room 17 and has its boss in room 22. Arena 3 is arena 2 again with its own prizes, and another boss in room 22 (0xC046, name 0x6706). After it comes the ending, then a new game with the same score and lives, where foes come faster.

**A wave** is 5 bytes: how many foes, a limit, where, and the address of the foe. 0xFE waits until nothing is left. 0xFF is the end. A foe comes in a pass when the random number of the pass is not below the limit of the last foe that came, a record is free, and the last pass gave no points. The first limit is 0x32. In a game after the ending, a limit from 0x33 on is 0x32 lower.

| Where | x | y |
|---|---|---|
| 0, 1 | 2, 27 | 11 + 0 to 7 |
| 2, 3 | 11 + 0 to 7 | 6, 23 |
| 4 | 8 + 0 to 15 | 6 |
| 5 | 2 | 14 |
| 6 | 6, then 6 more each time | 6 |

**A foe** is 10 bytes: the type, a byte with no use, the flags, the hits, the pictures, the movement, the points, the number of the boss. **A list of foes** from the start is a count, the movement, then x, y, flags and pictures for each. They take 45 hits.

When the waves are over and nothing is left, the exits open: the player leaves when he stands at the edge and in rows 14 to 16, or columns 13 to 16. In a boss room, 45 gifts come instead, one every second pass, with 2 lives. When those are gone, the arena is won. Rooms 2, 12 and 24 have 20 gifts from the start.

## The pass

In this order: the player moves, the exits, the count of his death, each thing, his fire, the name of the room, points or a new foe, gifts, the random number.

**Time.** Nothing paces the loop: a pass takes as long as its work. At 3.5 MHz that is 2.15 frames, and 0.11 for each thing, so it slows down in a crowd. The enhancer does not: `AGENTS.md`, Time.

**Random numbers.** The seed at 0xCE80 becomes 254 x seed + 253, modulo 65537. The number is the high byte of that product over 65536. The first seed is 0x13F3, and nothing changes it at a new game.

**Player.** One cell in each pass, from 2 to 27 and 6 to 23. 6 lives, 9 at most. A death takes 20 passes, and he is safe for 25 after it. Left comes before right, up before down.

**Each thing**, in the order of the records: the edges, its movement, the edges again, the bomb, its fire, the player's shots, the player, its picture.

- A thing that hunts takes one step to the player in every 16th pass, and that pass does not take from its script.
- Once in a pass, by a chance of 14 in 254, the next thing may fire. **Fault:** a thing with no gun takes the turn too.
- The way of a foe's shot is one of 16. **Fault:** the last one is an address in the picture buffer, 0xF53A. The lines of the floor there take the shot out of the room at its first step.
- A shot hits a small thing at the same place or one more, a large one 2 less to 2 more. A shot in column 2 hits nothing large. **Fault:** every shot that hits in the same pass counts, also after the foe is dead, so one foe can die more than once.
- A foe that dies leaves four blasts that fly apart. One of type 2 leaves 8 splinters too. Then a prize, by chance: 1 in 64 a life, 3 in 64 the saws, else 30 in 254 a gift and 29 in 254 one of four weapons.
- Hits on the first and the last boss make them red for a pass. Any boss drops a weapon when a random number is 0xDE or more.
- When the hits of one part of a boss are gone, the boss is gone: 70 passes with 60 blasts, 6.2 frames each. The list of the blasts is in the memory of the things.

**Scarface** has eyes that change their colour in each pass: the attributes at 0x97A1 and 0x9934.

**The cobras** have no script. Each part goes to where the head pointer is, and the pointer then goes on by chance. The random numbers start again in each pass, two further, so each part follows the one before it. The first cobra starts from (19, 13), the second from (8, 13).

**Prizes** stay for 40 passes and give 500 points.

| Picture | What |
|---|---|
| 0x0F | 35 shots of three |
| 0x10 | 75 passes with a shield |
| 0x11 | a bomb: all foes that are no boss are gone |
| 0x12 | 80 passes of quick fire |
| 0x13 | 8 saws around the player, for 75 passes |
| 0x14 | one of the three gifts of the arena, by chance |
| 0x15, 0x16 | cash |
| 0x6B | a life |

**Points.** 16 bits at 0x5EC9, in tens. The best score is at 0xE8FE and starts at 200.

**The end of an arena.** For each of the three gifts, then the cash: its picture once for each that was won, 30 at most, and 50 points each. `won/0` to `won/9`: the count, the column of the text, the number of the picture, the text.

## Controls

Kempston, Sinclair (6 left, 7 right, 8 down, 9 up, 0 fire), or keys: O, P, Q, A, SPACE and H for pause. The player can choose the keys. CAPS SHIFT and SPACE end a game.

## Screens

1. The title: a frame of 16 x 15 cells with lights that run around it, and lights that fall behind. Keys 1 to 4.
2. The stage: the player walks from the left to the middle, and the crowd cheers. A key ends it.
3. The doors of the arena open, and the player walks in for 15 passes.
4. The name of the arena and its plan: 6 x 5 cells of 16 pixels. A cell is 0 nothing, 1 a room, 2 the start, 3 a gift room, 4 and 5 the boss. 200 frames or fire.
5. Going to another room moves the floor by the size of the play area: 28 frames sideways, 50 up, 46 down. No room has an exit to the left.
6. The end of an arena, the ending, game over with a high score.

## Sound

The beeper, and the game stops for each sound.

| When | What |
|---|---|
| a shot (0x7C97) | 4 pulses with lengths from the bytes at the random number of the pass |
| a blast (0xB7DC) | 6 pulses with lengths from the bytes at the seed, bits 0 to 3 |
| the end of a boss (0xC615) | the speaker on or off by chance, twice for each of the 60 blasts of a pass |
| a death (0x82C2) | the same, 3 times |
| a prize (0xB7CC) | 3 tones: pitch 300, 285 and 270, 15 cycles each |
| a life (0xB78D) | 3 tones of pitch 300, 45 cycles, with a gap of 260000 T-states |
| the prizes screen (0x7CB7) | 12 cycles of pitch 500, a gap, 16 of pitch 400 |
| a high score (0x7153) | 60 tones of 2 cycles, pitch 400 down by 5, a gap, then 120 of one cycle, pitch 600 up |

A tone of the routine at 0x7C42 has a half cycle of 118 + 4 x pitch T-states, as the ROM's beeper.

## The tune

By Sound Images. A player for the AY at 0xF006, once in each frame. The song at 0xF931: the frames for a beat, then for each of the three channels the address of its list of parts. A part is a row of bytes, a list ends with 0 and the address to go on from.

| Byte | What |
|---|---|
| 0x00 to 0x7F | a note: the table of pitches at 0xF387 |
| 0x80 | the next part |
| 0x81, 0x82 | the note goes up, down by one at each beat |
| 0x83, a, bc | the end of a note: at a beats before it, quieter by c every b frames |
| 0x85, 0x9A: lo, hi, n | a slide of the pitch for n frames, once or for each note. Bit 15: down |
| 0x86, 0x87 | a note that starts at another pitch: on (offset, slide, frames), off |
| 0x88: a, b, c, d | a wave in the pitch, by b, c frames, after a beats, deeper every d frames |
| 0x89 | no wave |
| 0x8A, 0x8B, 0x8C, 0x8D | tone, noise, both, in turn. 0x8B and 0x8C have 4 bytes for the noise |
| 0x8E, 0x8F | the note goes on, silence |
| 0x90, n | n is added to all notes |
| 0x92, 0x93 | two drums |
| 0x98, 0x99 | a short noise at the start of each note: on, off |
| 0xB0 to 0xB9 | a chord: the table at 0xF42F |
| 0xC0 to 0xCF | the volume |
| 0xD0 to 0xDF, 3 bytes | the volume, how it rises and falls: steps and size, then their times |
| 0xE0 to 0xFF | the length of the notes, 1 to 32 beats |

`src/title/tune.c` plays it. The same data has two more songs and 10 effects that nothing plays.
