/* Text on the tilemap. */
#include <stdint.h>
#include <string.h>
#include <arch/zxn.h>
#include "game/game.h"
#include "game/text.h"

uint8_t text_colour;
static uint8_t line[30];                /* place, height, characters, 0 */

static uint8_t *cell(uint8_t x, uint8_t y)
{
    return (uint8_t *)TEXT_MAP + (uint16_t)(y + 4) * 80 + ((x + 4) << 1);
}

void text_put(uint8_t x, uint8_t y, uint8_t c)
{
    uint8_t *p;

    ZXN_WRITE_MMU3(TEXT_PAGE);
    p = cell(x, y);
    p[0] = c;
    p[1] = text_colour << 4;
}

void text_digits(uint8_t x, uint8_t y, const uint8_t *digits, uint8_t n)
{
    while (n--)
        text_put(x++, y, *digits++);
}

void text_clear(uint8_t y, uint8_t rows)
{
    uint8_t n;
    uint8_t *p;

    ZXN_WRITE_MMU3(TEXT_PAGE);
    for (; rows; --rows, ++y)
        for (p = cell(0, y), n = 24; n; --n) {
            *p++ = TEXT_BLANK;
            *p++ = 0;
        }
}

static void put_line(uint8_t x, uint8_t y)
{
    const uint8_t *s = line + 3;
    uint8_t c;

    for (; *s; ++s, ++x) {
        c = *s - '0';
        if (!line[2])
            text_put(x, y, c);
        else if (c >= 'A' - '0' && c <= 'Z' - '0') {
            c = TEXT_TALL + ((c - ('A' - '0')) << 1);
            text_put(x, y, c);
            text_put(x, y + 1, c + 1);
        } else if (c != TEXT_BLANK)
            text_put(x, y, c);
    }
}

static uint8_t length(void)
{
    uint8_t n = 0;

    while (line[3 + n])
        ++n;
    return n;
}

static uint16_t place(uint16_t address)
{
    uint16_t at = WORD_AT(line) - 0xDD00u;
    uint8_t y = 0;

    while (at >= 192) {
        at -= 192;
        ++y;
    }
    put_line((uint8_t)at, y);
    return address + 4 + length();
}

uint16_t text_print(uint16_t address)
{
    orig_copy(line, address, sizeof line - 1);
    return place(address);
}

uint16_t text_print_stage(uint16_t address)
{
    ZXN_WRITE_MMU2(PAGE_STAGE);
    memcpy(line, ORIG_STAGE(address), sizeof line - 1);
    return place(address);
}

void text_banner(uint16_t address, uint8_t y)
{
    orig_copy(line, address, sizeof line - 1);
    put_line((24 - length()) >> 1, y);
}

void text_words(uint16_t address, uint8_t y)
{
    orig_copy(line + 3, address, sizeof line - 4);
    line[2] = 0;
    put_line((24 - length()) >> 1, y);
}
