#ifndef GAME_H
#define GAME_H

#include <stdint.h>
#include "game/windows.h"
#include "rules/rules.h"
#include "things/objects.h"

/* --- the pictures of things ------------------------------------------------
 *
 * An image is a picture as sprite tiles, 4 bits a pixel. PAGE_IMAGES has the records. The
 * tiles of an image are one after the other, by rows, and a tile with nothing in it is
 * left out: `has` has a bit for each place, the lowest of its first byte first.
 *
 * Images are 21 poses, 3 boards, and three for each picture of a thing: the picture, and
 * two sizes between the next smaller one and it. */
typedef struct {
    uint8_t w, h;                       /* pixels */
    uint16_t tile;                      /* the first */
    uint8_t has[4];
} image_t;

#define IMAGE_POSES   0
#define IMAGE_BOARDS  21
#define IMAGE_THINGS  24
#define IMAGES        (IMAGE_THINGS + 3 * THING_IMAGES)
#define NO_SLOT       0xFF
typedef char images_fit[sizeof(image_t) * IMAGES <= 8192 ? 1 : -1];
#define images ((image_t *)WIN_B)       /* with PAGE_IMAGES there */

/* PAGE_SLOTS: where each tile is in the pattern memory, or NO_SLOT, and the image of each
 * type of this stage at each second depth. */
#define DEPTHS 64
typedef struct {
    uint8_t slot[TILES_MOST];
    uint16_t image[16][DEPTHS];
} slots_t;
#define slots ((slots_t *)WIN_A)        /* with PAGE_SLOTS there */

/* --- main memory ----------------------------------------------------------- */

extern volatile uint8_t ticks;          /* frames */
extern uint8_t view_part;               /* how far the picture is from the last pass to this, 0 to 255 */
extern uint8_t back;                    /* the 16K bank of the picture that is not on the screen */
extern uint8_t last_error;
extern uint8_t sprites_shown, sprites_missed, tiles_shown;     /* of the last picture, for the tests */
extern uint8_t best_score[8];

/* Copies from the original's program. Changes and puts back both windows. */
void orig_copy(uint8_t *to, uint16_t from, uint16_t length);
extern uint16_t tiles_made;
extern uint16_t picture_group;          /* setup_images: the first picture, and how many */
extern uint8_t picture_count;

extern uint8_t type_palette[16];        /* of each type of this stage, times 16 */

void game_run(void);

/* --- bank rules ------------------------------------------------------------
 *
 * With PAGE_STAGE at WIN_A. */

void *rules_far_start(uint8_t first);
void *rules_far_loaded(void);
void *rules_far_pass(uint8_t keys);

/* --- bank setup ------------------------------------------------------------ */

void *setup_tables(void);               /* the tables above */
void *setup_ground(void);               /* PAGE_GROUND */
void *setup_images_clear(void);
void *setup_images(uint8_t group);      /* the pictures of a group in PAGE_WORK to tiles */
void *setup_font(void);                 /* the tilemap */
void *setup_look(void);                 /* the colours and the horizon of world.stage */
void *setup_types(void);                /* the images and palettes of world.stage's types */
void *setup_panel(void);                /* the panel, in both pictures */

/* --- bank view ------------------------------------------------------------- */

void *view_start(void);                 /* before the first picture of a stage */
void *view_scene(void);                 /* the same with no text, for the front */
void *view_pass(void);                  /* after each pass of the rules */
void *view_draw(void);                  /* the picture at view_part, on `back` */
void *view_send(void);                  /* its sprites, while the beam is below the window */

/* Layer 2 colours that are the program's. */
#define INK_SKY       240
#define INK_GROUND    241               /* and the next one */
#define INK_SHADE     243

#endif
