/* The rules, as sp_far16 calls them. */
#include "../game.h"

void *game_new(void) { rules_game(); return 0; }
void *game_arena(void) { rules_arena(); return 0; }
void *game_walk(void) { rules_walk(); return 0; }
void *game_pass(void) { rules_pass(); return 0; }
