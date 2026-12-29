/* The sounds of the beeper, as samples. The copper writes one to the DACs on
 * every second line, and the interrupt gives it those of the next frame. */

#include <string.h>
#include <arch/zxn.h>
#include <z80.h>

#include "game.h"
#include "title/tune.h"

#define DAC 0x2D                        /* NextReg: DACs A and D */
#define REST 0x80
#define LOUD 56                         /* the speaker, on */
#define STATES 451                      /* of 3.5 MHz in a sample: 7760 samples in a second */
#define FIRST 100                       /* the sample of line 200, the first that the interrupt writes */
#define MOST 155

#define CLIP_SHOT 0                     /* 16 of each: their lengths come from the ROM */
#define CLIP_BLAST 16
#define CLIP_PRIZE 32
#define CLIP_LIFE 33
#define CLIP_COUNT 34
#define CLIP_BEST 35
#define CLIP_ROAR 36
#define CLIPS 37
#define ROAR 1100                       /* samples: some more than the pass that it is for */

uint8_t ay[11];

typedef struct { uint16_t at, n; } clip_t;
static clip_t clips[CLIPS];
static uint8_t lines;                   /* samples in a frame */
static uint8_t samples[MOST];

/* Two voices: the noises wait for each other, a tone takes the place of the last. */
#define QUEUE 16
static volatile uint8_t queue[QUEUE];
static volatile uint8_t queue_in, queue_out, tone_next;
static uint16_t noise_at, noise_n, tone_at, tone_n;
static uint16_t roar;                   /* the place of that clip */
static uint8_t quiet;                   /* the copper has only REST */

/* --- the clips ------------------------------------------------------------- */

static uint8_t *out;
static uint16_t filled, high;           /* T-states in this sample, and those with the speaker on */

static void level(uint16_t t, uint8_t on)
{
    uint16_t n;

    while (t) {
        n = STATES - filled;
        if (n > t)
            n = t;
        t -= n;
        filled += n;
        if (on)
            high += n;
        if (filled == STATES) {
            *out++ = (uint8_t)(high >> 3);      /* 56 when it was on all the time */
            filled = high = 0;
        }
    }
}

/* n cycles of a pitch, as the ROM's beeper counts them. */
static void tone(uint16_t pitch, uint8_t n)
{
    pitch = 118 + (pitch << 2);
    for (; n; --n) {
        level(pitch, 1);
        level(pitch, 0);
    }
}

static void clip_end(uint8_t n, uint8_t *from)
{
    if (filled)
        level(STATES - filled, 0);
    clips[n].at = (uint16_t)from;
    clips[n].n = out - from;
}

void sound_start(void)
{
    uint8_t n, i, bytes[64], *from;
    uint16_t p, at;

    for (n = 0; n < 64; ++n)
        bytes[n] = *(uint8_t *)((uint16_t)n << 2);      /* the ROM */
    win_b(PAGE_CLIPS);
    out = WIN_B;
    for (n = 0; n < 16; ++n) {
        from = out;
        for (i = 0; i < 4; ++i) {
            p = ((uint16_t)(bytes[(n << 2) + i] & 0x7F) << 4) + 30;
            level(p, 1);
            level(p, 0);
        }
        clip_end(CLIP_SHOT + n, from);
        from = out;
        for (i = 0; i < 6; ++i)
            level(((uint16_t)((bytes[(n * 3 + i) & 63] & 0x0F) + 1) << 4) + 30, !(i & 1));
        clip_end(CLIP_BLAST + n, from);
    }
    from = out;
    for (p = 300; p > 255; p -= 15)
        tone(p, 15);
    clip_end(CLIP_PRIZE, from);
    from = out;
    for (n = 3; n; --n) {
        tone(300, 45);
        for (i = 26; i; --i)
            level(10000, 0);
    }
    clip_end(CLIP_LIFE, from);
    from = out;
    tone(500, 12);
    level(3200, 0);
    tone(400, 16);
    clip_end(CLIP_COUNT, from);
    from = out;
    for (p = 400, n = 60; n; --n, p -= 5)
        tone(p, 2);
    level(60000, 0);
    level(24000, 0);
    for (p = 600, n = 120; n; --n, ++p)
        tone(p, 1);
    clip_end(CLIP_BEST, from);
    from = out;
    for (at = 0; out - from < ROAR + 256; ++at)          /* a chance for the speaker, each half blast */
        level(3400, *(uint8_t *)(at + 0x0300) & 0x10);
    clip_end(CLIP_ROAR, from);
    roar = clips[CLIP_ROAR].at;
    win_end();

    lines = slow ? 130 : MOST;
    ZXN_NEXTREG(REG_COPPER_CONTROL_H, 0);
    ZXN_NEXTREG(REG_COPPER_CONTROL_L, 0);
    for (n = 0, at = 0; n < lines; ++n, at += 2) {
        ZXN_NEXTREGA(REG_COPPER_DATA, 0x80 | (uint8_t)(at >> 8));
        ZXN_NEXTREGA(REG_COPPER_DATA, (uint8_t)at);
        ZXN_NEXTREGA(REG_COPPER_DATA, DAC);
        ZXN_NEXTREGA(REG_COPPER_DATA, REST);
    }
    ZXN_NEXTREG(REG_COPPER_DATA, 0xFF);
    ZXN_NEXTREG(REG_COPPER_DATA, 0xFF);
    ZXN_NEXTREG(REG_COPPER_CONTROL_H, 0xC0);
    ZXN_NEXTREGA(REG_PERIPHERAL_3, ZXN_READ_REG(REG_PERIPHERAL_3) | 0x08);  /* the DACs */
    quiet = 1;
}

/* --- the frame ------------------------------------------------------------- */

/* Writes n samples to the copper, from sample `first` on. */
static uint8_t send_first, send_n;
static uint8_t *send_from;
static void samples_send(void) __naked __preserves_regs(iyl,iyh)
{
__asm
    ld hl,(_send_from)
    ld a,(_send_n)
    ld b,a
    ld a,(_send_first)
    ld e,a
    ld d,4
    mul de                      ; 4 bytes each, and the value is the last
    ld a,e
    or 3
    ld e,a
    ld c,d
samples_high:
    ld a,c
    or 0xC0                     ; the copper goes on
    nextreg 0x62,a
samples_next:
    ld a,e
    nextreg 0x61,a
    ld a,(hl)
    inc hl
    nextreg 0x60,a
    ld a,e
    add a,4
    ld e,a
    jr c,samples_carry
    djnz samples_next
    ret
samples_carry:
    inc c
    djnz samples_high
    ret
__endasm;
}
/* The same in C:
static void samples_send(void)
{
    uint8_t *from = send_from, n;
    uint16_t at = ((uint16_t)send_first << 2) | 3;

    for (n = send_n; n; --n, at += 4) {
        ZXN_NEXTREGA(REG_COPPER_CONTROL_H, 0xC0 | at >> 8);
        ZXN_NEXTREGA(REG_COPPER_CONTROL_L, (uint8_t)at);
        ZXN_NEXTREGA(REG_COPPER_DATA, *from++);
    }
}
 */

/* Adds a voice to the samples from place `to` on. Returns how many. */
static uint8_t mix(uint8_t to, uint16_t *at, uint16_t *left)
{
    uint8_t n = lines - to, i, *p = samples + to, *from = (uint8_t *)*at + 0x2000;

    if (*left < n)
        n = (uint8_t)*left;
    for (i = n; i; --i)
        *p++ += *from++;
    *at += n;
    *left -= n;
    return n;
}

void sound_frame(void)
{
    uint8_t to = 0, old;

    if (tone_next) {
        tone_at = clips[tone_next].at;
        tone_n = clips[tone_next].n;
        tone_next = 0;
    }
    if (!tone_n && !noise_n && queue_in == queue_out) {
        if (quiet)
            return;
        quiet = 1;
        memset(samples, REST, MOST);
    } else {
        quiet = 0;
        memset(samples, REST, MOST);
        old = ZXN_READ_MMU2();
        ZXN_WRITE_MMU2(PAGE_CLIPS);
        while (to < lines) {
            if (!noise_n) {
                if (queue_in == queue_out)
                    break;
                noise_at = clips[queue[queue_out]].at;
                noise_n = clips[queue[queue_out]].n;
                queue_out = (queue_out + 1) & (QUEUE - 1);
            }
            to += mix(to, &noise_at, &noise_n);
        }
        if (tone_n)
            mix(0, &tone_at, &tone_n);
        ZXN_WRITE_MMU2(old);
    }
    /* the frame starts at line 200, below the picture */
    send_first = FIRST;
    send_n = lines - FIRST;
    send_from = samples;
    samples_send();
    send_first = 0;
    send_n = FIRST;
    send_from = samples + (lines - FIRST);
    samples_send();
}

void sound(uint8_t n)
{
    static uint8_t turn;
    uint8_t next = (queue_in + 1) & (QUEUE - 1);

    switch (n) {
    case SOUND_SHOT:
        n = CLIP_SHOT + (world.chance >> 4);
        break;
    case SOUND_BLAST:
        n = CLIP_BLAST + (++turn & 15);
        break;
    case SOUND_ROAR:                    /* not always from the same place */
        clips[CLIP_ROAR].at = roar + turn++;
        clips[CLIP_ROAR].n = ROAR;
        tone_next = CLIP_ROAR;
        return;
    default:
        tone_next = n - SOUND_PRIZE + CLIP_PRIZE;
        return;
    }
    if (next == queue_out)
        return;
    queue[queue_in] = n;
    queue_in = next;
}

void sound_end(void)
{
    queue_out = queue_in;
    noise_n = tone_n = tone_next = 0;
}

void ay_send(void)
{
    uint8_t n;

    z80_outp(0xFFFD, 0xFF);                     /* the first chip, both sides */
    for (n = 0; n < 11; ++n) {
        z80_outp(0xFFFD, n);
        z80_outp(0xBFFD, ay[n]);
    }
}
