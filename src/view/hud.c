/* The text of the play: the score, the lives and the best score, and the name of a stage. */
#include <stdint.h>
#include <string.h>
#include "game/game.h"
#include "game/text.h"
#include "view/view.h"
#include "game/bank.h"

#define NAME_ROW 8
#define BONUS    0xC358u                /* the text of the points in a bonus stage */
#define NONE     0xFF
#define LETTERS  0xC79Fu                /* five times a place and a letter */
#define FONT     0xD389u

BANK_ARRAY(uint8_t, two, 2);

static uint8_t banner_shown, bonus_shown, lives_shown;
BANK_ARRAY(uint8_t, score_shown, 8);

static void two_digits(uint8_t x, uint8_t y, uint8_t n)
{
    uint8_t tens = 0;

    while (n >= 10) {
        n -= 10;
        ++tens;
    }
    text_put(x, y, tens ? tens : TEXT_BLANK);
    text_put(x + 1, y, n);
}

/* The word before the number of the stage: the original has the addresses of its letters. */
static void stage_word(void)
{
    uint8_t n;

    for (n = 0; n < 5; ++n) {
        orig_copy(two, LETTERS + (n << 2) + 2, 2);
        text_put(16 + n, 23, (uint8_t)((WORD_AT(two) - FONT) >> 3));
    }
}

void hud_start(void)
{
    text_colour = 0;
    text_clear(0, 24);
    text_print(0xC33C);
    text_digits(16, 1, best_score, 8);
    memset(score_shown, NONE, 8);
    banner_shown = lives_shown = NONE;
    bonus_shown = 0;
    stage_word();
    hud_pass();
}

void hud_pass(void)
{
    uint8_t n, digit, *shown = score_shown;

    text_colour = 0;
    /* WORKAROUND(z88dk array-same-index-one-read): the plain form is
     *     if (score_shown[n] != world.score[n])
     * and zsdcc reads one of the two for both. */
    for (n = 0; n < 8; ++n) {
        digit = world.score[n];
        if (digit != *shown) {
            *shown = digit;
            text_put(n, 1, digit);
        }
        ++shown;
    }
    if (world.lives != lives_shown) {
        lives_shown = world.lives;
        two_digits(10, 1, lives_shown);
    }
    /* after the last boss the number is past the table */
    n = world.banner && world.stage < 27 ? world.stage : NONE;
    if (n != banner_shown) {
        text_clear(NAME_ROW, 2);
        if (n != NONE)
            text_banner(WORD_AT(TAB_STAGES + world.stage * 12 + 6), NAME_ROW);
        banner_shown = n;
    }
    n = !world.number && world.script_done && world.shot_down;
    if (n != bonus_shown) {
        text_clear(9, 2);
        if (n)
            text_print(BONUS);
        bonus_shown = n;
    }
    /* what was shot in a bonus stage, or the number of the stage */
    if (!world.number)
        two_digits(22, 23, world.shot_down);
    else
        two_digits(22, 23, world.number);
}
