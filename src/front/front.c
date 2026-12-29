/* The screens around the game: the tune, the title, the stage, the plan of an
 * arena, its end, the ending, and the end of a game. */

#include <string.h>
#include <arch/zxn.h>
#include <intrinsic.h>
#include <z80.h>

#include "../game.h"
#include "../text.h"
#include "../title/tune.h"

#define C_GREY 0
#define C_BLUE 8
#define C_YELLOW 24

#define VIEW(f) sp_far16(f, BANK_VIEW)

/* Black, all of Layer 2. */
static void black(void)
{
    uint8_t n;

    for (n = 0; n < 6; ++n) {
        win_b(PAGE_L2 + n);
        memset(WIN_B, 0, 8192);
    }
    win_end();
}

/* A picture on Layer 2, with a cell that is not there for each transparent one. */
static void picture(uint16_t k, uint8_t x, uint8_t y, uint8_t mirror)
{
    pic_t pic;
    uint8_t i, w, h, c, *from, *to;

    pic_get(k, &pic);
    win_a(pic.page);
    from = WIN_A + pic.off;
    w = pic.w;
    for (h = pic.h; h; --h, ++y) {
        win_b(PAGE_L2 + (y >> 5));
        to = WIN_B + ((uint16_t)(y & 31) << 8) + x;
        if (mirror)
            to += w - 1;
        for (i = w; i; --i) {
            c = *from++;
            if (c != PIC_TRANSPARENT)
                *to = c;
            if (mirror)
                --to;
            else
                ++to;
        }
    }
    win_end();
}

static void fade_out(void)
{
    uint8_t n;

    for (n = 8; n; ) {
        --n;
        sp_far16_ptr(view_fade, (void *)n, BANK_VIEW);
        wait_ticks(2);
    }
}

/* --- the tune -------------------------------------------------------------- */

/* As on a 128K: it plays over the loading screen until a key is down. The end is
 * the same tune, some 20 times as fast, and quieter with each 32 frames of it. */
void *front_tune(void)
{
    uint8_t n;

    text_run(DAT_TEXTS_HIT_A_KEY, 10, 20, 7, 0);
    win_a(DATA_GAME + 4);
    tune_start();
    while (!key_any()) {
        if (!slow || frames % 6)
            tune_frame();
        ay_send();
        wait_frame();
    }
    tune_fade(32);
    for (n = 26; n; --n) {
        uint8_t i;

        for (i = 20; i; --i)
            tune_frame();
        ay_send();
        wait_frame();
    }
    ay[7] = 0x3F;
    ay[8] = ay[9] = ay[10] = 0;
    ay_send();
    win_end();
    text_clear();
    return 0;
}

/* --- the title -------------------------------------------------------------- */

/* A light that goes around a box of w x h cells. */
static uint8_t lights_at;

static void lights(uint8_t x, uint8_t y, uint8_t w, uint8_t h, uint8_t plan)
{
    uint8_t n, c = lights_at--;

    for (n = 0; n < w; ++n)
        text_sign(x + n, y, plan ? 2 : 1, c++ & 7);
    for (n = 1; n < h; ++n)
        text_sign(x + w - 1, y + n, plan ? 3 : 1, c++ & 7);
    for (n = 1; n < w; ++n)
        text_sign(x + w - 1 - n, y + h - 1, plan ? 4 : 1, c++ & 7);
    for (n = 1; n < h - 1; ++n)
        text_sign(x, y + h - 1 - n, plan ? 5 : 1, c++ & 7);
}

/* Stars that come and go in the black around the box. */
#define STARS 19
typedef struct { uint8_t x, y, n; } star_t;
static star_t star[STARS];
/* WORKAROUND(z88dk #3217): as in view.c, a pointer to each table */
static const uint8_t shine_body[14] = { 2, 3, 4, 5, 6, 7, 7, 7, 6, 5, 4, 3, 2, 0 };
static const uint8_t *shine = shine_body;
static uint16_t luck = 0x2D51;

static uint8_t lucky(void)
{
    luck = luck * 109 + 89;
    return luck >> 8;
}

static void stars(void)
{
    uint8_t n, x, y;
    star_t *s = star;

    for (n = STARS; n; --n, ++s) {
        if (!s->n) {
            if (lucky() > 90)
                continue;
            x = lucky();
            y = lucky();
            if (y >= 192 || (x >= 16 && x < 240))
                continue;
            s->x = x;
            s->y = y;
            s->n = 14;
        }
        --s->n;
        win_b(PAGE_L2 + (s->y >> 5));
        WIN_B[((uint16_t)(s->y & 31) << 8) + s->x] = C_GREY + shine[13 - s->n];
    }
    win_end();
}

/* The keys, in the order of the half rows: 0 SPACE, 1 SYMBOL SHIFT, 2 ENTER, 3 CAPS SHIFT. */
static const uint8_t keyboard[40] = {
    3, 'Z', 'X', 'C', 'V', 'A', 'S', 'D', 'F', 'G', 'Q', 'W', 'E', 'R', 'T', '1', '2', '3', '4', '5',
    '0', '9', '8', '7', '6', 'P', 'O', 'I', 'U', 'Y', 2, 'L', 'K', 'J', 'H', 0, 1, 'M', 'N', 'B'
};

static void key_name(uint8_t c, uint8_t x, uint8_t y)
{
    uint16_t at = DAT_TEXTS_KEY_NAMES;

    if (c >= 4) {
        text_put(x, y, c, 5);
        return;
    }
    for (; c; --c)
        while (sp_peek(at++, DATA_GAME) != 0xFF)
            ;
    text_run(at, x, y, 5, 0);
}

/* In the order of KEY_*. */
static void keys_choose(void)
{
    uint8_t n, i, r, b, taken;

    text_clear();
    black();
    key_none();
    memset(key_bit, 0, 6);
    text_run(DAT_TEXTS_KEYS, 8, 3, 7, 0);
    for (n = 0; n < 6; ++n) {
        for (;;) {
            wait_frame();
            keys_read();
            taken = 1;
            for (r = 0; r < 8 && taken; ++r)
                for (i = 0; i < 5; ++i) {
                    b = 1 << i;
                    if (rows[r] & b)
                        continue;
                    taken = 0;
                    for (b = 0; b < 6; ++b)
                        if (key_row[b] == r && key_bit[b] == 1 << i)
                            taken = 1;
                    if (!taken)
                        break;
                }
            if (!taken)
                break;
        }
        --r;
        key_row[n] = r;
        key_bit[n] = 1 << i;
        key_name(keyboard[r * 5 + i], 19, 6 + (n << 1));
        sound(SOUND_SHOT);
    }
    key_none();
    wait_ticks(20);
}

static void title_draw(void)
{
    text_clear();
    black();
    text_run(DAT_TEXTS_TITLE, 3, 1, 7, 0);
    sp_far16_ptr(view_fade, (void *)8, BANK_VIEW);
}

void *front_title(void)
{
    uint8_t n = 0;

    VIEW(view_hide);
    sp_far16_ptr(view_place, (void *)PLACE_STAGE, BANK_VIEW);
    ZXN_NEXTREG(REG_LAYER_2_RAM_PAGE, L2_BANK);
    title_draw();
    for (;;) {
        wait_frame();
        if (!(++n & 3))
            lights(2, 0, 28, 24, 0);
        stars();
        keys_read();
        if (!(rows[3] & 0x01)) {
            control = CONTROL_KEMPSTON;
            break;
        }
        if (!(rows[3] & 0x02)) {
            control = CONTROL_SINCLAIR;
            break;
        }
        if (!(rows[3] & 0x04)) {
            control = CONTROL_KEYS;
            break;
        }
        if (!(rows[3] & 0x08)) {
            sound(SOUND_COUNT);
            keys_choose();
            title_draw();
        }
    }
    text_clear();
    return 0;
}

/* --- the stage -------------------------------------------------------------- */

/* Colours that move: eight along the rails, seven down the arrow. The numbers are
 * those that tools/art/scene.py prints. */
#define C_DASH 160
#define C_ARROW 168

static const uint8_t dash_body[8] = { 0x40, 0x64, 0x84, 0xA4, 0xE8, 0xEC, 0xF1, 0xF5 };
static const uint8_t *dash = dash_body;
static const uint8_t pulse_body[8] = { 0x04, 0x24, 0x44, 0x84, 0xC8, 0xF0, 0xF8, 0xFD };
static const uint8_t *pulse = pulse_body;

static void stage_colours(uint8_t t)
{
    uint8_t n;

    ZXN_NEXTREG(REG_PALETTE_CONTROL, 0x10);
    ZXN_NEXTREG(REG_PALETTE_INDEX, C_DASH);
    for (n = 0; n < 8; ++n)
        ZXN_NEXTREGA(REG_PALETTE_VALUE_8, dash[((t >> 1) + n) & 7]);
    t >>= 2;
    for (n = 0; n < 7; ++n)
        ZXN_NEXTREGA(REG_PALETTE_VALUE_8, pulse[(t - n) & 7]);
}

/* The sign on both sides goes off for two frames in eight. */
static void stage_sign(uint8_t t)
{
    uint8_t n;

    t &= 7;
    if (t != 7 && t != 1)
        return;
    for (n = 0; n < 3; ++n) {
        picture(t == 7 ? PIC_GIFTS_BLACK : PIC_GIFTS_LOGO0 + n, 32 + (n << 4), 0, 0);
        picture(t == 7 ? PIC_GIFTS_BLACK : PIC_GIFTS_LOGO0 + n, 176 + (n << 4), 0, 0);
    }
}

/* The player comes in while the crowd cheers, then walks off to the right. */
void *front_stage(void)
{
    uint8_t n, crowd = 255, x = 0x13, step = 0, t = 0, look;

    black();
    VIEW(view_dissolve);
    key_none();
    for (;;) {
        ++t;
        n = 1;
        extra[0].x = 0x06 << 3;
        extra[0].y = 0x48;
        extra[0].picture = PICTURE_STAGE + 8 + (t & 8 ? 1 : 0);
        extra[1].x = 0x0E << 3;
        extra[1].y = 0x68;
        if (crowd) {
            --crowd;
            extra[1].picture = PICTURE_STAGE + 10 + (t & 16 ? 1 : 0);
            look = 0;
        } else {
            extra[1].picture = PICTURE_STAGE + 12;
            if (!(++step & 7)) {
                if (++x == 0x1C)
                    break;
            }
            look = (step & 15) >> 1;
        }
        extra[2].x = (x << 3) + (step & 7);
        extra[2].y = 0x48;
        extra[2].picture = PICTURE_STAGE + look;
        n = 3;
        sp_far16_ptr(view_extra, (void *)n, BANK_VIEW);
        stage_colours(t);
        stage_sign(t);
        if (slow && !(t % 5))
            wait_frame();
        if (key_any())
            break;
    }
    VIEW(view_hide);
    return 0;
}

/* --- the plan --------------------------------------------------------------- */

void *front_plan(void)
{
    uint8_t n, x, y, arena = world.arena3 ? 2 : world.room >= 0x11 ? 1 : 0;
    static const uint16_t name[3] = { DAT_TEXTS_PLAN1, DAT_TEXTS_PLAN2, DAT_TEXTS_PLAN3 };
    uint16_t at = DAT_TABLES_PLANS + (arena ? 30 : 0);

    VIEW(view_hide);
    text_run(DAT_TEXTS_PLAN_BLANK, 2, 7, 6, 0);  /* the box */
    text_run(name[arena], 4, 20, 6, 0);
    for (y = 72; y < 152; y += 16)
        for (x = 32; x < 128; x += 16) {
            n = sp_peek(at++, DATA_GAME);
            picture(PIC_GIFTS_EMPTY + n, x, y, 0);
        }
    for (n = 200; n; --n) {
        if (!(n & 3))
            lights(2, 7, 16, 16, 1);
        wait_ticks(1);
        controls();
        if (keys & K_FIRE)
            break;
    }
    text_clear();
    VIEW(view_show);
    VIEW(view_best);
    VIEW(view_panel);
    return 0;
}

/* --- the end of an arena ----------------------------------------------------- */

static void host(uint8_t wins)
{
    picture(wins ? PIC_WINNER_WINS : PIC_WINNER_WAITS, 16, 24, 0);
    picture(wins ? PIC_WINNER_WINS : PIC_WINNER_WAITS, 64, 24, 1);
}

static void total(uint8_t colour)
{
    text_run(DAT_TEXTS_TOTAL + 2, 2, 21, colour, 0);
    text_number(23, 21, world.score, 5, 7);
    text_put(28, 21, '0', 7);
}

/* The place of the gifts, black. */
static void wipe(void)
{
    uint8_t y;

    for (y = 24; y < 160; ++y) {
        win_b(PAGE_L2 + (y >> 5));
        memset(WIN_B + ((uint16_t)(y & 31) << 8) + 128, 0, 112);
    }
    win_end();
}

static void gift(uint8_t n)
{
    static const uint16_t text[10] = {
        DAT_WON_0, DAT_WON_1, DAT_WON_2, DAT_WON_3, DAT_WON_4, DAT_WON_5, DAT_WON_6, DAT_WON_7, DAT_WON_8, DAT_WON_9
    };
    uint8_t i, x = 128, y = 24, k = world.won[n];
    uint16_t at = text[n];

    wipe();
    for (i = 24; i; --i) {
        text_run(DAT_TEXTS_BLANK, 16, 0, i & 7, 0);
        sound(SOUND_COUNT);
        wait_ticks(3);
    }
    if (!k)
        return;
    for (i = k; i; --i) {
        picture(PIC_GIFTS_EMPTY + sp_peek(at + 2, DATA_GAME), x, y, 0);
        world.score += 5;
        total(7);
        sound(SOUND_COUNT);
        wait_ticks(3);
        x += 24;
        if (x >= 240) {
            x = 128;
            y += 24;
        }
    }
    text_run(at + 3, sp_peek(at + 1, DATA_GAME), 10, 7, 0);
    host(1);
    for (i = 75; i; --i) {
        total(i & 7);
        wait_ticks(1);
    }
    text_clear();
    text_run(DAT_TEXTS_WON, 1, 2, 7, 1);
    host(0);
    total(7);
}

void *front_won(void)
{
    uint8_t n, first = world.arena3 ? 6 : world.room < 0x0B ? 0 : 3;

    VIEW(view_hide);
    fade_out();
    text_clear();
    win_end();
    load_palette(SET_WINNER, RPC_SELECT_LAYER_2_PALETTE_0);
    VIEW(view_colours);
    sp_far16_ptr(view_fade, (void *)0, BANK_VIEW);
    black();
    host(0);
    text_run(DAT_TEXTS_WON, 1, 2, 7, 1);         /* the frame */
    total(7);
    sp_far16_ptr(view_fade, (void *)8, BANK_VIEW);
    for (n = 0; n < 3; ++n)
        gift(first + n);
    gift(9);
    wait_ticks(100);
    fade_out();
    text_clear();
    return 0;
}

/* --- endings ----------------------------------------------------------------- */

void *front_ending(void)
{
    VIEW(view_hide);
    fade_out();
    text_clear();
    black();
    text_run(DAT_TEXTS_ENDING, 7, 5, 7, 0);
    sp_far16_ptr(view_fade, (void *)8, BANK_VIEW);
    key_wait();
    fade_out();
    text_clear();
    return 0;
}

void *front_over(void)
{
    VIEW(view_hide);
    text_run(DAT_TEXTS_GAME_OVER, 7, 9, 7, 0);
    wait_ticks(100);
    fade_out();
    text_clear();
    return 0;
}

void *front_best(void)
{
    if (world.score <= world.best)
        return 0;
    world.best = world.score;
    black();
    sp_far16_ptr(view_fade, (void *)8, BANK_VIEW);
    text_run(DAT_TEXTS_HIGH_SCORE, 7, 9, 7, 0);
    sound(SOUND_BEST);
    wait_ticks(150);
    fade_out();
    text_clear();
    return 0;
}
