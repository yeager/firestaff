#include "csb_v22_live_scene_pc34.h"

#include "csb_v22_door_source.h"

static int read_runtime_square(void *context, int level, int x, int y)
{
    /* ReDMCSB DUNGEON.C F0151 supplies the source square byte used by
     * F0172; keep the loaded runtime dungeon as the sole scene owner. */
    return csb_v1_dungeon_f0151_get_square_pc34(
        (const CSB_V1_DungeonData *)context, level, x, y);
}

int csb_v22_live_scene_build_pc34(
    const CSB_V1_RuntimeProfile *runtime,
    CSB_V22_SceneSnapshot *snapshot,
    CSB_V22_SceneMesh *mesh)
{
    CSB_V22_SceneSnapshot next_snapshot;
    CSB_V22_SceneMesh next_mesh;
    if (!runtime || !snapshot || !mesh || !runtime->dungeon_handle ||
        runtime->current_level < 0 ||
        runtime->current_level >= runtime->dungeon_handle->level_count ||
        runtime->party_dir < 0 || runtime->party_dir > 3 ||
        !csb_v22_scene_snapshot_build_with_doors(
            read_runtime_square, csb_v22_door_vertical_from_dungeon,
            runtime->dungeon_handle, runtime->current_level,
            runtime->party_x, runtime->party_y, runtime->party_dir,
            &next_snapshot) ||
        !csb_v22_scene_mesh_build(&next_snapshot, &next_mesh)) {
        return 0;
    }
    for (int i = 0; i < next_mesh.quad_count; ++i) {
        CSB_V22_MeshQuad *quad = &next_mesh.quads[i];
        if (quad->surface == CSB_V22_MESH_DOOR ||
            quad->surface == CSB_V22_MESH_DOOR_DESTROYED) {
            const CSB_V22_SnapshotCell *cell =
                &next_snapshot.cells[quad->source_square];
            /* The D1 stair's timber faces use the fixed timber atlas.
             * They do not belong to a door square. */
            if (cell->square_type == 3 && quad->door_shadow_skip == 2)
                continue;
            quad->door_set = csb_v22_door_set_from_dungeon(
                runtime->dungeon_handle, next_snapshot.level, cell->map_x, cell->map_y);
            if (quad->door_set < 0) return 0;
        }
    }
    *snapshot = next_snapshot;
    *mesh = next_mesh;
    return 1;
}
