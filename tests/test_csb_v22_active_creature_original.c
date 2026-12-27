#include "csb_v1_dungeon_loader_pc34_compat.h"
#include "csb_v1_runtime_pc34_compat.h"
#include "csb_v22_mummy_aspect_pc34.h"
#include "csb_v22_scene_snapshot.h"
#include "csb_v22_scene_things_pc34.h"

#include <stdio.h>
#include <stdlib.h>

static int square(void *context, int level, int x, int y)
{
    return csb_v1_dungeon_f0151_get_square_pc34(
        (const CSB_V1_DungeonData *)context, level, x, y);
}

static int verify(const char *path)
{
    CSB_V1_DungeonData dungeon = {0};
    CSB_V1_RuntimeProfile *runtime = NULL;
    CSB_V22_SceneSnapshot snapshot;
    CSB_V22_SceneThings things, resolved;
    CSB_V22_F31_MummyAspect aspect;
    float x, z;
    int mirror, ok = 0;
    if (csb_v1_dungeon_load_from_file(&dungeon, path) != 0) return 0;
    runtime = (CSB_V1_RuntimeProfile *)calloc(1, sizeof(*runtime));
    if (!runtime) goto done;
    csb_v1_runtime_init(runtime, NULL);
    runtime->dungeon_handle = &dungeon;
    runtime->current_level = 1;
    /* ReDMCSB GROUP1.C F0195:788-814 activates the current map's C04s;
     * DUNVIEW.C F0115:5220-5224 then reads each group's live Cells. */
    if (csb_v1_runtime_f0195_group_add_all_active_groups(runtime) != 12 ||
        runtime->active_group_state_count != 12 ||
        !csb_v22_scene_snapshot_build(square, &dungeon, 1, 0, 9, 1,
                                       &snapshot) ||
        !csb_v22_scene_things_collect_pc34(&dungeon, &snapshot, &things) ||
        things.count != 1 || things.items[0].handle != 0x1003u ||
        !csb_v22_scene_things_resolve_active_groups_pc34(
            runtime, &things, &resolved) ||
        !resolved.items[0].active_group_resolved ||
        resolved.items[0].active_cells != 0x2cu ||
        resolved.items[0].active_directions != 0 ||
        !csb_v22_scene_creature_position_pc34(
            &resolved.items[0], 1, 0, &x, &z) ||
        x != 0.75f || z != -0.75f ||
        !csb_v22_scene_creature_position_pc34(
            &resolved.items[0], 1, 1, &x, &z) ||
        x != 1.25f || z != -0.75f ||
        !csb_v22_scene_creature_position_pc34(
            &resolved.items[0], 1, 2, &x, &z) ||
        x != 1.25f || z != -1.25f ||
        !csb_v22_mummy_aspect_for_group_pc34(
            &resolved.items[0], 1, 0, &aspect, &mirror) ||
        aspect != CSB_V22_F31_MUMMY_SIDE || !mirror)
        goto done;
    ok = 1;
done:
    if (runtime) {
        runtime->dungeon_handle = NULL; /* The test owns the dungeon. */
        csb_v1_runtime_cleanup(runtime);
        free(runtime);
    }
    csb_v1_dungeon_free(&dungeon);
    return ok;
}

int main(int argc, char **argv)
{
    if (argc != 3 || !verify(argv[1]) || !verify(argv[2])) {
        fputs("FAIL: CSB V2.2 original active creature placement\n", stderr);
        return 1;
    }
    puts("CSB V2.2 original active creature: 12 map groups, mummy Cells=2c, 3 positions and side aspect (English/Japanese)");
    return 0;
}
