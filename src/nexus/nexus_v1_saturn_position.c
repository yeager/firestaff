#include "nexus_v1_saturn_position.h"
#include "nexus_v1_movement.h"

#include <limits.h>
#include <stddef.h>

static int32_t position_axis(int16_t grid, int32_t offset)
{
    /* SH-2 0x0601abd4..0x0601ac02 multiplies the signed grid
     * word by 0x14000 and the offset by 0x400 in 16.16. */
    int64_t scaled = offset / 64;
    int64_t sum;
    uint32_t word;
    if (offset < 0 && offset % 64 != 0) --scaled;
    sum = (int64_t)grid * 0x14000 + scaled + 0xa000;
    word = (uint32_t)sum;
    if (word > INT32_MAX) return (int32_t)((int64_t)word - INT64_C(4294967296));
    return (int32_t)word;
}

int nexus_v1_saturn_position(int16_t grid_x, int16_t grid_z,
                              int32_t offset_x, int32_t offset_z,
                              int32_t output_xz[2])
{
    if (!output_xz) return 0;
    output_xz[0] = position_axis(grid_x, offset_x);
    output_xz[1] = position_axis(grid_z, offset_z);
    return 1;
}

/* 0601ac24 adds sin(angle) to X and cos(angle) to Z. The retail
 * North and East captures establish the signs of the grid axes. */
int nexus_v1_saturn_heading_direction(uint16_t heading, int *direction)
{
    int result;
    if (!direction) return 0;
    switch (heading) {
    case 0x8000: result = NEXUS_DIR_NORTH; break;
    case 0x4000: result = NEXUS_DIR_EAST; break;
    case 0x0000: result = NEXUS_DIR_SOUTH; break;
    case 0xc000: result = NEXUS_DIR_WEST; break;
    default: return 0;
    }
    *direction = result;
    return 1;
}

int nexus_v1_saturn_direction_heading(int direction, uint16_t *heading)
{
    static const uint16_t values[4] = {0x8000, 0x4000, 0x0000, 0xc000};
    if (!heading || direction < NEXUS_DIR_NORTH || direction > NEXUS_DIR_WEST)
        return 0;
    *heading = values[direction];
    return 1;
}
