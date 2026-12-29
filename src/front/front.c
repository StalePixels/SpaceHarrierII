/* What is not play: the best scores and the credits, the controls, the choice of a stage,
 * the end of a game, and the end of the last round. The words are the original's. */
#include <stdint.h>
#include <string.h>
#include <arch/zxn.h>
#include "mem/mem.h"
#include "spooge.h"
#include "sound/sound.h"
#include "game/game.h"
#include "game/text.h"
#include "front/front.h"
#include "game/bank.h"

BANK_ARRAY(uint8_t, line, 19);
BANK_ARRAY(uint8_t, mine, 8);
BANK_ARRAY(uint8_t, kept, 8);

extern pic_t picture_now;

#define SCORES      7
#define LINES       0xC392u             /* the head, then a line for each score, then "enter name" */
#define TITLE       0xC43Eu
#define CONTROLS    0xC4BCu
#define CHOICE      0xA7ACu
#define OVER        0xA79Fu
#define PAGE_FRAMES 750                 /* 250 passes of three frames */

typedef struct {
    uint8_t digits[8], name[3];
} score_t;
BANK_ARRAY(score_t, scores, SCORES);

#define ROW_CAPS  0xFE                  /* half rows of the keyboard, and bits in them */
#define ROW_A     0xFD
#define ROW_1     0xF7
#define ROW_0     0xEF

void *front_init(void)
{
    uint8_t n, k;

    for (n = 0; n < SCORES; ++n) {
        orig_copy(line, 0xC3AB + n * 19, 19);
        for (k = 0; k < 8; ++k)
            scores[n].digits[k] = line[6 + k] - '0';
        for (k = 0; k < 3; ++k)
            scores[n].name[k] = line[15 + k] - '0';
    }
    memcpy(best_score, scores[0].digits, 8);
    return 0;
}

static void lines(uint16_t at, uint8_t n)
{
    while (n--)
        at = text_print(at);
}

static void scores_show(void)
{
    uint8_t n;

    text_colour = 0;
    lines(LINES, 1 + SCORES);
    for (n = 0; n < SCORES; ++n) {
        text_colour = n == 0 ? 1 : 0;
        text_digits(7, 5 + n, scores[n].digits, 8);
        text_digits(16, 5 + n, scores[n].name, 3);
    }
}

static void title_show(void)
{
    text_colour = 0;
    lines(TITLE, 8);
}

/* A frame of the moving ground behind the menus. */
static void ground_step(void)
{
    static uint8_t part;

    if (++part == 4) {
        part = 0;
        world.turn = (world.turn - 1) & 7;
        world.bands = (world.bands - 2) & 7;
        world.scroll = 1;
        world.speed = 2;
        scene_pass();
    }
    view_part = part << 6;
    scene_draw();
    scene_show();
}

static void mark(uint8_t y, uint8_t on)
{
    text_colour = on;
    text_put(18, y, on ? '>' - '0' + 1 : TEXT_BLANK);
}

static void controls_marks(void)
{
    uint8_t n;

    for (n = 0; n < 4; ++n)
        mark(6 + n, n == control_set);
    mark(10, control_turned);
    mark(11, sound_music);
}

static void released(void)
{
    while (key_pressed(0, 31))
        ground_step();
}

static void controls_run(void)
{
    uint8_t n;

    text_clear(0, 24);
    text_colour = 0;
    lines(CONTROLS, 8);
    controls_marks();
    released();
    while (!key_pressed(ROW_0, 1)) {
        for (n = 0; n < 4; ++n)
            if (key_pressed(ROW_1, 1 << n))
                control_set = n;
        if (key_pressed(ROW_1, 16)) {
            control_turned ^= 1;
            controls_marks();
            released();
        }
        if (key_pressed(ROW_0, 16)) {
            sound_music ^= 1;
            sound_tune(TUNE_PLAY);
            controls_marks();
            released();
        }
        controls_marks();
        ground_step();
    }
    released();
}

static void scene_begin(uint8_t stage)
{
    memset(&world, 0, sizeof world);
    world.stage = stage;
    world.horizon = 120;
    world.eye = 64;
    world.pose = POSE_NONE;
    shown_count = 0;
    memset(things, 0, sizeof things);
    scene_look(stage);
    scene_start();
}

/* The title and the best scores in turn, until S. */
static void title_run(void)
{
    uint16_t n = 0;
    uint8_t page = 0;

    scene_begin(0);
    text_clear(0, 24);
    title_show();
    released();
    while (!key_pressed(ROW_A, 2)) {
        if (key_pressed(ROW_CAPS, 8)) {
            controls_run();
            n = PAGE_FRAMES - 1;
            page = 1;
        }
        if (++n >= PAGE_FRAMES) {
            n = 0;
            page ^= 1;
            text_clear(0, 24);
            if (page)
                scores_show();
            else
                title_show();
        }
        ground_step();
    }
}

static void choice_show(void)
{
    uint8_t stage = TAB_CHOICES[front_choice];

    world.stage = stage;
    world.turn = world.bands = world.speed = 0;
    world.scroll = 0;
    scene_look(stage);
    view_part = 255;
    scene_pass();
    scene_draw();
    pic_get(PIC_FRONT_ROOM, &picture_now);
    room_draw();
    text_clear(0, 24);
    text_colour = 2;
    lines(CHOICE, 5);
    text_colour = 0;
    text_banner(WORD_AT(TAB_STAGES + stage * 12 + 6), 17);
    scene_show();
}

static void choice_run(void)
{
    uint8_t k, wait = 0;

    choice_show();
    while (controls_read() & KEY_FIRE)
        frame_wait();
    for (;;) {
        frame_wait();
        k = controls_read();
        if (k & KEY_FIRE)
            break;
        if (wait) {
            --wait;
            continue;
        }
        if (k & KEY_LEFT)
            front_choice = front_choice ? front_choice - 1 : 11;
        else if (k & KEY_RIGHT)
            front_choice = front_choice == 11 ? 0 : front_choice + 1;
        else
            continue;
        choice_show();
        wait = 12;
    }
}

void *front_menu(void)
{
    title_run();
    choice_run();
    text_clear(0, 24);
    return 0;
}

static void letters_enter(uint8_t n)
{
    uint8_t *name = scores[n].name;
    uint8_t at = 0, k, last = KEY_FIRE, c;

    scene_begin(world.stage < 26 ? world.stage : 0);
    text_clear(0, 24);
    scores_show();
    text_print(LINES + 0x9E);           /* the line after the scores */
    for (;;) {
        text_colour = 1;
        text_digits(16, 5 + n, name, 3);
        ground_step();
        k = controls_read();
        if (k == last)
            continue;
        last = k;
        c = name[at];
        if (k & KEY_FIRE) {
            if (++at == 3)
                break;
            name[at] = 'A' - '0';
        } else if (k & (KEY_RIGHT | KEY_UP))
            name[at] = c == 'Z' - '0' ? TEXT_BLANK : c == TEXT_BLANK ? 'A' - '0' : c + 1;
        else if (k & (KEY_LEFT | KEY_DOWN))
            name[at] = c == 'A' - '0' ? TEXT_BLANK : c == TEXT_BLANK ? 'Z' - '0' : c - 1;
    }
    memcpy(best_score, scores[0].digits, 8);
}

static void score_enter(void)
{
    uint8_t n, k;

    memcpy(mine, world.score, 8);
    for (n = 0; n < SCORES; ++n)
        if (memcmp(mine, scores[n].digits, 8) > 0)
            break;
    if (n == SCORES)
        return;
    for (k = SCORES - 1; k > n; --k)
        memcpy(scores + k, scores + k - 1, sizeof(score_t));
    memcpy(scores[n].digits, mine, 8);
    scores[n].name[0] = 'A' - '0';
    scores[n].name[1] = scores[n].name[2] = TEXT_BLANK;
    sound_tune(TUNE_SCORES);
    letters_enter(n);
}

void *front_over(void)
{
    uint8_t n;

    text_colour = 1;
    text_print(OVER);
    for (n = 250; n; --n)
        frame_wait();
    score_enter();
    sound_tune(TUNE_PLAY);
    return 0;
}

static void story(uint8_t n, uint8_t count, uint16_t frames)
{
    uint16_t at;

    ZXN_WRITE_MMU2(PAGE_STAGE);
    at = WORD_AT(ORIG_STAGE(0x8585 + (n << 1)));
    text_clear(0, 24);
    text_colour = n & 1;
    while (count--)
        at = text_print_stage(at);
    while (frames--)
        ground_step();
}

void *front_end(void)
{

    memcpy(kept, world.score, 8);
    sound_tune(TUNE_END);
    scene_begin(26);
    story(0, 20, 1530);
    story(1, 6, 510);
    story(2, 13, 1530);
    memcpy(world.score, kept, 8);
    score_enter();
    sound_tune(TUNE_PLAY);
    return 0;
}
