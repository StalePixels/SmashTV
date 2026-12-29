/* The end of a boss: 60 blasts at once are more than the sprites of the Next, so
 * they are on Layer 2. The next picture is made where nobody sees it. */

#include <string.h>
#include "dma/dma.h"
#include "view.h"

void sparks_player(void);
void name_show(uint8_t on);

static uint8_t made, hidden, started;   /* hidden: the first page of the picture that does not show */

/* The blasts have the last slice of the sprites' colours. This is each of its
 * shades in the colours of every place. */
static const uint8_t shade_body[16] = {
    0, C_RED, C_RED + 2, PIC_TRANSPARENT, C_RED + 4, C_RED + 5, C_RED + 6, C_YELLOW + 2,
    C_YELLOW + 4, C_YELLOW + 6, C_YELLOW + 7, C_GREY + 4, C_GREY + 5, C_GREY + 6, C_GREY + 7, C_GREY + 7
};
static const uint8_t *shade = shade_body;       /* WORKAROUND(z88dk #3217): as in view.c */

static void sparks_make(void)
{
    uint8_t n, *from, *to = WIN_B;
    uint16_t i;
    pic_t pic;

    win_b(PAGE_SPARKS);
    for (n = 0; n < 6; ++n) {
        pic_get(PIC_BLAST_0 + n, &pic);
        win_a(pic.page);
        from = WIN_A + pic.off;
        for (i = 576; i; --i, ++from)
            *to++ = *from == PIC_TRANSPARENT ? PIC_TRANSPARENT : shade[*from & 15];
    }
    made = 1;
}

/* A blast of 24 x 24 pixels from A to B, but its holes. */
static uint8_t *blast_from, *blast_to;
static uint8_t blast_rows;
static void blast_draw(void) __naked __preserves_regs(iyl,iyh)
{
__asm
    ld hl,(_blast_from)
    ld de,(_blast_to)
    exx
    ld a,(_blast_rows)
    ld b,a
blast_next:
    exx
    ld bc,24
    ld a,0xE3
    ldirx                       ; copies each byte that is not A
    add de,232
    exx
    djnz blast_next
    exx
    ret
__endasm;
}
/* In C:
    for (y = blast_rows; y; --y, blast_to += 232)
        for (x = 24; x; --x, ++blast_from, ++blast_to)
            if (*blast_from != PIC_TRANSPARENT)
                *blast_to = *blast_from;
 */

static void floor_copy(void)
{
    uint8_t n;

    for (n = started ? 1 : 0; n < 6; ++n) {
        win_a(PAGE_STORE + n);
        win_b(hidden + n);
        sp_dma_copy(WIN_A, WIN_B, 8192);
    }
}

void *view_sparks(void)
{
    static uint8_t began;
    uint8_t n, page, old;
    spark_t *s = SPARK(0);

    if (!made)
        sparks_make();
    if (!started) {
        view_stop();
        name_show(0);
        hidden = PAGE_L2_B;
        began = frames;
    }
    floor_copy();
    started = 1;
    old = ZXN_READ_MMU2();
    win_a(PAGE_SPARKS);
    for (n = 0; n < SPARKS; ++n, ++s) {
        if (!s->age)
            continue;
        page = hidden + (s->y >> 2);
        win_b(page);                            /* two pages, for a blast across both */
        ++page;
        ZXN_WRITE_MMU2(page);
        blast_from = WIN_A + s->age * 576;
        blast_to = WIN_B + (((uint16_t)(s->y & 3) << 11) | (uint8_t)(s->x << 3));
        blast_rows = s->y < 22 ? 24 : 16;       /* the rest is below the picture */
        blast_draw();
    }
    ZXN_WRITE_MMU2(old);
    win_end();
    n = frames_of(PASS_TICKS);
    if ((uint8_t)(frames - began) >= n && late != 255)
        ++late;
    while ((uint8_t)(frames - began + 1) < n)
        wait_frame();
    sparks_player();                            /* in the next frame */
    n = hidden >> 1;
    ZXN_NEXTREGA(REG_LAYER_2_RAM_PAGE, n);
    began = frames;
    sound(SOUND_ROAR);
    hidden = hidden == PAGE_L2 ? PAGE_L2_B : PAGE_L2;
    view_panel();
    return 0;
}

void *view_sparks_end(void)
{
    if (started) {
        started = 0;
        view_show();
        wait_frame();
        ZXN_NEXTREG(REG_LAYER_2_RAM_PAGE, L2_BANK);
    }
    return 0;
}
