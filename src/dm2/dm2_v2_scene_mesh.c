#include "dm2_v2_scene_mesh.h"
#include <string.h>

static int known_floor(const DM2_V2_SceneCells *cells, int forward, int right)
{
    int index;
    const DM2_V2_SceneCell *cell;
    if (forward < -1 || forward > 3 || right < -1 || right > 1) return 0;
    /* dm2_v2_scene_capture_cells stores forward-major rows of three. */
    index = (forward + 1) * 3 + right + 1;
    cell = &cells->cells[index];
    return cell->valid && cell->square_type == 1;
}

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
            /* Draw only faces toward a known floor. Unknown and special
             * neighbors cannot establish an exposed surface. */
            if (known_floor(cells, cell->forward, cell->right + 1))
                instance->face_mask |= DM2_V2_SCENE_FACE_POS_X;
            if (known_floor(cells, cell->forward, cell->right - 1))
                instance->face_mask |= DM2_V2_SCENE_FACE_NEG_X;
            if (known_floor(cells, cell->forward + 1, cell->right))
                instance->face_mask |= DM2_V2_SCENE_FACE_POS_Z;
            if (known_floor(cells, cell->forward - 1, cell->right))
                instance->face_mask |= DM2_V2_SCENE_FACE_NEG_Z;
        } else {
            /* Top of the slab aligns with the base of a unit wall. */
            instance->center[1] = -0.525f;
            instance->size[1] = 0.05f;
            instance->face_mask = DM2_V2_SCENE_FACE_POS_Y;
        }
    }
    return 1;
}
