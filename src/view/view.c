/* The picture. Layer 2 has the sky, the horizon and the ground, in two pictures. What
 * moves is sprites. The rules make a pass in four and a half frames, and each picture is
 * between the last two passes, at view_part. */
#include <stdint.h>
#include <string.h>
#include <arch/zxn.h>
#include <intrinsic.h>
#include "dma/dma.h"
#include "mem/mem.h"
#include "game/game.h"
#include "view/view.h"
#include "game/bank.h"

/* --- between two passes --- */

typedef struct {
    int16_t x, y;                       /* the middle and the foot, in the window */
    uint8_t z;
    uint8_t live;
} place_t;

BANK_ARRAY(place_t, before, THING_COUNT);
BANK_ARRAY(place_t, now, THING_COUNT);
BANK_ARRAY(uint8_t, order, THING_COUNT);
static uint8_t order_count;
static uint8_t horizon_before, horizon_now;
static uint16_t turn_before, turn_now;          /* 256 for each step of 8 */
static uint8_t scroll_before, scroll_now;       /* of the horizon, 0 to 191 */
static uint8_t bands_before, bands_speed;
static uint8_t px_before, px_now, py_before, py_now;
static uint8_t rise;                            /* rows of the horizon that show */

BANK_ARRAY(uint8_t, sky_rows, 2);               /* in each picture: how far down the sky is */

static int16_t between(int16_t a, int16_t b)
{
    int16_t d = b - a;

    if (d > 254 || d < -254)
        return b;
    if (d < 0)
        return a - (int16_t)(((uint16_t)(uint8_t)-d * view_part) >> 8);
    return a + (int16_t)(((uint16_t)(uint8_t)d * view_part) >> 8);
}

static void take(void)
{
    thing_t *t = things;
    place_t *p = now;
    uint8_t n;

    for (n = THING_COUNT; n; --n, ++t, ++p) {
        p->live = t->shown;
        if (!t->shown)
            continue;
        p->x = t->middle - 32;
        p->y = t->foot;
        p->z = t->z;
    }
    memcpy(order, shown_order, THING_COUNT);
    order_count = shown_count;
    horizon_now = world.horizon;
    turn_now = (uint16_t)world.turn << 8;
    px_now = (uint8_t)(world.column << 3);
    py_now = (uint8_t)(world.pose_row << 3);
    /* the horizon sinks before a stage and rises after its colours came */
    rise = world.change > 8 ? world.change - 8 : 8 - world.change;
    if (rise > 8)
        rise = 8;
}

void *view_scene(void)
{
    place_t *a = before, *b = now;
    uint8_t n;

    memcpy(before, now, THING_COUNT * sizeof(place_t));
    horizon_before = horizon_now;
    turn_before = turn_now;
    scroll_before = scroll_now;
    bands_before = (world.bands + world.speed) & 7;
    bands_speed = world.state == HURT ? 0 : world.speed;
    if (world.state == HURT)
        bands_before = world.bands;
    px_before = px_now;
    py_before = py_now;
    take();
    if (world.scroll)
        scroll_now = world.scroll > 0 ? (scroll_now ? scroll_now - 1 : 191) : scroll_now == 191 ? 0 : scroll_now + 1;
    /* a thing that was not there, or another one in its place, does not move here */
    for (n = THING_COUNT; n; --n, ++a, ++b)
        if (!a->live || (uint8_t)(b->z - a->z + 24) > 48)
            *a = *b;
    return 0;
}

void *view_pass(void)
{
    view_scene();
    hud_pass();
    return 0;
}

void *view_start(void)
{
    ZXN_NEXTREG(REG_CLIP_WINDOW_CONTROL, 0x0F);
    /* sprites in the window only; bit 5 of 0x15 makes the clip count over the border */
    ZXN_NEXTREG(REG_CLIP_WINDOW_SPRITES, 0);
    ZXN_NEXTREG(REG_CLIP_WINDOW_SPRITES, 191);
    ZXN_NEXTREG(REG_CLIP_WINDOW_SPRITES, 0);
    ZXN_NEXTREG(REG_CLIP_WINDOW_SPRITES, 191);
    ZXN_NEXTREG(REG_SPRITE_TRANSPARENCY_INDEX, 3);
    /* the first sprite is on top; tilemap, sprites, Layer 2 */
    ZXN_NEXTREG(REG_SPRITE_LAYER_SYSTEM, 0x51);
    sprites_reset();
    take();
    memcpy(before, now, THING_COUNT * sizeof(place_t));
    horizon_before = horizon_now;
    turn_before = turn_now;
    scroll_before = scroll_now = 0;
    bands_before = world.bands;
    bands_speed = 0;
    px_before = px_now;
    py_before = py_now;
    sky_rows[0] = sky_rows[1] = 0;
    hud_start();
    return 0;
}

/* --- Layer 2 --- */

static uint8_t back_page;

/* A row of the picture, from its number: its page is at WIN_B then. */
#define ROW_PAGE(y) ZXN_WRITE_MMU3(back_page + ((y) >> 5))
#define ROW_AT(y)   ((uint8_t *)WIN_B + ((uint16_t)((y) & 31) << 8))

static void sky_draw(uint8_t top)
{
    uint8_t *have = sky_rows + (back == L2_BACK), y = *have;

    while (y < top) {
        ROW_PAGE(y);
        sp_dma_fill(ROW_AT(y), 192, INK_SKY);
        ++y;
    }
    *have = top;
}

static void horizon_draw(uint8_t top)
{
    int16_t s = scroll_now - scroll_before;
    uint8_t n, from = scroll_before;

    if (s == 1 || s == -191)
        from += view_part >> 7;
    else if (s)
        from -= view_part >> 7;
    if (from >= 192)
        from = from > 224 ? 191 : 0;
    ZXN_WRITE_MMU2(PAGE_HORIZON);
    for (n = 0; n < 8; ++n, ++top) {
        ROW_PAGE(top);
        if (n < 8 - rise)
            sp_dma_fill(ROW_AT(top), 192, INK_SKY);
        else
            sp_dma_copy((const uint8_t *)WIN_A + ((uint16_t)(n - (8 - rise)) << 9) + from, ROW_AT(top), 192);
    }
}

/* The ground has as many rows as the eye is high. They are taken from 64 depths. */
static void ground_draw(uint8_t top)
{
    uint8_t eye = 192 - top, y = top, acc = 0, depth = 0, start, page, last = 0xFF;
    uint8_t mask, turn;
    const uint8_t *band = tab_bands;
    uint16_t t = turn_before;

    /* the way of the turn is the short one round */
    if (world.scroll && turn_now != turn_before) {
        if (world.scroll > 0)
            t -= view_part;
        else
            t += view_part;
    }
    turn = (uint8_t)((t & 0x7FF) >> 3);
    mask = 1 << ((bands_before - (uint8_t)(((uint16_t)bands_speed * view_part + 128) >> 8)) & 7);
    while (y != 192) {
        acc += eye;
        while (acc < 64) {
            acc += eye;
            ++depth;
        }
        acc -= 64;
        start = (uint8_t)(((uint16_t)turn * (depth + 2)) >> 8) + 1;
        page = PAGE_GROUND + (depth >> 5) + (*band & mask ? 2 : 0);
        if (page != last) {
            ZXN_WRITE_MMU2(page);
            last = page;
        }
        ROW_PAGE(y);
        sp_dma_copy((const uint8_t *)WIN_A + ((uint16_t)(depth & 31) << 8) + start, ROW_AT(y), 192);
        ++depth;
        ++band;
        ++y;
    }
}

/* --- all of it --- */

void *view_draw(void)
{
    uint8_t n, i, top, z, d;
    int16_t x, y;
    thing_t *t;
    place_t *a, *b;
    const image_t *im;

    back_page = back << 1;
    top = (uint8_t)between(horizon_before, horizon_now);
    sky_draw(top);
    horizon_draw(top);
    ground_draw(top + 8);

    ZXN_WRITE_MMU2(PAGE_SLOTS);
    ZXN_WRITE_MMU3(PAGE_IMAGES);
    sprites_begin();
    if (world.pose != POSE_NONE) {
        x = between(px_before, px_now);
        y = between(py_before, py_now);
        sprite_image(images + IMAGE_POSES + world.pose, x, y, 0);
        if (world.board)
            sprite_image(images + IMAGE_BOARDS + (world.column < 7 ? 0 : world.column < 15 ? 1 : 2),
                         x - 8, (world.board_row << 3) + 1, 0);
    }
    for (n = order_count; n; ) {
        i = order[--n];
        t = things + i;
        a = before + i;
        b = now + i;
        z = b->z;
        d = b->z - a->z;
        if (d && (uint8_t)(d + 24) <= 48)
            z = (uint8_t)between(a->z, b->z);
        im = images + slots->image[t->type][z >> 1];
        x = between(a->x, b->x) - (im->w >> 1);
        y = between(a->y, b->y) - im->h;
        if (x > 191 || y > 191 || x + im->w < 1)
            continue;
        sprite_image(im, x, y, type_palette[t->type]);
    }
    sprites_end();
    sprites_shown = sprites_used;
    sprites_missed = sprites_lost;
    tiles_shown = tiles_sent;
    return 0;
}

void *view_send(void)
{
    sprites_send();
    return 0;
}
