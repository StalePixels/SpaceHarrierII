/* The original on a small +3 of our own, for comparisons. It needs the two disk images.
 *
 *   original SIDE_A SIDE_B KEYS [FRAMES] [STAGE] [RECORD]
 *
 * KEYS is a file of lines "PASS KEYS": from that pass on, these are held. KEYS are the
 * letters l r u d f. Each pass of the main loop writes one line of state to stdout.
 * STAGE is the stage that the game starts with. RECORD starts at that record of the stage
 * table instead. With LIVES set, there are always 50 lives. Reads of the disk are done by the host. */
#include "z80.h"
static u8 ram[8][16384], disk[2][256][16][512], lastfffd, ay[16];
static int p7, held, frames;
static u8 *page(u16 a) { static const u8 b[4] = { 0, 5, 2, 0 }; int s = a >> 14; return ram[s == 3 ? p7 & 7 : b[s]] + (a & 16383); }
u8 rd(u16 a) { return a < 0x4000 ? 0xFF : *page(a); }
void wr(u16 a, u8 v) { if (a >= 0x4000) *page(a) = v; }
u8 in(u16 p)
{
    static const struct { u8 half, bit, key; } k[] = { { 0xFE, 1, 1 }, { 0xFE, 2, 2 }, { 0xDF, 1, 4 }, { 0xBF, 2, 8 }, { 0x7F, 0, 16 } };
    u8 v = 0xFF; int i;
    if (p & 1) return 0xFF;
    for (i = 0; i < 5; i++) if (!((p >> 8 | k[i].half) & 0xFF & ~k[i].half) && !((p >> 8) & ~k[i].half & 0xFF) && (held & k[i].key)) v &= ~(1 << k[i].bit);
    return v;
}
void out(u16 p, u8 v)
{
    if (p == 0x7FFD) p7 = v;
    else if (p == 0xFFFD) lastfffd = v & 15;
    else if (p == 0xBFFD) ay[lastfffd] = v;
}
static void load(int side, const char *name)
{
    static u8 im[400000]; FILE *f = fopen(name, "rb"); int t, s, at = 256, n;
    if (!f) { perror(name); exit(2); }
    fread(im, 1, sizeof im, f); fclose(f);
    for (t = 0; t < im[48]; t++) {
        int d = at + 256; if (!im[52 + t]) continue;
        for (s = 0; s < im[at + 21]; s++) { u8 *e = im + at + 24 + 8 * s; n = e[6] + 256 * e[7]; memcpy(disk[side][e[0]][e[2] & 15], im + d, n > 512 ? 512 : n); d += n; }
        at += im[52 + t] * 256;
    }
}
static int side, kind[32], loaded, between;   /* between: the script is that of the stage before */
static void readdisk(void)          /* the routine at 0xA10E */
{
    u16 to = P2(H, L); int t = z.r[D], s = z.r[E], n = z.r[B] * 9 + z.r[C], i;
    while (n--) { for (i = 0; i < 512; i++) wr(to++, disk[side][t][s][i]); if (++s > 9) { s = 1; t++; } }
    side = 1; z.pc = pop();
}
int main(int c, char **v)
{
    static struct { int pass, keys; } plan[4096]; int plans = 0, now = 0, pass = -1, last = 0, max = c > 4 ? atoi(v[4]) : 3000, start = c > 5 ? atoi(v[5]) : 0, a; long long next = 70908;
    char k[32]; FILE *f; static u8 cat[37824 + 128];
    if (c < 4) return 2;
    load(0, v[1]); load(1, v[2]);
    f = fopen(v[3], "r"); if (!f) return 2;
    while (plans < 4096 && fscanf(f, "%d %31s", &plan[plans].pass, k) == 2) { const char *q; int b = 0; for (q = k; *q; q++) { const char *w = strchr("lrudf", *q); if (w) b |= 1 << (w - "lrudf"); } plan[plans++].keys = b; }
    fclose(f);
    {   /* the CODE file: blocks of 1K from the directory on track 1 */
        int e, b, n = 0; u8 *dir = disk[0][1][1]; (void)dir;
        for (e = 0; e < 16 * 4 && n < (int)sizeof cat; e++) { u8 *x = disk[0][1][1 + e / 16] + (e % 16) * 32;
            if (x[0] < 16 && !memcmp(x + 1, "CODE    ", 8)) for (b = 16; b < 32 && n < (int)sizeof cat; b++) if (x[b]) { int s2_, j; for (j = 0; j < 2 && n < (int)sizeof cat; j++) { s2_ = 9 + x[b] * 2 + j; memcpy(cat + n, disk[0][s2_ / 9][s2_ % 9 + 1], (int)sizeof cat - n < 512 ? (int)sizeof cat - n : 512); n += 512; } } }
    }
    p7 = 0x10; for (a = 0; a < 37824; a++) wr((u16)(0x6A00 + a), cat[128 + a]);
    z.pc = 0x9E98; z.sp = 0x6900;
    while (frames < max) {
        if (z.pc == 0xA10E) { readdisk(); continue; }
        if (z.pc == 0xA222) { z.pc = pop(); continue; }      /* the menu */
        if (z.pc == 0xA536) {                                 /* the choice of a stage */
            static const u16 parts[] = { 0xAA20, 0xAA60, 0xC81F, 0xAA0C, 0xAE4D, 0xA613, 0xAE57, 0xA63D };
            for (a = 0; a < 8; a++) { z.r[A] = (u8)start; push(0xA536); z.pc = parts[a]; while (z.pc != 0xA536) step(); }
            if (c > 6) { start = 0; wr(0xCC04, (u8)atoi(v[6])); push(0xA536); z.pc = 0xADED; while (z.pc != 0xA536) step(); }
            wr(0xCBE9, (u8)start); wr(0xCBFC, 5); wr(0xCBFE, 0); z.pc = pop(); continue;
        }
        if (z.pc == 0x6A9A) { z.pc = 0x6AA1; continue; }     /* side B is there */
        if (z.pc == 0xB70A) between = 1;
        if (z.pc == 0xAE36) {                                 /* and those of rules_loaded */
            between = 0; loaded = 1;
            for (a = 21; a < 32; a++) { u16 l = r16((u16)(0xCC26 + 21 * a + 13)); kind[a] = l == r16(0x8579) ? 3 : l == r16(0x857D) ? 4 : 0; }
        }
        if (z.pc == 0x9F3E && loaded) {
            loaded = 0;
            for (a = 21; a < 32; a++) if (rd((u16)(0xCC26 + 21 * a))) w16((u16)(0xCC26 + 21 * a + 13), r16((u16)(0x856D + 4 * kind[a])));
        }
        if (z.pc == 0xAD13 && between) { z.pc = pop(); continue; }     /* the spawns of rules.c, script_pass */
        if (z.pc == 0xB6BF && between) { z.pc = 0xB650; continue; }
        if (z.pc == 0x9EF9 || z.pc == 0x9F78) {
            if (getenv("LIVES")) wr(0xCC15, 50);
            pass++; while (now < plans && plan[now].pass <= pass) held = plan[now++].keys;
            printf("%d frames %d stage %d state %d.%d col %d row %d horizon %d lives %d score ", pass, frames - last, rd(0xCC04), rd(0xCBFC), rd(0xCBFE), rd(0xCC18), rd(0xCC1A), rd(0xCC1C), rd(0xCC15)); last = frames;
            for (a = 0; a < 8; a++) printf("%d", rd((u16)(0xC367 + a)));
            printf(" script %04X wait %d hits %d shots %d", rd(0xCC06) | rd(0xCC07) << 8, rd(0xCC16), rd(0xCBF5), rd(0xCBDD));
            for (a = 0; a < 32; a++) { u16 o = (u16)(0xCC26 + 21 * a); if (rd(o)) printf(" | %d x%d y%d z%d l%04X e%d n%d s%d,%d", a, rd((u16)(o + 11)) << 8 | rd((u16)(o + 8)), rd((u16)(o + 9)), rd((u16)(o + 10)), r16((u16)(o + 13)), rd((u16)(o + 18)), rd((u16)(o + 20)), rd((u16)(o + 1)), rd((u16)(o + 2))); }
            printf("\n");
        }
        step();
        if (z.t >= next) { next += 70908; frames++; interrupt(); }
        if (z.halted) { z.t = next; next += 70908; frames++; interrupt(); }
    }
    if (getenv("WHERE")) fprintf(stderr, "at %04X, pass %d, frame %d\n", z.pc, pass, frames);
    if (getenv("SCREEN")) { f = fopen(getenv("SCREEN"), "wb"); fwrite(ram[5], 1, 6912, f); fclose(f); }
    return 0;
}
