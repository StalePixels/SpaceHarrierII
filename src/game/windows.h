#ifndef WINDOWS_H
#define WINDOWS_H

/* The memory of the game. Every page above 23 that is not SPO/OGE's is here. */
#include <stdint.h>

/* 24, 25     bank front
 * 26, 27     the original's sound driver: its tunes and tables
 * 32 to 37   the second Layer 2 picture
 * 38, 39     bank view: the picture
 * 44, 45     bank setup: what is made before the play
 * 46, 47     bank rules
 * 48 and up  below. The game needs 2 MB.
 *            gfx/pictures.json has 48 to 59 (tools/map/tables.py) */
#define BANK_FRONT    12
#define BANK_VIEW     19
#define BANK_SETUP    22
#define BANK_RULES    23
#define PAGE_CODE     48                /* the original's program, 5 pages from 0x6A00 */
#define PAGE_STAGE    53                /* the stage that is played, from 0x8565 */
#define PAGE_WORK     54                /* 6 pages: pictures before they are tiles */
#define PAGE_GROUND   60                /* 4 pages: 64 rows of 256 pixels, and with the other colour first */
#define PAGE_HORIZON  64                /* 8 rows of 384 pixels, 512 apart */
#define PAGE_IMAGES   65                /* image_t */
#define PAGE_SLOTS    66                /* slots_t */
#define PAGE_TILES    96                /* 128 bytes each, 64 in a page, to page 159 */
#define TILES_MOST    4096
#define L2_FRONT      9                 /* 16K banks of the two pictures */
#define L2_BACK       16

/* Two windows, for main memory and every bank. File calls need both as they were. */
#define WIN_A         0x4000            /* MMU2 */
#define WIN_B         0x6000            /* MMU3 */
#define PAGE_SYSTEM   10                /* what file calls need in MMU2; MMU3 has the next one */

/* An address of the stage's data, with PAGE_STAGE at WIN_A. */
#define ORIG_STAGE(a) ((const uint8_t *)(WIN_A - 0x8565u + (a)))

/* Tables of the original's program, copied to main memory at the start. */
extern uint8_t tab_stages[27 * 12];
extern uint8_t tab_choices[12];
extern uint8_t tab_columns[44];
extern uint8_t tab_heights[21];
extern uint8_t tab_poses[20];
extern uint8_t tab_rides[20];
extern uint8_t tab_near[256];            /* 128 depths, and what follows: a depth can wrap round */
extern uint8_t tab_bands[64];           /* bit n: the colours of a row change places at step n */
#define TAB_STAGES  tab_stages
#define TAB_CHOICES tab_choices
#define TAB_COLUMNS tab_columns
#define TAB_HEIGHTS tab_heights
#define TAB_POSES   tab_poses
#define TAB_RIDES   tab_rides
#define TAB_NEAR    tab_near

#endif
