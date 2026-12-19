#ifndef CSB_V1_FMTOWNS_F0093_VIEWPORT_PALETTE_H
#define CSB_V1_FMTOWNS_F0093_VIEWPORT_PALETTE_H

#include <stdint.h>
#include <string.h>

/* F0694 writes COLOR_DEF entries by their Index, stopping at 0xff.
 * G8154_LIGHT3 contains 0x18 twice and no 0x17. The last write wins,
 * while the omitted register retains its previous value. */
static inline void csb_v1_fmtowns_apply_dungeon_palette(
    uint8_t destination[16][3], const uint8_t rows[6][16][3], int light)
{
    int color;
    if (!destination || !rows || light < 0 || light >= 6) return;
    for (color = 0; color < 16; ++color) {
        const int index = light == 3 && color == 7 ? 8 : color;
        memcpy(destination[index], rows[light][color], 3u);
    }
}

/* ReDMCSB DRAWVIEW.C G8175_CREAT_PAL and F0695. Each set supplies
 * six RGB6 values written to the corresponding viewport palette rows. */
static inline const uint8_t (*csb_v1_fmtowns_f0093_colors(void))[6][3]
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
    return colors;
}

static inline void csb_v1_fmtowns_f0093_viewport_palette(
    uint8_t rgb[256][3], int light, int set9, int set10)
{
    const uint8_t (*colors)[6][3] = csb_v1_fmtowns_f0093_colors();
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

/* F0097(C1) selects a source light row and then the F0093 replacements
 * from G8151..G8156. C0 selects C08 without replacements; C2 writes
 * nothing. Keep this at source execution, independent of host presentation. */
static inline void csb_v1_fmtowns_apply_replaced_dungeon_palette(
    uint8_t registers[16][3], const uint8_t rows[6][16][3],
    int light, int set9, int set10)
{
    const uint8_t (*colors)[6][3] = csb_v1_fmtowns_f0093_colors();
    if (!registers || !rows || light < 0 || light >= 6) return;
    csb_v1_fmtowns_apply_dungeon_palette(registers, rows, light);
    if (set9 < 0 || set9 >= 13 || set10 < 0 || set10 >= 13) return;
    memcpy(registers[9], colors[set9][light], 3u);
    memcpy(registers[10], colors[set10][light], 3u);
}

#endif
