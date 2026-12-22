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
    *snapshot = next_snapshot;
    *mesh = next_mesh;
    return 1;
}
