#ifndef TEXT_H
#define TEXT_H

/* Text over the window, on the tilemap, in main memory. A place is a column 0 to 23 and a
 * row 0 to 23 of the window. A character is its code in the original less '0'. These
 * change MMU3. */
#include <stdint.h>

#define TEXT_PAGE   11
#define TEXT_MAP    0x6000              /* 40 x 32, two bytes each */
#define TEXT_TILES  0x6A00
#define TEXT_BLANK  ('_' - '0')
#define TEXT_TALL   68                  /* the letters A to Z twice as high, two tiles each */

extern uint8_t text_colour;             /* 0 to 15, for what comes */

void text_put(uint8_t x, uint8_t y, uint8_t c);
void text_digits(uint8_t x, uint8_t y, const uint8_t *digits, uint8_t n);
void text_clear(uint8_t y, uint8_t rows);

/* A text of the original at its own place. Returns the address of the next one. The second
 * reads the stage's data. */
uint16_t text_print(uint16_t address);
uint16_t text_print_stage(uint16_t address);

/* The same at a row of its own, in the middle. */
void text_banner(uint16_t address, uint8_t y);

/* Characters of the original from an address to the next 0, in the middle of a row. */
void text_words(uint16_t address, uint8_t y);

#endif
