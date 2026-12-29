/* Main memory: what every bank uses. */
#include <string.h>
#include <arch/zxn.h>
#include "mem/mem.h"
#include "game/game.h"

void orig_copy(uint8_t *to, uint16_t from, uint16_t length)
{
    uint8_t a = ZXN_READ_MMU2(), b = ZXN_READ_MMU3(), page;

    from -= 0x6A00;
    page = PAGE_CODE + (uint8_t)(from >> 13);
    ZXN_WRITE_MMU2(page);
    ZXN_WRITE_MMU3(page + 1);
    memcpy(to, (const uint8_t *)WIN_A + (from & 0x1FFF), length);
    ZXN_WRITE_MMU2(a);
    ZXN_WRITE_MMU3(b);
}
