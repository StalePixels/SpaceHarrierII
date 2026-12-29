/* The calls of the rules from main memory. */
#include "game/game.h"

void *rules_far_start(uint8_t first)
{
    rules_start(first);
    return 0;
}

void *rules_far_loaded(void)
{
    rules_loaded();
    return 0;
}

void *rules_far_pass(uint8_t keys)
{
    rules_pass(keys);
    return 0;
}
