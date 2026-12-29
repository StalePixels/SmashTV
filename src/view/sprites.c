/* Everything that moves, as hardware sprites of 16 x 16 with 16 colours.
 *
 * A pass of the rules takes 3 frames, however much there is to show. The things go
 * from their last place to the new one in equal parts, one in each frame. There is
 * a list of the sprites for each of these frames, and the interrupt sends it. So
 * the lists of a pass are made while those of the last one show. The pattern RAM has the 128 patterns that were used last. */

#include <string.h>
#include "view.h"

void name_show(uint8_t on);
void panel_pass(void);

#define PICTURES 130                    /* 111 large, 6 small, 13 of the stage */
#define FULL 128
#define NOWHERE 0xFF

/* The numbers here: 0 to 0x6E as the original's, then the stage, then the small. */
#define N_STAGE PICTURE_STAGE           /* 13, up to 0x7B */
#define N_SMALL 0x7C                    /* 6 */

/* WORKAROUND(z88dk #3217): plain arrays, and a pointer to each. An index into an
 * array of a bank makes z80asm warn "integer range". */
static uint8_t left_body[PICTURES], top_body[PICTURES], tiles_body[PICTURES], slice_body[PICTURES], many_body[PICTURES], seen_body[PICTURES];
static uint8_t *left_of = left_body, *top_of = top_body, *tiles_of = tiles_body, *slice_of = slice_body;
static uint8_t *many_of = many_body;    /* tiles of a picture */
static uint8_t *seen_in = seen_body;    /* the pass that had it last */
static uint8_t slot_body[PICTURES * 4];
static uint8_t *slot_of = slot_body;    /* of each tile: its place in the pattern RAM */
static uint16_t in_body[FULL];
static uint16_t *in_slot = in_body;
static uint8_t used_body[FULL];
static uint8_t *used = used_body;       /* the pass that used it */
static uint8_t now, hand;

/* The sprites of this pass: where each ends, and what it still has to go. */
typedef struct { uint16_t x; uint8_t y, dx, dy, b2, b3, b4; } entry_t;
static entry_t entry[FULL];
static uint8_t count, shown_count;
#define LIST 640                        /* 128 sprites of 5 bytes */
#define DIRECT (WIN_B + 8 * LIST)       /* a list that no interrupt sends, after those of the two sets */
static uint8_t *list;                   /* where list_make puts it */

typedef struct { uint8_t x, y, there; } was_t;
static was_t was_body[THINGS + 1];
static was_t *was = was_body;


/* --- the patterns ---------------------------------------------------------- */

static uint8_t *pattern_at(uint16_t tile)
{
    win_b(PAGE_PATTERNS + (uint8_t)(tile >> 6));
    return WIN_B + ((uint16_t)((uint8_t)tile & 63) << 7);
}

/* The number of a picture in the tables, or 0xFFFF: 3 of the original's have no use. */
static uint16_t pic_of(uint8_t n)
{
    if (n >= N_SMALL)
        return PIC_SMALL_SHOT + (n - N_SMALL);
    if (n >= N_STAGE)
        return PIC_STAGE_WALK0 + (n - N_STAGE);
    if (n == 0x52 || n == 0x6C || n == 0x6D)
        return 0xFFFF;
    return n == 0x6E ? PIC_BLAST_SPLINTER : n > 0x52 ? n - 1 : n;
}

/* One tile of a picture to 128 bytes, from pixel (x0, y0) on. 0: it is empty. */
static uint8_t pattern_make(uint8_t *from, uint8_t w, uint8_t h, uint8_t x0, uint8_t y0, uint8_t *to)
{
    uint8_t x, y, c, v, any = 0;

    for (y = y0; y < y0 + 16; ++y)
        for (x = x0; x < x0 + 16; ++x) {
            c = 3;
            if (x < w && y < h) {
                c = from[(uint16_t)y * w + x];
                if (c == PIC_TRANSPARENT)
                    c = 3;
                else
                    any = 1;
            }
            if (x - x0 & 1)
                *to++ = v | (c & 15);
            else
                v = c << 4;
        }
    return any;
}

void *view_start(void)
{
    uint8_t n, w, h, x, y, x0, x1, y0, y1, c, i;
    uint8_t *p;
    uint16_t k;
    pic_t pic;

    for (n = 0; n < PICTURES; ++n) {
        tiles_of[n] = many_of[n] = 0;
        k = pic_of(n);
        if (k == 0xFFFF)
            continue;
        pic_get(k, &pic);
        win_a(pic.page);
        p = WIN_A + pic.off;
        w = pic.w;
        h = pic.h;
        x0 = y0 = 24;
        x1 = y1 = 0;
        for (y = 0; y < h; ++y)
            for (x = 0; x < w; ++x) {
                c = *p++;
                if (c == PIC_TRANSPARENT)
                    continue;
                slice_of[n] = c & 0xF0;
                if (x < x0) x0 = x;
                if (x > x1) x1 = x;
                if (y < y0) y0 = y;
                if (y > y1) y1 = y;
            }
        if (x1 < x0)
            continue;
        if (x1 - x0 >= 16)
            x0 = 0;
        if (y1 - y0 >= 16)
            y0 = 0;
        left_of[n] = x0;
        top_of[n] = y0;
        p = WIN_A + pic.off;
        for (i = 0; i < 4; ++i)
            if (pattern_make(p, w, h, i & 1 ? x0 + 16 : x0, i & 2 ? y0 + 16 : y0, pattern_at(((uint16_t)n << 2) + i))) {
                tiles_of[n] |= 1 << i;
                ++many_of[n];
            }
    }
    memset(slot_of, NOWHERE, PICTURES * 4);
    memset(in_slot, 0xFF, sizeof in_body);
    memset(used, 0, FULL);
    now = 2;
    win_end();

    ZXN_NEXTREG(REG_SPRITE_TRANSPARENCY_INDEX, 3);
    ZXN_NEXTREG(REG_GLOBAL_TRANSPARENCY_COLOR, 0xE3);
    ZXN_NEXTREG(REG_FALLBACK_COLOR, 0);
    ZXN_NEXTREG(REG_CLIP_WINDOW_CONTROL, 0x02);         /* sprites: x in steps of 2, over the border */
    ZXN_NEXTREG(REG_CLIP_WINDOW_SPRITES, 24);
    ZXN_NEXTREG(REG_CLIP_WINDOW_SPRITES, 135);
    ZXN_NEXTREG(REG_CLIP_WINDOW_SPRITES, 32);
    ZXN_NEXTREG(REG_CLIP_WINDOW_SPRITES, 223);
    ZXN_NEXTREG(REG_SPRITE_LAYER_SYSTEM, 0x73);         /* text, sprites, Layer 2; sprite 0 in front; clipped */
    shown_count = FULL;
    view_hide();
    return 0;
}

/* The patterns go to the hardware at once: into a place that neither this pass nor
 * the one that shows now uses. The interrupt has the same ports, so it waits. */
static uint8_t *data;
static uint8_t data_n;
static void send_128(void) __naked __preserves_regs(d,e,iyl,iyh)
{
__asm
    di
    ld a,(_data_n)
    ld bc,0x303b
    out (c),a
    ld hl,(_data)
    ld bc,0x805b
    otir
    ei
    ret
__endasm;
}
/* In C:
    IO_SPRITE_SLOT = data_n;
    for (n = 0; n < 128; ++n)
        IO_SPRITE_PATTERN = data[n];
 */

/* The number of the pass goes round after 255: what is older must not look new. */
static void pass_next(void)
{
    uint8_t n;

    if (++now)
        return;
    now = 2;
    memset(seen_in, 0, PICTURES);
    for (n = 0; n < FULL; ++n)
        used[n] = used[n] == 255 ? 1 : 0;
}

static uint8_t slot(uint16_t tile)
{
    uint8_t s = slot_of[tile], tries;

    if (s == NOWHERE) {
        tries = 0;
        do {
            hand = (hand + 1) & (FULL - 1);
            ++tries;
        } while (used[hand] == now || (tries < FULL && used[hand] == (uint8_t)(now - 1)));
        s = hand;
        if (in_slot[s] != 0xFFFF)
            slot_of[in_slot[s]] = NOWHERE;
        in_slot[s] = tile;
        slot_of[tile] = s;
        data = pattern_at(tile);
        data_n = (s >> 1) | (s << 7);           /* half patterns: the half is bit 7 */
        send_128();
    }
    used[s] = now;
    return s;
}

/* --- the list ----------------------------------------------------------------- */

/* What put_tiles needs: for each of the 4 tiles its x and y, for all of them the
 * rest, and where the next entry goes. */
typedef struct { uint16_t x; uint8_t y; } corner_t;
static corner_t corner[4];
static uint8_t *put_slots;
static uint8_t put_bits, put_dx, put_dy, put_b2;
static entry_t *put_at;

static void put_tiles(void) __naked __preserves_regs(iyl,iyh)
{
__asm
    ld de,(_put_at)
    ld hl,_corner
    exx
    ld hl,(_put_slots)
    ld a,(_put_bits)
    ld c,a
put_next:
    srl c
    jr nc,put_hole
    ld a,(hl)
    inc hl
    exx
    ex af,af'
    ldi
    ldi
    ldi
    ld a,(_put_dx)
    ld (de),a
    inc de
    ld a,(_put_dy)
    ld (de),a
    inc de
    ld a,(_put_b2)
    ld (de),a
    inc de
    ex af,af'
    ld b,0x80
    srl a
    jr nc,put_first
    set 6,b                     ; the second half of a pattern
put_first:
    or 0xC0
    ld (de),a
    inc de
    ld a,b
    ld (de),a
    inc de
    exx
    jr put_next
put_hole:
    jr z,put_done
    inc hl
    exx
    inc hl
    inc hl
    inc hl
    exx
    jr put_next
put_done:
    exx
    ld (_put_at),de
    ret
__endasm;
}
/* In C:
    for (i = 0; put_bits; ++i, put_bits >>= 1)
        if (put_bits & 1) {
            s = put_slots[i];
            put_at->x = corner[i].x;
            put_at->y = corner[i].y;
            put_at->dx = put_dx;
            put_at->dy = put_dy;
            put_at->b2 = put_b2;
            put_at->b3 = 0xC0 | s >> 1;
            put_at->b4 = s & 1 ? 0xC0 : 0x80;
            ++put_at;
        }
 */

/* A picture with its top left at a pixel of the 256 x 192 screen. dx and dy: the
 * cells that it goes in this pass. */
static void put(uint8_t n, uint8_t mirror, int16_t x, uint8_t y, int8_t dx, int8_t dy)
{
    uint8_t i, bits = tiles_of[n];
    int8_t left = left_of[n];
    uint16_t tile = (uint16_t)n << 2;

    if (count + many_of[n] > FULL)
        return;
    count += many_of[n];
    if (seen_in[n] != now) {                    /* once in a pass for each picture */
        seen_in[n] = now;
        for (i = 0; i < 4; ++i)
            if (bits & (1 << i))
                slot(tile + i);
    }
    x += 32;
    y += 32 + top_of[n];
    if (mirror) {
        x += (n >= N_SMALL ? 8 - 16 : 24 - 16) - left;
        corner[0].x = corner[2].x = x;
        corner[1].x = corner[3].x = x - 16;
    } else {
        x += left;
        corner[0].x = corner[2].x = x;
        corner[1].x = corner[3].x = x + 16;
    }
    corner[0].y = corner[1].y = y;
    corner[2].y = corner[3].y = y + 16;
    put_bits = bits;
    put_dx = dx + 4;
    put_dy = dy + 4;
    put_b2 = slice_of[n] | (mirror ? 0x08 : 0);
    put_slots = slot_of + tile;
    put_at = entry + (uint8_t)(count - many_of[n]);
    put_tiles();
}

static uint8_t back_body[9];
static uint8_t *back = back_body;       /* pixels that a way of -4 to 4 cells still has to go */

/* The list for a frame, from the entries. */
static void list_make(void) __naked
{
__asm
    ld a,(_count)
    or a
    ret z
    push ix
    ld ixl,a
    ld hl,_entry
    ld de,(_list)
list_next:
    ld c,(hl)                   ; x
    inc hl
    ld b,(hl)
    inc hl
    push hl                     ; at y
    inc hl
    ld a,(hl)                   ; dx
    ld hl,_back_body
    add hl,a
    ld a,(hl)
    ld l,a                      ; its sign to H
    rla
    sbc a,a
    ld h,a
    ld a,c
    sub l
    ld (de),a
    inc de
    ld a,b
    sbc a,h
    and 1
    ld b,a                      ; the ninth bit of x
    pop hl
    ld c,(hl)                   ; y
    inc hl
    inc hl
    ld a,(hl)                   ; dy
    push hl
    ld hl,_back_body
    add hl,a
    ld a,c
    sub (hl)
    ld (de),a
    inc de
    pop hl
    inc hl
    ld a,(hl)
    or b
    ld (de),a
    inc de
    inc hl
    ld bc,2
    ldir
    dec ixl
    jp nz,list_next
    pop ix
    ret
__endasm;
}
/* In C:
static void list_make(void)
{
    uint8_t n, *p = list;
    entry_t *e = entry;
    uint16_t x;

    for (n = count; n; --n, ++e) {
        x = e->x - (int8_t)back[e->dx];
        *p++ = (uint8_t)x;
        *p++ = e->y - back[e->dy];
        *p++ = e->b2 | (x >> 8 & 1);
        *p++ = e->b3;
        *p++ = e->b4;
    }
}
 */

/* Hides the sprites that the last lists had and this one has not. A hidden one has
 * 5 bytes too: with 4, the next ones would read theirs from the wrong place.
 * Returns the length of the list. */
static uint8_t list_end(void)
{
    uint8_t n = count, *p = list + (uint16_t)count * 5;

    for (; n < shown_count; ++n) {
        p[3] = 0x40;
        p += 5;
    }
    return n;
}

/* The last frame of the last pass shows, and the interrupt sends no more. */
void *view_stop(void)
{
    while (show_on && (set_next != NO_SET || set_step + 1 < set_frames[set_shown]))
        intrinsic_halt();
    show_on = 0;
    return 0;
}

/* The sprites that were put, in the next frame and with no movement. */
static void direct(void)
{
    memset(back, 0, 9);
    win_b(PAGE_LISTS);
    list = DIRECT;
    list_make();
    list_from = DIRECT;
    list_n = list_end();
    shown_count = count;
    wait_frame();
    sprites_send();
    win_end();
}

void *view_hide(void)
{
    view_stop();
    count = 0;
    name_show(0);
    direct();
    return 0;
}

/* --- a pass ------------------------------------------------------------------- */

void *view_new(void)
{
    memset(was, 0, sizeof was_body);
    return 0;
}

static int8_t way_x, way_y;

/* The way from the last place. A record can be another thing's now: a jump is no way. */
static void way(was_t *w, uint8_t x, uint8_t y)
{
    way_x = way_y = 0;
    if (w->there) {
        way_x = x - w->x;
        way_y = y - w->y;
        if (way_x > 4 || way_x < -4 || way_y > 4 || way_y < -4)
            way_x = way_y = 0;
    }
    w->x = x;
    w->y = y;
    w->there = 1;
}

/* Things from the last to the first, so that the last one is in front. When there
 * are more sprites than the hardware has, the blasts go first. */
static void things_put(void)
{
    uint8_t n = THINGS, need = 0, few, picture;
    shown_t *s = shown + THINGS;
    was_t *w = was + THINGS;

    for (n = 0; n < THINGS; ++n) {
        picture = shown[n].picture;
        if (picture != 0xFF)
            need += shown[n].flags & F_BIG ? 4 : 1;
    }
    few = need > FULL - 8;
    for (n = THINGS; n; --n) {
        --s;
        --w;
        picture = s->picture;
        if (picture == 0xFF) {
            w->there = 0;
            continue;
        }
        way(w, s->x, s->y);
        if (few && picture >= 0x1D && picture <= 0x22 && (n + world.tick & 1))
            continue;
        put(s->flags & F_BIG ? picture : N_SMALL + picture, s->flags & (F_MIRROR | F_TURNED), (int16_t)(int8_t)s->x << 3, s->y << 3, way_x, way_y);
    }
}

/* The eyes of Scarface: another colour in each pass. */
#define C_EYES 192
static const uint8_t eyes_body[8] = { 0x00, 0x03, 0xE0, 0xE7, 0x1C, 0x1F, 0xFC, 0xFF };
static const uint8_t *eyes = eyes_body;

static void eyes_change(void)
{
    ZXN_NEXTREG(REG_PALETTE_CONTROL, 0x20);
    ZXN_NEXTREG(REG_PALETTE_INDEX, C_EYES);
    ZXN_NEXTREGA(REG_PALETTE_VALUE_8, eyes[world.tick & 7]);
    ZXN_NEXTREG(REG_PALETTE_CONTROL, 0x00);
}

void *view_pass(void)
{
    uint8_t n, k, i, d, step, set;
    was_t *w = was + THINGS;

    pass_next();
    count = 0;
    things_put();
    if (world.man != 0xFF) {
        way(w, world.x, world.y);
        put(world.man, world.look & 0x80 && !world.dead, world.x << 3, world.y << 3, way_x, way_y);
        if (world.shield && count < FULL - 4)
            put(0x36 + world.spin, 0, world.x << 3, (world.y << 3) + 8, way_x, way_y);
    } else
        w->there = 0;
    name_show(world.name_now);
    panel_pass();
    if (world.room == 0x16)
        eyes_change();
    n = frames_of(PASS_TICKS);
    set = set_shown ^ 1;
    win_b(PAGE_LISTS);
    list = WIN_B + (set ? 4 * LIST : 0);
    for (k = n; k; list += LIST) {
        --k;
        /* what is left of 8, 16, 24 and 32 pixels */
        step = 0;
        for (i = 0, d = 0; i < 5; ++i) {
            back[4 + i] = d;
            back[4 - i] = -d;
            step += k << 3;
            while (step >= n) {
                step -= n;
                ++d;
            }
        }
        list_make();
        set_sprites[set] = list_end();
    }
    shown_count = count;
    set_frames[set] = n;
    win_end();
    if (!show_on) {
        set_frames[set_shown] = 1;
        set_step = 0;
    }
    set_next = set;
    show_on = 1;
    return 0;
}

/* The end of a boss: only the player is a sprite. */
void sparks_player(void)
{
    pass_next();
    count = 0;
    if (world.man != 0xFF)
        put(world.man, world.look & 0x80 && !world.dead, world.x << 3, world.y << 3, 0, 0);
    direct();
}

void *view_extra(void *many)
{
    uint8_t n;

    pass_next();
    count = 0;
    for (n = 0; n < (uint8_t)(uint16_t)many; ++n)
        put(extra[n].picture, 0, extra[n].x, extra[n].y, 0, 0);
    direct();
    return 0;
}
