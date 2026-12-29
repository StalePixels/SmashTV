/* What is always there: the interrupt, the time, the keys, the windows. */

#include <arch/zxn.h>
#include <intrinsic.h>
#include <z80.h>

#include "irq/irq.h"
#include "game.h"

volatile uint8_t frames;
uint8_t slow;
uint8_t late;
uint8_t rows[8];
uint8_t control;
sprite_t extra[4];
/* left, right, up, down, fire, pause: the start has the keys of the original */
uint8_t key_row[6], key_bit[6];

static uint8_t part;
static uint8_t vectors[63];

void win_end(void)
{
    ZXN_WRITE_MMU0(0xFF);
    ZXN_WRITE_MMU1(0xFF);
}

volatile uint8_t show_on, set_next = NO_SET, set_shown, set_step;
uint8_t set_frames[2], set_sprites[2];
uint8_t *list_from;
uint8_t list_n;

void sprites_send(void) __naked __preserves_regs(iyl,iyh)
{
__asm
    ld bc,0x303b
    xor a
    out (c),a
    ld a,(_list_n)
    or a
    ret z
    ld hl,(_list_from)
    ld e,a
    ld c,0x57
sprites_next:
    outi
    outi
    outi
    outi
    outi
    dec e
    jp nz,sprites_next
    ret
__endasm;
}
/* In C:
    IO_SPRITE_SLOT = 0;
    for (n = list_n; n; --n)
        for (i = 0; i < 5; ++i)
            IO_SPRITE_ATTRIBUTE = *p++;
 */

static void sets_frame(void)
{
    static uint8_t over;
    uint8_t old;

    if (set_step + 1 < set_frames[set_shown])
        ++set_step;
    else if (set_next != NO_SET) {
        set_shown = set_next;
        set_next = NO_SET;
        set_step = over = 0;
    } else {
        if (!over && late != 255)
            ++late;
        over = 1;
        return;
    }
    old = ZXN_READ_MMU2();
    ZXN_WRITE_MMU2(PAGE_LISTS);
    list_from = (uint8_t *)0x4000 + (set_shown ? 2560 : 0) + (uint16_t)set_step * 640;
    list_n = set_sprites[set_shown];
    sprites_send();
    ZXN_WRITE_MMU2(old);
}

/* The next pass starts one frame after the last one is on the screen: later keys,
 * and still two frames for the work. */
void sets_wait(void)
{
    while (show_on && (set_next != NO_SET || !set_step))
        intrinsic_halt();
}

static void frame(void)
{
    ++frames;
    if (show_on)
        sets_frame();
    sound_frame();
}

void machine_start(void)
{
    slow = sp_video_is_60hz();
    sp_irq_im2_on((uint8_t *)(((uint16_t)vectors + 31) & 0xFFE0), frame);
}

void wait_frame(void)
{
    uint8_t from = frames;

    while (frames == from)
        intrinsic_halt();
}

/* 6 frames for 5 ticks at 60 Hz. */
uint8_t frames_of(uint8_t ticks)
{
    uint8_t n = ticks;

    if (slow)
        for (; ticks; --ticks)
            if (++part >= 5) {
                part = 0;
                ++n;
            }
    return n;
}

void wait_ticks(uint8_t n)
{
    for (n = frames_of(n); n; --n)
        wait_frame();
}

void keys_read(void)
{
    uint8_t n, row = 0xFE;

    for (n = 0; n < 8; ++n) {
        rows[n] = z80_inp(((uint16_t)row << 8) | 0xFE) | 0xE0;
        row = row << 1 | 1;
    }
}

uint8_t key_any(void)
{
    uint8_t n, r = 0xFF;

    keys_read();
    for (n = 0; n < 8; ++n)
        r &= rows[n];
    return r != 0xFF;
}

void key_none(void)
{
    while (key_any())
        wait_frame();
}

void key_wait(void)
{
    key_none();
    while (!key_any())
        wait_frame();
}

#define HELD(n) (!(rows[key_row[n]] & key_bit[n]))

void controls(void)
{
    uint8_t k = 0, n;

    keys_read();
    switch (control) {
    case CONTROL_KEMPSTON:              /* right, left, down, up, fire: as K_* */
        k = z80_inp(0x1F) & 0x1F;
        break;
    case CONTROL_SINCLAIR:              /* 6 to 0 */
        n = ~rows[4];
        if (n & 0x10) k |= K_LEFT;
        if (n & 0x08) k |= K_RIGHT;
        if (n & 0x04) k |= K_DOWN;
        if (n & 0x02) k |= K_UP;
        if (n & 0x01) k |= K_FIRE;
        break;
    default:
        if (HELD(KEY_LEFT)) k |= K_LEFT;
        if (HELD(KEY_RIGHT)) k |= K_RIGHT;
        if (HELD(KEY_UP)) k |= K_UP;
        if (HELD(KEY_DOWN)) k |= K_DOWN;
        if (HELD(KEY_FIRE)) k |= K_FIRE;
    }
    keys = k;
}

uint8_t orig_get(uint16_t at) __z88dk_fastcall
{
    return sp_peek(at - 0x6300, DATA_GAME);
}
