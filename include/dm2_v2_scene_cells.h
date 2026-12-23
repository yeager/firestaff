#ifndef FIRESTAFF_DM2_V2_SCENE_CELLS_H
#define FIRESTAFF_DM2_V2_SCENE_CELLS_H

#include "dm2_v1_dungeon_loader.h"
#include <stdint.h>

#define DM2_V2_SCENE_CELL_COUNT 15

/* Read-only V2 geometry input. The caller must pass the authenticated live
 * dungeon owner and a current party pose from the V1 runtime. This adapter
 * does not choose a map, mutate records, or substitute procedural tiles. */
typedef struct DM2_V2_SceneCell {
    int16_t map_x;
    int16_t map_y;
    int16_t right;
    int16_t forward;
    uint16_t raw_tile;
    int16_t square_type;
    uint8_t valid;
} DM2_V2_SceneCell;

typedef struct DM2_V2_SceneCells {
    int16_t map;
    int16_t party_x;
    int16_t party_y;
    uint8_t party_dir;
    uint8_t valid_count;
    DM2_V2_SceneCell cells[DM2_V2_SCENE_CELL_COUNT];
    /* Forward -1..3, then right -1..1; the first nine keep their indices. */
    uint32_t source_hash;
} DM2_V2_SceneCells;

/* Returns zero when the map/pose is invalid. Edge cells are marked invalid;
 * no out-of-range tile is interpreted as a wall or floor. */
int dm2_v2_scene_capture_cells(const DM2_V1_DungeonData *dungeon,
    int map, int party_x, int party_y, int party_dir,
    DM2_V2_SceneCells *out);

/* Relate a source wall panel's SKProject view-cell identity to the captured
 * tile. This identifies the owning square only; projected panel pixels do
 * not establish a physical face or texture UVs. Returns NULL for side cells
 * outside the 3x5 capture or non-wall tiles. */
const DM2_V2_SceneCell *dm2_v2_scene_wall_cell_for_skproject(
    const DM2_V2_SceneCells *cells, unsigned skproject_cell);

/* Query the full 23-cell SKProject source window directly from the mounted
 * dungeon. Side cells can lie beyond the bounded 3x5 geometry capture. The
 * output identifies an original wall tile, not face geometry or UVs. */
int dm2_v2_scene_capture_skproject_wall_cell(
    const DM2_V1_DungeonData *dungeon, int map, int party_x, int party_y,
    int party_dir, unsigned skproject_cell, DM2_V2_SceneCell *out);

typedef enum DM2_V2_SceneWallCellKind {
    DM2_V2_SCENE_WALL_CELL_NONE = 0,
    DM2_V2_SCENE_WALL_CELL_MAP = 1,
    DM2_V2_SCENE_WALL_CELL_BOUNDARY_SENTINEL = 2
} DM2_V2_SceneWallCellKind;

/* Preserve the source distinction between an actual map wall and a 0xe0
 * out-of-map view sentinel. A sentinel is not evidence of solid geometry. */
DM2_V2_SceneWallCellKind dm2_v2_scene_query_skproject_wall_cell(
    const DM2_V1_DungeonData *dungeon, int map, int party_x, int party_y,
    int party_dir, unsigned skproject_cell, DM2_V2_SceneCell *out);

#endif
