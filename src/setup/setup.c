/* What is made before the play: the tables, the rows of the ground, and the sprite tiles
 * of every picture. */
#include <stdint.h>
#include <string.h>
#include <arch/zxn.h>
#include "mem/mem.h"
#include "spooge.h"
#include "game/game.h"
#include "game/bank.h"

extern pic_t picture_now;               /* in main memory, for pic_get */
extern const uint8_t thing_smaller[];   /* objects.h, in look.c */

void *setup_tables(void)
{
    orig_copy(tab_stages, 0xAEDD, sizeof tab_stages);
    orig_copy(tab_choices, 0xA621, sizeof tab_choices);
    orig_copy(tab_columns, 0xB214, sizeof tab_columns);
    orig_copy(tab_heights, 0xB240, sizeof tab_heights);
    orig_copy(tab_poses, 0xB5D9, sizeof tab_poses);
    orig_copy(tab_rides, 0xB5EF, sizeof tab_rides);
    orig_copy(tab_near, 0xEF00, sizeof tab_near);
    orig_copy(tab_bands, 0xFD80, sizeof tab_bands);
    return 0;
}

BANK_ARRAY(uint8_t, bits, 32);

/* A row of the ground at each depth, as the original has it, in two colours; then the same
 * with the colours in each other's place. */
void *setup_ground(void)
{
    uint8_t row, i, k, v, *a, *b;

    for (row = 0; row < 64; ++row) {
        orig_copy(bits, 0xF400 + ((uint16_t)row << 5), 32);
        ZXN_WRITE_MMU2(PAGE_GROUND + (row >> 5));
        ZXN_WRITE_MMU3(PAGE_GROUND + 2 + (row >> 5));
        a = (uint8_t *)(WIN_A + ((uint16_t)(row & 31) << 8));
        b = a + (WIN_B - WIN_A);
        for (i = 0; i < 32; ++i)
            for (v = bits[i], k = 8; k; --k, v <<= 1) {
                *a++ = INK_GROUND + (v >> 7);
                *b++ = INK_GROUND + 1 - (v >> 7);
            }
    }
    return 0;
}

void *setup_images_clear(void)
{
    ZXN_WRITE_MMU3(PAGE_IMAGES);
    memset((void *)WIN_B, 0, 8192);
    tiles_made = 0;
    return 0;
}

#define CLEAR (PIC_TRANSPARENT & 15)

BANK_ARRAY(uint8_t, tile, 128);
BANK_ARRAY(uint8_t, column, 66);        /* where each column comes from */

static const uint8_t *row_from, *row_columns;
static uint8_t *row_to;
static uint8_t row_pairs, row_any;

/* Packs a row of a tile: row_pairs times two pixels from row_from, at the columns that
 * row_columns lists, to row_to. row_any gets bits when a pixel is not clear. In C:
 *     while (row_pairs--) {
 *         a = row_from[*row_columns++];
 *         b = row_from[*row_columns++];
 *         row_any |= (a ^ PIC_TRANSPARENT) | (b ^ PIC_TRANSPARENT);
 *         *row_to++ = a << 4 | b & 15;
 *     } */
static void row_pack(void) __naked __preserves_regs(iyl,iyh)
{
__asm
    ld bc,(_row_columns)
    ld de,(_row_to)
row_pack_pair:
    ld hl,(_row_from)
    ld a,(bc)
    inc bc
    add hl,a
    ld a,(hl)
    push af
    ld hl,(_row_from)
    ld a,(bc)
    inc bc
    add hl,a
    ld l,(hl)                   ; l = the second pixel
    pop af
    ld h,a                      ; h = the first
    xor a,0xe3
    push bc
    ld b,a
    ld a,l
    xor a,0xe3
    or a,b
    pop bc
    push hl
    ld hl,_row_any
    or a,(hl)
    ld (hl),a
    pop hl
    ld a,h
    add a,a
    add a,a
    add a,a
    add a,a
    ld h,a
    ld a,l
    and a,15
    or a,h
    ld (de),a
    inc de
    ld hl,_row_pairs
    dec (hl)
    jr nz,row_pack_pair
    ret
__endasm;
}

/* The tile at column x0 of a picture, into `tile`. `row` is its first row in 1/256, `step`
 * how much of the picture a pixel is. Returns 0 when all of it is clear. */
static uint8_t tile_cut(const uint8_t *from, uint16_t row, uint16_t step, uint8_t width, uint8_t x0,
    uint8_t across, uint8_t down)
{
    if (across > 16)
        across = 16;
    if (down > 16)
        down = 16;
    memset(tile, CLEAR << 4 | CLEAR, 128);
    row_any = 0;
    across = (across + 1) >> 1;
    for (row_to = tile; down; --down, row += step) {
        row_from = from + (uint16_t)(uint8_t)(row >> 8) * width;
        row_columns = column + x0;
        row_pairs = across;
        row_pack();
        row_to += 8;
    }
    return row_any;
}

/* An image of picture_now, h rows high. */
static void image_make(uint16_t n, uint8_t h)
{
    image_t *im = images + n;
    uint8_t w = (uint8_t)picture_now.w, x, y, bit = 1, byte = 0, any;
    const uint8_t *from = (const uint8_t *)WIN_A + picture_now.off;
    uint16_t step = 256, at;

    if (h != (uint8_t)picture_now.h) {
        step = (uint16_t)(((uint16_t)(uint8_t)picture_now.h << 8) / h);
        w = (uint8_t)((uint16_t)(w * h + (picture_now.h >> 1)) / picture_now.h);
    }
    for (x = 0, at = step >> 1; x < w; ++x, at += step)
        column[x] = (uint8_t)(at >> 8) < (uint8_t)picture_now.w ? (uint8_t)(at >> 8) : (uint8_t)picture_now.w - 1;
    if (w & 1)
        column[w++] = column[x - 1];
    im->w = w;
    im->h = h;
    im->tile = tiles_made;
    for (y = 0; y < h; y += 16)
        for (x = 0; x < w; x += 16) {
            ZXN_WRITE_MMU2(picture_now.page);
            any = tile_cut(from, (step >> 1) + y * step, step, (uint8_t)picture_now.w, x, w - x, h - y);
            if (any && tiles_made < TILES_MOST) {
                im->has[byte] |= bit;
                ZXN_WRITE_MMU2(PAGE_TILES + (uint8_t)(tiles_made >> 6));
                memcpy((uint8_t *)WIN_A + ((tiles_made & 63) << 7), tile, 128);
                ++tiles_made;
            }
            bit <<= 1;
            if (!bit) {
                bit = 1;
                ++byte;
            }
        }
}

void *setup_images(uint8_t group)
{
    uint8_t n, h, less;
    uint16_t index;

    ZXN_WRITE_MMU3(PAGE_IMAGES);
    for (n = 0; n < picture_count; ++n) {
        index = picture_group + n;
        /* the pictures of the front are between the player's and the things' */
        pic_get(group ? index + PIC_FIRST_THING : index, &picture_now);
        h = (uint8_t)picture_now.h;
        if (!group) {
            image_make(index, h);
            continue;
        }
        less = thing_smaller[index];
        index = IMAGE_THINGS + index * 3;
        image_make(index, h);
        if (less) {
            less = h - less;
            image_make(index + 1, h - (uint8_t)((uint16_t)(less << 1) / 3));
            image_make(index + 2, h - less / 3);
        }
    }
    return 0;
}

/* The panel at the right, in both pictures. */
void *setup_panel(void)
{
    uint8_t n, y, k;
    const uint8_t *from;

    for (n = 0; n < 2; ++n) {
        pic_get(PIC_FRONT_PANEL0 + n, &picture_now);
        ZXN_WRITE_MMU2(picture_now.page);
        from = (const uint8_t *)WIN_A + picture_now.off;
        for (y = n * 96; y < 96 + n * 96; ++y, from += 64)
            for (k = 0; k < 2; ++k) {
                ZXN_WRITE_MMU3((k ? L2_BACK : L2_FRONT) * 2 + (y >> 5));
                memcpy((uint8_t *)WIN_B + ((uint16_t)(y & 31) << 8) + 192, from, 64);
            }
    }
    return 0;
}
