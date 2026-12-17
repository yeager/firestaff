#ifndef CSB_V1_FMTOWNS_F0093_VIEWPORT_PALETTE_H
#define CSB_V1_FMTOWNS_F0093_VIEWPORT_PALETTE_H

#include <stdint.h>
#include <string.h>

/* ReDMCSB DRAWVIEW.C G8175_CREAT_PAL and F0695. Each set supplies
 * six RGB6 values written to the corresponding viewport palette rows. */
static inline void csb_v1_fmtowns_f0093_viewport_palette(
    uint8_t rgb[256][3], int light, int set9, int set10)
{
    static const uint8_t colors[14][6][3] = {
        {{48,40,0}, {40,32,0}, {32,24,0}, {24,16,0}, {16,8,0}, {8,0,0}},
        {{0,24,0}, {0,16,0}, {0,8,0}, {0,0,0}, {0,0,0}, {0,0,0}},
        {{32,24,0}, {24,16,0}, {16,8,0}, {8,0,0}, {0,0,0}, {0,0,0}},
        {{24,16,0}, {16,8,0}, {8,0,0}, {0,0,0}, {0,0,0}, {0,0,0}},
        {{0,0,40}, {0,0,32}, {0,0,24}, {0,0,16}, {0,0,8}, {0,0,0}},
        {{0,0,32}, {0,0,24}, {0,0,16}, {0,0,8}, {0,0,0}, {0,0,0}},
        {{32,0,32}, {24,0,24}, {16,0,16}, {8,0,8}, {0,0,0}, {0,0,0}},
        {{40,0,40}, {32,0,32}, {24,0,24}, {16,0,16}, {8,0,8}, {0,0,0}},
        {{56,40,0}, {48,32,0}, {40,24,0}, {32,16,0}, {24,8,0}, {16,0,0}},
        {{56,32,0}, {48,24,0}, {40,16,0}, {32,8,0}, {24,0,0}, {16,0,0}},
        {{32,0,0}, {24,0,0}, {16,0,0}, {8,0,0}, {0,0,0}, {0,0,0}},
        {{24,0,0}, {16,0,0}, {8,0,0}, {0,0,0}, {0,0,0}, {0,0,0}},
        {{48,32,24}, {40,24,16}, {32,16,8}, {24,8,0}, {16,0,0}, {8,0,0}},
        {{0,0,0}, {0,0,0}, {0,0,0}, {0,0,0}, {0,0,0}, {0,0,0}}
    };
    int index;
    if (!rgb || light < 0 || light >= 6 ||
        set9 < 0 || set9 >= 13 || set10 < 0 || set10 >= 13) return;
    for (index = 0; index < 256; ++index) {
        /* Bit 4 selects the host's separate non-viewport palette bank. */
        if (index & 16) continue;
        if ((index & 15) == 9) memcpy(rgb[index], colors[set9][light], 3);
        if ((index & 15) == 10) memcpy(rgb[index], colors[set10][light], 3);
    }
}

#endif
