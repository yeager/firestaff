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
    uint16_t source_record_handle;
    uint16_t source_record_word2;
    uint16_t door_gfx_index;
    uint32_t panel_image_receipt_hash;
    uint8_t state;
    uint8_t open_pct;
    uint8_t cell_index;
    uint8_t record_source_bound;
    uint8_t gfx_source_bound;
    uint8_t panel_image_source_bound;
    uint8_t panel_image_field;
    uint8_t panel_image_fallback;
    uint8_t record_type;
    uint8_t opening_dir;
    uint8_t ornament_index;
    uint8_t button;
    uint8_t button_state;
} DM2_V2_SceneDoor;

typedef struct DM2_V2_SceneDoors {
    DM2_V2_SceneDoor doors[DM2_V2_SCENE_CELL_COUNT];
    uint8_t count;
    uint16_t unresolved_mask; /* type-4 tiles without a valid live state */
    uint16_t record_unresolved_mask; /* live door without a valid DB0 record */
    uint16_t gfx_unresolved_mask; /* DB0 type without a mounted map graphics slot */
    uint16_t panel_image_unresolved_mask; /* visible closed panel without GDAT image */
    uint32_t source_hash;
} DM2_V2_SceneDoors;

/* A closed panel in the scene's unit-cell coordinate system. The unit
 * dimensions are a provisional 3D presentation convention; source image
 * cropping and opening motion remain separate. */
typedef struct DM2_V2_SceneDoorPanelPose {
    float center[3];
    float width;
    float height;
} DM2_V2_SceneDoorPanelPose;

/* Derive only a closed, fully sourced panel's cell center. Moving/open
 * doors and missing DB0/GDAT identities remain unresolved. */
int dm2_v2_scene_door_panel_pose(const DM2_V2_SceneDoor *door,
    DM2_V2_SceneDoorPanelPose *out);

/* Provisional unit-cell leaves clipped to the doorway. UVs refer to the
 * complete closed panel, in top-left image coordinates. */
typedef struct DM2_V2_SceneDoorLeaf {
    float center[3];
    float width, height;
    float uv[4]; /* left, top, right, bottom */
} DM2_V2_SceneDoorLeaf;

typedef struct DM2_V2_SceneDoorLeaves {
    unsigned count;
    DM2_V2_SceneDoorLeaf leaves[2];
} DM2_V2_SceneDoorLeaves;

/* Source direction 0 splits horizontally, 1 lifts vertically. The source
 * states advance in quarters. Open and destroyed doors have no leaves.
 * Returns zero when the source identity or state is unresolved. */
int dm2_v2_scene_door_leaf_poses(const DM2_V2_SceneDoor *door,
    DM2_V2_SceneDoorLeaves *out);

/* Only source type-4 cells with live states 0..5 become door receipts.
 * This does not resolve door geometry, assets, controls, or record overlays. */
int dm2_v2_scene_capture_doors(const DM2_V2_SceneCells *cells,
    DM2_V2_DoorStateQuery query, void *context, DM2_V2_SceneDoors *out);

#endif
