#include "nexus_v1_live_grid_center.h"

int nexus_v1_live_grid_center(const int32_t world_xz[2],
                                uint8_t map_width, uint8_t map_height,
                                int16_t output_xz[2])
{
    uint32_t x, z;
    if (!world_xz || !output_xz || !map_width || !map_height ||
        world_xz[0] < 0 || world_xz[1] < 0) return 0;
    /* Normalized offsets are in [-0x280000, 0x280000). The source
     * conversion shifts them right six bits and adds the cell center
     * 0xA000. Each resulting position lies within its 0x14000-wide cell.
     */
    x = (uint32_t)world_xz[0] / 0x14000u;
    z = (uint32_t)world_xz[1] / 0x14000u;
    if (x >= map_width || z >= map_height) return 0;
    output_xz[0] = (int16_t)x;
    output_xz[1] = (int16_t)z;
    return 1;
}
