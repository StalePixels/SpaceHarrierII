/* The sprites of a picture. Pattern RAM holds 128 tiles of 4 bits and works as a cache:
 * a tile stays while pictures use it. What is drawn first is on top. */
#include <stdint.h>
#include <string.h>
#include <arch/zxn.h>
#include "view/view.h"
#include "game/bank.h"

#define SPRITES 128
#define HIDDEN  0x40                    /* attribute 3 of a sprite that does not show. Bit 6
                                           stays: without it the sprite has 4 bytes */

BANK_ARRAY(uint8_t, attributes, SPRITES * 5);
static uint8_t *next;
uint8_t sprites_used, sprites_lost, tiles_sent;
static uint8_t used_before;
static uint8_t picture;                 /* counts them, never 0 */
BANK_ARRAY(uint8_t, slot_picture, 128); /* the picture that last used a slot */
BANK_ARRAY(uint16_t, slot_tile, 128);
static uint8_t rover;
static uint8_t changed;                 /* how many sprites go to the hardware */

typedef struct {
    uint8_t slot;
    uint16_t tile;
} send_t;
BANK_ARRAY(send_t, sends, 128);

void sprites_reset(void)
{
    uint8_t n;

    memset(slot_picture, 0, 128);
    memset(slot_tile, 0xFF, 256);
    ZXN_WRITE_MMU2(PAGE_SLOTS);
    memset(slots->slot, NO_SLOT, sizeof slots->slot);
    picture = 1;
    for (n = 0; n < SPRITES; ++n)
        attributes[n * 5 + 3] = HIDDEN;
    used_before = SPRITES;
    sprites_used = 0;
}

void sprites_begin(void)
{
    if (!++picture) {
        memset(slot_picture, 0, 128);
        picture = 1;
    }
    next = attributes;
    sprites_used = 0;
    sprites_lost = 0;
    tiles_sent = 0;
}

/* A slot for the tile: its own, or one that this picture does not use. */
static uint8_t slot_get(uint16_t tile)
{
    uint8_t s = slots->slot[tile], n;

    if (s != NO_SLOT) {
        slot_picture[s] = picture;
        return s;
    }
    for (n = 128; n; --n) {
        rover = (rover + 1) & 127;
        if (slot_picture[rover] != picture) {
            s = rover;
            if (slot_tile[s] != 0xFFFF)
                slots->slot[slot_tile[s]] = NO_SLOT;
            slot_tile[s] = tile;
            slot_picture[s] = picture;
            slots->slot[tile] = s;
            sends[tiles_sent].slot = s;
            sends[tiles_sent].tile = tile;
            ++tiles_sent;
            return s;
        }
    }
    return NO_SLOT;
}

void sprite_image(const image_t *im, int16_t x, int16_t y, uint8_t palette)
{
    const uint8_t *has = im->has;
    uint8_t row, col, slot, bits = *has, left = 8;
    uint8_t across = (im->w + 15) >> 4;
    uint16_t tile = im->tile;
    int16_t sx;

    for (row = (im->h + 15) >> 4; row; --row, y += 16) {
        sx = x + 32;
        for (col = across; col; --col, sx += 16) {
            if (!left) {
                bits = *++has;
                left = 8;
            }
            --left;
            if (bits & 1) {
                if (y > -16 && y < 192 && sx > 16 && sx < 224) {
                    if (sprites_used == SPRITES)
                        ++sprites_lost;
                    else {
                        slot = slot_get(tile);
                        if (slot == NO_SLOT)
                            ++sprites_lost;
                        else {
                            *next++ = (uint8_t)sx;
                            *next++ = (uint8_t)(y + 32);
                            *next++ = palette;
                            *next++ = 0xC0 | slot >> 1;
                            *next++ = 0x80 | (slot & 1 ? 0x40 : 0);
                            ++sprites_used;
                        }
                    }
                }
                ++tile;
            }
            bits >>= 1;
        }
    }
}

void sprites_end(void)
{
    uint8_t n;

    for (n = sprites_used; n < used_before; ++n) {
        next[3] = HIDDEN;
        next += 5;
    }
    changed = used_before > sprites_used ? used_before : sprites_used;
    used_before = sprites_used;
}

/* n bytes to a port, by DMA. */
static void port_send(const void *from, uint16_t n, uint8_t port) __naked __z88dk_callee __preserves_regs(iyl,iyh)
{
    (void)from;
    (void)n;
    (void)port;
__asm
    pop hl                      ; the return address
    pop de                      ; from
    pop bc                      ; n
    dec sp
    pop af                      ; a = port
    push hl
    ld hl,port_program
    ld (port_from),de
    ld (port_length),bc
    ld (port_port),a
    ld bc,port_program_end - port_program
    ld b,c
    ld c,0x6b
    otir
    ret
port_program:
    defb 0x83                   ; stop
    defb 0x7d                   ; port A to port B, with an address and a length
port_from:
    defw 0
port_length:
    defw 0
    defb 0x54, 0x02             ; A is memory and goes up, 2 T a byte
    defb 0x68, 0x02             ; B is a port and stays
    defb 0xad                   ; continuous, with the address of B
port_port:
    defw 0
    defb 0x82, 0xcf, 0x87       ; load, go
port_program_end:
__endasm;
}

void sprites_send(void)
{
    const send_t *s = sends;
    uint8_t n;

    for (n = tiles_sent; n; --n, ++s) {
        ZXN_WRITE_MMU2(PAGE_TILES + (uint8_t)(s->tile >> 6));
        IO_303B = s->slot >> 1 | (s->slot & 1 ? 0x80 : 0);
        port_send((const uint8_t *)WIN_A + ((s->tile & 63) << 7), 128, 0x5B);
    }
    IO_303B = 0;
    if (changed)
        port_send(attributes, (uint16_t)changed * 5, 0x57);
}
