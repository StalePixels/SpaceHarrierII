#ifndef SOUND_H
#define SOUND_H

/* The sound, in main memory. sound_frame runs in the frame interrupt. It uses MMU6 and
 * MMU7 and puts them back, so no interrupt may come in a read of the card. */
#include <stdint.h>
#include "sound/tune.h"

#define PAGE_SOUND  26                  /* two pages: the original's driver and its data */
#define SOUND_BYTES 12080u

void sound_init(void);
void sound_frame(void);
void sound_hold(uint8_t on);            /* 1: the tune stops, in silence. 0: it goes on */
void sound_tune(uint8_t tune);          /* from its start; it starts again at its end */
void sound_effects(uint8_t noises);     /* the bits NOISE_* of the rules */

enum { VOICE_BACK, VOICE_HURT };
/* A voice sample. All else stops, as in the original. */
void sound_voice(uint8_t n);

extern uint8_t sound_music;             /* 0: no tunes, only effects and voices */

#endif
