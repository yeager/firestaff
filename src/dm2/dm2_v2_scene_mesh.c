#include "dm2_v2_scene_mesh.h"
#include <string.h>

int dm2_v2_scene_build_mesh(const DM2_V2_SceneCells *cells,
                            DM2_V2_SceneMesh *out)
{
    int i;
    if (out) memset(out, 0, sizeof(*out));
    if (!cells || !out || !cells->source_hash ||
        cells->valid_count > DM2_V2_SCENE_CELL_COUNT)
        return 0;
    out->source_hash = cells->source_hash;
    for (i = 0; i < DM2_V2_SCENE_CELL_COUNT; ++i) {
        const DM2_V2_SceneCell *cell = &cells->cells[i];
        DM2_V2_SceneMeshInstance *instance;
        if (!cell->valid) {
            out->invalid_mask |= (uint16_t)(1u << i);
            continue;
        }
        out->record_overlay_unresolved_mask |= (uint16_t)(1u << i);
        if (cell->square_type != 0 && cell->square_type != 1) {
            out->unresolved_mask |= (uint16_t)(1u << i);
            continue;
        }
        instance = &out->instances[out->count++];
        instance->kind = cell->square_type == 0 ?
            DM2_V2_SCENE_MESH_WALL : DM2_V2_SCENE_MESH_FLOOR;
        instance->source_x = cell->map_x;
        instance->source_y = cell->map_y;
        instance->source_tile = cell->raw_tile;
        instance->center[0] = (float)cell->right;
        instance->center[2] = (float)cell->forward;
        instance->size[0] = 1.0f;
        instance->size[2] = 1.0f;
        if (instance->kind == DM2_V2_SCENE_MESH_WALL) {
            instance->center[1] = 0.0f;
            instance->size[1] = 1.0f;
        } else {
            /* Top of the slab aligns with the base of a unit wall. */
            instance->center[1] = -0.525f;
            instance->size[1] = 0.05f;
        }
    }
    return 1;
}
