#ifndef RULES_H
#define RULES_H

/* The rules of the game: what docs/map.md describes, one call for each pass. They change
 * the state below and draw nothing. They read the loaded original through two windows. */
#include <stdint.h>

#define STAGE_FIRST 0x8565u             /* the original's address of the stage data */

#ifdef RULES_HOST                       /* the test on a computer */
extern uint8_t host_ram[65536];
#define ORIG_STAGE(a) (host_ram + (a))
#define TAB_STAGES  (host_ram + 0xAEDD)
#define TAB_CHOICES (host_ram + 0xA621)
#define TAB_COLUMNS (host_ram + 0xB214)
#define TAB_HEIGHTS (host_ram + 0xB240)
#define TAB_POSES   (host_ram + 0xB5D9)
#define TAB_RIDES   (host_ram + 0xB5EF)
#define TAB_NEAR    (host_ram + 0xEF00)
#else
#include "game/windows.h"
#endif
#define WORD_AT(p) ((uint16_t)((p)[0] | (uint16_t)(p)[1] << 8))

/* The tables of the original's program that the rules read: TAB_STAGES (the records of
 * the stages), TAB_CHOICES (the 12 that the player can choose), TAB_COLUMNS (x of each
 * column, words), TAB_HEIGHTS (y of each row), TAB_POSES and TAB_RIDES (the pose of each
 * row, in the air and on the board), TAB_NEAR (the perspective). */

#define SCENERY       0                 /* the first thing of each class, and how many */
#define SCENERY_COUNT 10
#define ENEMIES       10
#define ENEMY_COUNT   11
#define SHOTS         21
#define SHOT_COUNT    5
#define BULLETS       26                /* what the enemies fire */
#define BULLET_COUNT  6
#define THING_COUNT   32

typedef struct {
    uint8_t live;                       /* 0, LIVE_SCENERY, LIVE_ENEMY or LIVE_SHOT */
    uint8_t left, bottom;               /* where it is on the screen: 32 is the window's edge */
    uint16_t picture;                   /* the original's address of its picture */
    uint8_t width;                      /* the code of its width */
    uint8_t height;
    uint16_t x;                         /* 0 to 0x7FF, 0x400 is ahead */
    uint8_t y, z;
    uint8_t flags;
    uint16_t sizes;                     /* its list of sizes */
    uint16_t path;                      /* an enemy's; a bullet's dx (low) and dy (high) */
    uint8_t repeat;                     /* an enemy's; a bullet's dz */
    uint8_t burst;                      /* the picture of the explosion, 0: none. A bullet's directions */
    uint8_t flash;                      /* a bullet's remainder for x */
    uint8_t hits;                       /* a bullet's remainder for y */
    uint8_t shown;                      /* in this pass it has a place in the picture */
    uint8_t size;                       /* the entry of its list of sizes, 0 the farthest */
    int16_t middle, foot;               /* its place on the picture, also when that is
                                           outside the window: column 128 is ahead */
    uint8_t type;                       /* the number of its type, for the pictures */
} thing_t;

#define LIVE_SCENERY 1
#define LIVE_ENEMY   0x80
#define LIVE_SHOT    0x81

#define FLAG_SOLID  0x80                /* a shot stops at it. For enemies: it can be hurt */
#define FLAG_FALLS  0x40
#define FLAG_TRIPS  0x20
#define FLAG_FLASH  0x10
#define FLAG_STILL  0x08
#define FLAG_GHOST  0x04                /* the player goes through it */
#define FLAG_WIDE   0x01

/* What the player does, and the control that he has. */
enum { FLYING, RIDING, HURT, TRIPPED, BLINKING, STARTING };
enum { CONTROL_ALL, CONTROL_SIDES, CONTROL_NONE = 3 };

#define KEY_RIGHT 1
#define KEY_LEFT  2
#define KEY_DOWN  4
#define KEY_UP    8
#define KEY_FIRE  16

/* Sounds that a pass asks for: bits of `noises`. */
#define NOISE_SHOT   1
#define NOISE_BOUNCE 2
#define NOISE_HIT    4

#define POSE_NONE 255

typedef struct {
    uint8_t stage;                      /* the record in the stage table */
    uint8_t number;                     /* 1 to 12, 13 the last round, 0 a bonus stage */
    uint8_t boss;                       /* its boss routine */
    uint8_t chosen, choice;             /* where the play goes on after the chosen stage */
    uint8_t over;                       /* 1: the last round is won, 2: no lives are left */
    uint8_t load;                       /* the stage has to be loaded after this pass */
    uint8_t new_look;                   /* the colours and the horizon change in this pass */
    uint8_t between;                    /* the script is that of the stage before */
    uint8_t change;                     /* counts down between two stages */
    uint8_t banner;                     /* passes that the name of the stage stays */
    uint16_t script;                    /* the next byte of the script */
    uint8_t wait;
    uint8_t boss_here, script_done;
    uint16_t boss_list;
    uint8_t boss_step;
    uint8_t group;                      /* one hit destroys all */
    uint8_t shot_down;                  /* what was destroyed since the count began */
    uint8_t struck, laps;               /* for the paths that ask if the boss was hit */
    uint8_t enemies, shots, bullets;    /* how many there are */
    uint8_t state, phase, control;      /* the player's */
    uint8_t column, row;
    uint8_t pose, pose_row;             /* his picture in this pass, and the row it is drawn at */
    uint8_t board, board_row;           /* on the board: 1, and its row */
    uint8_t stride, rest, trip, blink;
    uint8_t cooldown;
    uint8_t horizon;                    /* its row on the screen, 120 to 152 */
    uint8_t eye;                        /* 64 at the top, 32 on the ground */
    int8_t drift;                       /* what the scenery moves to the side each pass */
    uint8_t turn;                       /* 0 to 7: how far the stripes are to the side */
    uint8_t bands;                      /* 0 to 7: how far the bands have come */
    uint8_t speed;                      /* what the bands move by */
    int8_t scroll;                      /* the horizon moved by a pixel: 1 right, -1 left */
    uint8_t lives;
    uint8_t score[8];
    uint8_t alarm;                      /* a boss was hit: the border */
    uint8_t noises;
    uint8_t boss_came;
} world_t;

extern world_t world;
extern thing_t things[THING_COUNT];

/* The things of the picture, the farthest first. */
extern uint8_t shown_order[THING_COUNT];
extern uint8_t shown_count;

/* A new game. `first` is 0 to 11, the stage that the player chose. Then the caller loads
 * the data of world.stage and calls rules_loaded. */
void rules_start(uint8_t first);
void rules_loaded(void);

/* One pass, with the keys that are down. After it, when world.load is set, the caller
 * loads the stage and calls rules_loaded. */
void rules_pass(uint8_t keys);

/* The record of a stage in the original. */
const uint8_t *stage_record(uint8_t stage);

#endif
