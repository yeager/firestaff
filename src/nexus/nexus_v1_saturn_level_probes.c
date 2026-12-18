#include "nexus_v1_dungeon.h"

/* SH-2 06019100..060191ee copies the initial moved placement to each probe.
 * 06019454 selects the destination cell before the reverse-path bounds test.
 * The original cell bytes and bounds table are retained by the DGN loader. */
int nexus_v1_level_saturn_collision_probes(const Nexus_V1_Level *level,
    const uint8_t *origin, size_t origin_size, const uint8_t *dm, size_t dm_size,
    uint16_t angle, int32_t initial_scale, int32_t probe_scale,
    Nexus_V1_SaturnLevelProbes *output)
{
    Nexus_V1_SaturnLevelProbes result = {0};
    uint8_t initial[16];
    unsigned i;
    if (!level || !level->saturn_source_cells_bound || !origin || origin_size < 16 ||
        !dm || !output || level->width <= 0 || level->width > NEXUS_MAX_MAP_SIZE ||
        level->height <= 0 || level->height > NEXUS_MAX_MAP_SIZE || initial_scale < 0 || probe_scale < 0)
        return 0;
    result.initial_status = nexus_v1_saturn_move_scaled_placement(origin,
        origin_size, (uint8_t)level->width, (uint8_t)level->height,
        dm, dm_size, angle, initial_scale, initial, sizeof(initial));
    if (result.initial_status < 0) return 0;
    for (i = 0; i < 5; ++i) {
        uint8_t destination[16], cell[NEXUS_DGN_STRUCTURE1B_CELL_BYTES];
        Nexus_V1_SaturnCellBounds bounds;
        int x, z, status, kind, rejected;
        status = nexus_v1_saturn_collision_probe_placement(initial, sizeof(initial),
            (uint8_t)level->width, (uint8_t)level->height, dm, dm_size,
            angle, probe_scale, i, destination, sizeof(destination));
        if (status < 0) return 0;
        x = ((int)destination[0] << 8) | destination[1];
        z = ((int)destination[2] << 8) | destination[3];
        if (nexus_v1_level_saturn_source_cell(level, x, z, cell) != 0) return 0;
        rejected = nexus_v1_saturn_collision_cell_rejected(cell, sizeof(cell),
            destination, sizeof(destination), origin, origin_size);
        if (rejected < 0) return 0;
        result.hits[i] = -1;
        result.secondary[i] = 0xffffU;
        if (rejected || ((cell[1] & 1U) && (cell[2] & 0xf0U) == 0x10U)) continue;
        kind = nexus_v1_level_saturn_cell_bounds(level, x, z, &bounds);
        if (kind < 0) return 0;
        if (kind == 0)
            result.hits[i] = nexus_v1_saturn_cell_motion_collision(destination,
                sizeof(destination), origin, origin_size, &bounds);
        /* 0601b1a0..0601b1a6 writes the cell's low seven bits to the
         * scratch word. 06019248 retains it only for a hit. */
        if (result.hits[i] != -1 && (cell[1] & 1U))
            result.secondary[i] = cell[3] & 0x7fU;
    }
    *output = result;
    return 1;
}
