/* The colours of a stage: the sky and the ground by the copper, the horizon, and the
 * palettes of its things. */
#include <stdint.h>
#include <string.h>
#include <arch/zxn.h>
#include "mem/mem.h"
#include "copper/copper.h"
#include "palette/palette.h"
#include "spooge.h"
#include "game/game.h"
#include "game/bank.h"
#define OBJECTS_DATA
#undef OBJECTS_H
#include "things/objects.h"
#include "things/colours.h"

BANK_ARRAY(uint8_t, cells, 24);
BANK_ARRAY(uint8_t, tile, 64);

extern pic_t picture_now;

/* The colours of a look, each 0xRGB with digits 0 to 7: the sky at the top and on the
 * horizon, the two colours of the ground far away and near, and the horizon. The hues are
 * those of the original's attributes. */
typedef struct {
    uint16_t top, low, far_a, far_b, near_a, near_b, dark, light;
} look_t;

static const look_t looks[] = {
    { 0x021, 0x374, 0x236, 0x455, 0x013, 0x676, 0x022, 0x265 },     /* 1 */
    { 0x003, 0x367, 0x354, 0x565, 0x130, 0x675, 0x023, 0x477 },     /* 2 */
    { 0x013, 0x476, 0x246, 0x466, 0x014, 0x677, 0x123, 0x567 },     /* 3 */
    { 0x002, 0x646, 0x414, 0x646, 0x203, 0x757, 0x102, 0x536 },     /* 4 */
    { 0x030, 0x573, 0x246, 0x466, 0x014, 0x677, 0x021, 0x352 },     /* bonus */
    { 0x001, 0x347, 0x224, 0x446, 0x000, 0x777, 0x012, 0x346 },     /* 5 */
    { 0x200, 0x740, 0x410, 0x630, 0x100, 0x751, 0x200, 0x520 },     /* 6 */
    { 0x003, 0x764, 0x420, 0x652, 0x200, 0x773, 0x113, 0x643 },     /* 7 */
    { 0x102, 0x636, 0x225, 0x447, 0x003, 0x677, 0x203, 0x525 },     /* 8 */
    { 0x000, 0x114, 0x301, 0x523, 0x200, 0x766, 0x012, 0x456 },     /* bonus */
    { 0x203, 0x757, 0x223, 0x445, 0x001, 0x667, 0x303, 0x646 },     /* 9 */
    { 0x100, 0x732, 0x313, 0x535, 0x202, 0x757, 0x200, 0x632 },     /* 10 */
    { 0x000, 0x510, 0x210, 0x420, 0x100, 0x741, 0x100, 0x300 },     /* 11 */
    { 0x000, 0x144, 0x022, 0x244, 0x001, 0x377, 0x011, 0x255 },     /* 12 */
    { 0x003, 0x367, 0x354, 0x565, 0x130, 0x675, 0x123, 0x466 },     /* the last round */
    { 0x000, 0x301, 0x201, 0x412, 0x100, 0x722, 0x100, 0x310 },     /* and its end */
};

BANK_ARRAY(uint16_t, list, 420);
static uint16_t *at;

static uint8_t mix(uint8_t a, uint8_t b, uint8_t part)
{
    return (uint8_t)((a * (64 - part) + b * part + 32) >> 6);
}

/* The colour between two, part 0 to 64, as the two bytes of a palette entry. */
static void colour(uint16_t a, uint16_t b, uint8_t part)
{
    uint8_t r = mix(a >> 8, b >> 8, part);
    uint8_t g = mix((a >> 4) & 7, (b >> 4) & 7, part);
    uint8_t u = mix(a & 7, b & 7, part);

    *at++ = SP_COPPER_MOVE(REG_PALETTE_VALUE_16, (uint8_t)(r << 5 | g << 2 | u >> 1));
    *at++ = SP_COPPER_MOVE(REG_PALETTE_VALUE_16, u & 1);
}

static const look_t *look_now(void)
{
    if (world.stage >= 26)
        return looks + 15;
    return looks + (world.stage > 14 ? 14 : world.stage);
}

/* The colours change in the right border of the line before, so that a line has one colour
 * from its first pixel. The first line has its own from the end of the picture before. */
#define BORDER 40

static void sky_colour(const look_t *k, uint8_t line)
{
    *at++ = SP_COPPER_MOVE(REG_PALETTE_INDEX, INK_SKY);
    colour(k->top, k->low, (line >> 1) + 4);
}

static void copper_make(const look_t *k)
{
    uint8_t line, part;

    at = list;
    *at++ = SP_COPPER_MOVE(REG_PALETTE_CONTROL, 0x10);      /* the first palette of Layer 2 */
    for (line = 4; line < 120; line += 4) {
        *at++ = SP_COPPER_WAIT(line - 1, BORDER);
        sky_colour(k, line);
    }
    for (line = 120; line < 192; line += 3) {
        part = line - 120;
        part = part > 63 ? 64 : part;
        *at++ = SP_COPPER_WAIT(line - 1, BORDER);
        *at++ = SP_COPPER_MOVE(REG_PALETTE_INDEX, INK_GROUND);
        colour(k->far_a, k->near_a, part);
        colour(k->far_b, k->near_b, part);
    }
    *at++ = SP_COPPER_WAIT(192, BORDER);
    sky_colour(k, 0);
    *at++ = SP_COPPER_HALT;
    sp_copper_load(0, list, (uint16_t)(at - list));
}

BANK_ARRAY(uint8_t, two, 2);

static void ink_set(uint8_t index, uint16_t a, uint16_t b, uint8_t part)
{
    two[0] = (uint8_t)(mix(a >> 8, b >> 8, part) << 5 | mix((a >> 4) & 7, (b >> 4) & 7, part) << 2 | mix(a & 7, b & 7, part) >> 1);
    two[1] = mix(a & 7, b & 7, part) & 1;
    sp_pal_9bit_load(0x10, index, two, 1);
}

/* The horizon of the stage twice, one after the other: a picture shows 192 pixels of it. */
static void horizon_make(void)
{
    const uint8_t *r = TAB_STAGES + world.stage * 12;
    uint8_t n, y;
    uint8_t *to;

    orig_copy(cells, WORD_AT(r + 4), 24);
    pic_get(PIC_FRONT_HORIZON, &picture_now);
    ZXN_WRITE_MMU3(PAGE_HORIZON);
    for (n = 0; n < 24; ++n) {
        ZXN_WRITE_MMU2(picture_now.page);
        memcpy(tile, (const uint8_t *)WIN_A + picture_now.off + ((uint16_t)cells[n] << 6), 64);
        for (y = 0; y < 64; ++y)
            if (tile[y] == PIC_TRANSPARENT)
                tile[y] = INK_SKY;
        for (y = 0; y < 8; ++y) {
            to = (uint8_t *)WIN_B + ((uint16_t)y << 9) + (n << 3);
            memcpy(to, tile + (y << 3), 8);
            memcpy(to + 192, tile + (y << 3), 8);
        }
    }
}

void *setup_look(void)
{
    const look_t *k = look_now();
    uint8_t n;

    sp_copper_mode(SP_COPPER_STOP);
    for (n = 0; n < 6; ++n)
        ink_set(16 + n, k->dark, k->light, n * 12);
    ink_set(INK_SKY, k->top, k->low, 64);
    copper_make(k);
    horizon_make();
    sp_copper_mode(SP_COPPER_FRAME);
    return 0;
}

#define PAL_SPRITES 0x20

/* The tables of objects.h through pointers: see BANK_ARRAY. */
static const uint16_t *firsts = object_first, *sizes = object_images;
static const uint8_t *smaller = thing_smaller;
static const uint8_t *types_of = (const uint8_t *)stage_objects;
static const uint8_t *things_in = (const uint8_t *)thing_colours;
static const uint8_t *player_in = (const uint8_t *)player_colours;

/* The image of an object at a depth: its size there, and how far that size has come to
 * the next larger one, in thirds. */
static void depths_fill(uint8_t type, uint8_t object)
{
    const uint8_t *s = ORIG_STAGE(WORD_AT(ORIG_STAGE(0x856Du + ((uint16_t)type << 2))));
    const uint16_t *f = firsts + object;
    const uint16_t *im = sizes + f[0];
    uint8_t most = (uint8_t)((object + 1 < OBJECTS ? f[1] : sizeof object_images / 2) - f[0]);
    uint8_t z = 128, k = 0, top = 128, third, wide;
    uint16_t image;

    ZXN_WRITE_MMU3(PAGE_SLOTS);
    do {
        z -= 2;
        while (z < *s && k + 1 < most) {
            top = *s;
            s += 5;
            ++k;
        }
        image = im[k];
        wide = top - *s;
        third = (uint8_t)((uint16_t)((uint8_t)(top - 1 - z) * 3) / wide);
        if (third > 2)
            third = 2;
        if (third && k + 1 < most && smaller[im[k + 1]])
            image = im[k + 1] * 3 + third;
        else
            image *= 3;
        ((slots_t *)WIN_B)->image[type][z >> 1] = image + IMAGE_THINGS;
    } while (z);
}

/* The things of a stage. Sprite colours: 0 the player, then a group of 16 for each type.
 * The two kinds of enemy fire share one. */
void *setup_types(void)
{
    const uint8_t *objects = types_of + ((uint16_t)world.stage << 4);
    uint8_t t, object;

    sp_copper_mode(SP_COPPER_STOP);
    ZXN_WRITE_MMU2(PAGE_STAGE);
    sp_pal_9bit_load(PAL_SPRITES, 0, player_in, 16);
    for (t = 0; t < 16; ++t) {
        object = objects[t];
        type_palette[t] = (t < 4 ? t + 1 : t) << 4;
        if (t && !object)
            continue;                   /* no such type */
        depths_fill(t, object);
        sp_pal_9bit_load(PAL_SPRITES, type_palette[t], things_in + ((uint16_t)object << 5), 16);
    }
    sp_copper_mode(SP_COPPER_FRAME);
    return 0;
}
