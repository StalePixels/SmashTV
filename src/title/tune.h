/* The player of the title tune. It reads the original's own notes: docs/map.md,
 * The tune. */
#ifndef TUNE_H
#define TUNE_H

#include <stdint.h>

/* The bytes of the original from 0xE300 on, which TUNE_AT gives. */
#define TUNE_FIRST 0xE300
#ifdef __SDCC
#define TUNE_AT(a) ((uint8_t *)((a) - TUNE_FIRST))      /* in MMU0 */
#else
extern uint8_t tune_bytes[0x1D00];
#define TUNE_AT(a) (tune_bytes + ((a) - TUNE_FIRST))
#endif

extern uint8_t ay[11];          /* the registers 0 to 10, after each tune_frame */
void tune_start(void);
void tune_frame(void);          /* 50 times in a second */
void tune_fade(uint8_t frames); /* one step quieter each time */

#endif
