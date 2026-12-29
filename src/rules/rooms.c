/* The rooms: the waves of foes, the exits, the end of an arena. */
#include "rules.h"

#define ROOMS 0x6717
#define ROOM_FIRST 0x03
#define ROOM_BOSS1 0x08
#define ROOM_ARENA2 0x11
#define ROOM_BOSS2 0x16
#define FOES_BOSS2 0xBF07
#define FOES_SECOND 0xBF8C              /* the second form of that boss */
#define FOES_BOSS3 0xC046               /* the same room, in arena 3 */
#define WAVE_WAIT 0xFE                  /* until all foes are gone */
#define WAVE_END 0xFF

static uint16_t exits;                  /* the four exits of the room */
static uint16_t foes;                   /* the foes that are there from the start */

/* A list of foes: how many, their way, then 5 bytes for each. */
static void foes_place(uint16_t at)
{
    uint8_t *p = orig_at(at), n = *p++;
    uint16_t way = p[0] | (uint16_t)p[1] << 8;
    thing_t *t;

    p += 2;
    world.group += 3;
    for (; n; --n) {
        t = FREE_FOE();
        if (!t)
            continue;
        t->type = T_FOE;
        t->x = p[0];
        t->y = p[1];
        t->flags = p[2];
        t->hits = 45;
        t->look = p[3] | (uint16_t)p[4] << 8;
        t->way = way;
        t->score = 100;
        t->look_n = t->way_n = 0;
        t->group = world.group;
        p += 5;
    }
}

void room_enter(uint8_t room)
{
    uint16_t at = orig_word(ROOMS + (room << 1));
    uint8_t n;

    for (n = 0; n < THINGS; ++n)
        things[n].type = T_NONE;
    world.room = room;
    world.column = 6;
    world.name_left = 3;
    foes = orig_word(at + 4);
    if (foes == FOES_BOSS2 && world.arena3)
        foes = FOES_BOSS3;
    if (foes >> 8)
        foes_place(foes);
    world.wave = orig_word(at + 6);
    world.wave_n = world.open = world.alive = world.gifts = world.cleared = 0;
    exits = at + 10;
    if (room == 0x02 || room == 0x0C || room == 0x18) {
        world.gifts = 20;
        prize_any();
    }
}

/* --- the exits ------------------------------------------------------------- */

static void exit_sign(uint8_t x, uint8_t y)
{
    thing_t *t = FREE_FOE();

    if (!t)
        return;
    t->type = T_BLAST;
    t->x = x;
    t->y = y;
    t->flags = F_BIG;
    t->hits = 0;
    t->look = 0xE863;
    t->way = 0;
    t->look_n = t->way_n = t->group = 0;
}

static void exits_open(void)
{
    uint8_t *p = orig_at(exits);

    if (world.open)
        return;
    world.open = 1;
    if (p[0] != 0xFF)
        exit_sign(0x03, 0x0F);
    if (p[1] != 0xFF)
        exit_sign(0x1A, 0x0F);
    if (p[2] != 0xFF)
        exit_sign(0x0E, 0x06);
    if (p[3] != 0xFF)
        exit_sign(0x0E, 0x17);
}

void exits_pass(void)
{
    uint8_t *p = orig_at(exits), n;

    if (!world.open)
        return;
    if (world.y >= 0x0E && world.y < 0x11) {
        if (p[0] != 0xFF && world.x == 0x02)
            n = 0;
        else if (p[1] != 0xFF && world.x == 0x1B)
            n = 1;
        else
            return;
    } else {
        if (world.x < 0x0D || world.x >= 0x11)
            return;
        if (p[2] != 0xFF && world.y == 0x06)
            n = 2;
        else if (p[3] != 0xFF && world.y == 0x17)
            n = 3;
        else
            return;
    }
    room_enter(p[n]);
    if (n == 0)
        world.x = 0x1B;
    else if (n == 1)
        world.x = 0x02;
    else if (n == 2)
        world.y = 0x17;
    else
        world.y = 0x06;
    world.open = 0;
    world.gone = n;
    event = E_ROOM;
}

/* --- the waves ------------------------------------------------------------- */

static void wave_over(void)
{
    if (world.alive)
        return;
    if (world.cleared) {
        event = E_ARENA;
        return;
    }
    if (world.room != ROOM_BOSS1 && world.room != ROOM_BOSS2) {
        exits_open();
        return;
    }
    if (world.room == ROOM_BOSS2 && !world.second) {
        world.second = 1;
        foes_place(FOES_SECOND);
        return;
    }
    world.gifts = world.cleared = 45;
    prize_any();
    world.lives = world.lives + 2 >= 10 ? 9 : world.lives + 2;
}

static void foe_comes(uint8_t *p)
{
    thing_t *t = FREE_FOE();
    uint8_t x = 0x02, y = 0x06, side;

    if (!t)
        return;
    world.limit = p[1];
    if (world.again && world.limit >= 0x33)
        world.limit -= 0x32;
    side = p[2];
    switch (side) {
    case 1:
        x = 0x1B;
    case 0:
        y = (chance() & 7) + 11;
        break;
    case 3:
        y = 0x17;
    case 2:
        x = (chance() & 7) + 11;
        break;
    case 4:
        x = (chance() & 15) + 8;
        break;
    case 5:
        y = 0x0E;
        break;
    default:
        x = world.column;
        world.column += 6;
    }
    ++world.wave_n;
    p = orig_at(p[3] | (uint16_t)p[4] << 8);
    t->type = p[0];
    t->x = x;
    t->y = y;
    t->flags = p[2];
    t->hits = p[3];
    t->look = p[4] | (uint16_t)p[5] << 8;
    t->way = p[6] | (uint16_t)p[7] << 8;
    t->score = p[8];
    t->look_n = t->way_n = 0;
    t->group = p[9];
}

void score_take(void)
{
    world.score += world.score_add;
    world.score_add = 0;
}

/* No foe comes in a pass that brought points. */
void waves_pass(void)
{
    uint8_t *p;

    if (world.score_add) {
        score_take();
        return;
    }
    if (world.dead)
        return;
    p = orig_at(world.wave);
    if (world.chance < world.limit) {
        if (*p == WAVE_END)
            wave_over();
        return;
    }
    if (!FREE_FOE())
        return;
    for (;;) {
        if (*p == WAVE_WAIT) {
            if (world.alive)
                return;
            ++p;
            ++world.wave;
        } else if (*p == WAVE_END) {
            wave_over();
            return;
        } else if (*p == world.wave_n) {
            p += 5;
            world.wave += 5;
            world.wave_n = 0;
        } else
            break;
    }
    foe_comes(p);
}

/* --- the pass -------------------------------------------------------------- */

void rules_pass(void)
{
    world.flash = 0;
    player_move();
    exits_pass();
    world.man = player_life();
    if (event & E_DEAD_END)
        return;
    things_pass();
    if (event & E_DEAD_END)
        return;
    fire_pass();
    world.name_now = 0;
    if (world.name_left && (world.tick & 0x1F) >= 0x10) {
        world.name_now = 1;
        if ((world.tick & 0x1F) == 0x1F)
            --world.name_left;
    }
    waves_pass();
    if ((world.tick & 1) && world.gifts) {
        --world.gifts;
        prize_any();
    }
    world.chance = chance();
    ++world.tick;
    if (world.shield)
        --world.shield;
}

static void won_none(void)
{
    uint8_t n;

    for (n = 0; n < 10; ++n)
        world.won[n] = 0;
}

void rules_walk(void)
{
    world.walks_in = 1;
    world.flash = world.name_now = 0;
    player_move();
    world.man = player_life();
    ++world.tick;
    world.walks_in = 0;
}

/* A new game. `again` and the score stay after the ending. */
void rules_game(void)
{
    world.x = 0x0F;
    world.y = 0;
    world.arena3 = 0;
    room_enter(ROOM_FIRST);
    won_none();
}

/* The arena is won. Returns with event 0 when the ending comes. */
void rules_arena(void)
{
    world.x = 0x0F;
    world.y = 0;
    if (world.room == ROOM_BOSS2) {
        if (world.arena3) {
            event = 0;
            world.again = 1;
            return;
        }
        world.arena3 = 1;
    }
    room_enter(ROOM_ARENA2);
    won_none();
}
