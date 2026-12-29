#ifndef VIEW_H
#define VIEW_H

/* Inside bank view. */
#include <stdint.h>
#include "game/game.h"

void sprites_reset(void);
void sprites_begin(void);               /* with PAGE_SLOTS at WIN_A and PAGE_IMAGES at WIN_B */
void sprite_image(const image_t *im, int16_t x, int16_t y, uint8_t palette);
void sprites_end(void);
void sprites_send(void);                /* the tiles and the attributes to the hardware */

extern uint8_t sprites_used, sprites_lost, tiles_sent;

void hud_start(void);
void hud_pass(void);

#endif
