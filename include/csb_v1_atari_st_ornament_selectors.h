#ifndef CSB_V1_ATARI_ST_ORNAMENT_SELECTORS_H
#define CSB_V1_ATARI_ST_ORNAMENT_SELECTORS_H

#include <stdint.h>

/* ReDMCSB DUNVIEW.C:907-929 G0195/G0196. The ST20/ST21 bytes live in
 * original GRAPHICS.DAT C558 at offsets 3136 and 3124 respectively.
 * PC34 uses different selector values for these same ornament families. */
static const uint8_t csb_atari_st_g0195_floor_sets[9] =
    {0, 0, 0, 0, 2, 0, 0, 2, 0};
static const uint8_t csb_atari_st_g0196_door_sets[12] =
    {0, 1, 1, 1, 0, 2, 3, 1, 2, 2, 1, 1};

#endif
