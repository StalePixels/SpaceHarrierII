/* The sound: tunes on the first AY, effects on the second, voices on the DAC. */
#include <stdint.h>
#include <arch/zxn.h>
#include <intrinsic.h>
#include "irq/irq.h"
#include "rules/rules.h"
#include "sound/sound.h"

#define CHIP_TUNES   0xFF
#define CHIP_EFFECTS 0xFE

uint8_t sound_music = 1;
static uint8_t held, tune, wanted;
static uint8_t slow, part;              /* at 60 Hz, 5 frames of 6 play */

/* An effect: the period of the noise and the level, for each frame. */
typedef struct {
    uint8_t period, level;
} noise_t;
static const noise_t shot[] = { { 1, 12 }, { 2, 6 }, { 0, 0 } };
static const noise_t bounce[] = { { 4, 11 }, { 0, 0 } };
static const noise_t hit[] = { { 7, 15 }, { 12, 13 }, { 18, 10 }, { 26, 6 }, { 0, 0 } };
static const noise_t *effect;

static void effect_frame(void)
{
    if (!effect)
        return;
    IO_FFFD = CHIP_EFFECTS;
    IO_FFFD = 6;
    IO_BFFD = effect->period;
    IO_FFFD = 8;
    IO_BFFD = effect->level;
    if (effect->level)
        ++effect;
    else
        effect = 0;
    IO_FFFD = CHIP_TUNES;
}

void sound_frame(void)
{
    uint8_t a, b;

    effect_frame();
    if (held)
        return;
    if (slow && ++part == 6) {
        part = 0;
        return;
    }
    a = ZXN_READ_MMU6();
    b = ZXN_READ_MMU7();
    ZXN_WRITE_MMU6(PAGE_SOUND);
    ZXN_WRITE_MMU7(PAGE_SOUND + 1);
    if (wanted || (sound_music && !tune_playing)) {
        wanted = 0;
        if (sound_music)
            tune_start(tune);
        else
            tune_stop();
    }
    if (sound_music)
        tune_frame();
    ZXN_WRITE_MMU6(a);
    ZXN_WRITE_MMU7(b);
}

void sound_init(void)
{
    ZXN_WRITE_REG(REG_PERIPHERAL_3, ZXN_READ_REG(REG_PERIPHERAL_3) | 0x0A);     /* the DACs and three AYs */
    IO_FFFD = CHIP_EFFECTS;
    IO_FFFD = 7;
    IO_BFFD = 0x37;                     /* noise on channel A */
    IO_FFFD = 8;
    IO_BFFD = 0;
    IO_FFFD = CHIP_TUNES;
    slow = sp_video_is_60hz();
    wanted = 1;
}

void sound_hold(uint8_t on)
{
    uint8_t n;

    held = on;
    if (!on)
        return;                         /* each frame of a tune writes the levels again */
    intrinsic_di();
    for (n = 8; n < 11; ++n) {
        IO_FFFD = n;
        IO_BFFD = 0;
    }
    intrinsic_ei();
}

void sound_tune(uint8_t n)
{
    tune = n;
    wanted = 1;
}

void sound_effects(uint8_t noises)
{
    if (noises & NOISE_HIT)
        effect = hit;
    else if ((noises & NOISE_SHOT) && (!effect || effect < hit || effect > hit + 3))
        effect = shot;
    else if ((noises & NOISE_BOUNCE) && !effect)
        effect = bounce;
}

/* The levels of an AY for a DAC. */
static const uint8_t levels[16] = { 0, 1, 2, 3, 5, 7, 11, 17, 21, 34, 48, 61, 79, 100, 125, 150 };

static uint16_t voice_at, voice_count;
static uint8_t voice_wait;

/* At 3.5 MHz: each value lasts as long as in the original, 386 T or 1010 T. */
static void voice_loop(void) __naked
{
__asm
    ld hl,(_voice_at)
    ld de,(_voice_count)
voice_next:
    ld a,(hl)                   ; 7
    inc hl                      ; 6
    and a,15                    ; 7
    push hl                     ; 11
    ld hl,_levels               ; 10
    add a,l                     ; 4
    ld l,a                      ; 4
    ld a,0                      ; 7
    adc a,h                     ; 4
    ld h,a                      ; 4
    ld a,(hl)                   ; 7
    out (0xdf),a                ; 11
    pop hl                      ; 10
    ld a,(_voice_wait)          ; 13
    ld b,a                      ; 4
voice_hold:
    djnz voice_hold             ; 13 each
    dec de                      ; 6
    ld a,d                      ; 4
    or a,e                      ; 4
    jr nz,voice_next            ; 12
    ret
__endasm;
}

void sound_voice(uint8_t n)
{
    uint8_t a, b;
    const uint8_t *s = (const uint8_t *)(n ? 0xDF17 : 0xCE60);

    intrinsic_di();
    a = ZXN_READ_MMU6();
    b = ZXN_READ_MMU7();
    ZXN_WRITE_MMU6(PAGE_SOUND);
    ZXN_WRITE_MMU7(PAGE_SOUND + 1);
    tune_stop();
    voice_count = s[0] | (uint16_t)s[1] << 8;
    voice_wait = n ? 68 : 20;
    voice_at = (uint16_t)(s + 3);
    ZXN_NEXTREG(REG_TURBO_MODE, 0);
    voice_loop();
    ZXN_NEXTREG(REG_TURBO_MODE, 3);
    ZXN_WRITE_MMU6(a);
    ZXN_WRITE_MMU7(b);
    wanted = 1;
    intrinsic_ei();
}
