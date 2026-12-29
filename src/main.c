/* The start, and the loop of the game. */

#include <string.h>
#include <arch/zxn.h>
#include <intrinsic.h>

#include "game.h"

/* The pieces of the original that the rules read: rules.h. */
static void tables_load(void)
{
    static const struct { uint16_t at; uint8_t *to; uint16_t n; } part[4] = {
        { AT_WAYS, HAVE_WAYS, 0x800 }, { AT_LOOKS, HAVE_LOOKS, 0x500 }, { AT_ROOMS, HAVE_ROOMS, 0x200 }, { AT_RUNNER, HAVE_RUNNER, 0x100 }
    };
    /* the keys of the original: port, bit, letter. Its order is left, right, up, down, fire, pause */
    uint8_t n, i, port;
    uint16_t k;

    for (n = 0; n < 4; ++n)
        for (k = 0; k < part[n].n; ++k)
            part[n].to[k] = orig_get(part[n].at + k);
    for (n = 0; n < 6; ++n) {
        port = sp_peek(DAT_TABLES_KEYS + n * 3, DATA_GAME);
        for (i = 0; port & 1; ++i)
            port >>= 1;
        key_row[n] = i;
        key_bit[n] = sp_peek(DAT_TABLES_KEYS + n * 3 + 1, DATA_GAME);
    }
}

/* The card gave no data after the start-up: nothing can go on. */
static void failed(void)
{
    ZXN_NEXTREG(REG_FALLBACK_COLOR, 0xE0);
    intrinsic_di();
    for (;;)
        ;
}

static uint8_t sparks_on;

/* The rules call it in the middle of a pass. */
void show_sparks(void)
{
    sparks_on = 1;
    sp_far16(view_sparks, BANK_VIEW);
}

#define VIEW(f) sp_far16(f, BANK_VIEW)
#define FRONT(f) sp_far16(f, BANK_FRONT)
#define PLAY(f) sp_far16(f, BANK_PLAY)

/* A new arena: its picture, the doors, the player walks in. */
static void arena_begin(void)
{
    uint8_t n;

    text_clear();
    sp_far16_ptr(view_place, (void *)(world.arena3 ? PLACE_ARENA3 : world.room >= 0x11 ? PLACE_ARENA2 : PLACE_ARENA1), BANK_VIEW);
    VIEW(view_dissolve);
    VIEW(view_best);
    VIEW(view_panel);
    VIEW(view_doors);
    VIEW(view_new);
    memset(shown, 0xFF, sizeof shown);
    world.alive = 0;
    for (n = 15; n; --n) {
        sets_wait();
        PLAY(game_walk);
        VIEW(view_pass);
    }
    VIEW(view_stop);
    VIEW(view_show);
    VIEW(view_name);
    FRONT(front_plan);
}

static void pause(void)
{
    VIEW(view_stop);
    sound_end();
    while (PAUSE_HELD)
        keys_read();
    while (!key_any())
        wait_frame();
    key_none();
}

/* From the first pass to the last life. */
static void play(void)
{
    uint8_t white = 0;

    for (;;) {
        sets_wait();
        controls();
        if (ABORT_HELD)
            return;
        if (PAUSE_HELD)
            pause();
        event = 0;
        PLAY(game_pass);
        if (sparks_on) {
            sparks_on = 0;
            VIEW(view_sparks_end);
        }
        if (event & E_DEAD_END) {
            FRONT(front_over);
            return;
        }
        if (event & E_ROOM) {
            VIEW(view_scroll);
            VIEW(view_new);
            VIEW(view_name);
        }
        VIEW(view_pass);
        if (white)
            VIEW(view_flash_end);
        white = world.flash;
        if (white)
            VIEW(view_flash);
        if (event & E_ARENA) {
            if (world.room == 0x16 && world.arena3) {
                FRONT(front_ending);
                PLAY(game_arena);
                PLAY(game_new);
            } else {
                FRONT(front_won);
                PLAY(game_arena);
            }
            arena_begin();
        }
    }
}

int main(void)
{
    uint16_t best = 200, seed = 0x13F3, cobra = 0x04D2;

    intrinsic_di();
    ZXN_NEXTREG(REG_TURBO_MODE, 0x03);          /* 28 MHz */
    sp_far8(boot_run, SPO_PAGE_BOOT);
    if (load_group(GROUP_SPRITES) || load_group(GROUP_SCENE))
        failed();
    tables_load();
    load_palette(SET_SPRITES, RPC_SELECT_SPRITES_PALETTE_0);
    sound_start();
    machine_start();
    VIEW(text_start);
    VIEW(view_start);
    win_end();
    FRONT(front_tune);
    world.limit = 0x32;
    for (;;) {
        world.best = best;
        world.seed = seed;
        world.cobra = world.cobra_start = cobra;
        FRONT(front_best);
        best = world.best;
        FRONT(front_title);
        FRONT(front_stage);
        seed = world.seed;
        cobra = world.cobra_start;
        {
            uint8_t limit = world.limit;

            memset(&world, 0, sizeof world);
            world.limit = limit;
        }
        world.best = best;
        world.seed = seed;
        world.cobra = world.cobra_start = cobra;
        world.lives = 6;
        PLAY(game_new);
        arena_begin();
        play();
        seed = world.seed;
        cobra = world.cobra_start;
        sound_end();
    }
}
