#ifndef M11_CSB_ATARI_ST_HUD_HATCH_H
#define M11_CSB_ATARI_ST_HUD_HATCH_H

#include <stdint.h>

/* ReDMCSB STARTUP2.C F0456, DATA.C G0000-G0002 and
 * UTSTGRAP.C F0135/F0136: black checkerboard over inclusive screen
 * rectangles. The movement arrows are hatched when inventory is closed. */
static inline void m11_csb_atari_st_hatch_rest_menus(
    uint8_t *pixels, int inventory_open)
{
    static const int top[3] = {42, 77, 124};
    static const int bottom[3] = {74, 121, 168};
    if (!pixels) return;
    for (int box = 0; box < (inventory_open ? 2 : 3); ++box)
        for (int y = top[box]; y <= bottom[box]; ++y)
            for (int x = 224; x <= 319; ++x)
                if (((x ^ y) & 1) == 0) pixels[y * 320 + x] = 0;
}

#endif
