#ifndef TUNE_H
#define TUNE_H

/* The player of the original's tunes. It reads them from the original's data, which is at
 * 0xC000 while these run. docs/map.md has the format. */
#include <stdint.h>

enum { TUNE_PLAY, TUNE_WHEN_LOST, TUNE_SCORES, TUNE_END, TUNE_BOSS, TUNES };

void tune_start(uint8_t tune);
void tune_stop(void);
void tune_frame(void);                  /* 50 times a second */

extern uint8_t tune_playing;

#ifdef TUNE_HOST
extern uint8_t *tune_data;              /* what is at 0xC000 */
#define TUNE_AT(a) (tune_data + (uint16_t)((a) - 0xC000u))
void ay_write(uint8_t reg, uint8_t value);
#else
#define TUNE_AT(a) ((const uint8_t *)(a))
#endif

#endif
