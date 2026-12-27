#include "csb_v22_wide_scene.h"
#include "csb_v22_door_source.h"

static int read_square(void *context, int level, int x, int y)
{
    return csb_v1_dungeon_f0151_get_square_pc34(context, level, x, y);
}

static int read_door_set(void *context, int level, int x, int y)
{
    return csb_v22_door_set_from_dungeon(context, level, x, y);
}

static int prepare(
    const CSB_V1_RuntimeProfile *runtime, int width, int height,
    const CSB_V22_AtlasRect rects[CSB_V22_F31_SURFACE_COUNT],
    CSB_V22_WideScene *workspace, int full)
{
    if (!workspace) return 0;
    workspace->valid = 0;
    workspace->unresolved_groups = 0;
    if (!runtime || !rects || !runtime->dungeon_handle ||
        (runtime->variant_id != CSB_V1_VARIANT_FMTOWNS_EN &&
         runtime->variant_id != CSB_V1_VARIANT_FMTOWNS_JA) ||
        runtime->current_level < 0 ||
        runtime->current_level >= runtime->dungeon_handle->level_count ||
        width <= 0 || height <= 0 || (int64_t)width * 5 < (int64_t)height * 8 ||
        (int64_t)width * 9 > (int64_t)height * 32 ||
        !csb_v22_scene_snapshot_build_with_doors(
            read_square, csb_v22_door_vertical_from_dungeon,
            runtime->dungeon_handle, runtime->current_level, runtime->party_x,
            runtime->party_y, runtime->party_dir, &workspace->snapshot) ||
        !csb_v22_wide_cells_build(read_square, runtime->dungeon_handle,
            runtime->current_level, runtime->party_x, runtime->party_y,
            runtime->party_dir, width, height, &workspace->cells) ||
        !csb_v22_wide_mesh_build(&workspace->cells, runtime->current_level,
            runtime->party_dir, csb_v22_door_vertical_from_dungeon,
            read_door_set, runtime->dungeon_handle, &workspace->mesh) ||
        !(full ? csb_v22_wide_draw_packet_build(&workspace->mesh, rects,
                     &workspace->packet) :
                 csb_v22_wide_visible_packet_build(&workspace->cells,
                     &workspace->mesh, rects, &workspace->packet)) ||
        !csb_v22_wide_things_collect_pc34(runtime->dungeon_handle,
            &workspace->cells, &workspace->snapshot, &workspace->things))
        return 0;

    /* Use the same live-group owner as the source-framed path. A group
     * outside the active simulation set cannot safely be inferred from its
     * static record. Keep it unresolved for the presentation caller. */
    for (int i = 0; i < workspace->things.count; ++i) {
        CSB_V22_SceneThings one, resolved;
        if (workspace->things.items[i].type != 4) continue;
        one.count = 1;
        one.items[0] = workspace->things.items[i];
        if (!csb_v22_scene_things_resolve_active_groups_pc34(
                runtime, &one, &resolved)) {
            ++workspace->unresolved_groups;
            continue;
        }
        workspace->things.items[i] = resolved.items[0];
    }
    workspace->valid = 1;
    return 1;
}

int csb_v22_wide_scene_prepare(
    const CSB_V1_RuntimeProfile *runtime, int width, int height,
    const CSB_V22_AtlasRect rects[CSB_V22_F31_SURFACE_COUNT],
    CSB_V22_WideScene *workspace)
{
    return prepare(runtime, width, height, rects, workspace, 0);
}

int csb_v22_wide_scene_prepare_full(
    const CSB_V1_RuntimeProfile *runtime, int width, int height,
    const CSB_V22_AtlasRect rects[CSB_V22_F31_SURFACE_COUNT],
    CSB_V22_WideScene *workspace)
{
    return prepare(runtime, width, height, rects, workspace, 1);
}
