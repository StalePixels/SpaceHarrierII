/* The game in main memory: the loop, the frame interrupt, and the loads. */
#include <stdint.h>
#include <string.h>
#include <arch/zxn.h>
#include <z80.h>
#include <intrinsic.h>

#include "irq/irq.h"
#include "mem/mem.h"
#include "input/input.h"
#include "spooge.h"
#include "game/game.h"
#include "game/text.h"
#include "front/front.h"
#include "sound/sound.h"

#define OBJECTS_GROUPS
#undef OBJECTS_H
#include "things/objects.h"

#define BEAM_OUT      192               /* the line under the window */

volatile uint8_t ticks;
uint8_t view_part, back, last_error;
uint16_t tiles_made;
uint16_t picture_group;                 /* the image of the first picture of the group */
uint8_t picture_count;
uint8_t type_palette[16];
uint8_t tab_stages[27 * 12], tab_choices[12], tab_columns[44], tab_heights[21];
uint8_t tab_poses[20], tab_rides[20], tab_near[256], tab_bands[64];

uint8_t keys_down;                      /* KEY_* */
uint8_t keys_forced;                    /* a test holds these */
uint8_t best_score[8];
uint8_t front_choice, control_set, control_turned;
uint16_t pictures_drawn, passes_done;   /* for the tests */
uint8_t sprites_shown, sprites_missed, tiles_shown;
uint8_t late;                           /* frames that the last picture took */

static uint8_t vectors[63];
static orig_read_t request;
pic_t picture_now;

static void frame(void)
{
    ++ticks;
    sound_frame();
}

static uint8_t beam_below(void)
{
    uint8_t high = ZXN_READ_REG(REG_ACTIVE_VIDEO_LINE_H), low = ZXN_READ_REG(REG_ACTIVE_VIDEO_LINE_L);

    return (high & 1) || low >= BEAM_OUT;
}

static void windows_system(void)
{
    ZXN_WRITE_MMU2(PAGE_SYSTEM);
    ZXN_WRITE_MMU3(PAGE_SYSTEM + 1);
}

static void read_places(const stage_place_t *p)
{
    request.off = 0;
    request.pos = p->at;
    request.len = p->length;
    if ((uint8_t)(uint16_t)sp_far8_ptr(orig_read, &request, SPO_PAGE_DISK) != SPO_OK)
        last_error = SPO_READ;
    if (p->size > p->length) {
        request.off = p->length;
        request.pos = p->then;
        request.len = p->size - p->length;
        if ((uint8_t)(uint16_t)sp_far8_ptr(orig_read, &request, SPO_PAGE_DISK) != SPO_OK)
            last_error = SPO_READ;
    }
}

/* The data of world.stage, from side B to PAGE_STAGE. */
static void stage_load(void)
{
    intrinsic_di();                     /* a read of the card uses what the interrupt does */
    windows_system();
    request.file = 1;
    request.page = PAGE_STAGE;
    read_places(stage_places + world.stage);
    intrinsic_ei();
    sp_far16(setup_types, SP_BANK16(BANK_SETUP));
    ZXN_WRITE_MMU2(PAGE_STAGE);
    sp_far16(rules_far_loaded, SP_BANK16(BANK_RULES));
}

/* The original's sound driver with its tunes, from side A. */
static void driver_load(void)
{
    uint8_t n;

    windows_system();
    request.file = 0;
    request.page = PAGE_SOUND;
    request.off = 0;
    for (n = 0; n < DRIVER_PLACES; ++n) {
        request.pos = driver_places[n].at;
        request.len = driver_places[n].length;
        if ((uint8_t)(uint16_t)sp_far8_ptr(orig_read, &request, SPO_PAGE_DISK) != SPO_OK)
            last_error = SPO_READ;
        request.off += request.len;
        request.page += (uint8_t)(request.off >> 13);
        request.off &= 0x1FFF;
    }
}

/* --- keys --- */

/* The keys of a half row, by its high address byte; 0 is all of them. */
uint8_t key_pressed(uint8_t row, uint8_t bit)
{
    return ~z80_inp((uint16_t)row << 8 | 0xFE) & bit;
}

/* The controls of the original: keys, Kempston, and the two joysticks of the +3. */
uint8_t controls_read(void)
{
    uint8_t k = keys_forced, j;

    switch (control_set) {
    case 0:
        if (key_pressed(0xFE, 2)) k |= KEY_LEFT;
        if (key_pressed(0xFE, 4)) k |= KEY_RIGHT;
        if (key_pressed(0xDF, 2)) k |= KEY_UP;
        if (key_pressed(0xBF, 4)) k |= KEY_DOWN;
        if (key_pressed(0x7F, 1)) k |= KEY_FIRE;
        break;
    case 1:
        k |= z80_inp(0x001F) & 31;
        break;
    case 2:                             /* 6 7 8 9 0 */
        j = key_pressed(0xEF, 31);
        if (j & 16) k |= KEY_LEFT;
        if (j & 8) k |= KEY_RIGHT;
        if (j & 4) k |= KEY_DOWN;
        if (j & 2) k |= KEY_UP;
        if (j & 1) k |= KEY_FIRE;
        break;
    default:                            /* 1 2 3 4 5 */
        j = key_pressed(0xF7, 31);
        if (j & 1) k |= KEY_LEFT;
        if (j & 2) k |= KEY_RIGHT;
        if (j & 4) k |= KEY_DOWN;
        if (j & 8) k |= KEY_UP;
        if (j & 16) k |= KEY_FIRE;
    }
    if (control_turned && (k & (KEY_UP | KEY_DOWN)) && (k & (KEY_UP | KEY_DOWN)) != (KEY_UP | KEY_DOWN))
        k ^= KEY_UP | KEY_DOWN;
    return k;
}

void frame_wait(void)
{
    uint8_t n = ticks;

    while (n == ticks)
        ;
}

/* Shows `back` and its sprites. Both change while the beam is below the window. */
static void picture_show(void)
{
    static uint8_t last;
    uint8_t shown = back;

    while (ticks == last)               /* one picture a frame */
        ;
    while (!beam_below())
        ;
    ZXN_NEXTREGA(REG_LAYER_2_RAM_PAGE, shown);
    back = L2_FRONT + L2_BACK - shown;
    sp_far16(view_send, SP_BANK16(BANK_VIEW));
    late = ticks - last;
    last = ticks;
    ++pictures_drawn;
}

/* --- scenes, for the front --- */

void scene_look(uint8_t stage)
{
    (void)stage;
    sp_far16(setup_look, SP_BANK16(BANK_SETUP));
}

void scene_start(void)
{
    sp_far16(view_start, SP_BANK16(BANK_VIEW));
    text_clear(0, 24);
}

void scene_pass(void)
{
    sp_far16(view_scene, SP_BANK16(BANK_VIEW));
}

void scene_draw(void)
{
    sp_far16(view_draw, SP_BANK16(BANK_VIEW));
}

void scene_show(void)
{
    picture_show();
}

/* --- the play --- */

#define ROW_Q 0xFB
#define ROW_P 0xDF

#define RESUME     0xC47Au              /* the words for it in the text of the title */
#define RESUME_ROW 12

/* Until R, or P again, or fire. Q ends the game from here too. */
static void pause(void)
{
    sound_hold(1);
    text_colour = 1;
    text_words(RESUME, RESUME_ROW);
    while (key_pressed(ROW_P, 1) || (controls_read() & KEY_FIRE))
        ;
    while (!key_pressed(ROW_Q, 8) && !key_pressed(ROW_P, 1) && !(controls_read() & KEY_FIRE))
        if (key_pressed(ROW_Q, 1)) {
            world.over = 3;
            break;
        }
    while (key_pressed(ROW_P, 1))
        ;
    text_clear(RESUME_ROW, 1);
    sound_hold(0);
}

/* A pass takes four and a half frames of a fiftieth. `rate` is its part of a frame. */
static void play(void)
{
    uint8_t rate = sp_video_is_60hz() ? 47 : 57, last = ticks, n, look, state;
    uint16_t part = 255;

    view_part = 255;
    while (!world.over) {
        n = ticks - last;
        last += n;
        if (n > 5)
            n = 5;
        while (n--)
            part += rate;
        while (part >= 256) {
            part -= 256;
            keys_down = controls_read();
            state = world.state;
            look = world.lives;
            ZXN_WRITE_MMU2(PAGE_STAGE);
            sp_far16_u8(rules_far_pass, keys_down, SP_BANK16(BANK_RULES));
            sound_effects(world.noises);
            /* the border is white for the pass in which a boss was hit */
            ZXN_NEXTREGA(REG_FALLBACK_COLOR, world.alarm ? 0xFF : 0);
            if (world.state == HURT && state != HURT)
                sound_voice(VOICE_HURT);
            if (world.lives < look && !world.over)
                sound_voice(VOICE_BACK);
            if (world.boss_came)
                sound_tune(TUNE_BOSS);
            if (world.new_look)
                sp_far16(setup_look, SP_BANK16(BANK_SETUP));
            if (world.load) {
                stage_load();
                sound_tune(TUNE_PLAY);
            }
            sp_far16(view_pass, SP_BANK16(BANK_VIEW));
            ++passes_done;
            if (key_pressed(ROW_Q, 1))
                world.over = 3;
            if (key_pressed(ROW_P, 1)) {
                pause();
                last = ticks;
            }
        }
        view_part = (uint8_t)part;
        sp_far16(view_draw, SP_BANK16(BANK_VIEW));
        picture_show();
    }
}

void game_run(void)
{
    uint8_t n;

    load_group(GROUP_PLAYER);
    sp_far16(setup_tables, SP_BANK16(BANK_SETUP));
    sp_far16(setup_ground, SP_BANK16(BANK_SETUP));
    sp_far16(setup_images_clear, SP_BANK16(BANK_SETUP));
    picture_group = 0;
    picture_count = IMAGE_THINGS;
    sp_far16_u8(setup_images, 0, SP_BANK16(BANK_SETUP));
    picture_count = 0;
    for (n = 0; n < THING_GROUPS; ++n) {
        windows_system();
        if (load_group(thing_groups[n]) != SPO_OK)
            last_error = SPO_READ;
        picture_group += picture_count;
        picture_count = thing_counts[n];
        sp_far16_u8(setup_images, n + 1, SP_BANK16(BANK_SETUP));
    }
    windows_system();
    load_group(GROUP_FRONT);
    load_palette(SET_SCREEN, RPC_SELECT_LAYER_2_PALETTE_0);
    driver_load();
    back = L2_BACK;
    sp_far16(setup_panel, SP_BANK16(BANK_SETUP));
    sp_far16(setup_font, SP_BANK16(BANK_SETUP));
    sp_far16(front_init, SP_BANK16(BANK_FRONT));

    sound_init();
    sound_tune(TUNE_PLAY);
    sp_irq_im2_on((void *)(((uint16_t)vectors + 31) & 0xFFE0), frame);
    for (;;) {
        sp_far16(front_menu, SP_BANK16(BANK_FRONT));
        ZXN_WRITE_MMU2(PAGE_STAGE);
        sp_far16_u8(rules_far_start, front_choice, SP_BANK16(BANK_RULES));
        sp_far16(setup_look, SP_BANK16(BANK_SETUP));
        stage_load();
        sp_far16(view_start, SP_BANK16(BANK_VIEW));
        play();
        if (world.over == 1)
            sp_far16(front_end, SP_BANK16(BANK_FRONT));
        else if (world.over == 2)
            sp_far16(front_over, SP_BANK16(BANK_FRONT));
    }
}
