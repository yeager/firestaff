#ifndef FIRESTAFF_DM2_V2_SCENE_DOORS_H
#define FIRESTAFF_DM2_V2_SCENE_DOORS_H

#include "dm2_v2_scene_cells.h"
#include <stdint.h>

/* A read-only adapter for dm2_v1_runtime_get_door_state(level, x, y).
 * The caller supplies the live runtime query and its context. */
typedef int (*DM2_V2_DoorStateQuery)(void *context, int map, int x, int y);

typedef struct DM2_V2_SceneDoor {
    int16_t source_x;
    int16_t source_y;
    int16_t right;
    int16_t forward;
    uint16_t source_tile;
    uint8_t state;
    uint8_t open_pct;
    uint8_t cell_index;
} DM2_V2_SceneDoor;

typedef struct DM2_V2_SceneDoors {
    DM2_V2_SceneDoor doors[9];
    uint8_t count;
    uint16_t unresolved_mask; /* type-4 tiles without a valid live state */
    uint32_t source_hash;
} DM2_V2_SceneDoors;

/* Only source type-4 cells with live states 0..5 become door receipts.
 * This does not resolve door geometry, assets, controls, or record overlays. */
int dm2_v2_scene_capture_doors(const DM2_V2_SceneCells *cells,
    DM2_V2_DoorStateQuery query, void *context, DM2_V2_SceneDoors *out);

#endif
