/* The rules on this computer, for test/rules/rules.py. */
#include "../../src/rules/rules.h"

uint32_t heard[4], sparks_shown;
void sound(uint8_t n) { ++heard[n]; }
void show_sparks(void) { ++sparks_shown; }
uint32_t world_size(void) { return sizeof world; }
