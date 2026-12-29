/* Text on the tilemap, for all banks. The words are the original's, from the
 * player's file. */

#include <string.h>
#include <arch/zxn.h>

#include "game.h"
#include "text.h"

uint8_t *text_at(uint8_t x, uint8_t y)
{
    return MAP_AT + (uint16_t)(uint8_t)(y + 4) * 80 + ((uint8_t)(x + 4) << 1);
}

void text_clear(void)
{
    memset(MAP_AT, 0, 2560);
}

void text_put(uint8_t x, uint8_t y, uint8_t c, uint8_t colour)
{
    uint8_t *p = text_at(x, y);

    c = c == ' ' ? T_CLEAR : ((c - ' ') << 1) + T_FONT;
    colour <<= 4;
    p[0] = c;
    p[1] = colour;
    p[80] = c ? c + 1 : T_CLEAR;
    p[81] = colour;
}

void text_sign(uint8_t x, uint8_t y, uint8_t n, uint8_t colour)
{
    uint8_t *p = text_at(x, y);

    p[0] = T_SIGN + n;
    p[1] = colour << 4;
}

/* docs/map.md, Texts. Black ink and paper alone make a box. */
void text_run(uint16_t offset, uint8_t x, uint8_t y, uint8_t colour, uint8_t signs)
{
    uint8_t c, n, down, black = 0;
    static uint8_t w;

    for (;;) {
        c = sp_peek(offset++, DATA_GAME);
        if (c == 0xFF)
            return;
        if (c < 0x5B) {
            if (signs)
                text_sign(x, y, c, colour);
            else
                text_put(x, y, c, colour);
            ++x;
        } else if (c < 0x8C)
            y += c - 0x73;
        else if (c < 0xCD)
            x += c - 0xAC;
        else if (c < 0xE6 || c == 0xFA) {
            down = c != 0xFA;
            n = down ? c - 0xCD : sp_peek(offset++, DATA_GAME);
            c = sp_peek(offset++, DATA_GAME);
            for (; n; --n) {
                text_sign(x, y, c, colour);
                colour = (colour + 1) & 7;
                if (down)
                    ++y;
                else
                    ++x;
            }
        } else if (c < 0xED)
            colour = (c - 0xA5) & 7;
        else if (c < 0xF4)
            colour = (c - 0xEC) & 7;
        else if (c == 0xF6)
            offset += 2;
        else if (c == 0xF8) {
            c = sp_peek(offset++, DATA_GAME);
            black = !c;
            colour = c & 7 ? c & 7 : 7;
        } else if (c == 0xF9) {
            w = sp_peek(offset++, DATA_GAME);
            n = sp_peek(offset++, DATA_GAME);
            ++offset;
            box(x << 3, y << 3, w << 3, n << 4, black ? 0xFF : 8);
        }
    }
}

void text_number(uint8_t x, uint8_t y, uint16_t n, uint8_t digits, uint8_t colour)
{
    x += digits;
    for (; digits; --digits) {
        text_put(--x, y, (uint8_t)(n % 10) + '0', colour);
        n /= 10;
    }
}

void box(uint8_t x, uint8_t y, uint8_t w, uint8_t h, uint8_t ramp)
{
    uint8_t n, c, *p, old = ZXN_READ_MMU2();

    for (n = 0; n < h; ++n, ++y) {
        c = ramp == 0xFF ? 0 : ramp + (n < 2 ? 6 : n >= h - 2 ? 0 : 3);
        ZXN_WRITE_MMU2(PAGE_L2 + (y >> 5));
        p = (uint8_t *)0x4000 + ((uint16_t)(y & 31) << 8) + x;
        memset(p, c, w ? w : 256);
        if (ramp != 0xFF && n >= 2 && n < h - 2) {
            p[0] = p[1] = ramp + 5;
            p[(uint8_t)(w - 1)] = p[(uint8_t)(w - 2)] = ramp + 1;
        }
    }
    ZXN_WRITE_MMU2(old);
}
