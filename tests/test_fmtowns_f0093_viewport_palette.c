#include "csb_v1_fmtowns_f0093_viewport_palette.h"
#include <stdio.h>

#ifdef BASELINE
/* The former frame palette path never applied F0695 replacements. */
static void baseline_palette(uint8_t rgb[256][3], int light, int set9, int set10)
{
    (void)rgb; (void)light; (void)set9; (void)set10;
}
#define csb_v1_fmtowns_f0093_viewport_palette baseline_palette
#endif

int main(void)
{
    uint8_t rgb[256][3];
    memset(rgb, 0x55, sizeof(rgb));
    csb_v1_fmtowns_f0093_viewport_palette(rgb, 2, 8, 4);
    if (memcmp(rgb[9], (uint8_t[]){40,24,0}, 3) ||
        memcmp(rgb[10], (uint8_t[]){0,0,24}, 3) ||
        memcmp(rgb[25], (uint8_t[]){0x55,0x55,0x55}, 3) ||
        memcmp(rgb[8], (uint8_t[]){0x55,0x55,0x55}, 3) ||
        memcmp(rgb[41], (uint8_t[]){40,24,0}, 3)) {
        fprintf(stderr, "F0695 viewport palette mismatch\n");
        return 1;
    }
    csb_v1_fmtowns_f0093_viewport_palette(rgb, 5, 8, 12);
    if (memcmp(rgb[9], (uint8_t[]){16,0,0}, 3) ||
        memcmp(rgb[10], (uint8_t[]){8,0,0}, 3)) return 2;
    {
        uint8_t rows[6][16][3] = {{{0}}};
        uint8_t destination[16][3];
        memset(destination, 0x55, sizeof(destination));
        rows[3][7][0] = 27u;
        rows[3][8][0] = 36u;
        rows[2][7][1] = 36u;
        csb_v1_fmtowns_apply_dungeon_palette(destination, rows, 2);
        csb_v1_fmtowns_apply_dungeon_palette(destination, rows, 3);
        /* Missing 0x17 survives from LIGHT2; duplicate 0x18 uses the
         * second source entry. The next full row replaces both. */
        if (memcmp(destination[7], rows[2][7], 3u) ||
            memcmp(destination[8], rows[3][8], 3u)) return 3;
        csb_v1_fmtowns_apply_dungeon_palette(destination, rows, 5);
        if (memcmp(destination[7], rows[5][7], 3u)) return 4;
        {
            uint8_t other_session[16][3] = {{0}};
            rows[0][7][2] = 63u;
            /* Source ticks advance even if the host skips presentation.
             * A separate session starts with zeroed G8183 registers. */
            csb_v1_fmtowns_apply_dungeon_palette(destination, rows, 0);
            csb_v1_fmtowns_apply_dungeon_palette(destination, rows, 3);
            csb_v1_fmtowns_apply_dungeon_palette(other_session, rows, 3);
            if (destination[7][2] != 63u ||
                memcmp(other_session[7], (uint8_t[]){0,0,0}, 3u)) return 5;
            /* Inventory C08 writes LIGHT0; F0097(C2) while paused and
             * repeated host presentation perform no palette writes. */
            csb_v1_fmtowns_apply_dungeon_palette(other_session, rows, 0);
            if (other_session[7][2] != 63u) return 6;
            csb_v1_fmtowns_apply_dungeon_palette(other_session, rows, 3);
            if (other_session[7][2] != 63u) return 7;
        }
    }
    {
        uint8_t rows[6][16][3] = {{{0}}};
        uint8_t registers[16][3] = {{0}};
        uint8_t saved[16][3];
        rows[0][9][0] = 11;
        rows[0][10][0] = 12;
        rows[3][8][0] = 33;
        /* F0097(C1) writes the F0093 replacement colors. */
        csb_v1_fmtowns_apply_replaced_dungeon_palette(registers, rows, 2, 8, 4);
        if (memcmp(registers[9], (uint8_t[]){40,24,0}, 3) ||
            memcmp(registers[10], (uint8_t[]){0,0,24}, 3)) return 8;
        memcpy(saved, registers, sizeof(saved));
        /* F0093 changes the source tables, but C2 during rest/freeze
         * retains the displayed registers, even if presentation is skipped. */
        csb_v1_fmtowns_f0093_viewport_palette(rgb, 2, 4, 8);
        if (memcmp(registers, saved, sizeof(saved))) return 9;
        /* C0 selects C08_INVENTORY without F0093 replacements. */
        csb_v1_fmtowns_apply_dungeon_palette(registers, rows, 0);
        if (registers[9][0] != 11 || registers[10][0] != 12) return 10;
        /* The next C1 installs the new map's replacements, even with no
         * intervening host presentation. LIGHT3 omits register 7. */
        registers[7][0] = 63;
        csb_v1_fmtowns_apply_replaced_dungeon_palette(registers, rows, 3, 4, 8);
        if (registers[7][0] != 63 || registers[8][0] != 33 ||
            memcmp(registers[9], (uint8_t[]){0,0,16}, 3) ||
            memcmp(registers[10], (uint8_t[]){32,16,0}, 3)) return 11;
    }
    return 0;
}
