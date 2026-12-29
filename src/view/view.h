/* What the files of bank `view` share. */
#ifndef VIEW_H
#define VIEW_H

#include <arch/zxn.h>
#include <intrinsic.h>
#include "../game.h"
#include "../text.h"

/* The colours 0 to 63 of every place: eight ramps of 8, from dark to light. */
#define C_GREY 0
#define C_BLUE 8
#define C_RED 16
#define C_YELLOW 24
#define C_GREEN 32
#define C_CYAN 40
#define C_MAGENTA 48
#define C_SKIN 56

/* The play area in the picture. */
#define FLOOR_X 16
#define FLOOR_Y 32
#define FLOOR_W 224
#define FLOOR_H 160

void colours_keep(void);                /* reads the palette of Layer 2 */
void colours_fade(uint8_t n);           /* n of 8 of it */

#endif
