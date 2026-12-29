#include <string.h>
#include "tune.h"

#define SONG 0xF932                     /* the tempo is in the byte before */
#define TEMPO 0xF931
#define NOTES 0xF387                    /* the pitch of each note */
#define CHORDS 0xF42F                   /* the steps of each chord */
#define VOLUMES 0xF500                  /* 16 tables of 16: a volume at each level of the whole */
#define NOTE_HOLD 0x8E

#define G_CHORD 0x01
#define G_SLIDE 0x02                    /* the pitch goes on moving */
#define G_BEND 0x04                     /* the same, from another pitch */
#define G_WAVE 0x08
#define G_MIX 0x10                      /* tone and noise in turn */
#define G_SLIDES 0x20                   /* each note has the slide */
#define G_WAVE_UP 0x40
#define G_NOISE 0x80                    /* a note starts the noise again */

typedef struct {
    uint16_t order;                     /* the list of its parts */
    uint16_t at;                        /* the next byte of this part */
    uint8_t on, does;                   /* G_* */
    uint8_t left, length;               /* of the note, in beats */
    uint16_t pitch;
    uint8_t volume, loud;               /* now, and at the start of a note */
    uint8_t note, step;                 /* step: added to the note at each beat */
    uint8_t up;                         /* added to all its notes */
    uint8_t rises, falls;               /* steps of the volume and their size, for a note */
    uint8_t rise, fall;                 /* steps left */
    uint8_t rise_wait, rise_time, fall_wait, fall_time;
    uint8_t cut_at, cut_by, cut, cut_wait, cut_time;    /* the end of a note */
    uint16_t chord;
    uint8_t chord_n;
    uint16_t slide;                     /* bit 15: down */
    uint8_t slide_n;
    uint16_t bend;
    uint8_t bend_n;
    uint8_t wave_from, wave, wave_by, wave_n, wave_len, grow_n, grow_time;
} channel_t;

static channel_t channel[3];
static channel_t *c;
static uint8_t tone_bit, noise_bit;
static uint8_t beat, tempo, mixer, master, fade_time, fade_n;
static uint8_t noise, noise_by, noise_wait, noise_n, noise_first, noise_once;

static uint8_t get(void)
{
    return *TUNE_AT(c->at++);
}

static uint16_t word(uint16_t a)
{
    uint8_t *p = TUNE_AT(a);

    return p[0] | (uint16_t)p[1] << 8;
}

static uint16_t get_word(void)
{
    uint8_t n = get();

    return n | (uint16_t)get() << 8;
}

static void pitch_set(uint8_t note)
{
    c->pitch = word(NOTES + (uint8_t)((note + c->up) << 1));
    if (c->does & G_BEND) {
        c->pitch += c->bend;
        c->slide_n = c->bend_n;
    }
    if (c->does & G_SLIDES)
        c->does &= ~G_SLIDE;
}

static void note_start(uint8_t n)
{
    c->note = n;
    pitch_set(n);
    c->volume = c->loud;
    c->left = c->length;
    c->cut = 0;
    c->wave_n = c->wave_len >> 1;
    c->wave = c->wave_by;
    if (c->does & G_NOISE) {
        noise = noise_first;
        noise_wait = noise_n = noise_by = 0;
        noise_once = 1;
        mixer &= ~noise_bit;
    }
    c->rise = c->rises & 15;
    c->fall = c->falls & 15;
}

/* What this channel sounds with. In the mixer a 0 is on. */
static void mix(uint8_t on)
{
    mixer = (mixer | tone_bit | noise_bit) & ~on;
}

static void drum(uint8_t with_tone)
{
    c->chord = CHORDS + 20;
    c->does |= G_CHORD;
    if (!with_tone) {
        mix(tone_bit | noise_bit);
        noise = 0x1F;
        noise_wait = 0;
        noise_by = 0xE1;
        noise_n = 3;
        c->does = (c->does | G_SLIDE) & ~(G_MIX | G_NOISE);
        note_start(0x18 - c->up);
    } else {
        mix(tone_bit);
        c->slide = 0x70;
        c->slide_n = 12;
        c->does = (c->does | G_SLIDE) & ~G_MIX;
        note_start(0x05 - c->up);
    }
}

static void noise_get(void)
{
    noise = get();
    noise_by = get();
    noise_wait = get();
    noise_n = get();
}

static void next_part(void)
{
    uint16_t to = word(c->order);

    c->order += 2;
    if (!to) {                          /* again from the place that follows */
        c->order = word(c->order);
        to = word(c->order);
        c->order += 2;
    }
    c->at = to;
}

/* Up to the next note. */
static void read(void)
{
    uint8_t n;

    for (;;) {
        n = get();
        if (n < 0x80) {
            note_start(n);
            return;
        }
        if (n >= 0xE0) {
            c->length = n - 0xDF;
            continue;
        }
        if (n >= 0xD0) {
            c->loud = n - 0xD0;
            c->rises = get();
            c->falls = get();
            n = get();
            c->rise_wait = c->rise_time = n >> 4;
            c->fall_wait = c->fall_time = n & 15;
            continue;
        }
        if (n >= 0xC0) {
            c->loud = n - 0xC0;
            continue;
        }
        if (n >= 0xB0) {
            c->chord = word(CHORDS + ((n - 0xB0) << 1));
            c->chord_n = 0;
            c->does |= G_CHORD;
            continue;
        }
        n -= 0x80;
        switch (n) {
        case 0x00: next_part(); break;
        case 0x01: c->step = 1; break;
        case 0x02: c->step = 0xFF; break;
        case 0x03:
            c->cut_at = get();
            n = get();
            c->cut_wait = c->cut_time = n >> 4;
            c->cut_by = n & 15;
            break;
        case 0x04: c->does &= ~G_CHORD; break;
        case 0x05:
        case 0x1A:
            c->does |= n == 0x05 ? G_SLIDE : G_SLIDES;
            c->slide = get_word();
            c->slide_n = get();
            break;
        case 0x06:
            c->bend = get_word();
            c->slide = get_word();
            c->bend_n = get();
            c->does |= G_BEND;
            break;
        case 0x07: c->does &= ~G_BEND; break;
        case 0x08:
            c->wave_from = get();
            c->wave = c->wave_by = get();
            c->wave_n = get();
            c->wave_len = c->wave_n << 1;
            c->grow_n = c->grow_time = get();
            c->does |= G_WAVE | G_WAVE_UP;
            break;
        case 0x09: c->does &= ~G_WAVE; break;
        case 0x0A: mix(tone_bit); c->does &= ~(G_MIX | G_CHORD); break;
        case 0x0B: noise_get(); mix(noise_bit); c->does &= ~(G_MIX | G_CHORD); break;
        case 0x0C: noise_get(); mix(tone_bit | noise_bit); c->does &= ~(G_MIX | G_CHORD); break;
        case 0x0D: mix(noise_bit); c->does |= G_MIX; break;
        case NOTE_HOLD - 0x80: c->left = c->length; return;
        case 0x0F: c->volume = 0; c->left = c->length; return;
        case 0x10: c->up = get(); break;
        case 0x12: drum(0); return;
        case 0x13: drum(1); return;
        case 0x16: c->does &= ~G_SLIDES; break;
        case 0x18: c->does |= G_NOISE; break;
        case 0x19: c->does &= ~G_NOISE; break;
        default:                        /* the tune has no others */
            mix(0);
            c->on = 0;
            return;
        }
    }
}

static void quieter(uint8_t by)
{
    c->volume = c->volume < by ? 0 : c->volume - by;
}

static void volume_step(void)
{
    uint8_t v;

    if (c->rise) {
        if (--c->rise_wait)
            return;
        c->rise_wait = c->rise_time;
        --c->rise;
        v = c->volume + (c->rises >> 4);
        if (v < 15)
            c->volume = v;
    } else if (c->fall) {
        if (--c->fall_wait)
            return;
        c->fall_wait = c->fall_time;
        --c->fall;
        quieter(c->falls >> 4);
    } else if (c->cut) {
        if (--c->cut_wait)
            return;
        c->cut_wait = c->cut_time;
        quieter(c->cut_by);
    }
}

static void slide_step(void)
{
    if (!c->slide_n)
        return;
    --c->slide_n;
    if (c->slide & 0x8000)
        c->pitch -= c->slide & 0x7FFF;
    else
        c->pitch += c->slide;
}

static void wave_step(void)
{
    if (*TUNE_AT(c->at - 1) != NOTE_HOLD && (uint8_t)(c->length - c->wave_from) < c->left)
        return;
    if (!(c->does & G_WAVE))
        return;
    if (c->grow_time && !--c->grow_n) {
        c->grow_n = c->grow_time;
        ++c->wave;
    }
    if (!--c->wave_n) {
        c->wave_n = c->wave_len;
        c->does ^= G_WAVE_UP;
    } else if (c->does & G_WAVE_UP)
        c->pitch += c->wave;
    else
        c->pitch -= c->wave;
}

static void chord_step(void)
{
    uint8_t n = *TUNE_AT(c->chord + c->chord_n);

    c->chord_n = n & 0x80 ? 0 : c->chord_n + 1;
    pitch_set(c->note + n);
}

static void channel_frame(void)
{
    if (!c->on)
        return;
    if ((c->does & G_NOISE) && !--noise_once)
        mixer |= noise_bit;
    if (!beat) {
        if (!--c->left) {
            read();
            return;
        }
        if (c->step) {
            c->note += c->step;
            pitch_set(c->note);
        }
        if (c->left == c->cut_at && *TUNE_AT(c->at) != NOTE_HOLD) {
            c->cut = 1;
            c->step = 0;
            if (c->does & G_SLIDES)
                c->does |= G_SLIDE;
            else
                c->does &= ~G_SLIDE;
        }
    }
    volume_step();
    if (c->does & G_SLIDE)
        slide_step();
    if (c->does & G_BEND)
        slide_step();
    wave_step();
    if (c->does & G_CHORD)
        chord_step();
    if (c->does & G_MIX)
        mixer ^= tone_bit | noise_bit;
}

void tune_start(void)
{
    uint8_t n;

    memset(channel, 0, sizeof channel);
    for (n = 0; n < 3; ++n) {
        c = &channel[n];
        c->order = word(SONG + (n << 1));
        next_part();
        c->on = c->left = 1;
        c->length = 4;
        c->volume = c->loud = 15;
    }
    tempo = *TUNE_AT(TEMPO);
    beat = 1;
    mixer = 0x3F;
    master = 16;
    fade_time = noise = noise_by = noise_wait = noise_n = noise_first = noise_once = 0;
}

void tune_fade(uint8_t frames)
{
    fade_time = fade_n = frames;
}

void tune_frame(void)
{
    uint8_t n, *out = ay;

    --beat;
    tone_bit = 1;
    noise_bit = 8;
    for (n = 0; n < 3; ++n) {
        c = &channel[n];
        channel_frame();
        tone_bit <<= 1;
        noise_bit <<= 1;
    }
    if (fade_time && !--fade_n) {
        fade_n = fade_time;
        if (master)
            --master;
        if (!master)
            for (n = 0; n < 3; ++n)
                channel[n].on = 0;
    }
    if (noise_wait)
        --noise_wait;
    else if (noise_n) {
        --noise_n;
        noise += noise_by;
    }
    if (!beat)
        beat = tempo;
    for (n = 0; n < 3; ++n) {
        *out++ = (uint8_t)channel[n].pitch;
        *out++ = channel[n].pitch >> 8;
    }
    *out++ = noise;
    *out++ = mixer;
    for (n = 0; n < 3; ++n)
        *out++ = master ? *TUNE_AT(VOLUMES + (uint8_t)(master << 4) + channel[n].volume) : 0;
}
