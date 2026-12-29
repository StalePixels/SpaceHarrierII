/* The tune player against the original's: tunes SIDE_A [TUNE]. With a tune, its first 3000 frames
 * are written too, 11 registers each. The original's driver runs on the
 * Z80 of z80.h, ours beside it, and all AY registers are compared after each frame. */
#include "z80.h"
#define TUNE_HOST
#include "../../src/sound/tune.c"
static u8 ram[65536], theirs[16], ours[16], sel, copy[0x4000];
uint8_t *tune_data = copy;
u8 rd(u16 a) { return ram[a]; }
void wr(u16 a, u8 v) { ram[a] = v; }
u8 in(u16 p) { (void)p; return 0xFF; }
void out(u16 p, u8 v) { if (p == 0xFFFD) sel = v & 15; else if (p == 0xBFFD) theirs[sel] = v; }
void ay_write(uint8_t r, uint8_t v) { ours[r] = v; }
static void call(u16 a) { push(0x1234); z.pc = a; while (z.pc != 0x1234) step(); }
int main(int c, char **v)
{
    static u8 im[400000]; FILE *f = fopen(v[1], "rb"); int t, s, at = 256, n, k, bad = 0;
    if (c < 2 || !f) return 2;
    fread(im, 1, sizeof im, f); fclose(f);
    for (t = 0; t < 40; t++) { for (s = 0; s < 9; s++) if (t >= 37) memcpy(ram + 0xC000 + ((t - 37) * 9 + im[at + 24 + 8 * s + 2] - 1) * 512, im + at + 256 + 512 * s, 512); at += im[52 + t] * 256; }
    memcpy(copy, ram + 0xC000, 0x4000);
    for (t = 0; t < TUNES; t++) {
        long long worst = 0, was;
        z.sp = 0x9000; z.r[A] = (u8)t; call(0xC000); tune_start((u8)t);
        for (n = 0; n < 15000; n++) {
            was = z.t; call(0xC003); if (z.t - was > worst) worst = z.t - was;
            tune_frame();
            for (k = 0; k < 14; k++) if (((theirs[k] ^ ours[k]) & (k == 6 ? 31 : 255) && (k != 6 || (~ours[7] & 0x38))) || !ram[0xC009] != !tune_playing) break;
            if (c > 2 && atoi(v[2]) == t && n < 3000) { for (k = 0; k < 11; k++) printf("%s%02x", k ? " " : "ay ", k == 6 && !(~ours[7] & 0x38) ? 0 : ours[k]); printf("\n"); k = 14; }
            if (k < 14) { printf("tune %d frame %d register %d: %d, ours %d, playing %d %d\n", t, n, k, theirs[k], ours[k], ram[0xC009], tune_playing); bad = 1; break; }
            if (!tune_playing) break;
        }
        printf("tune %d: %d frames, %s, at most %lld T a frame in the original\n", t, n, tune_playing ? "goes on" : "ends", worst);
    }
    for (t = 0; t < 2; t++) { long long was = z.t; n = ram[t ? 0xDF17 : 0xCE60] + 256 * ram[t ? 0xDF18 : 0xCE61]; z.sp = 0x9000; z.r[A] = (u8)t; call(0xCDF0); printf("sample %d: %d values, %.1f T each\n", t, n, (double)(z.t - was) / n); }
    return bad;
}
