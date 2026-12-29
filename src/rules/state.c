/* The state of the game, in main memory: every bank reads it. */
#include "rules/rules.h"

world_t world;
thing_t things[THING_COUNT];
uint8_t shown_order[THING_COUNT];
uint8_t shown_count;
