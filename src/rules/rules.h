/* The rules. docs/map.md describes them. Nothing here draws or reads the
 * hardware, and it compiles for the computer too: test/rules/. */
#ifndef RULES_H
#define RULES_H

#include <stdint.h>

/* --- the things ------------------------------------------------------------ */

/* The bytes of the original, in its order: test/rules/rules.py compares them. */
typedef struct {
    uint8_t type;               /* T_* */
    uint8_t x, y;               /* cells of 8 pixels */
    uint8_t flags;              /* F_* */
    uint8_t hits;               /* that it can take, or the passes it has left */
    uint16_t look;              /* its pictures: a script, or 0xFF00 + one picture */
    uint16_t way;               /* its movement: a script, or 0 */
    uint8_t score;
    uint8_t look_n, way_n;      /* loops left in each script */
    uint8_t group;              /* the parts of one boss have the same number */
} thing_t;

#define FOES 32                 /* foes, their shots, prizes, blasts */
#define SHOTS 12                /* the player's shots, after them */
#define THINGS (FOES + SHOTS)

#define T_NONE 0
#define T_SHOT 1                /* a foe's shot, or a splinter */
#define T_ROUGH 2               /* a foe that bursts into splinters */
#define T_FOE 3
#define T_PRIZE 4
#define T_MINE 5                /* the player's shot */
#define T_BLAST 6
#define T_TAKEN 7               /* a prize on its way to the panel */
#define T_COMES 8               /* a foe that nothing can hit yet */

#define F_MIRROR 0x01
#define F_UP 0x02               /* moves upside down */
#define F_HUNTS 0x04
#define F_FIRES 0x08
#define F_BIG 0x10              /* 24 x 24, else 8 x 8 */
#define F_SOLID 0x20            /* no holes */
#define F_LEAVES 0x40           /* gone at the edge */
#define F_TURNED 0x80           /* drawn mirrored */

extern thing_t things[THINGS];

/* --- the state ------------------------------------------------------------- */

typedef struct {
    uint16_t score, best;       /* tens of points */
    uint8_t score_add;
    uint8_t look;               /* the way the player faces, in steps of 2, + a step; bit 7 is left */
    uint8_t tick;
    uint8_t held;               /* fire was down in the last pass */
    uint8_t chance;             /* the random number of the pass */
    uint8_t x, y;
    uint8_t bomb;
    uint8_t name_left;          /* times that the name of the room still shows */
    uint8_t open;               /* the exits are open */
    uint8_t room;
    uint8_t group;
    uint8_t shield;             /* passes */
    uint8_t triple;             /* shots of three */
    uint16_t wave;              /* the place in the list of waves */
    uint8_t wave_n;             /* foes that this wave sent */
    uint8_t alive;
    int8_t dx, dy;              /* the player's step */
    uint8_t spray;              /* passes of quick fire */
    uint8_t gifts;              /* prizes after the end of a room */
    uint8_t cleared;            /* the boss is dead */
    uint8_t arena3;
    uint8_t lives;
    uint8_t hurt;               /* a boss was hit */
    uint8_t second;             /* the second form of the boss of room 0x16 */
    uint8_t dead;               /* passes until the player is back */
    uint8_t column;
    uint8_t fired;              /* a foe had its turn to fire in this pass */
    uint8_t again;              /* a game after the ending */
    uint8_t walks_in;
    uint8_t edge;               /* the edges that the thing is at */
    uint8_t limit;              /* for the next foe, against `chance` */
    uint16_t seed;
    uint8_t head_x, head_y;     /* the cobra */
    uint16_t cobra, cobra_start;
    uint8_t won[10];            /* 3 prizes for each arena, then cash */
    uint8_t gone;               /* 0 left, 1 right, 2 up, 3 down */
    uint8_t name_now;           /* the name of the room shows */
    uint8_t flash;              /* the bomb went off in this pass */
    uint8_t spin;               /* the picture of the shield: 0 to 2 */
    uint8_t man;                /* the picture of the player, or 0xFF; bit 7 of `look` is the mirror */
} world_t;

extern world_t world;

/* What the pass asks of the loop. */
#define E_DEAD_END 1            /* no life left */
#define E_ARENA 2               /* the arena is won */
extern uint8_t event;
#define E_ROOM 4                /* went to another room, by the exit in world.gone */

#define K_RIGHT 0x01
#define K_LEFT 0x02
#define K_DOWN 0x04
#define K_UP 0x08
#define K_FIRE 0x10
extern uint8_t keys;

/* --- the original's tables, as addresses of the running original ------------ */

/* Four pieces of its memory. The program gives their places. */
#define AT_ROOMS 0x6700         /* to 0x68FF */
#define AT_RUNNER 0x7B00        /* to 0x7BFF: one kind of foe, between the code */
#define AT_WAYS 0xBC00          /* to 0xC3FF */
#define AT_LOOKS 0xE400         /* to 0xE8FF */
#define AT_FAULT 0xF53A         /* a fault: in the original's picture. floor_bits has what is there */
#ifdef __SDCC
#define HAVE_ROOMS ((uint8_t *)0x4D00)
#define HAVE_WAYS ((uint8_t *)0x4000)
#define HAVE_LOOKS ((uint8_t *)0x4800)
#define HAVE_RUNNER ((uint8_t *)0x4F00)
#else
extern uint8_t have_rooms[0x200], have_ways[0x800], have_looks[0x500], have_runner[0x100];
#define HAVE_ROOMS have_rooms
#define HAVE_WAYS have_ways
#define HAVE_LOOKS have_looks
#define HAVE_RUNNER have_runner
#endif
uint8_t *orig_at(uint16_t a);
uint16_t orig_of(uint8_t *p);    /* the other way */
uint16_t orig_word(uint16_t a);

typedef struct { uint16_t plan, name, foes, waves, prizes; uint8_t exits[4]; } room_t;
#define ROOM_NAME(r) orig_word(orig_word(0x6717 + ((r) << 1)) + 2)
#define NAME_ARENA3 0x6706      /* the last boss of the third arena */

/* --- calls ----------------------------------------------------------------- */

void rules_game(void);          /* a new game: lives, score, first room */
void rules_arena(void);         /* the next arena, or `again` from the start */
void rules_walk(void);          /* a pass of the way in */
void rules_pass(void);
void room_enter(uint8_t room);

uint8_t chance(void);
uint8_t player_life(void);      /* counts his death. The picture for world.man */
void player_move(void);
void things_pass(void);
void fire_pass(void);
void exits_pass(void);
void waves_pass(void);
void blast(thing_t *t);
void prize_any(void);
thing_t *prize_new(uint8_t kind);
thing_t *thing_free(uint8_t first, uint8_t n);
#define FREE_FOE() thing_free(0, FOES)
#define FREE_SHOT() thing_free(FOES, SHOTS)
void score_take(void);
uint8_t prize_first(void);      /* the first of the 3 prizes in world.won */

/* --- given by the program -------------------------------------------------- */

#define SOUND_SHOT 0
#define SOUND_BLAST 1
#define SOUND_PRIZE 2
#define SOUND_LIFE 3
void sound(uint8_t n);

/* The end of a boss: 70 passes with 60 blasts, in the bytes of the things. */
typedef struct { uint8_t age, x, y; } spark_t;
#define SPARKS 60
#define SPARK(n) ((spark_t *)things + (n))
void show_sparks(void);         /* draws a pass of them, in its time */

#endif
