/* What the rules drew in a pass, for the view: a thing can be gone, or its record
 * another one's, before the pass ends. */
#ifndef SHOWN_H
#define SHOWN_H

#include "rules.h"

typedef struct {
    uint8_t picture;            /* 0xFF: nothing */
    uint8_t x, y, flags;
} shown_t;

extern shown_t shown[THINGS];

#endif
