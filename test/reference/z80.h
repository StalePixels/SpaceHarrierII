/* A small Z80 for the tests: documented instructions, their T-states, IXH and IXL. */
#include <stdint.h>
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
typedef uint8_t u8; typedef uint16_t u16;
typedef struct { u8 r[8], alt[8], i, rr, iff, im, halted; u16 sp, pc, ix, iy; long long t; } Z80; /* r: b c d e h l f a */
static Z80 z;
u8 rd(u16 a); void wr(u16 a, u8 v); u8 in(u16 p); void out(u16 p, u8 v);
enum { B, C, D, E, H, L, F, A };
#define CF 1
#define NF 2
#define PF 4
#define HF 16
#define ZF 64
#define SF 128
#define P2(h, l) ((u16)(z.r[h] << 8 | z.r[l]))
static void s2(int h, int l, u16 v) { z.r[h] = v >> 8; z.r[l] = (u8)v; }
static u8 par(u8 v) { return __builtin_parity(v) ? 0 : PF; }
static u8 sz(u8 v) { return (v & SF) | (v ? 0 : ZF); }
static u16 r16(u16 a) { return rd(a) | rd((u16)(a + 1)) << 8; }
static void w16(u16 a, u16 v) { wr(a, (u8)v); wr((u16)(a + 1), v >> 8); }
static u16 imm(void) { u16 v = r16(z.pc); z.pc += 2; return v; }
static void push(u16 v) { z.sp -= 2; w16(z.sp, v); }
static u16 pop(void) { u16 v = r16(z.sp); z.sp += 2; return v; }
static void alu(int op, u8 v)
{
    u8 a = z.r[A], c = z.r[F] & CF; int r;
    switch (op) {
    case 0: c = 0; /* fall through */
    case 1: r = a + v + c;
        z.r[F] = sz((u8)r) | (r >> 8 & 1) | ((a ^ v ^ r) & HF) | (((a ^ ~v) & (a ^ r) & 0x80) >> 5); z.r[A] = (u8)r; break;
    case 2: case 7: c = 0; /* fall through */
    case 3: r = a - v - c;
        z.r[F] = sz((u8)r) | (r >> 8 & 1) | NF | ((a ^ v ^ r) & HF) | (((a ^ v) & (a ^ r) & 0x80) >> 5); if (op != 7) z.r[A] = (u8)r; break;
    case 4: z.r[A] &= v; z.r[F] = sz(z.r[A]) | par(z.r[A]) | HF; break;
    case 5: z.r[A] ^= v; z.r[F] = sz(z.r[A]) | par(z.r[A]); break;
    case 6: z.r[A] |= v; z.r[F] = sz(z.r[A]) | par(z.r[A]); break;
    }
}
static u8 rot(int op, u8 v)
{
    u8 c = z.r[F] & CF, n;
    switch (op) {
    case 0: n = v >> 7; v = v << 1 | n; break;
    case 1: n = v & 1; v = v >> 1 | n << 7; break;
    case 2: n = v >> 7; v = v << 1 | c; break;
    case 3: n = v & 1; v = v >> 1 | c << 7; break;
    case 4: n = v >> 7; v <<= 1; break;
    case 5: n = v & 1; v = v >> 1 | (v & 0x80); break;
    case 6: n = v >> 7; v = v << 1 | 1; break;
    default: n = v & 1; v >>= 1; break;
    }
    z.r[F] = sz(v) | par(v) | n;
    return v;
}
static int cond(int c)
{
    static const u8 m[4] = { ZF, CF, PF, SF };
    return !(z.r[F] & m[c >> 1]) == !(c & 1);
}
static void interrupt(void)
{
    if (!z.iff) return;
    if (z.halted) { z.halted = 0; z.pc++; }
    z.iff = 0; push(z.pc); z.pc = z.im == 2 ? r16((u16)(z.i << 8 | 0xFF)) : 0x38; z.t += z.im == 2 ? 19 : 13;
}
static void step(void)
{
    u8 op, v; u16 *ii = 0, ad = 0; int x, y, q, disp = 0, n, r32; u16 hl;
    if (z.halted) { z.t += 4; return; }
again:
    op = rd(z.pc++); z.rr++;
    if (op == 0xDD) { ii = &z.ix; z.t += 4; goto again; }
    if (op == 0xFD) { ii = &z.iy; z.t += 4; goto again; }
    x = op >> 6; y = op >> 3 & 7; q = op & 7;
#define HLV (ii ? *ii : P2(H, L))
#define SETHL(v) do { u16 vv = (v); if (ii) *ii = vv; else s2(H, L, vv); } while (0)
#define EA() do { if (ii) { disp = (int8_t)rd(z.pc++); ad = (u16)(*ii + disp); z.t += 8; } else ad = P2(H, L); } while (0)
#define GET(i) ((i) == 7 ? z.r[A] : ii && (i) == 4 ? (u8)(*ii >> 8) : ii && (i) == 5 ? (u8)*ii : z.r[i])
#define PUT(i, vv) do { u8 w_ = (vv); if ((i) == 7) z.r[A] = w_; else if (ii && (i) == 4) *ii = (u16)((*ii & 255) | w_ << 8); else if (ii && (i) == 5) *ii = (u16)((*ii & 0xFF00) | w_); else z.r[i] = w_; } while (0)
#define RP(i) ((i) == 0 ? P2(B, C) : (i) == 1 ? P2(D, E) : (i) == 2 ? HLV : z.sp)
#define SRP(i, vv) do { u16 q_ = (vv); if ((i) == 0) s2(B, C, q_); else if ((i) == 1) s2(D, E, q_); else if ((i) == 2) SETHL(q_); else z.sp = q_; } while (0)
    if (op == 0xCB) {
        if (ii) { disp = (int8_t)rd(z.pc++); ad = (u16)(*ii + disp); }
        op = rd(z.pc++); x = op >> 6; y = op >> 3 & 7; q = op & 7;
        if (ii || q == 6) { if (!ii) ad = P2(H, L); v = rd(ad); z.t += ii ? (x == 1 ? 16 : 19) : (x == 1 ? 12 : 15); }
        else { v = z.r[q == 7 ? A : q]; z.t += 8; }
        if (x == 0) v = rot(y, v);
        else if (x == 1) { z.r[F] = (z.r[F] & CF) | HF | (v >> y & 1 ? (y == 7 ? SF : 0) : ZF | PF); return; }
        else if (x == 2) v &= ~(1 << y);
        else v |= 1 << y;
        if (ii || q == 6) wr(ad, v); else z.r[q == 7 ? A : q] = v;
        return;
    }
    if (op == 0xED) {
        op = rd(z.pc++); x = op >> 6; y = op >> 3 & 7; q = op & 7;
        if (x == 1) switch (q) {
        case 0: v = in(P2(B, C)); if (y != 6) z.r[y == 7 ? A : y] = v; z.r[F] = (z.r[F] & CF) | sz(v) | par(v); z.t += 12; return;
        case 1: out(P2(B, C), y == 6 ? 0 : z.r[y == 7 ? A : y]); z.t += 12; return;
        case 2: hl = P2(H, L); ad = RP(y >> 1); z.t += 15;
            if (y & 1) { r32 = hl + ad + (z.r[F] & CF); z.r[F] = (r32 >> 16 & 1) | ((r32 >> 8) & SF) | ((r32 & 0xFFFF) ? 0 : ZF) | (((hl ^ ~ad) & (hl ^ r32) & 0x8000) >> 13) | (((hl ^ ad ^ r32) >> 8) & HF); }
            else { r32 = hl - ad - (z.r[F] & CF); z.r[F] = (r32 >> 16 & 1) | NF | ((r32 >> 8) & SF) | ((r32 & 0xFFFF) ? 0 : ZF) | (((hl ^ ad) & (hl ^ r32) & 0x8000) >> 13) | (((hl ^ ad ^ r32) >> 8) & HF); }
            s2(H, L, (u16)r32); return;
        case 3: ad = imm(); z.t += 20; if (y & 1) SRP(y >> 1, r16(ad)); else w16(ad, RP(y >> 1)); return;
        case 4: v = z.r[A]; z.r[A] = 0; alu(2, v); z.t += 8; return;
        case 5: z.pc = pop(); z.t += 14; return;
        case 6: z.im = y == 0 ? 0 : y - 1; z.t += 8; return;
        default: z.t += 9; if (y == 0) z.i = z.r[A]; else if (y == 1) z.rr = z.r[A]; else if (y == 2 || y == 3) { z.r[A] = y == 2 ? z.i : z.rr; z.r[F] = (z.r[F] & CF) | sz(z.r[A]) | (z.iff ? PF : 0); }
            else if (y == 4 || y == 5) { u8 m = rd(P2(H, L)), a = z.r[A]; if (y == 4) { wr(P2(H, L), a << 4 | m >> 4); a = (a & 0xF0) | (m & 15); } else { wr(P2(H, L), m << 4 | (a & 15)); a = (a & 0xF0) | m >> 4; } z.r[A] = a; z.r[F] = (z.r[F] & CF) | sz(a) | par(a); z.t += 9; } return;
        }
        if (x == 2 && y >= 4 && q < 2) {
            int d = y & 1 ? -1 : 1;
            v = rd(P2(H, L)); z.t += 16;
            if (q == 0) { wr(P2(D, E), v); s2(D, E, (u16)(P2(D, E) + d)); }
            s2(H, L, (u16)(P2(H, L) + d)); s2(B, C, (u16)(P2(B, C) - 1));
            if (q == 0) z.r[F] = (z.r[F] & (CF | ZF | SF)) | (P2(B, C) ? PF : 0);
            else { u8 r = z.r[A] - v; z.r[F] = (z.r[F] & CF) | NF | sz(r) | ((z.r[A] ^ v ^ r) & HF) | (P2(B, C) ? PF : 0); }
            if (y >= 6 && P2(B, C) && !(q == 1 && (z.r[F] & ZF))) { z.pc -= 2; z.t += 5; }
            return;
        }
        fprintf(stderr, "ED %02X at %04X\n", op, z.pc - 2); exit(2);
    }
    switch (x) {
    case 0: switch (q) {
        case 0:
            if (y == 0) { z.t += 4; return; }
            if (y == 1) { v = z.r[A]; z.r[A] = z.alt[A]; z.alt[A] = v; v = z.r[F]; z.r[F] = z.alt[F]; z.alt[F] = v; z.t += 4; return; }
            disp = (int8_t)rd(z.pc++);
            if (y == 2) { z.t += 8; if (--z.r[B]) { z.pc += disp; z.t += 5; } return; }
            z.t += 7; if (y == 3 || cond(y - 4)) { z.pc += disp; z.t += 5; } return;
        case 1:
            if (!(y & 1)) { ad = imm(); SRP(y >> 1, ad); z.t += 10; return; }
            hl = HLV; ad = RP(y >> 1); r32 = hl + ad; z.r[F] = (z.r[F] & (SF | ZF | PF)) | (r32 >> 16 & 1) | (((hl ^ ad ^ r32) >> 8) & HF); SETHL((u16)r32); z.t += 11; return;
        case 2:
            switch (y) {
            case 0: wr(P2(B, C), z.r[A]); z.t += 7; return;
            case 1: z.r[A] = rd(P2(B, C)); z.t += 7; return;
            case 2: wr(P2(D, E), z.r[A]); z.t += 7; return;
            case 3: z.r[A] = rd(P2(D, E)); z.t += 7; return;
            case 4: w16(imm(), HLV); z.t += 16; return;
            case 5: ad = r16(imm()); SETHL(ad); z.t += 16; return;
            case 6: wr(imm(), z.r[A]); z.t += 13; return;
            default: z.r[A] = rd(imm()); z.t += 13; return;
            }
        case 3: ad = RP(y >> 1); SRP(y >> 1, (u16)(y & 1 ? ad - 1 : ad + 1)); z.t += 6; return;
        case 4: case 5:
            if (y == 6) { EA(); v = rd(ad); z.t += 11; } else { v = GET(y); z.t += 4; }
            n = q == 4 ? v + 1 : v - 1;
            z.r[F] = (z.r[F] & CF) | sz((u8)n) | (q == 5 ? NF : 0) | ((v ^ n ^ 1) & HF) | ((q == 4 ? v == 0x7F : v == 0x80) ? PF : 0);
            if (y == 6) wr(ad, (u8)n); else PUT(y, (u8)n);
            return;
        case 6:
            if (y == 6) { EA(); if (ii) z.t -= 3; v = rd(z.pc++); wr(ad, v); z.t += 10; } else { v = rd(z.pc++); PUT(y, v); z.t += 7; }
            return;
        default: z.t += 4;
            switch (y) {
            case 0: case 1: case 2: case 3: v = z.r[F] & (SF | ZF | PF); z.r[A] = rot(y, z.r[A]); z.r[F] = v | (z.r[F] & CF); return;
            case 4: { u8 a = z.r[A], c = z.r[F] & CF, k = 0; if ((z.r[F] & HF) || (a & 15) > 9) k = 6; if (c || a > 0x99) { k |= 0x60; c = 1; } n = z.r[F] & NF ? a - k : a + k; z.r[F] = (z.r[F] & NF) | c | sz((u8)n) | par((u8)n) | ((a ^ n) & HF); z.r[A] = (u8)n; return; }
            case 5: z.r[A] = ~z.r[A]; z.r[F] |= HF | NF; return;
            case 6: z.r[F] = (z.r[F] & (SF | ZF | PF)) | CF; return;
            default: v = z.r[F] & CF; z.r[F] = (z.r[F] & (SF | ZF | PF)) | (v ? HF : CF); return;
            }
        }
    case 1:
        if (op == 0x76) { z.halted = 1; z.pc--; z.t += 4; return; }
        if (q == 6) { EA(); v = rd(ad); z.r[y == 7 ? A : y] = v; z.t += 7; }
        else if (y == 6) { EA(); wr(ad, z.r[q == 7 ? A : q]); z.t += 7; }
        else { v = GET(q); PUT(y, v); z.t += 4; }
        return;
    case 2: if (q == 6) { EA(); v = rd(ad); z.t += 7; } else { v = GET(q); z.t += 4; } alu(y, v); return;
    default: switch (q) {
        case 0: z.t += 5; if (cond(y)) { z.pc = pop(); z.t += 6; } return;
        case 1:
            if (!(y & 1)) { ad = pop(); if (y == 6) { z.r[A] = ad >> 8; z.r[F] = (u8)ad; } else SRP(y >> 1, ad); z.t += 10; return; }
            if (y == 1) { z.pc = pop(); z.t += 10; }
            else if (y == 3) { for (n = 0; n < 6; n++) { v = z.r[n]; z.r[n] = z.alt[n]; z.alt[n] = v; } z.t += 4; }
            else if (y == 5) { z.pc = HLV; z.t += 4; }
            else { z.sp = HLV; z.t += 6; }
            return;
        case 2: ad = imm(); z.t += 10; if (cond(y)) z.pc = ad; return;
        case 3:
            switch (y) {
            case 0: z.pc = imm(); z.t += 10; return;
            case 2: v = rd(z.pc++); out((u16)(z.r[A] << 8 | v), z.r[A]); z.t += 11; return;
            case 3: v = rd(z.pc++); z.r[A] = in((u16)(z.r[A] << 8 | v)); z.t += 11; return;
            case 4: ad = r16(z.sp); w16(z.sp, HLV); SETHL(ad); z.t += 19; return;
            case 5: ad = P2(D, E); s2(D, E, P2(H, L)); s2(H, L, ad); z.t += 4; return;
            case 6: z.iff = 0; z.t += 4; return;
            default: z.iff = 1; z.t += 4; return;
            }
        case 4: ad = imm(); z.t += 10; if (cond(y)) { push(z.pc); z.pc = ad; z.t += 7; } return;
        case 5: if (y & 1) { ad = imm(); push(z.pc); z.pc = ad; z.t += 17; } else { if (y == 6) push((u16)(z.r[A] << 8 | z.r[F])); else push(RP(y >> 1)); z.t += 11; } return;
        case 6: alu(y, rd(z.pc++)); z.t += 7; return;
        default: push(z.pc); z.pc = y * 8; z.t += 11; return;
        }
    }
}
