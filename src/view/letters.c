/* The tiles of the text: the original's font and signs in our colours, and the
 * name of a room in the letters of the ROM. */

#include <string.h>
#include "view.h"

#define SHADE 9                         /* below and right of each letter */
#define PAPER 10

/* The eight inks: 8 shades, from the top row of a letter to its foot. */
static const uint8_t ramp_body[8][8] = {
    { 0x49, 0x49, 0x49, 0x24, 0x24, 0x24, 0x24, 0x24 },
    { 0x97, 0x73, 0x53, 0x33, 0x13, 0x0F, 0x0B, 0x07 },
    { 0xF6, 0xF2, 0xED, 0xE8, 0xE4, 0xE0, 0xC0, 0xA0 },
    { 0xFB, 0xF7, 0xF3, 0xEF, 0xE7, 0xC7, 0xA3, 0x83 },
    { 0xDE, 0xBD, 0x9D, 0x7C, 0x5C, 0x3C, 0x1C, 0x18 },
    { 0xDF, 0xBF, 0x9F, 0x7F, 0x5F, 0x3F, 0x1F, 0x1B },
    { 0xFF, 0xFE, 0xFD, 0xFC, 0xF8, 0xF4, 0xF0, 0xEC },
    { 0xFF, 0xFF, 0xFF, 0xFF, 0xDB, 0xDB, 0xB6, 0x92 }
};
static const uint8_t *ramps = &ramp_body[0][0];         /* WORKAROUND(z88dk #3217): as in view.c */

/* Eight rows of bits to one tile, each row once or twice. */
static void tile(uint8_t n, uint8_t *bits, uint8_t first, uint8_t twice, uint8_t paper)
{
    uint8_t *to = DEFS_AT + ((uint16_t)n << 5), y, x, r, b, up, c, v;

    for (y = 0; y < 8; ++y) {
        r = first + (twice ? y >> 1 : y);
        b = bits[r];
        up = twice && (y & 1) ? b : r ? bits[r - 1] : 0;        /* the row above it casts a shade */
        up >>= 1;
        for (x = 4; x; --x) {
            c = b & 0x80 ? r + 1 : up & 0x80 ? SHADE : paper;
            v = c << 4;
            b <<= 1;
            up <<= 1;
            c = b & 0x80 ? r + 1 : up & 0x80 ? SHADE : paper;
            *to++ = v | c;
            b <<= 1;
            up <<= 1;
        }
    }
}

static uint8_t eight_body[8];
static uint8_t *eight = eight_body;

static uint8_t *bits_get(uint16_t offset)
{
    uint8_t n;

    for (n = 0; n < 8; ++n)
        eight[n] = sp_peek(offset++, DATA_GAME);
    return eight;
}

void *text_start(void)
{
    uint8_t n, c;
    const uint8_t *p = ramps;

    ZXN_NEXTREG(0x6B, 0x00);
    text_clear();
    memset(DEFS_AT, 0, 32);
    for (n = 0; n < 7; ++n)
        tile(T_SIGN + n, bits_get(DAT_TEXT_SIGNS + (n << 3)), 0, 0, 0);
    for (n = 0; n < 59; ++n) {
        bits_get(DAT_TEXT_FONT + ((uint16_t)n << 3));
        tile(T_FONT + (n << 1), eight, 0, 1, 0);
        tile(T_FONT + (n << 1) + 1, eight, 4, 1, 0);
    }
    ZXN_NEXTREG(REG_PALETTE_CONTROL, 0x30);     /* the first palette of the tilemap */
    ZXN_NEXTREG(REG_PALETTE_INDEX, 0);
    for (c = 0; c < 9; ++c) {
        if (c == COLOUR_NAME)
            p = ramps + 48;
        ZXN_NEXTREG(REG_PALETTE_VALUE_8, 0);
        for (n = 0; n < 8; ++n)
            ZXN_NEXTREGA(REG_PALETTE_VALUE_8, *p++);
        ZXN_NEXTREG(REG_PALETTE_VALUE_8, 0);
        ZXN_NEXTREG(REG_PALETTE_VALUE_8, 0x80);
        for (n = 0; n < 5; ++n)
            ZXN_NEXTREG(REG_PALETTE_VALUE_8, 0);
    }
    ZXN_NEXTREG(REG_PALETTE_CONTROL, 0x00);
    ZXN_NEXTREG(0x6E, 0x20);                    /* the map at 0x6000 */
    ZXN_NEXTREG(0x6F, 0x2A);                    /* the pictures at 0x6A00 */
    ZXN_NEXTREG(0x4C, 0x00);                    /* colour 0 is transparent */
    ZXN_NEXTREG(0x1C, 0x08);
    ZXN_NEXTREG(0x1B, 0);
    ZXN_NEXTREG(0x1B, 159);
    ZXN_NEXTREG(0x1B, 0);
    ZXN_NEXTREG(0x1B, 255);
    ZXN_NEXTREG(0x30, 0);
    ZXN_NEXTREG(0x2F, 0);
    ZXN_NEXTREG(0x31, 0);
    ZXN_NEXTREG(0x6B, 0x81);                    /* on, 40 x 32, over the rest */
    return 0;
}

/* --- the name of the room ----------------------------------------------------- */

static uint8_t name_x, name_n, name_shows;

/* The original writes it with the ROM's letters, each pixel twice as wide. */
void *view_name(void)
{
    uint16_t at = world.arena3 && world.room == 0x16 ? NAME_ARENA3 : ROOM_NAME(world.room);
    uint8_t c, i;

    name_x = orig_get(at++);
    for (name_n = 0; name_n < 21; ++name_n) {
        c = orig_get(at++);
        if (c == 0xFF)
            break;
        win_end();
        for (i = 0; i < 8; ++i) {
            eight[i] = *(uint8_t *)(0x3C00 + ((uint16_t)c << 3) + i);
            eight[i] |= eight[i] << 1;
        }
        tile(T_NAME + (name_n << 1), eight, 0, 1, PAPER);
        tile(T_NAME + (name_n << 1) + 1, eight, 4, 1, PAPER);
    }
    name_shows = 0;
    return 0;
}

void name_show(uint8_t on)
{
    uint8_t n, *p;

    if (on == name_shows)
        return;
    name_shows = on;
    p = text_at(name_x, 8);
    for (n = 0; n < name_n; ++n, p += 2) {
        p[0] = on ? T_NAME + (n << 1) : T_CLEAR;
        p[80] = on ? T_NAME + (n << 1) + 1 : T_CLEAR;
        p[1] = p[81] = 0x80;     /* COLOUR_NAME */
    }
}
