#ifndef GAME_H
#define GAME_H

#include <stdint.h>
#include "mem/mem.h"
#include "spooge.h"
#include "rules/shown.h"

/* Code. Call it with sp_far16. */
#define BANK_PLAY SP_BANK16(16)         /* the rules */
#define BANK_VIEW SP_BANK16(17)         /* the arena, the sprites */
#define BANK_FRONT SP_BANK16(18)        /* the other screens, the tune */

/* Pages. gfx/pictures.json has 48 to 52 for the original's bytes and 64 to 76
 * for the finished pictures. */
#define PAGE_L2 18                      /* to 23: 256 x 192 */
#define L2_BANK 9                       /* the same, as Layer 2 counts */
#define PAGE_L2_B 54                    /* to 59: the second picture, for the end of a boss */
#define PAGE_SPARKS 60                  /* the blasts in the colours of Layer 2 */
#define PAGE_STRIP 61                   /* rows of the floor, for the way to another room */
#define PAGE_READ 78                    /* 8K from the card */
#define PAGE_CLIPS 79                   /* the sounds */
#define PAGE_PATTERNS 80                /* 9 pages: 64 sprite patterns of 4 bits in each */
#define PAGE_LISTS 89                   /* the sprites of 2 passes, 4 frames each */
#define PAGE_STORE 90                   /* 6 pages: the place as it is with nothing on it */

/* Windows for data in MMU0 and MMU1. The ROM is not there then: call win_end
 * before any read from the card. */
#define WIN_A ((uint8_t *)0x0000)
#define WIN_B ((uint8_t *)0x2000)
#define win_a(page) ZXN_WRITE_MMU0(page)
#define win_b(page) ZXN_WRITE_MMU1(page)
void win_end(void);                     /* puts the ROM back */

/* --- machine.c, main memory ------------------------------------------------ */

extern volatile uint8_t frames;         /* of the display */
extern uint8_t slow;                    /* 1: 60 frames in a second */
extern uint8_t late;                    /* passes that were not ready in time */

/* The lists of the sprites: the interrupt sends one of the set in each frame. */
#define NO_SET 0xFF
extern volatile uint8_t show_on, set_next, set_shown, set_step;
extern uint8_t set_frames[2], set_sprites[2];
void sets_wait(void);                   /* until the last pass shows: then the keys can be read */
void sprites_send(void);                /* list_n sprites from list_from */
extern uint8_t *list_from;
extern uint8_t list_n;
void machine_start(void);
void wait_frame(void);
#define PASS_TICKS 3                    /* the time of a pass of the rules, always */
void wait_ticks(uint8_t n);             /* fiftieths of a second */
uint8_t frames_of(uint8_t ticks);       /* ticks as frames, with the rest carried on */

extern uint8_t rows[8];                 /* half rows, from CAPS SHIFT, 0 = held */
void keys_read(void);
uint8_t key_any(void);
void key_none(void);                    /* waits until no key is down */
void key_wait(void);                    /* waits for a new key */
#define CONTROL_KEMPSTON 0
#define CONTROL_SINCLAIR 1
#define CONTROL_KEYS 2
extern uint8_t control;
#define KEY_LEFT 0
#define KEY_RIGHT 1
#define KEY_UP 2
#define KEY_DOWN 3
#define KEY_FIRE 4
#define KEY_PAUSE 5
extern uint8_t key_row[6], key_bit[6];
void controls(void);                    /* fills `keys` of the rules */
#define PAUSE_HELD (!(rows[key_row[KEY_PAUSE]] & key_bit[KEY_PAUSE]))
#define ABORT_HELD (!(rows[0] & 1) && !(rows[7] & 1))

/* --- sound.c, main memory --------------------------------------------------- */

void sound_start(void);                 /* once: makes the clips */
void sound_frame(void);                 /* the interrupt */
void sound_end(void);                   /* silence */
#define SOUND_COUNT 4                   /* a gift of the winner's screen */
#define SOUND_BEST 5
#define SOUND_ROAR 6                    /* a pass of the end of a boss */
void ay_send(void);                     /* the 11 registers of `ay` */

/* --- text.c, main memory --------------------------------------------------- */

/* Text is on the tilemap: columns and rows of 8 pixels in the 256 x 192 screen. */
void text_clear(void);
void text_put(uint8_t x, uint8_t y, uint8_t c, uint8_t colour);
void text_sign(uint8_t x, uint8_t y, uint8_t n, uint8_t colour);
void text_run(uint16_t offset, uint8_t x, uint8_t y, uint8_t colour, uint8_t signs);   /* offset: DAT_TEXTS_* */
void text_number(uint8_t x, uint8_t y, uint16_t n, uint8_t digits, uint8_t colour);
uint8_t orig_get(uint16_t at) __z88dk_fastcall;          /* a byte of the original, by its address */

/* --- bank view ------------------------------------------------------------- */

void *text_start(void);
void *view_start(void);                 /* once: the patterns of the sprites */
void *view_place(void *n);              /* PLACE_*: makes the picture in the store, loads the colours */
#define PLACE_STAGE 0
#define PLACE_ARENA1 1
#define PLACE_ARENA2 2
#define PLACE_ARENA3 3
void *view_show(void);                  /* the store on the screen, at once */
void *view_dissolve(void);              /* the same, cell by cell */
void *view_doors(void);
void *view_scroll(void);                /* to another room, by world.gone */
void *view_name(void);                  /* makes the letters for the name of the room */
void *view_new(void);                   /* no thing was there before */
void *view_pass(void);                  /* makes the lists of the pass that is done, to show next */
void *view_stop(void);                  /* after the last list */
void *view_sparks(void);
void *view_sparks_end(void);
void *view_hide(void);                  /* no sprites */
void *view_panel(void);                 /* score, lives */
void *view_best(void);
void *view_flash(void);
void *view_flash_end(void);
void *view_fade(void *n);               /* n of 8 of the colours */
void *view_colours(void);               /* takes the colours of now as the full ones */
/* A sprite that is no thing: `one` says which. */
typedef struct { uint8_t picture; uint8_t x, y; } sprite_t;     /* pixels */
extern sprite_t extra[4];
void *view_extra(void *n);              /* shows the first n of `extra`, in the next frame */
#define PICTURE_STAGE 0x6F              /* the 13 people of the stage come after the things */

/* --- bank play: the rules, as sp_far16 calls them ---------------------------- */

void *game_new(void);
void *game_arena(void);
void *game_walk(void);
void *game_pass(void);

/* --- bank front ------------------------------------------------------------ */

void *front_tune(void);                 /* the tune over the loading screen, until a key */
void *front_title(void);
void *front_stage(void);
void *front_plan(void);
void *front_won(void);
void *front_ending(void);
void *front_over(void);
void *front_best(void);

#endif
