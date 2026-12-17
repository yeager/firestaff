#ifndef NEXUS_V1_LIVE_GRID_CENTER_H
#define NEXUS_V1_LIVE_GRID_CENTER_H

#include <stdint.h>

/* Recover the grid cell of an already normalized entity world position.
 * The caller must establish the same normalization and map dimensions as
 * the retail movement state. This cannot recover the lost offset bits or
 * establish that an arbitrary world position has a normalized owner.
 * Output is unchanged on failure.
 */
int nexus_v1_live_grid_center(const int32_t world_xz[2],
                                uint8_t map_width, uint8_t map_height,
                                int16_t output_xz[2]);
#endif
