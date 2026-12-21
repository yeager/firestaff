#ifndef NEXUS_V1_SCENE_PLACEMENT_LIST_H
#define NEXUS_V1_SCENE_PLACEMENT_LIST_H
#include <stddef.h>
#include <stdint.h>
#include "nexus_v1_floor_decoration_placement.h"

typedef enum {
    NEXUS_V1_PLACEMENT_FLAT = 0,
    NEXUS_V1_PLACEMENT_STRUCTURE1E = 1,
    NEXUS_V1_PLACEMENT_FLOOR_DECORATION = 2,
    NEXUS_V1_PLACEMENT_FLOOR_TEXTURE = 3,
    NEXUS_V1_PLACEMENT_STRUCTURE1F12 = 4
} Nexus_V1_PlacementFamily;

typedef struct {
    uint32_t family, source_index, mesh_index, next;
    uint32_t grid_x, grid_z, grid_rotation;
    int32_t position[3];
    uint16_t angles[3];
    /* Full Structure1A resource-cache key for flat placements. */
    uint16_t resource_key;
} Nexus_V1_ScenePlacement;

/* Enumerate supported flat-ground source placements in the inclusive grid
 * rectangle. The order follows the title's observed row, cell and family
 * order. UINT32_MAX terminates the next-index chain. Flat entries retain
 * their full resource-cache key in resource_key.
 * This excludes the root and unsupported placement forms. The caller supplies
 * visibility bounds and authenticates the DGN. Query with NULL output and
 * zero capacity. An insufficient output capacity leaves output unchanged. */
int nexus_v1_scene_placement_list(const uint8_t *dgn, size_t size,
    unsigned x0, unsigned z0, unsigned x1, unsigned z1,
    Nexus_V1_ScenePlacement *output, size_t capacity, size_t *count);
/* Resolve the first three linked placement groups and the floor group offset. */
int nexus_v1_scene_slot_layout(const uint8_t *dgn, size_t size,
    uint32_t *floor_offset, uint32_t *slot_count);
/* Use live S1F slots, 64 row heads and a 64-by-64 grid.
 * The caller validates the spans in work RAM. */
int nexus_v1_scene_placement_list_live(const uint8_t *dgn, size_t size,
    unsigned x0, unsigned z0, unsigned x1, unsigned z1,
    const uint8_t *slots, const uint8_t *rows, const uint8_t *grid,
    Nexus_V1_ScenePlacement *output, size_t capacity, size_t *count);
/* Include texture-backed floor slots in the same live row and cell order.
 * Their mesh_index is the Structure2 image ID. Position and angles require
 * the separate terrain-bound texture builder. The generic placement transform
 * rejects this family. */
int nexus_v1_scene_placement_list_live_with_textures(const uint8_t *dgn, size_t size,
    unsigned x0, unsigned z0, unsigned x1, unsigned z1,
    const uint8_t *slots, const uint8_t *rows, const uint8_t *grid,
    Nexus_V1_ScenePlacement *output, size_t capacity, size_t *count);
/* Include type-0x12 slots in live cell order after the floor group. Their
 * mesh_index records the procedural kind and their position is unresolved. */
int nexus_v1_scene_placement_list_live_with_procedural(const uint8_t *dgn, size_t size,
    unsigned x0, unsigned z0, unsigned x1, unsigned z1,
    const uint8_t *slots, const uint8_t *rows, const uint8_t *grid,
    Nexus_V1_ScenePlacement *output, size_t capacity, size_t *count);
/* Enumerate texture-backed floor slots in live row order. The caller
 * validates all RAM spans and keeps them stable during the call. Query with
 * NULL output and zero capacity. Insufficient capacity leaves output unchanged. */
int nexus_v1_scene_floor_texture_list_live(const uint8_t *dgn, size_t size,
    unsigned x0, unsigned z0, unsigned x1, unsigned z1,
    const uint8_t *slots, const uint8_t *rows, const uint8_t *grid,
    Nexus_V1_FloorTexturePlacement *output, size_t capacity, size_t *count);

typedef struct {
    uint32_t source_index, slot_index;
    uint8_t grid_x, grid_z, kind;
    uint8_t record[16];
} Nexus_V1_Structure1F12Placement;

/* Enumerate the live type-0x12 group in scene order. The record retains the
 * live slot's first 16 bytes. The caller validates the RAM spans. */
int nexus_v1_structure1f12_list_live(const uint8_t *dgn, size_t size,
    unsigned x0, unsigned z0, unsigned x1, unsigned z1,
    const uint8_t *slots, const uint8_t *rows, const uint8_t *grid,
    Nexus_V1_Structure1F12Placement *output, size_t capacity, size_t *count);
/* Compose a supported placement with the supplied parent matrix using the
 * source node's rotation order. The caller supplies the retail DM.BIN trig
 * table. Output is unchanged on failure. */
int nexus_v1_scene_placement_transform(const Nexus_V1_ScenePlacement *placement,
    const uint8_t *dm_bin, size_t dm_size, const int32_t parent[12],
    int32_t output[12]);
/* Append a supported source placement to the traversal pool. The caller
 * supplies the resolved mesh address, node header and allocation order. */
int nexus_v1_scene_placement_append(const Nexus_V1_ScenePlacement *placement,
    uint16_t header_word, uint32_t mesh_address, uint8_t *pool, size_t pool_size,
    uint32_t base, size_t *used, uint32_t parent, int sibling,
    uint32_t *out_address);
#endif
