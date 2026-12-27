#include "dm2_v2_scene_wall_bindings.h"
#include <string.h>

int dm2_v2_scene_bind_wall_panels(const DM2_V2_SceneCells *cells,
    const DM2_V2_SceneMesh *mesh, const DM2_V2_LiveWallBatch *batch,
    DM2_V2_SceneWallBindings *out)
{
    DM2_V2_SceneWallBindings result;
    unsigned p, i, face;
    if (!cells || !mesh || !batch || !out || !cells->source_hash ||
        mesh->source_hash != cells->source_hash ||
        cells->party_dir > 3u || cells->valid_count > DM2_V2_SCENE_CELL_COUNT ||
        mesh->count > DM2_V2_SCENE_CELL_COUNT ||
        !batch->pose_valid || batch->map != cells->map ||
        batch->party_x != cells->party_x ||
        batch->party_y != cells->party_y ||
        batch->party_dir != cells->party_dir ||
        !batch->frame_generation || !batch->wall_plan_hash ||
        batch->count > DM2_V2_LIVE_WALL_BATCH_MAX) return 0;
    memset(&result, 0xff, sizeof(result));
    result.count = mesh->count;
    result.source_hash = cells->source_hash;
    result.wall_plan_hash = batch->wall_plan_hash;
    for (p = 0; p < batch->count; ++p) {
        const DM2_V2_WallMaterialSnapshot *panel = batch->panels[p];
        const DM2_V2_SceneCell *cell;
        unsigned source_cell;
        if (!panel) return 0;
        source_cell = panel->skproject_cell;
        /* SKULLWIN/dm2data.cpp:634-642 table1d6ad0 and
         * c_gui_vp.cpp:6703-6713 DM2_DRAW_WALL_TILE:
         * centers 0/3/6/11, left 1/4/7/12, right 2/5/8/13.
         * 9/10/14+ lie outside the authenticated 3x5 mesh. */
        if (source_cell >= 14u || source_cell == 9u || source_cell == 10u)
            continue;
        cell = dm2_v2_scene_wall_cell_for_skproject(cells, source_cell);
        if (!cell) continue;
        face = source_cell == 0u || source_cell == 3u ||
            source_cell == 6u || source_cell == 11u ? 5u :
            source_cell == 1u || source_cell == 4u ||
            source_cell == 7u || source_cell == 12u ? 0u : 1u;
        for (i = 0; i < mesh->count; ++i) {
            const DM2_V2_SceneMeshInstance *instance = &mesh->instances[i];
            if (instance->kind != DM2_V2_SCENE_MESH_WALL ||
                instance->source_x != cell->map_x ||
                instance->source_y != cell->map_y) continue;
            if (instance->source_tile != cell->raw_tile ||
                !(instance->face_mask & (1u << face)) ||
                result.panel_index[i][face] != -1) return 0;
            result.panel_index[i][face] = (int8_t)p;
            break;
        }
        if (i == mesh->count) return 0;
    }
    *out = result;
    return 1;
}
