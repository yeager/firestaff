#ifndef FIRESTAFF_DM2_V2_SCENE_WALL_BINDINGS_H
#define FIRESTAFF_DM2_V2_SCENE_WALL_BINDINGS_H

#include "dm2_v2_scene_mesh.h"
#include "dm2_v2_live_wall_batch.h"

/* Index by mesh instance, then shader face order (+X,-X,+Y,-Y,+Z,-Z).
 * -1 means the accepted source frame supplied no material for that face.
 * This is an identity receipt, not a UV or texture projection. */
typedef struct DM2_V2_SceneWallBindings {
    int8_t panel_index[DM2_V2_SCENE_CELL_COUNT][6];
    uint8_t count;
    uint32_t source_hash;
    uint32_t wall_plan_hash;
} DM2_V2_SceneWallBindings;

int dm2_v2_scene_bind_wall_panels(const DM2_V2_SceneCells *cells,
    const DM2_V2_SceneMesh *mesh, const DM2_V2_LiveWallBatch *batch,
    DM2_V2_SceneWallBindings *out);

#endif
