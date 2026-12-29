/* The rules. The order of the work in a pass is the original's, because collisions use
 * the places that the pass before left. */
#include <string.h>
#include "rules/rules.h"
#include "game/bank.h"

/* Which thing is at each depth: a thing goes to the first free place from its z on, and
 * places from 128 are not cleared. A thing with no place below 128 is not on the picture. */
BANK_ARRAY(uint8_t, depths, 256);

#define W world
#define NEAR(z) (TAB_NEAR[z])
#define TYPE(n) (ORIG_STAGE(STAGE_FIRST + 8 + ((uint16_t)(n) << 2)))

const uint8_t *stage_record(uint8_t stage)
{
    return TAB_STAGES + (uint16_t)stage * 12;
}

/* ---- score ---- */

static void score_add(uint8_t place, uint8_t digit, uint8_t place2, uint8_t digit2)
{
    uint8_t million = W.score[1], i;

    W.score[place] += digit;
    W.score[place2] += digit2;
    for (i = 7; i; --i)
        if (W.score[i] >= 10) {
            W.score[i] -= 10;
            ++W.score[i - 1];
        }
    if (W.score[0] >= 10)
        W.score[0] -= 10;
    if (W.score[1] != million && W.lives < 99)
        ++W.lives;
}

/* ---- stages ---- */

static void stage_begin(void)
{
    const uint8_t *r = stage_record(W.stage);
    uint8_t i;

    W.shot_down = 0;
    W.number = r[0];
    W.boss = r[1];
    for (i = 0; i < THING_COUNT; ++i) {
        things[i].live = 0;
        things[i].hits = 0;
        things[i].burst = 0;
    }
    W.shots = 0;
    W.enemies = 0;
}

static void stage_next(void)
{
    W.between = 1;
    W.script_done = 0;
    if (W.chosen) {
        if (++W.choice != 12) {
            W.stage = TAB_CHOICES[W.choice];
            stage_begin();
            return;
        }
        W.choice = 0;
        W.chosen = 0;
        W.stage = 0;
    }
    if (++W.stage == 27) {
        W.over = 1;
        return;
    }
    stage_begin();
}

static void stage_won(void)
{
    stage_next();
    W.change = 16;
    W.enemies = 0;
    W.boss_here = 0;
}

void rules_loaded(void)
{
    thing_t *t = things + SHOTS;
    uint8_t n = SHOT_COUNT + BULLET_COUNT;

    /* what still flies takes its sizes from the new stage. In the original it keeps an
     * address in the old one, and that can stop the program */
    do {
        if (t->live)
            t->sizes = WORD_AT(TYPE(t->type));
        ++t;
    } while (--n);
    W.script = WORD_AT(ORIG_STAGE(STAGE_FIRST));
    W.load = 0;
    W.between = 0;
}

/* ---- things ---- */

static void spawn_place(thing_t *t, uint8_t spawn)
{
    const uint8_t *s = ORIG_STAGE(WORD_AT(ORIG_STAGE(STAGE_FIRST + 2))) + ((uint16_t)spawn << 3);

    t->x = WORD_AT(s);
    t->y = s[2];
    t->z = s[3];
    t->path = WORD_AT(s + 4);
    t->repeat = 0;
}

static void type_set(thing_t *t, uint8_t type)
{
    const uint8_t *k = TYPE(type);

    t->sizes = WORD_AT(k);
    t->flags = k[2];
    t->type = type;
    t->burst = 0;
}

static void enemy_new(uint8_t type, uint8_t spawn)
{
    thing_t *t = things + ENEMIES;
    uint8_t n;

    if (W.enemies >= ENEMY_COUNT)
        return;
    for (n = ENEMY_COUNT; t->live; ++t)
        if (!--n)
            return;
    type_set(t, type);
    t->live = LIVE_ENEMY;
    spawn_place(t, spawn);
    t->hits = ORIG_STAGE(WORD_AT(ORIG_STAGE(STAGE_FIRST + 2)))[((uint16_t)spawn << 3) + 6];
    ++W.enemies;
}

static void scenery_new(uint8_t type, uint8_t place)
{
    thing_t *t = things + SCENERY;
    uint8_t n;

    for (n = SCENERY_COUNT; t->live; ++t)
        if (!--n)
            return;
    type_set(t, type);
    t->live = LIVE_SCENERY;
    t->x = 0x200 + ((uint16_t)place << 2);
    t->y = 0;
    t->z = 0x7F;
    t->hits = 1;
}

/* A picture of the explosion. 0 when it is over. */
static uint8_t burst_step(thing_t *t)
{
    if (++t->burst == 16)
        return 0;
    t->type = t->burst & 2 ? 2 : 1;
    t->sizes = WORD_AT(TYPE(t->type));
    return 1;
}

static void player_hurt(void)
{
    W.state = HURT;
    W.phase = 0;
    W.speed = 0;
    W.drift = 0;
}

/* Is the thing's middle within half its width of the player's? */
static uint8_t meets_column(thing_t *t)
{
    uint8_t w = (uint8_t)((t->width + 1) << 3);
    uint8_t a = (uint8_t)((W.column << 3) + 32 - (w >> 1));

    if (a >= t->left)
        return 0;
    a += w;
    return a >= t->left;
}

static void enemy_meets_player(thing_t *t)
{
    uint8_t top;

    if (t->z >= 8 || W.state != FLYING || !meets_column(t))
        return;
    top = (uint8_t)(W.row << 3);
    if (top >= t->bottom || (uint8_t)(top + t->height + 40) < t->bottom)
        return;
    player_hurt();
}

static void scenery_meets_player(thing_t *t)
{
    uint8_t top;

    if (t->z >= 8 || W.state != FLYING || !meets_column(t))
        return;
    top = (uint8_t)(W.row << 3);
    if (t->bottom < top || (uint8_t)(t->bottom - t->height - 40) >= top)
        return;
    if (W.row == 19 && (t->flags & FLAG_TRIPS)) {
        W.state = TRIPPED;
        W.phase = 0;
        return;
    }
    player_hurt();
}

static void scenery_pass(void)
{
    thing_t *t = things + SCENERY;
    uint8_t n = SCENERY_COUNT;

    do {
        if (t->live) {
            if (t->z < 4) {
                t->z -= 4;
                t->live = 0;
            } else {
                t->z -= 4;
                if (t->burst) {
                    if (!burst_step(t))
                        t->live = 0;
                } else
                    scenery_meets_player(t);
            }
        }
        ++t;
    } while (--n);
}

/* ---- what the enemies fire ---- */

/* How far a bullet goes in a pass along one side, in four steps of its line. */
static uint8_t line_move(uint8_t side, uint8_t depth, uint8_t *rest, uint8_t steep)
{
    uint8_t a = *rest, go = 0, n = 4;

    if (steep) {
        if (!depth)
            return 0;                   /* the original stops for ever here */
        do {
            do {
                ++go;
                if (a < depth) {
                    a -= depth;
                    break;
                }
                a -= depth;
            } while (1);
            a += side;
        } while (--n);
    } else {
        do {
            if (a < side) {
                a += depth;
                ++go;
            }
            a -= side;
        } while (--n);
    }
    *rest = a;
    return go;
}

#define DIR_LEFT  0x80
#define DIR_DOWN  0x40
#define DIR_XFLAT 0x20
#define DIR_YFLAT 0x10

static void bullet_new(thing_t *from, uint8_t low)
{
    thing_t *t = things + BULLETS;
    uint8_t n, dx, dy, y, to;
    uint16_t x;

    if (W.bullets >= BULLET_COUNT)
        return;
    for (n = BULLET_COUNT; t->live; ++t)
        if (!--n)
            return;
    t->burst &= 0x0F;
    x = WORD_AT(TAB_COLUMNS + (W.column << 1));
    if (x >= from->x)
        dx = (uint8_t)(x - from->x);
    else {
        dx = (uint8_t)~(uint8_t)(x - from->x);
        t->burst |= DIR_LEFT;
    }
    to = TAB_HEIGHTS[W.row];
    y = low ? 0 : from->y;
    if (y >= to) {
        dy = y - to;
        t->burst |= DIR_DOWN;
    } else
        dy = (uint8_t)~(uint8_t)(y - to);
    t->path = dx | (uint16_t)dy << 8;
    t->repeat = from->z;
    if (from->z >= dx) {
        t->burst |= DIR_XFLAT;
        t->flash = from->z;
    } else
        t->flash = dx;
    if (from->z >= dy) {
        t->burst |= DIR_YFLAT;
        t->hits = from->z;
    } else
        t->hits = dy;
    ++W.bullets;
    t->x = from->x;
    t->y = y;
    t->z = from->z;
    t->live = from->live;
    t->type = low ? 4 : 3;
    t->sizes = WORD_AT(TYPE(t->type));
}

static void bullets_pass(void)
{
    thing_t *t = things + BULLETS;
    uint8_t n = BULLET_COUNT, go;

    do {
        if (t->live) {
            if (t->z < 4) {
                t->z -= 4;
                t->live = 0;
                --W.bullets;
            } else {
                t->z -= 4;
                go = line_move((uint8_t)t->path, t->repeat, &t->flash, !(t->burst & DIR_XFLAT));
                if (t->burst & DIR_LEFT)
                    t->x -= go;
                else
                    t->x += go;
                go = line_move((uint8_t)(t->path >> 8), t->repeat, &t->hits, !(t->burst & DIR_YFLAT));
                if (t->burst & DIR_DOWN)
                    t->y -= go;
                else
                    t->y += go;
                enemy_meets_player(t);
            }
        }
        ++t;
    } while (--n);
}

/* ---- enemies ---- */

static void enemy_step(thing_t *t, uint8_t step)
{
    const uint8_t *s = ORIG_STAGE(WORD_AT(ORIG_STAGE(STAGE_FIRST + 4))) + ((uint16_t)step << 2);

    t->x = (t->x + WORD_AT(s)) & 0x7FF;
    t->y += s[2];
    t->z += s[3];
}

static void enemy_path(thing_t *t)
{
    const uint8_t *p;
    uint8_t c;

    for (;;) {
        p = ORIG_STAGE(t->path);
        c = *p;
        if (c < 0xF3) {
            t->repeat = p[1];
            enemy_step(t, c);
            return;
        }
        ++t->path;
        if (c >= 0xFA) {
            if (c == 0xFF) {
                --t->path;
                t->live = 0;
                --W.enemies;
                return;
            }
            if (c >= 0xFD)
                bullet_new(t, c == 0xFE);
            else {
                t->flash = c & 1 ? 31 : 15;
                t->flags |= FLAG_FLASH;
            }
        } else if (c == 0xF3)
            t->flags &= ~FLAG_GHOST;
        else if (c == 0xF4)
            t->flags |= FLAG_GHOST;
        else if (c == 0xF5)
            t->path = WORD_AT(p + 1);
        else if (c == 0xF6)
            t->hits = 3;
        else if (c == 0xF7)
            t->flags &= ~FLAG_SOLID;
        else if (c == 0xF8)
            t->flags |= FLAG_SOLID;
        else if (W.struck) {            /* 0xF9 */
            W.struck = 0xFF;
            t->path += 2;
        } else
            t->path = WORD_AT(p + 1);
    }
}

static void enemies_pass(void)
{
    thing_t *t = things + ENEMIES;
    uint8_t n = ENEMY_COUNT;

    do {
        if (!t->live || t->burst == 16)
            ;
        else if (t->burst) {
            if (!burst_step(t)) {
                t->live = 0;
                --W.enemies;
            } else if (t->flags & FLAG_FALLS) {
                t->y = t->y < 8 ? 0 : t->y - 8;
                t->z -= 4;
                if (t->z >= 252) {
                    t->live = 0;
                    --W.enemies;
                }
            }
        } else {
            if (!(t->flags & FLAG_STILL)) {
                if (t->repeat) {
                    --t->repeat;
                    enemy_step(t, *ORIG_STAGE(t->path));
                } else {
                    t->path += 2;
                    enemy_path(t);
                }
            }
            if (!(t->flags & FLAG_GHOST))
                enemy_meets_player(t);
        }
        ++t;
    } while (--n);
    if (W.struck == 0xFF) {
        W.struck = 0;
        ++W.laps;
    }
}

/* ---- bosses ---- */

/* Puts the first `n` enemies at the spawns of the boss's list, and shows the first. */
static void boss_again(uint8_t n)
{
    const uint8_t *l = ORIG_STAGE(W.boss_list) + 1;
    thing_t *t = things + ENEMIES;

    do {
        spawn_place(t++, *l);
        l += 2;
    } while (--n);
    things[ENEMIES].live = LIVE_ENEMY;
}

static void burst_from(uint8_t first, uint8_t n)
{
    thing_t *t = things + ENEMIES + first;

    do
        t++->burst = 1;
    while (--n);
}

static void boss_begin(void)
{
    W.boss_came = 1;
    switch (W.boss) {
    case 1: W.shot_down = 0; W.group = 0; break;
    case 2: W.shot_down = 0; W.boss_step = 0; break;
    case 4: case 8: W.shot_down = 0; break;
    case 3: case 7: case 9: case 12: break;
    default: W.struck = 0; W.shot_down = 0;
    }
}

static void boss_two(thing_t *t)
{
    switch (W.boss_step) {
    case 0:
        if (!t->live)
            boss_again(9);
        else if (W.shot_down == 8) {
            W.boss_step = 1;
            t->hits = 20;
            t->flags |= FLAG_SOLID | FLAG_STILL;
        }
        break;
    case 1:
        t->z -= 4;
        if (t->z < 8) {
            t->z = 7;
            W.boss_step = 2;
            t->flags &= ~FLAG_STILL;
            spawn_place(t, W.number == 13 ? 9 : 20);
        }
        break;
    case 2:
        if (!t->live) {
            W.boss_step = 3;
            stage_won();
        }
    }
}

static void boss_pass(void)
{
    thing_t *t = things + ENEMIES;

    switch (W.boss) {
    case 1:
        if (!t->live)
            boss_again(4);
        else if (W.shot_down == 3) {
            if (!t->burst)
                t->burst = 1;
            else if (t->burst == 15) {
                t->live = 0;
                stage_won();
            }
        }
        break;
    case 2: boss_two(t); break;
    case 3: case 7: case 12:
        if (t->burst) {
            if (t->burst == 2)
                burst_from(1, 5);
            else if (!t[1].live)
                stage_won();
        } else if (!t->live)
            boss_again(6);
        break;
    case 4: case 8:
        if (!(t->live | t[1].live | t[2].live | t[3].live | t[4].live))
            stage_won();
        break;
    case 6:
        if (t->live) {
            if (W.laps != 3)
                break;
            W.laps = 4;
        }
        stage_won();
        break;
    case 10:
        if (W.shot_down == 1 && !t->live) {
            W.shot_down = 2;
            stage_won();
        }
        break;
    case 11:
        if (t->burst == 2)
            burst_from(1, 3);
        else if (t->burst == 15 && !W.change)
            stage_won();
        break;
    default:                            /* 5, 9, 13 */
        if (!t->live && !W.change)
            stage_won();
    }
}

/* ---- the script ---- */

/* Between two stages the original reads on after the end of its script, in other data.
 * The waits that it finds there are the pause before the next stage. The things that it
 * finds have no type, so they are left out. */

static void script_pass(void)
{
    const uint8_t *p;
    uint8_t c;

    if (W.boss_here) {
        boss_pass();
        return;
    }
    if (!W.number && W.script_done)
        return;
    if (W.wait--)
        return;
    for (;;) {
        p = ORIG_STAGE(W.script);
        c = *p;
        ++W.script;
        if (c < 0x80) {
            W.wait = c;
            return;
        }
        if (c >= 0xE0) {
            W.wait = 1;
            c &= 0x1F;
            if (c == 3) {
                W.group = 1;
                W.shot_down = 0;
                continue;
            }
            if (c == 0x1E) {
                W.script_done = 1;
                return;
            }
            W.boss_list = WORD_AT(p + 1);
            W.boss_here = 1;
            boss_begin();
            return;
        }
        ++W.script;
        if (W.between)
            continue;
        if (c >= 0xC0)
            enemy_new(c & 0x1F, p[1]);
        else
            scenery_new(c & 0x3F, p[1]);
    }
}

/* ---- the player's shots ---- */

static void shot_new(void)
{
    thing_t *t = things + SHOTS;
    uint8_t n;

    if (W.cooldown || W.shots == SHOT_COUNT)
        return;
    for (n = SHOT_COUNT; t->live; ++t)
        if (!--n)
            return;
    t->live = LIVE_SHOT;                /* burst stays: a shot that left while it bounced leaves it */
    ++W.shots;
    t->x = WORD_AT(TAB_COLUMNS + (W.column << 1));
    t->y = TAB_HEIGHTS[W.row];
    t->z = 254;
    t->type = 0;
    t->sizes = WORD_AT(TYPE(0));
    W.cooldown = 3;
    W.noises |= NOISE_SHOT;
}

static void shots_pass(void)
{
    thing_t *t = things + SHOTS;
    uint8_t n = SHOT_COUNT, gone;

    do {
        if (t->live) {
            if (t->burst) {
                gone = !--t->burst;
                if (!gone) {
                    t->y += 16;
                    gone = t->y < 16;
                }
                if (!gone)
                    gone = !t->z--;
            } else {
                t->z += 8;
                gone = t->z >= 128;
            }
            if (gone) {
                t->live = 0;
                --W.shots;
            }
        }
        ++t;
    } while (--n);
}

static void shot_meets(thing_t *t, thing_t *s)
{
    uint8_t a, w;

    a = s->z - 4;
    if (a >= t->z || (uint8_t)(a + 8) < t->z || s->burst)
        return;
    w = (uint8_t)((t->width + s->width + 1) << 3);
    a = s->left - (w >> 1);
    if (a >= t->left || (uint8_t)(a + w) < t->left)
        return;
    if ((uint8_t)(t->bottom + s->height) < s->bottom || (uint8_t)(t->bottom - t->height) >= s->bottom)
        return;
    if (!(t->flags & FLAG_SOLID)) {
        s->burst = 15;
        W.noises |= NOISE_BOUNCE;
        return;
    }
    if (t->burst)
        return;
    --W.shots;
    s->live = 0;
    if (!--t->hits) {
        t->burst = 1;
        ++W.shot_down;
    } else {
        W.alarm = 7;
        W.struck = 7;
    }
    W.noises |= NOISE_HIT;
    score_add(5, 5, 4, 1);
}

static void hits_pass(void)
{
    thing_t *t = things, *s;
    uint8_t n, i, before = W.shot_down;

    for (n = 0; n < SCENERY_COUNT + ENEMY_COUNT; ++n, ++t) {
        if (n == ENEMIES && W.group)
            W.shot_down = before;
        if (t->live)
            for (i = SHOT_COUNT, s = things + SHOTS; i; --i, ++s)
                if (s->live)
                    shot_meets(t, s);
    }
}

/* ---- the place on the picture ---- */

static void place_things(void)
{
    thing_t *t = things;
    uint8_t n, z;

    for (n = 1; n <= THING_COUNT; ++n, ++t)
        if (t->live) {
            for (z = t->z; depths[z]; ++z)
                ;
            depths[z] = n;
        }
}

/* The picture for its distance. While it flashes, the frames of type 5's list instead. */
static void thing_size(thing_t *t)
{
    const uint8_t *s;
    uint8_t n, z;

    if (t->flags & FLAG_FLASH) {
        n = --t->flash & 15;
        if (n) {
            s = ORIG_STAGE(WORD_AT(TYPE(5))) + (n << 2);
            goto found;
        }
        t->flash = 0;
        t->flags &= ~FLAG_FLASH;
    }
    /* t->z in the condition is right too, but zsdcc then adds to its address in each turn */
    z = t->z;
    s = ORIG_STAGE(t->sizes);
    n = 0;
    while (z < *s) {
        s += 5;
        ++n;
    }
    t->size = n;
    ++s;
found:
    t->width = s[0];
    t->height = s[1];
    t->picture = WORD_AT(s + 2);
}

static void thing_place(thing_t *t)
{
    uint8_t p = NEAR(t->z), z = t->z, a, high, seen;
    uint16_t v;

    thing_size(t);
    a = 191 - p + (uint8_t)(((uint16_t)(uint8_t)(W.horizon - 120) * p) >> 6);
    t->bottom = a;
    if (t->live & 0x80)
        z >>= 2;
    v = (uint16_t)(uint8_t)(62 - NEAR(z)) * t->y;
    high = (uint8_t)(v >> 6);
    t->foot = (int16_t)a - high;
    /* the original leaves out what is not wholly in the window, and its place then stays
     * for the collisions. The picture has all of it */
    seen = a >= high;
    if (seen) {
        a -= high;
        t->bottom = a;
        seen = a >= t->height;
    }
    if (!(t->live & 0x80)) {
        if (seen)
            t->x = (t->x + W.drift) & 0x7FF;
    } else if (t->flags & FLAG_WIDE)
        z >>= 1;
    p = (uint8_t)(248 - (NEAR(z) << 2));
    if (t->x >= 0x400) {
        v = (uint16_t)((uint8_t)(t->x >> 8) - 4) * p + (((uint16_t)(uint8_t)t->x * p) >> 8);
        t->middle = 128 + (int16_t)v;
    } else {
        v = (uint16_t)(3 - (uint8_t)(t->x >> 8)) * p + (((uint16_t)(uint8_t)~(uint8_t)t->x * p) >> 8);
        t->middle = 127 - (int16_t)v;
    }
    t->shown = 1;
    if (!seen || v >= 128)
        return;
    a = (uint8_t)t->middle;
    high = (uint8_t)((t->width + 1) << 2);
    if (a >= high)
        t->left = a - high;
}

static void things_place(void)
{
    uint8_t n = 128, i;

    for (i = 0; i < THING_COUNT; ++i)
        things[i].shown = 0;
    shown_count = 0;
    place_things();
    do {
        --n;
        i = depths[n];
        if (i) {
            depths[n] = 0;
            if (things[i - 1].live) {
                thing_place(things + i - 1);
                shown_order[shown_count++] = i - 1;
            }
        }
    } while (n);
}

/* ---- the player ---- */

static void go_down(void)
{
    if (W.eye < 33)
        return;
    W.eye -= 2;
    W.horizon += 2;
    ++W.row;
}

static void go_up(void)
{
    if (W.eye >= 63)
        return;
    W.eye += 2;
    W.horizon -= 2;
    W.speed = 3;
    --W.row;
}

static void show(uint8_t pose)
{
    W.pose = pose;
    W.pose_row = W.row;
}

/* Flying, by the row, or running on the ground. */
static void show_free(void)
{
    if (W.row >= 19) {
        W.stride = (W.stride + 1) & 3;
        show(5 + W.stride);
    } else
        show(TAB_POSES[W.row]);
}

static void show_ride(uint8_t board_row)
{
    W.board = 1;
    W.board_row = board_row;
    show(TAB_RIDES[W.row]);
}

static void ride_pass(void)
{
    switch (W.phase) {
    case 1:
        W.control = CONTROL_SIDES;
        W.phase = 2;
        break;
    case 2:
        if (W.row == 19)
            W.phase = 3;
        else
            go_down();
        break;
    case 3:
        if (W.row == 15)
            W.phase = 4;
        else
            go_up();
        break;
    case 4:
        if (W.row != 18) {
            go_down();
            break;
        }
        W.phase = 0;
        W.control = CONTROL_ALL;
        /* fall through */
    default:
        show_ride(W.row + 4);
        return;
    }
    show_ride(22);
}

static void hurt_pass(void)
{
    static const uint8_t poses[5] = { 9, 10, 11, 12, 13 };
    uint8_t pose = poses[W.phase];

    switch (W.phase) {
    case 0:
        W.control = CONTROL_SIDES;
        W.phase = 1;
        break;
    case 1:
        W.phase = 2;
        break;
    case 2:
        if (W.row == 19) {
            W.phase = 3;
            W.rest = 6;
        } else
            go_down();
        break;
    case 3:
        if (W.rest)
            --W.rest;
        else {
            W.phase = 4;
            W.rest = 6;
        }
        break;
    default:
        if (W.rest)
            --W.rest;
        else {
            W.phase = 0;
            W.control = CONTROL_ALL;
            W.state = BLINKING;
        }
    }
    show(pose);
}

static void trip_pass(void)
{
    uint8_t pose = 18;

    switch (W.phase) {
    case 0:
        W.control = CONTROL_SIDES;
        W.phase = 1;
        W.row = 18;
        pose = 17;
        break;
    case 1:
        W.phase = 2;
        W.row = 17;
        break;
    case 2:
        pose = 19;
        if (++W.trip >= 5) {
            W.trip = 0;
            W.phase = 3;
            W.row = 18;
        }
        break;
    case 3:
        if (++W.trip >= 4) {
            W.trip = 0;
            W.phase = 4;
            W.row = 19;
        }
        break;
    default:
        pose = 17;
        if (++W.trip >= 4) {
            W.trip = 0;
            W.phase = 0;
            W.state = FLYING;
            W.control = CONTROL_ALL;
        }
    }
    show(pose);
}

static void player_pass(void)
{
    uint8_t row;

    W.pose = POSE_NONE;
    W.board = 0;
    switch (W.state) {
    case RIDING: ride_pass(); break;
    case HURT: hurt_pass(); break;
    case TRIPPED: trip_pass(); break;
    case BLINKING:
        if (W.blink == 48) {
            W.state = FLYING;
            W.phase = 0;
            W.blink = 0;
            show_free();
        } else if (W.blink++ & 2)
            show_free();
        break;
    case STARTING:
        if (!W.phase) {
            W.control = CONTROL_SIDES;
            show(20);
            break;
        }
        row = W.row;
        W.row = 15;
        show_free();
        W.row = row;
        go_down();
        if (W.row == 15) {
            W.state = BLINKING;
            W.control = CONTROL_ALL;
            W.phase = 0;
        }
        break;
    default: show_free();
    }
}

/* ---- a pass ---- */

static void change_pass(void)
{
    if (W.change == 7) {
        W.banner = 60;
        W.load = 1;
    } else if (W.change == 8) {
        W.new_look = 1;
        W.state = W.phase = W.stage == 4 || W.stage == 9;
    }
    --W.change;
}

static void controls_pass(uint8_t keys)
{
    if (W.control == CONTROL_ALL) {
        if (keys & KEY_UP)
            go_up();
        if (keys & KEY_DOWN)
            go_down();
    }
    if (W.control <= CONTROL_SIDES) {
        if ((keys & KEY_LEFT) && W.column != 1)
            --W.column;
        if ((keys & KEY_RIGHT) && W.column != 20)
            ++W.column;
        if (keys & KEY_FIRE)
            shot_new();
    }
}

static void bonus_pass(void)
{
    if (W.number || W.change || !W.script_done)
        return;
    if (!W.shot_down) {
        W.change = 16;
        stage_next();
        return;
    }
    --W.shot_down;
    score_add(3, 5, 4, 0);
}

/* A pass in which he was hit: the world stands still. */
static void hurt_world(void)
{
    things_place();
    player_pass();
    bonus_pass();
    if ((W.lives == 1 && W.phase == 4) || W.state == BLINKING) {
        if (!--W.lives)
            W.over = 2;
    }
}

void rules_pass(uint8_t keys)
{
    W.noises = 0;
    W.alarm = 0;
    W.new_look = 0;
    W.boss_came = 0;
    W.scroll = 0;
    if (W.state == HURT) {
        hurt_world();
        return;
    }
    if (W.cooldown)
        --W.cooldown;
    W.speed = 2;
    if (W.change)
        change_pass();
    else if (W.column < 7) {
        W.turn = (W.turn - 1) & 7;
        W.scroll = 1;
    } else if (W.column >= 15) {
        W.turn = (W.turn + 1) & 7;
        W.scroll = -1;
    }
    controls_pass(keys);
    W.bands = (W.bands - W.speed) & 7;
    W.drift = W.column < 7 ? 8 : W.column < 15 ? 0 : -8;
    enemies_pass();
    scenery_pass();
    script_pass();
    if (W.group && W.shot_down == 1) {
        burst_from(0, ENEMY_COUNT);
        W.group = 0;
    }
    shots_pass();
    bullets_pass();
    things_place();
    hits_pass();
    player_pass();
    bonus_pass();
    score_add(5, 3, 4, 0);
    if (W.banner)
        --W.banner;
}

void rules_start(uint8_t first)
{
    uint8_t i;

    memset(&world, 0, sizeof world);
    memset(things, 0, sizeof things);
    memset(depths, 0, 256);
    for (i = SHOTS; i < SHOTS + SHOT_COUNT; ++i)
        things[i].flags = FLAG_WIDE;
    W.choice = W.chosen = first;
    W.stage = TAB_CHOICES[first];
    W.horizon = 120;
    W.eye = 64;
    W.bands = 7;
    W.column = 11;
    W.row = 3;
    W.wait = 1;
    W.lives = 5;
    W.state = STARTING;
    W.phase = 1;
    W.control = CONTROL_NONE;
    W.banner = 60;
    W.speed = 2;
    stage_begin();
    things_place();
    player_pass();
}
