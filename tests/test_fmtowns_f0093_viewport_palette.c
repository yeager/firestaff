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
    return 0;
}
