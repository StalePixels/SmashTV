#ifndef TEXT_H
#define TEXT_H

/* The tiles: 32 bytes each. The font has two for each character, upper and lower half. */
#define MAP_AT ((uint8_t *)0x6000)
#define DEFS_AT ((uint8_t *)0x6A00)
#define T_CLEAR 0
#define T_SIGN 1                        /* 7 */
#define T_FONT 8                        /* 59 x 2, from the space */
#define T_NAME 126                      /* 21 x 2: the name of the room */
#define COLOUR_NAME 8

uint8_t *text_at(uint8_t x, uint8_t y);

/* A box on Layer 2, in pixels, with one ramp of 8 colours. 0xFF is black. */
void box(uint8_t x, uint8_t y, uint8_t w, uint8_t h, uint8_t ramp);

#endif
