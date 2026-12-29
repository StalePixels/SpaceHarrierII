/* The tilemap: the original's font as tiles of 4 bits, over everything else. */
#include <stdint.h>
#include <arch/zxn.h>
#include "palette/palette.h"
#include "spooge.h"
#include "game/game.h"

#include "game/text.h"

extern pic_t picture_now;

static const uint8_t gold[32] = {
    0, 0, 0, 0, 0x40, 0, 0xE3, 1, 0xFF, 1, 0xFD, 1, 0xFC, 0, 0xF8, 0, 0xF0, 0, 0xCC, 0, 0xA8, 0, 0x84, 0, 0, 0, 0, 0, 0xFF, 1, 0x40, 0
};
static const uint8_t pale[32] = {
    0, 0, 0, 0, 0x01, 0, 0xE3, 1, 0xFF, 1, 0xDF, 1, 0xBF, 1, 0x9F, 1, 0x7B, 1, 0x57, 0, 0x33, 0, 0x2E, 1, 0, 0, 0, 0, 0xFF, 1, 0x02, 0
};

void *setup_font(void)
{
    static uint8_t colours[32];
    uint16_t n;
    uint8_t tile, k;
    const uint8_t *from;
    uint8_t *to;

    ZXN_WRITE_MMU3(TEXT_PAGE);
    /* no text yet */
    to = (uint8_t *)WIN_B;
    for (n = 0; n < 1280; ++n) {
        *to++ = '_' - '0';
        *to++ = 0;
    }
    pic_get(PIC_FRONT_FONT, &picture_now);
    ZXN_WRITE_MMU2(picture_now.page);
    from = (const uint8_t *)WIN_A + picture_now.off;
    to = (uint8_t *)TEXT_TILES;
    for (tile = 0; tile < 68; ++tile)
        for (k = 32; k; --k, from += 2)
            *to++ = (uint8_t)(from[0] << 4) | (from[1] & 15);
    /* the letters twice as high: each row of a letter two times */
    from = (const uint8_t *)TEXT_TILES + ('A' - '0') * 32;
    for (tile = 26 * 8; tile; --tile, from += 4)
        for (k = 8; k; --k)
            *to++ = from[(8 - k) & 3];
    /* the text has colours 0 to 15 of the screens */
    ZXN_NEXTREG(REG_PALETTE_CONTROL, 0x10);
    for (k = 0; k < 16; ++k) {
        ZXN_NEXTREGA(REG_PALETTE_INDEX, k);
        colours[k << 1] = ZXN_READ_REG(REG_PALETTE_VALUE_8);
        colours[(k << 1) + 1] = ZXN_READ_REG(REG_PALETTE_VALUE_16) & 1;
    }
    sp_pal_9bit_load(0x30, 0, colours, 16);
    /* and in two other groups: gold, and pale blue */
    sp_pal_9bit_load(0x30, 16, gold, 16);
    sp_pal_9bit_load(0x30, 32, pale, 16);
    ZXN_NEXTREG(REG_TILEMAP_TRANSPARENCY_INDEX, 3);
    ZXN_NEXTREG(REG_TILEMAP_BASE_ADDRESS, 0x20);
    ZXN_NEXTREG(REG_TILE_DEFINITIONS_BASE_ADDRESS, 0x2A);
    ZXN_NEXTREG(REG_CLIP_WINDOW_CONTROL, 0x08);
    ZXN_NEXTREG(REG_CLIP_WINDOW_TILEMAP, 0);
    ZXN_NEXTREG(REG_CLIP_WINDOW_TILEMAP, 159);
    ZXN_NEXTREG(REG_CLIP_WINDOW_TILEMAP, 0);
    ZXN_NEXTREG(REG_CLIP_WINDOW_TILEMAP, 255);
    ZXN_NEXTREG(REG_TILEMAP_CONTROL, 0x80);
    return 0;
}
