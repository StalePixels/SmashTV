/* The foes, the shots, the prizes and the blasts: one pass. */
#include "shown.h"

/* WORKAROUND(z88dk #3217): the tables have a pointer to each. An index into an array
 * of a bank makes z80asm warn "integer range". */

#define LOOK_BLAST 0xE7B7
#define LOOK_END 0xE7BE         /* the last blast of a foe */
#define LOOK_FIRE 0xE7AB
#define LOOK_HURT_1 0xE7CB
#define LOOK_HURT_2 0xE7FC
#define PICTURE(n) (0xFF00 | (n))
#define WAY_DOWN 0xBC90
#define WAY_RIGHT 0xBC74
#define WAYS_16 0xBCC6

#define ROOM_BOSS1 0x08
#define ROOM_COBRA 0x15
#define ROOM_BOSS2 0x16

void blast(thing_t *t)
{
    t->type = T_BLAST;
    t->flags = F_BIG;
    t->look = LOOK_BLAST;
    t->way = 0;
    t->look_n = t->way_n = t->group = 0;
    sound(SOUND_BLAST);
}

/* --- prizes --------------------------------------------------------------- */

thing_t *prize_new(uint8_t kind)
{
    thing_t *t = FREE_FOE();
    uint8_t n;

    if (!t)
        return 0;
    t->type = T_PRIZE;
    do
        n = chance() & 0x1F;
    while (n >= 0x1A);
    t->x = (n + 2) | 4;
    t->y = (chance() & 0x0F) + 7;
    t->flags = F_BIG;
    t->hits = 40;
    t->look = PICTURE(kind);
    t->way = 0;
    t->score = 50;
    t->look_n = t->way_n = t->group = 0;
    return t;
}

void prize_any(void)
{
    uint8_t n = chance() & 3;

    prize_new(n == 3 ? 0x14 : 0x14 + n);
}

/* What a dead foe leaves. */
static void prize_drop(void)
{
    uint8_t n = chance() & 0x3F, x;
    thing_t *t;

    if (n == 0x1F) {
        prize_new(0x6B);
        return;
    }
    if (!(n & 0x0F)) {
        t = prize_new(0x13);
        x = (chance() & 3) + 11;
        n = (chance() & 3) + 12;
        if (t) {
            t->x = x;
            t->y = n;
        }
        return;
    }
    n = chance();
    if (n < 0x1E)
        prize_any();
    else if (n >= 0xE1)
        prize_new((n & 3) + 0x0F);
}

uint8_t prize_first(void)
{
    return world.arena3 ? 6 : orig_word(orig_word(0x6717 + (world.room << 1)) + 8) == 0xB498 ? 0 : 3;
}

static void take(thing_t *t)
{
    t->type = T_TAKEN;
    world.score_add += t->score;
}

static void count_won(uint8_t n)
{
    if (world.won[n] < 30)
        ++world.won[n];
}

/* Eight saws that go around the player. */
static void saws(void)
{
    uint8_t *p = orig_at(0xBD7F);       /* for each: x, y from the player, the way */
    uint8_t n;
    thing_t *t;

    for (n = 8; n; --n) {
        t = FREE_SHOT();
        if (!t)
            continue;
        t->type = T_MINE;
        t->flags = F_BIG | F_LEAVES;
        t->look = PICTURE(0x3A);
        t->hits = 75;
        t->look_n = t->way_n = t->group = 0;
        t->x = world.x + p[0];
        t->y = world.y + p[1];
        t->way = p[2] | (uint16_t)p[3] << 8;
        p += 4;
    }
    world.dx = world.dy = 0;
}

static void prize_got(thing_t *t)
{
    uint8_t n, kind = (uint8_t)t->look;

    sound(SOUND_PRIZE);
    switch (kind) {
    case 0x10:
        world.shield = 75;
        break;
    case 0x0F:
        world.triple = 35;
        world.spray = 0;
        break;
    case 0x11:
        world.bomb = 2;
        break;
    case 0x15:
    case 0x16:
        count_won(9);
        take(t);
        return;
    case 0x6B:
        if (world.lives < 9) {
            ++world.lives;
            sound(SOUND_LIFE);
        }
        break;
    case 0x13:
        saws();
        break;
    case 0x12:
        world.spray = 80;
        world.triple = 0;
        break;
    case 0x14:
        do
            n = chance() & 3;
        while (n == 3);
        count_won(prize_first() + n);
        take(t);
        return;
    default:
        return;
    }
    t->type = T_NONE;
}

/* --- the edges ------------------------------------------------------------- */

static void edges(thing_t *t)
{
    uint8_t c = 0, right = 0x1D, low = 0x19;

    if (t->x < 3) {
        t->x = 2;
        c = 1;
    }
    if (t->y < 7) {
        t->y = 6;
        c |= 4;
    }
    if (t->flags & F_BIG) {
        right = 0x1B;
        low = 0x17;
    }
    if (t->x >= right) {
        t->x = right;
        c |= 2;
    }
    if (t->y >= low) {
        t->y = low;
        c |= 8;
    }
    world.edge = c;
    if (c && (t->flags & F_LEAVES) && t->type != T_COMES)
        t->type = T_NONE;
}

/* --- movement -------------------------------------------------------------- */

/* The two cobras: each part goes to where the head was, and the head goes on by
 * chance. The same numbers come again in each pass, one further. */
static void cobra(thing_t *t)
{
    uint16_t seed;
    uint8_t n;

    if ((uint8_t)t->look == 0x42) {             /* the four pictures of the head */
        t[0].x = t[1].x = world.head_x;
        t[2].x = t[3].x = world.head_x + 3;
        t[0].y = t[2].y = world.head_y;
        t[1].y = t[3].y = world.head_y + 3;
        world.head_x = 0x08;
        world.head_y = 0x0D;
        return;
    }
    seed = world.seed;
    world.seed = world.cobra;
    t->x = world.head_x;
    n = chance() & 3;
    world.head_x += n == 3 ? 0 : n - 1;
    t->y = world.head_y;
    n = chance() & 3;
    world.head_y += n == 3 ? 0xFF : n - 1;
    world.cobra = world.seed;
    world.seed = seed;
}

static void script_way(thing_t *t)
{
    uint8_t *p, c, b;

    if (!t->way)
        return;
    p = orig_at(t->way);
    for (;;) {
        c = *p++;
        if (c < 0x73 || c > 0x80)
            break;
        switch (c) {
        case 0x80:
            t->way_n = *p++ - 1;
            break;
        case 0x7F:
            if (!t->way_n) {
                p += 2;
                break;
            }
            --t->way_n;
        case 0x7E:
            p = orig_at(p[0] | (uint16_t)p[1] << 8);
            break;
        case 0x7C:
            t->flags ^= F_MIRROR;
            break;
        default:                        /* the scripts have no others */
            return;
        }
    }
    b = *p++;
    if (t->flags & F_MIRROR)
        c = -c;
    if (world.edge & (c & 0x80 ? 1 : 2)) {
        t->flags ^= F_MIRROR;
        c = -c;
    }
    if (t->flags & F_UP)
        b = -b;
    if (world.edge & (b & 0x80 ? 4 : 8)) {
        t->flags ^= F_UP;
        b = -b;
    }
    t->x += c;
    t->y += b;
    t->way = orig_of(p);
}

static void move(thing_t *t)
{
    uint8_t x, y;

    if (world.room == ROOM_COBRA && ((uint8_t)t->look == 0x42 || (uint8_t)t->look == 0x44)) {
        cobra(t);
        return;
    }
    if (t->type == T_MINE && (uint8_t)t->look == 0x3A) {
        t->x += world.dx;
        t->y += world.dy;
        if (!--t->hits) {
            blast(t);
            return;
        }
    }
    if (t->type == T_TAKEN) {
        x = t->x;
        y = t->y;
        if (x >= 3)
            t->x -= (x >> 2) + 1;
        if (y >= 7)
            t->y -= ((uint8_t)(y - 4) >> 2) + 1;
        if (x < 3 && y < 7)
            t->type = T_NONE;
        return;
    }
    if ((t->flags & F_HUNTS) && !(world.tick & 0x0F)) {
        if (world.x < t->x) {
            t->flags |= F_MIRROR;
            --t->x;
        } else if (world.x > t->x) {
            t->flags &= ~F_MIRROR;
            ++t->x;
        }
        if (world.y < t->y)
            --t->y;
        else if (world.y > t->y)
            ++t->y;
        return;
    }
    script_way(t);
}

/* --- fire ------------------------------------------------------------------ */

static thing_t *shot_new(thing_t *from)
{
    thing_t *t = FREE_FOE();

    if (!t)
        return 0;
    t->type = T_SHOT;
    t->x = from->x;
    t->y = from->y;
    t->look_n = t->way_n = t->group = 0;
    return t;
}

/* The first thing of a pass that gets a high number may fire. Fault: a thing
 * that has no gun takes the turn too. */
static void foe_fires(thing_t *t)
{
    thing_t *s;

    if (world.fired || chance() < 0xF0)
        return;
    world.fired = 1;
    if (!(t->flags & F_FIRES))
        return;
    s = shot_new(t);
    if (!s)
        return;
    s->flags = world.x >= s->x ? F_LEAVES : F_LEAVES | F_MIRROR;
    s->way = orig_word(WAYS_16 + ((chance() & 0x0F) << 1));
    s->look = LOOK_FIRE;
    if ((uint8_t)t->look == 0x43) {
        s->look = PICTURE(0x61);
        s->flags = F_BIG | F_LEAVES;
    } else if ((uint8_t)t->look == 0x0C)
        s->look = PICTURE(0x05);
    else
        return;
    s->way = WAY_DOWN;
    ++s->x;
}

static void tank_fires(thing_t *t, uint8_t right)
{
    thing_t *s = shot_new(t);

    if (!s)
        return;
    ++s->y;
    if (right)
        s->x += 2;
    s->flags = right ? F_LEAVES : F_LEAVES | F_MIRROR;
    s->way = WAY_RIGHT;
    s->look = PICTURE(0x04);
}

/* --- hits ------------------------------------------------------------------ */

/* Where a part of a foe flies. */
typedef struct { uint16_t way; uint8_t mirror; } fly_t;

static uint8_t splinter(thing_t *from, uint16_t way, uint8_t mirror)
{
    thing_t *t = shot_new(from);

    if (!t)
        return 0;
    t->flags = F_BIG | F_LEAVES | mirror;
    t->look = PICTURE(0x6E);
    t->way = way;
    sound(SOUND_BLAST);
    return 1;
}

static const fly_t splinter_ways_body[] = {
    { 0xBC66, 0 }, { 0xBC58, 0 }, { 0xBC90, 0 }, { 0xBC82, 0 }, { 0xBC74, 0 },
    { 0xBC66, 1 }, { 0xBC82, 1 }, { 0xBC74, 1 }
};
static const fly_t *splinter_ways = splinter_ways_body;

static void splinters(thing_t *from)
{
    uint8_t n;

    for (n = 0; n < 8; ++n)
        if (!splinter(from, splinter_ways[n].way, splinter_ways[n].mirror))
            return;
}

static const fly_t piece_ways_body[] = {
    { 0xBC29, 0 }, { 0xBC3D, 0 }, { 0xBC29, 1 }, { 0xBC3D, 1 }
};
static const fly_t *piece_ways = piece_ways_body;

/* Four blasts that fly apart. */
static void pieces(thing_t *from)
{
    uint8_t n;
    thing_t *t;

    for (n = 0; n < 4; ++n) {
        t = FREE_FOE();
        if (!t)
            return;
        blast(t);
        t->way = piece_ways[n].way;
        t->x = from->x;
        t->y = from->y;
        t->flags |= F_LEAVES | piece_ways[n].mirror;
    }
}

static void spark_place(spark_t *s)
{
    s->x = (chance() & 0x0F) + 7;
    s->y = (chance() & 0x0F) + 7;
}

static void boss_ends(void)
{
    uint8_t n, pass, k;
    spark_t *s;

    s = SPARK(0);
    for (n = SPARKS; n; --n, ++s) {
        do
            k = chance() & 7;
        while (k >= 6);
        s->age = k;
        spark_place(s);
    }
    for (pass = 70; pass; --pass) {
        ++world.tick;
        player_move();
        world.man = player_life();
        if (event & E_DEAD_END)
            return;
        s = SPARK(0);
        for (n = SPARKS; n; --n, ++s) {
            if (++s->age >= 6) {
                s->age = 0;
                spark_place(s);
            } else
                chance();
            chance();
        }
        show_sparks();
    }
    for (n = 0; n < THINGS; ++n)
        things[n].type = T_NONE;
}

static void foe_dies(thing_t *t)
{
    uint8_t n, group = t->group;
    thing_t *o;

    if (!group) {
        if (t->type == T_ROUGH)
            splinters(t);
        blast(t);
        t->look = LOOK_END;
    } else {
        world.score_add += 100;
        score_take();
        for (n = FOES, o = things; n; --n, ++o)
            if (o->type && o->group == group)
                blast(o);
        boss_ends();
        if (event & E_DEAD_END)
            return;
    }
    pieces(t);
    world.score_add += t->score;
}

static void foe_hit(thing_t *t)
{
    thing_t *o;
    uint8_t n;

    if (!--t->hits) {
        foe_dies(t);
        if (!(event & E_DEAD_END))
            prize_drop();
        return;
    }
    if (t->group && (world.room == ROOM_BOSS1 || world.room == ROOM_COBRA || world.room == ROOM_BOSS2)) {
        if (world.room != ROOM_COBRA)
            world.hurt = 1;
        n = chance();
        if (n >= 0xDE) {
            o = prize_new((n & 3) + 0x0F);
            if (o)
                o->y = 0x17;
        }
    }
    o = FREE_FOE();
    if (o) {
        *o = *t;
        blast(o);
    }
}

/* The next of his shots, from `shot_at` on, that is in a box: x from box_x - size
 * to box_x, not below `box_least`, and y the same. shot_left is how many are left
 * to look at. 0: none. The Next has it in assembly: every foe looks at every shot. */
static thing_t *shot_at;
static uint8_t shot_left, box_x, box_y, box_size, box_least;
#ifdef __SDCC
static uint8_t shot_find(void) __naked __preserves_regs(iyl,iyh)
{
__asm
    ld a,(_shot_left)
    or a
    jr z,shot_none
    ld b,a
    ld hl,(_shot_at)
shot_next:
    ld a,(hl)
    or a
    jr z,shot_free
    push hl
    inc hl
    ld c,(hl)                   ; x
    inc hl
    ld e,(hl)                   ; y
    pop hl
    ld a,(_box_least)
    dec a
    cp c
    jr nc,shot_free             ; x is below the least
    ld a,(_box_size)
    ld d,a
    ld a,(_box_x)
    sub c
    cp d
    jr nc,shot_free
    ld a,(_box_y)
    sub e
    cp d
    jr c,shot_found
shot_free:
    ld de,13
    add hl,de
    djnz shot_next
shot_none:
    xor a
    ld (_shot_left),a
    ld l,a
    ret
shot_found:
    ld (_shot_at),hl
    ld a,b
    ld (_shot_left),a
    ld l,1
    ret
__endasm;
}
#else
static uint8_t shot_find(void)
{
    for (; shot_left; --shot_left, ++shot_at)
        if (shot_at->type && shot_at->x >= box_least && (uint8_t)(box_x - shot_at->x) < box_size && (uint8_t)(box_y - shot_at->y) < box_size)
            return 1;
    return 0;
}
#endif

/* A shot at x hits a small thing at x and x + 1, a big one from x - 2 to x + 2,
 * and no big one when x is less than 3. A foe that dies is a blast, so big, for
 * the shots after that one. */
static void shots_hit(thing_t *t)
{
    if (t->type >= T_PRIZE)
        return;
    shot_at = &things[FOES];
    shot_left = SHOTS;
    for (;;) {
        if (t->flags & F_BIG) {
            box_size = 5;
            box_least = 3;
            box_x = t->x + 2;
            box_y = t->y + 2;
        } else {
            box_size = 2;
            box_least = 1;
            box_x = t->x;
            box_y = t->y;
        }
        if (!shot_find())
            return;
        foe_hit(t);
        if (event & E_DEAD_END)
            return;
        shot_at->type = T_NONE;
        ++shot_at;
        --shot_left;
    }
}

/* The player and a thing at the same place. */
static void touch(thing_t *t)
{
    uint8_t n;

    if (world.dead || t->type >= T_MINE)
        return;
    if (t->type == T_PRIZE) {
        if (!t->hits) {
            blast(t);
            return;
        }
        --t->hits;
    }
    if (t->flags & F_BIG) {
        if ((uint8_t)(t->x + 1 - world.x) >= 3 || (uint8_t)(t->y + 2 - world.y) >= 5)
            return;
    } else if (t->x != world.x + 1 || (uint8_t)(t->y - world.y) >= 3)
        return;
    if (t->type == T_PRIZE)
        prize_got(t);
    else if (!world.shield) {
        world.dead = 20;
        for (n = 3; n; --n)
            chance();
    }
}

/* --- pictures -------------------------------------------------------------- */

/* The picture of this pass goes to `picture`. */
static uint8_t picture;

static void script_look(thing_t *t)
{
    uint8_t *p, c;

start:
    if (world.hurt && t->group && (t->look >> 8) != 0xFF)
        t->look = world.room == ROOM_BOSS2 ? LOOK_HURT_2 : LOOK_HURT_1;
    if ((t->look >> 8) == 0xFF) {
        picture = (uint8_t)t->look;
        return;
    }
    p = orig_at(t->look);
    for (;;) {
        c = *p++;
        if (c < 0x72 || c == 0xFF)
            break;
        switch (c) {
        case 0x80:
            t->look_n = *p++ - 1;
            break;
        case 0x7F:
            if (!t->look_n) {
                p += 2;
                break;
            }
            --t->look_n;
        case 0x7E:
            p = orig_at(p[0] | (uint16_t)p[1] << 8);
            break;
        case 0x7D:
            t->type = T_NONE;
            return;
        case 0x79:
            blast(t);
            goto start;
        case 0x77:
            t->flags ^= F_TURNED;
            break;
        case 0x76:
            t->type = T_FOE;
            break;
        case 0x75:
            tank_fires(t, 0);
            break;
        case 0x74:
            tank_fires(t, 1);
            break;
        case 0x73:
            t->type = T_ROUGH;
            break;
        default:
            return;
        }
    }
    t->look = (uint16_t)(p - HAVE_LOOKS) + AT_LOOKS;
    picture = c;
}

/* --- the pass -------------------------------------------------------------- */

void things_pass(void)
{
    uint8_t n;
    uint16_t seed;
    thing_t *t = things;
    shown_t *s = shown;

    if (world.room == ROOM_COBRA) {
        seed = world.seed;
        world.seed = world.cobra_start;
        chance();
        chance();
        world.cobra = world.cobra_start = world.seed;
        world.seed = seed;
        world.head_x = 0x13;
        world.head_y = 0x0D;
    }
    world.alive = world.hurt = world.fired = 0;
    for (n = 0; n < THINGS; ++n, ++t, ++s) {
        s->picture = 0xFF;
        if (!t->type)
            continue;
        edges(t);
        move(t);
        edges(t);
        if (world.bomb == 1 && (t->type == T_COMES || t->type == T_FOE) && !t->group) {
            blast(t);
            world.score_add += t->score;
        }
        if (!t->type)
            continue;
        foe_fires(t);
        shots_hit(t);
        if (event & E_DEAD_END)
            return;
        touch(t);
        if (t->type)
            script_look(t);
        if (!t->type)
            continue;
        ++world.alive;
        s->picture = picture;
        s->x = t->x;
        s->y = t->y;
        s->flags = t->flags;
    }
    if (world.bomb && !--world.bomb)
        world.flash = 1;
}
