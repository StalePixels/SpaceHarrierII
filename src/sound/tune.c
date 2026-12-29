/* The player of the original's tunes: a list of patterns for each of three channels, notes
 * with an instrument and an arpeggio, and a voice for each channel that shapes its level
 * and its pitch. */
#include "sound/tune.h"

#ifndef TUNE_HOST
#include <arch/zxn.h>
static void ay_write(uint8_t reg, uint8_t value)
{
    IO_FFFD = reg;
    IO_BFFD = value;
}
#endif

#define TUNE_LISTS   0xC9EFu            /* three lists of patterns for each tune */
#define PATTERNS_LOW 0xC9A9u
#define PATTERNS_TOP 0xC9CCu
#define INSTRUMENTS  0xCC65u            /* 10 bytes each */
#define ARPEGGIOS    0xCCC1u            /* 8 bytes each */
#define NOTES        0xCD3Du

#define WORD(p) ((uint16_t)((p)[0] | (uint16_t)(p)[1] << 8))

typedef struct {
    uint16_t list, first, at;           /* in the list, the pattern's start, in the pattern */
    uint16_t instrument;
    uint8_t slots[8];                   /* the instruments that the patterns can name */
    uint8_t repeat, transpose, ended, wait, playing;
    uint8_t note, arpeggio;
    uint16_t arp_at;
    uint8_t arp_wait, arp_steps, arp_state;
} channel_t;

typedef struct {
    uint16_t period, instrument;
    uint8_t level, length;
    uint8_t slide_wait, slide_steps;
    uint16_t slide, step;
    uint8_t shape;                      /* RISE and on */
    uint8_t flags;
} voice_t;

enum { RISE, FALL, HOLD, FADE };
#define TONE      1
#define NOISE     2
#define ENVELOPE  4

#define ARP_ON    0x80
#define ARP_FIRST 0x40

static channel_t channels[3];
static voice_t voices[3];
static const uint8_t tone_on[3] = { 0xFE, 0xFD, 0xFB }, noise_on[3] = { 0xF7, 0xEF, 0xDF };
static const uint8_t off[3] = { 0x09, 0x12, 0x24 };
static uint8_t mixer = 0xBF, noise;
uint8_t tune_playing;

void tune_stop(void)
{
    uint8_t n;

    tune_playing = 0;
    mixer |= 0x3F;
    ay_write(7, mixer);
    for (n = 8; n < 14; ++n)
        ay_write(n, n == 11);
    for (n = 0; n < 3; ++n)
        voices[n].flags = 0;
}

void tune_start(uint8_t tune)
{
    const uint8_t *t = TUNE_AT(TUNE_LISTS + tune * 6);
    channel_t *c = channels;
    uint8_t n, k;

    tune_stop();
    for (n = 3; n; --n, ++c, t += 2) {
        c->list = WORD(t);
        c->transpose = 0;
        c->arpeggio = 0;
        c->ended = 1;
        c->repeat = 1;
        c->wait = 1;
        c->playing = 1;
        c->instrument = INSTRUMENTS;
        for (k = 0; k < 8; ++k)
            c->slots[k] = k * 10;
    }
    tune_playing = 1;
}

static uint16_t note_period(uint8_t note)
{
    return WORD(TUNE_AT(NOTES + ((uint16_t)note << 1)));
}

/* --- voices --- */

static void voice_start(uint8_t n, const channel_t *c, uint16_t period, uint8_t length)
{
    voice_t *v = voices + n;
    const uint8_t *i = TUNE_AT(c->instrument);
    uint8_t half = (i[6] & 0x7F) >> 1;

    v->instrument = c->instrument;
    v->period = period;
    v->length = length;
    v->slide_wait = i[5];
    v->slide_steps = half ? half : 1;
    v->step = WORD(i + 7);
    v->slide = 0;
    v->flags = i[9];
    mixer |= off[n];
    if (v->flags & TONE)
        mixer &= tone_on[n];
    if (v->flags & NOISE)
        mixer &= noise_on[n];
    if (v->flags & ENVELOPE) {
        ay_write(13, i[0]);
        ay_write(11, i[4]);
        ay_write(12, 0);
        v->level = 0xFF;
    } else
        v->shape = RISE;
}

static void voice_slide(voice_t *v, const uint8_t *i)
{
    uint8_t a;

    if (v->slide_wait == 0xFF)
        return;
    if (v->slide_wait && --v->slide_wait)
        return;
    v->slide += v->step;
    if (--v->slide_steps)
        return;
    a = i[6];
    if (!a)
        return;
    if (a & 0x80) {
        v->slide_wait = 0xFF;
        return;
    }
    v->slide_steps = a;
    v->step = -v->step;
}

static void voice_frame(uint8_t n)
{
    voice_t *v = voices + n;
    const uint8_t *i;
    uint8_t a;

    if ((mixer & off[n]) == off[n])
        return;
    i = TUNE_AT(v->instrument);
    if (v->length && v->length != 0xFF)
        --v->length;
    voice_slide(v, i);
    if (v->flags & ENVELOPE) {
        if (v->length)
            return;
    } else {
        a = v->level;
        switch (v->shape) {
        case RISE:
            a += i[0];
            if (a >= i[4]) {
                a = i[4];
                v->shape = FALL;
            }
            v->level = a;
            return;
        case FALL:
            a += i[1];
            if ((a & 0x80) || a < i[2]) {
                a = i[2];
                v->shape = HOLD;
            }
            v->level = a;
            return;
        case HOLD:
            if (!v->length)
                v->shape = FADE;
            return;
        }
        a += i[3];
        if (!(a & 0x80)) {
            v->level = a;
            return;
        }
    }
    v->level = 0;
    mixer |= off[n];
}

static void voices_frame(void)
{
    uint8_t n, a;
    uint16_t p;
    voice_t *v = voices;

    if ((mixer & 0x3F) == 0x3F)
        return;
    for (n = 0; n < 3; ++n)
        voice_frame(n);
    ay_write(7, mixer);
    for (n = 0; n < 3; ++n, ++v) {
        p = v->period + v->slide;
        if (v->flags & NOISE)
            noise = (uint8_t)p;
        ay_write(n << 1, (uint8_t)p);
        ay_write((n << 1) + 1, (uint8_t)(p >> 8));
    }
    ay_write(6, noise >> 3);
    for (n = 0, v = voices; n < 3; ++n, ++v) {
        a = v->level;
        ay_write(8 + n, (a < 0x7F ? a : 0x7F) >> 3);
    }
}

/* --- channels --- */

static void arpeggio_frame(channel_t *c, voice_t *v)
{
    const uint8_t *p;
    uint8_t a, note = c->note;

    if (!(c->arp_state & ARP_ON))
        return;
    if (!(c->arp_state & 0x3F)) {
        c->arp_state = 0;
        return;
    }
    if (!(c->arp_state & ARP_FIRST)) {
        if (--c->arp_wait)
            return;
        if (--c->arp_steps) {
            a = *TUNE_AT(++c->arp_at);
            c->arp_wait = a & 7;
            v->period = note_period((a >> 3) + note);
            return;
        }
    }
    c->arp_at = ARPEGGIOS + (uint8_t)(c->arp_state << 3);
    p = TUNE_AT(c->arp_at);
    if (!(*p & 0x80) && !(c->arp_state & ARP_FIRST)) {
        c->arp_steps = 1;
        return;
    }
    c->arp_state &= ~ARP_FIRST;
    c->arp_wait = (*p >> 3) & 7;
    c->arp_steps = (*p & 7) + 1;
    v->period = note_period(note);
}

/* A byte from 0x80 in a pattern. */
static void control(channel_t *c, uint8_t a)
{
    if (a == 0xFF) {
        c->ended = 1;
        return;
    }
    ++c->at;
    if (a < 0x88)
        c->instrument = INSTRUMENTS + c->slots[a & 7];
    else if (a < 0xC0)
        c->arpeggio = a & 15;
    else if (a != 0xC2)
        c->at += 3;
}

/* The next pattern of the list. Returns 0 at its end. */
static uint8_t pattern_next(channel_t *c)
{
    const uint8_t *p;
    uint8_t a;

    if (--c->repeat)
        c->at = c->first;
    else {
        c->repeat = 1;
        for (;;) {
            p = TUNE_AT(c->list);
            a = *p;
            if (a == 0xFF) {
                c->playing = 0;
                return 0;
            }
            ++c->list;
            if (a < 0x80)
                break;
            if (a == 0xFE) {
                c->transpose = p[1];
                ++c->list;
            } else if (a < 0xC0)
                c->repeat = a & 31;
            else {
                c->slots[a & 7] = p[1];
                ++c->list;
            }
        }
        c->first = c->at = *TUNE_AT(PATTERNS_LOW + a) | (uint16_t)*TUNE_AT(PATTERNS_TOP + a) << 8;
    }
    c->ended = 0;
    return 1;
}

static void channel_frame(uint8_t n)
{
    channel_t *c = channels + n;
    const uint8_t *p;
    uint16_t period;
    uint8_t a;

    arpeggio_frame(c, voices + n);
    if (c->ended && !pattern_next(c))
        return;
    if (--c->wait) {
        a = *TUNE_AT(c->at);
        if (a >= 0x80)
            control(c, a);
        return;
    }
    for (;;) {
        p = TUNE_AT(c->at);
        a = *p;
        if (a < 0x80)
            break;
        control(c, a);
        if (c->ended) {
            if (!pattern_next(c))
                return;
            if (--c->wait) {
                a = *TUNE_AT(c->at);
                if (a >= 0x80)
                    control(c, a);
                return;
            }
        }
    }
    if (a == 0x7F) {
        c->wait = p[1];
        c->at += 2;
        return;
    }
    if (a == 0x7E) {
        period = WORD(p + 1);
        p += 2;
        c->at += 2;
    } else {
        c->note = a + c->transpose + 12;
        period = note_period(c->note);
    }
    c->arp_state = c->arpeggio | ARP_ON | ARP_FIRST;
    c->wait = p[1];
    c->at += 2;
    voice_start(n, c, period, c->wait);
}

void tune_frame(void)
{
    uint8_t n;

    voices_frame();
    if (!tune_playing)
        return;
    if (!channels[0].playing || !channels[1].playing || !channels[2].playing) {   /* one is enough */
        if ((mixer & 0x3F) == 0x3F)
            tune_playing = 0;
        return;
    }
    for (n = 0; n < 3; ++n)
        channel_frame(n);
}
