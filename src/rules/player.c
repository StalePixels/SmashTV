/* The player: his steps, his shots, his lives. */
#include "rules.h"

#define LEFT 2
#define RIGHT 0x1B
#define TOP 6
#define LOW 0x17

void player_move(void)
{
    uint8_t x = world.x, y = world.y, look = world.look & 0xFE;

    if (world.dead)
        return;
    if (world.walks_in) {
        if (y != LOW) {
            ++y;
            look = 8;
        } else
            goto done;
    } else if (keys & (K_LEFT | K_RIGHT)) {
        if (keys & K_LEFT) {
            if (x != LEFT) {
                --x;
                look = 0x84;
            }
        } else if (x != RIGHT) {
            ++x;
            look = 0x04;
        }
        if (keys & K_UP) {
            if (y != TOP) {
                --y;
                look = keys & K_LEFT ? 0x82 : 0x02;
            }
        } else if ((keys & K_DOWN) && y != LOW) {
            ++y;
            look = keys & K_LEFT ? 0x86 : 0x06;
        }
    } else if (keys & K_UP) {
        if (y != TOP) {
            --y;
            look = 0;
        }
    } else if (!(keys & K_DOWN) || y == LOW)
        goto done;
    else {
        ++y;
        look = 8;
    }
    world.look = look + (world.tick & 1);
done:
    world.dx = x - world.x;
    world.dy = y - world.y;
    world.x = x;
    world.y = y;
}

uint8_t player_life(void)
{
    if (world.dead) {
        if (!--world.dead) {
            if (!world.lives)
                event = E_DEAD_END;
            else {
                --world.lives;
                world.shield = 25;
            }
            return 0xFF;
        }
    }
    if (world.shield && ++world.spin >= 3)
        world.spin = 0;
    return world.dead ? 0x23 + (world.tick & 1) : world.look & 0x7F;
}

/* --- his shots ------------------------------------------------------------- */

#define WAYS_1 0xBC9E                   /* for each way that he faces */
#define WAYS_3 0xBCA8
#define LOOK_SHOT 0xFF00
#define LOOK_SPRAY 0xE7A3

static thing_t *shot(uint16_t look, uint16_t way)
{
    thing_t *t = FREE_SHOT();

    if (!t)
        return 0;
    t->type = T_MINE;
    t->x = world.x + 1;
    t->y = world.y + 1;
    t->flags = world.look & 0x80 ? F_LEAVES | F_MIRROR : F_LEAVES;
    t->look = look;
    t->way = orig_word(way);
    t->look_n = t->way_n = t->group = 0;
    return t;
}

void fire_pass(void)
{
    uint8_t n;
    uint16_t way;
    thing_t *t;

    if (world.dead)
        return;
    if (!(keys & K_FIRE)) {
        world.held = 0;
        return;
    }
    way = WAYS_1 + (world.look & 0x7E);
    if (world.spray) {
        --world.spray;
        sound(SOUND_SHOT);
        if (!FREE_SHOT())
            return;
        t = shot(LOOK_SPRAY, way);
        t->x = world.x + (chance() & 1);
        t->y = world.y + (chance() & 1);
        return;
    }
    if (world.held)
        return;
    sound(SOUND_SHOT);
    world.held = 1;
    if (!world.triple) {
        shot(LOOK_SHOT, way);
        return;
    }
    --world.triple;
    way = WAYS_3 + 3 * (world.look & 0x7E);
    for (n = 3; n; --n)
        if (shot(LOOK_SHOT, way))
            way += 2;
}
