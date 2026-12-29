/* The arena on Layer 2: its picture, the colours, the doors, the way to another
 * room, and the panel. */

#include <string.h>
#include "file/file.h"
#include "dma/dma.h"
#include "view.h"

#define L2(y) (PAGE_L2 + ((y) >> 5))
#define STORE(y) (PAGE_STORE + ((y) >> 5))
#define ROW(y) ((uint16_t)((y) & 31) << 8)
#define PLACES 3
#define PLACE_SIZE 49152UL

/* The colours of Layer 2, as the hardware has them: 8 bits, and the low blue. */
static uint8_t colour_body[512];
static uint8_t *colour = colour_body;       /* WORKAROUND(z88dk #3217): an index into an array of a bank makes z80asm warn */

void colours_keep(void)
{
    uint8_t n = 0;
    uint8_t *p = colour;

    ZXN_NEXTREG(REG_PALETTE_CONTROL, 0x10);
    do {
        ZXN_NEXTREGA(REG_PALETTE_INDEX, n);
        *p++ = ZXN_READ_REG(REG_PALETTE_VALUE_8);
        *p++ = ZXN_READ_REG(REG_PALETTE_VALUE_16);
    } while (++n);
}

void colours_fade(uint8_t k)
{
    uint8_t n = 0, c, r, g, b;
    uint8_t *p = colour;

    ZXN_NEXTREG(REG_PALETTE_CONTROL, 0x10);
    ZXN_NEXTREG(REG_PALETTE_INDEX, 0);
    do {
        c = *p++;
        if (k == 8) {
            ZXN_NEXTREGA(REG_PALETTE_VALUE_16, c);
            ZXN_NEXTREGA(REG_PALETTE_VALUE_16, *p++);
            continue;
        }
        r = (uint8_t)((c >> 5) * k) >> 3;
        g = (uint8_t)((c >> 2 & 7) * k) >> 3;
        b = (uint8_t)(((c << 1 & 6) | *p++) * k) >> 3;
        ZXN_NEXTREGA(REG_PALETTE_VALUE_16, r << 5 | g << 2 | b >> 1);
        ZXN_NEXTREGA(REG_PALETTE_VALUE_16, b & 1);
    } while (++n);
}

void *view_fade(void *n)
{
    colours_fade((uint8_t)(uint16_t)n);
    return 0;
}

void *view_colours(void)
{
    colours_keep();
    return 0;
}

/* --- a place ---------------------------------------------------------------- */

/* The picture is not in the file as it is: the original builds it from tiles, the
 * right half as the mirror of the left one. This makes that picture, one bit as
 * one byte, and puts our own colours over it, from the end of the NEX. */
static const uint16_t plan_body[PLACES] = { DAT_PLACES_STAGE, DAT_PLACES_ARENA1, DAT_PLACES_ARENA2 };
static const uint16_t *plan_of = plan_body;
static const uint8_t set_body[4] = { SET_STAGE, SET_ARENA1, SET_ARENA2, SET_ARENA3 };
static const uint8_t *set_of = set_body;
static uint8_t bits_body[32];           /* a row of the original's picture */
static uint8_t *bits = bits_body;

static void place_rows(uint8_t third, uint16_t plan)
{
    uint8_t *mask = (uint8_t *)0x6000, *to = WIN_B, *line = bits, y, x, b, n;
    uint16_t tile;

    plan += (uint16_t)third << 6;
    for (y = 0; y < 32; ++y) {
        for (x = 0; x < 16; ++x) {
            tile = sp_peek(plan + ((uint16_t)(y & 0x18) << 1) + x, DATA_GAME);
            b = sp_peek(plan - (((uint16_t)third) << 6) + 384 + tile * 9 + 1 + (y & 7), DATA_GAME);
            line[x] = b;
            n = 0;
            if (b & 0x80) n |= 0x01;
            if (b & 0x40) n |= 0x02;
            if (b & 0x20) n |= 0x04;
            if (b & 0x10) n |= 0x08;
            if (b & 0x08) n |= 0x10;
            if (b & 0x04) n |= 0x20;
            if (b & 0x02) n |= 0x40;
            if (b & 0x01) n |= 0x80;
            line[31 - x] = n;
        }
        for (x = 0; x < 32; ++x) {
            b = line[x];
            for (n = 8; n; --n) {
                *to++ = b & 0x80 ? ~*mask : *mask;
                ++mask;
                b <<= 1;
            }
        }
    }
}

void *view_place(void *place)
{
    uint8_t n = (uint8_t)(uint16_t)place, k = n == PLACE_ARENA3 ? PLACE_ARENA2 : n, third;

    win_end();
    load_palette(SET_COMMON, RPC_SELECT_LAYER_2_PALETTE_0);
    load_palette(set_of[n], RPC_SELECT_LAYER_2_PALETTE_0);
    colours_keep();
    colours_fade(0);
    for (third = 0; third < 6; ++third) {
        ZXN_WRITE_MMU3(PAGE_READ);
        sp_nex_data_seek(((uint32_t)(((uint16_t)k * 6 + third)) << 13) - PLACES * PLACE_SIZE);
        sp_nex_data_read((void *)0x6000, 8192);
        win_b(PAGE_STORE + third);
        place_rows(third, plan_of[k]);
        win_end();
        ZXN_WRITE_MMU3(11);
    }
    return 0;
}

void *view_show(void)
{
    uint8_t n;

    for (n = 0; n < 6; ++n) {
        win_a(PAGE_STORE + n);
        win_b(PAGE_L2 + n);
        sp_dma_copy(WIN_A, WIN_B, 8192);
    }
    win_end();
    ZXN_NEXTREG(0x70, 0);                     /* 256 x 192 */
    ZXN_NEXTREG(0x69, 0x80);
    return 0;
}

/* Cells of 8 x 8 by chance, then the rest. */
void *view_dissolve(void)
{
    uint8_t f, n, x, y, i;
    uint16_t at, r = 1;

    colours_fade(8);
    for (f = 40; f; --f) {
        wait_frame();
        for (n = 24; n; --n) {
            r = r & 1 ? (r >> 1) ^ 0x240 : r >> 1;      /* each number from 1 to 1023 once */
            x = (uint8_t)r << 3;
            y = (uint8_t)(r >> 5) << 3;
            if (y >= 192)
                continue;
            win_a(STORE(y));
            win_b(L2(y));
            at = ROW(y) | x;
            for (i = 8; i; --i, at += 256)
                memcpy(WIN_B + at, WIN_A + at, 8);
        }
    }
    return view_show();
}

/* --- the doors --------------------------------------------------------------- */

/* The two halves of the door, columns 13 to 18 and rows 8 to 23, slide apart. */
void *view_doors(void)
{
    uint8_t f, y, *p;

    for (f = 24; f; --f) {
        wait_ticks(1);
        win_a(PAGE_L2);
        p = WIN_A + (8 << 8) + 104;
        for (y = 16; y; --y, p += 256) {
            memmove(p, p + 1, 23);
            p[23] = p[24] = f & 4 ? C_GREY + 7 : C_YELLOW + 7;
            memmove(p + 25, p + 24, 23);
            p[24] = p[23];
        }
    }
    win_end();
    return 0;
}

/* --- to another room ---------------------------------------------------------- */

/* The time that it takes in the original, in ticks: left, right, up, down. */
static const uint8_t steps_body[4] = { 28, 28, 50, 46 };
static const uint8_t *steps = steps_body;
#define REPEAT 16                       /* the floor is the same again after so many rows */

/* The rows of the floor, each twice side by side, in 512 bytes. */
static void strip_make(void)
{
    uint8_t n, *from = WIN_B + FLOOR_X, *to = WIN_A;

    win_a(PAGE_STRIP);
    win_b(STORE(FLOOR_Y));
    for (n = REPEAT; n; --n, from += 256, to += 512) {
        memcpy(to, from, FLOOR_W);
        memcpy(to + FLOOR_W, from, FLOOR_W);
    }
}

/* The floor turns once around, sideways or down, so it ends as it began. */
void *view_scroll(void)
{
    uint8_t f, y, by = 0, n;
    uint8_t size = world.gone < 2 ? FLOOR_W : FLOOR_H, right, down;
    uint16_t part = 0;

    view_hide();
    strip_make();
    n = frames_of(steps[world.gone]);
    for (f = 1; f < n; ++f) {
        part += size;
        while (part >= n) {
            part -= n;
            ++by;
        }
        right = world.gone == 0 ? FLOOR_W - by : world.gone == 1 ? by : 0;
        down = world.gone == 2 ? FLOOR_H - by : world.gone == 3 ? by : 0;
        wait_frame();
        for (y = 0; y < FLOOR_H; ++y) {
            if (!(y & 31))
                win_b(L2(y + FLOOR_Y));
            sp_dma_copy(WIN_A + ((uint16_t)((y + down) & (REPEAT - 1)) << 9) + right, WIN_B + ROW(y) + FLOOR_X, FLOOR_W);
        }
    }
    view_show();
    return 0;
}

/* The bomb: all is white for a pass. */
void *view_flash(void)
{
    uint8_t n;

    ZXN_NEXTREG(REG_PALETTE_CONTROL, 0x10);
    ZXN_NEXTREG(REG_PALETTE_INDEX, 0);
    n = 0;
    do {
        ZXN_NEXTREG(REG_PALETTE_VALUE_8, 0xFC);
    } while (++n);
    return 0;
}

void *view_flash_end(void)
{
    colours_fade(8);
    return 0;
}

/* --- the panel ---------------------------------------------------------------- */

#define HEART '"'

static uint16_t score_was;
static uint8_t lives_was;

void *view_panel(void)
{
    score_was = world.score;
    lives_was = world.lives;
    text_number(0, 0, world.score, 5, 4);
    text_put(5, 0, '0', 4);
    text_put(7, 0, HEART, 2);
    text_put(8, 0, world.lives + '0', 6);
    return 0;
}

/* Only when a number is another one. */
void panel_pass(void)
{
    if (world.score != score_was || world.lives != lives_was)
        view_panel();
}

void *view_best(void)
{
    text_run(DAT_TEXTS_BEST, 23, 0, 6, 0);
    text_number(26, 0, world.best, 5, 4);
    text_put(31, 0, '0', 4);
    return 0;
}
