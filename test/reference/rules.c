/* Runs src/rules on the computer with the disks and the same keys as original_z80.c, and
 * writes the same lines: rules SIDE_A SIDE_B KEYS PASSES STAGE [RECORD] */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define RULES_HOST
#include "../../src/rules/state.c"
#include "../../src/rules/rules.c"
uint8_t host_ram[65536];
static uint8_t disk[2][64][16][512];
static void load(int side, const char *name)
{
    static uint8_t im[400000]; FILE *f = fopen(name, "rb"); int t, s, at = 256, n, d;
    if (!f) { perror(name); exit(2); }
    fread(im, 1, sizeof im, f); fclose(f);
    for (t = 0; t < im[48]; t++) {
        if (!im[52 + t]) continue;
        for (d = at + 256, s = 0; s < im[at + 21]; s++) { uint8_t *e = im + at + 24 + 8 * s; n = e[6] + 256 * e[7]; memcpy(disk[side][e[0]][e[2] & 15], im + d, 512); d += n; }
        at += im[52 + t] * 256;
    }
}
static void stage_load(void)
{
    const uint8_t *r = stage_record(W.stage); static uint8_t b[16384]; int t = r[10], s = 1, n = 9 * r[11] + 9, i;
    for (i = 0; i < n; i++) { memcpy(b + 512 * i, disk[1][t][s], 512); if (++s > 9) { s = 1; t++; } }
    memcpy(host_ram + STAGE_FIRST, b, 0x18CC);
    rules_loaded();
}
int main(int c, char **v)
{
    static struct { int pass, keys; } plan[4096]; int plans = 0, now = 0, keys = 0, pass, a, passes = atoi(v[4]); char k[32]; FILE *f;
    load(0, v[1]); load(1, v[2]);
    f = fopen(v[3], "r");
    while (fscanf(f, "%d %31s", &plan[plans].pass, k) == 2) { char *q; int b = 0; for (q = k; *q; q++) { const char *w = strchr("rlduf", *q); if (w) b |= 1 << (w - "rlduf"); } plan[plans++].keys = b; }
    fclose(f);
    { static uint8_t cat[38912]; int e, b, j, n = 0;
      for (e = 0; e < 64; e++) { uint8_t *x = disk[0][1][1 + e / 16] + e % 16 * 32; if (x[0] < 16 && !memcmp(x + 1, "CODE    ", 8)) for (b = 16; b < 32; b++) if (x[b]) for (j = 0; j < 2; j++, n += 512) memcpy(cat + n, disk[0][(9 + x[b] * 2 + j) / 9][(x[b] * 2 + j) % 9 + 1], 512); }
      memcpy(host_ram + 0x6A00, cat + 128, 37824); }
    rules_start((uint8_t)atoi(v[5]));
    if (c > 6) { W.chosen = 0; W.stage = (uint8_t)atoi(v[6]); stage_begin(); }
    stage_load();
    for (pass = 0; pass < passes && !W.over; pass++) {
        if (getenv("LIVES")) W.lives = 50;
        while (now < plans && plan[now].pass <= pass) keys = plan[now++].keys;
        printf("%d stage %d state %d.%d col %d row %d horizon %d lives %d score ", pass, W.stage, W.state, W.phase, W.column, W.row, W.horizon, W.lives);
        for (a = 0; a < 8; a++) printf("%d", W.score[a]);
        printf(" script %04X wait %d hits %d shots %d", W.script, W.wait, W.shot_down, W.shots);
        for (a = 0; a < 32; a++) { thing_t *t = things + a; if (t->live) printf(" | %d x%d y%d z%d l%04X e%d n%d s%d,%d", a, t->x, t->y, t->z, t->sizes, t->burst, t->hits, t->left, t->bottom); }
        printf("\n");
        rules_pass((uint8_t)keys);
        if (W.load) stage_load();
    }
    return 0;
}
