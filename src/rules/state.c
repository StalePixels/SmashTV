/* The state, chance, and the original's tables. Main memory. */
#include "shown.h"

thing_t things[THINGS];
shown_t shown[THINGS];
world_t world;
uint8_t event, keys;
#ifndef __SDCC
uint8_t have_rooms[0x200], have_ways[0x800], have_looks[0x500], have_runner[0x100];
#endif

/* One of the 16 ways of a foe's shot is a fault: its address is in the picture
 * that the original draws, on the lines of the floor. This is what it reads
 * there. It takes the shot out of the room at its first step. */
static const uint8_t floor_bits[2] = { 0x00, 0x80 };

uint8_t *orig_at(uint16_t a)
{
    if (a >= AT_FAULT)
        return (uint8_t *)floor_bits + (a - AT_FAULT);
    if (a >= AT_LOOKS)
        return HAVE_LOOKS + (a - AT_LOOKS);
    if (a >= AT_WAYS)
        return HAVE_WAYS + (a - AT_WAYS);
    if (a >= AT_RUNNER)
        return HAVE_RUNNER + (a - AT_RUNNER);
    return HAVE_ROOMS + (a - AT_ROOMS);
}

uint16_t orig_of(uint8_t *p)
{
    if (p >= HAVE_WAYS && p < HAVE_WAYS + 0x800)
        return (uint16_t)(p - HAVE_WAYS) + AT_WAYS;
    if (p >= HAVE_LOOKS && p < HAVE_LOOKS + 0x500)
        return (uint16_t)(p - HAVE_LOOKS) + AT_LOOKS;
    return (uint16_t)(p - floor_bits) + AT_FAULT;
}

uint16_t orig_word(uint16_t a)
{
    uint8_t *p = orig_at(a);

    return p[0] | (uint16_t)p[1] << 8;
}

/* 254 * seed + 253, modulo 65537. The result is its top 8 bits. */
uint8_t chance(void)
{
    uint16_t twice = world.seed << 1, low = (world.seed << 8) | 253, n;
    uint8_t high = world.seed >> 8;

    if (world.seed & 0x8000)
        --high;
    if (low < twice)
        --high;
    low -= twice;
    n = low - high;
    if (low < high)
        ++n;
    world.seed = n;
    return high;
}

thing_t *thing_free(uint8_t first, uint8_t n)
{
    thing_t *t = &things[first];

    for (; n; --n, ++t)
        if (!t->type)
            return t;
    return 0;
}
