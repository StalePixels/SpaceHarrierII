/* The room in which the player chooses a stage. It is tiles of the original, each piece
 * and its image in a mirror. */
#include <stdint.h>
#include <arch/zxn.h>
#include "mem/mem.h"
#include "spooge.h"
#include "game/game.h"
#include "front/front.h"
#include "game/bank.h"

BANK_ARRAY(uint8_t, piece, 8);
BANK_ARRAY(uint8_t, map, 60);

extern pic_t picture_now;

#define PIECES 0xA958u                  /* 8 bytes each: map, width, height, place right, place left */

static void tile_draw(uint8_t tile, uint8_t x, uint8_t y, uint8_t mirror)
{
    const uint8_t *from = (const uint8_t *)WIN_A + picture_now.off + ((uint16_t)tile << 6);
    uint8_t *to;
    uint8_t n, k;

    ZXN_WRITE_MMU3((back << 1) + (y >> 5));
    to = (uint8_t *)WIN_B + ((uint16_t)(y & 31) << 8) + x;
    for (n = 8; n; --n) {
        if (mirror)
            for (to += 7, k = 8; k; --k)
                *to-- = *from++;
        else
            for (k = 8; k; --k)
                *to++ = *from++;
        to += mirror ? 257 : 248;
    }
}

static void place(uint16_t at, uint8_t *x, uint8_t *y)
{
    at -= 0xDD00u;
    *y = 0;
    while (at >= 24) {
        at -= 24;
        ++*y;
    }
    *x = (uint8_t)at << 3;
}

void room_draw(void)
{
    uint8_t n, r, c, xr, xl, y;
    const uint8_t *m;

    for (n = 0; n < 5; ++n) {
        orig_copy(piece, PIECES + (n << 3), 8);
        orig_copy(map, WORD_AT(piece), piece[2] * piece[3]);
        place(WORD_AT(piece + 4), &xr, &y);
        place(WORD_AT(piece + 6), &xl, &y);
        ZXN_WRITE_MMU2(picture_now.page);
        m = map;
        for (r = piece[3]; r; --r, y += 8)
            for (c = 0; c < piece[2]; ++c, ++m) {
                tile_draw(*m, xr + (c << 3), y, 0);
                tile_draw(*m, xl - (c << 3), y, 1);
            }
    }
}
