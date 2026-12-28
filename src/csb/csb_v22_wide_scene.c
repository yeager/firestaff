#include "csb_v22_wide_scene.h"
#include "csb_v22_door_source.h"
#include "csb_v1_boot.h"
#include "csb_v22_source_projection.h"

static int read_square(void *context, int level, int x, int y)
{
    return csb_v1_dungeon_f0151_get_square_pc34(context, level, x, y);
}

static int read_door_set(void *context, int level, int x, int y)
{
    return csb_v22_door_set_from_dungeon(context, level, x, y);
}

/* F31 F0111 draws the front door at C3790, C3760, C3730.
 * A full world-width panel hides outer uprights or boards behind the
 * jambs. Fit the relief to the C726/727, C724/725 and C722/723
 * clear spans. F31 paints the wider door over the frame, while Modern
 * recesses it between the jambs. Apply the same width to
 * the back, edges and moving leaves before building the shadow packet.
 * Keep the floor and ceiling contacts of the world-space panel. */
static void fit_center_panels(CSB_V22_WideScene *scene, int direction,
                              const CSB_V1_F31DoorFrame *doors)
{
    static const float widths[] = {
        155 - (44 + 25), 141 - (65 + 18), 132 - (82 + 10)
    };
    /* F0111 anchors rising leaves at an inclusive bottom row. Convert
     * the source crop to a fraction before fitting the full-size G257
     * texture used at every distance. Atlas V starts at the bottom. */
    float ra_visible[4] = {0}, ra_top_v[4] = {0};
    for (int i = 0; i < CSB_V22_SCENE_SNAPSHOT_CELLS; ++i) {
        const CSB_V22_SnapshotCell *cell = &scene->snapshot.cells[i];
        const int depth = cell->local.depth;
        if (depth < 1 || depth > 3 || cell->local.lateral ||
            cell->door_vertical != 1 || cell->door_state < 1 ||
            cell->door_state > 3) continue;
        static const int panel_width[] = {96, 64, 44};
        static const int panel_height[] = {88, 61, 38};
        DM1_CenterDoorBlitPc34 blits[2];
        if (csb_v1_viewport_f31_center_door_blits_pc34(depth - 1,
                cell->door_state, 1, panel_width[depth-1], panel_height[depth-1],
                blits) == 1) {
            ra_visible[depth] = (float)blits[0].height / panel_height[depth-1];
            /* Atlas bounds are texel centers, so N rows span N-1 intervals. */
            ra_top_v[depth] = (float)(blits[0].height - 1) / (panel_height[depth-1] - 1);
        }
    }
    for (int i = 0; i < scene->mesh.quad_count; ++i) {
        CSB_V22_MeshQuad *quad = &scene->mesh.quads[i];
        if ((quad->surface != CSB_V22_MESH_DOOR &&
             quad->surface != CSB_V22_MESH_DOOR_DESTROYED) ||
             (quad->door_set < 0 || quad->door_set > 3))
            continue;
        const CSB_V22_WideCell *cell = &scene->cells.cells[quad->source_square];
        if (cell->depth < 1 || cell->depth > 3 || cell->lateral != 0 ||
            ((cell->raw_square >> 3) & 1) == (direction & 1)) continue;
        /* Use the near face of give_door_panels_depth, even for the back. */
        const float z = 0.02f - (float)cell->depth;
        const float w = CSB_V22_PROJECTION_A - CSB_V22_PROJECTION_B*z;
        const float scale = widths[cell->depth - 1] * (2.0f*w / 160.0f);
        /* F0111 reflects the full bitmap before clipping. Mapping the
         * cropped coordinates back into that bitmap preserves this order. */
        const int state = cell->raw_square & 7;
        const int flip = doors && quad->door_set == 3 && state >= 1 && state <= 4 &&
            doors->state[cell->depth - 1] == state ? doors->flip[cell->depth - 1] : 0;
        for (int v = 0; v < 4; ++v) {
            CSB_V22_MeshVertex *vertex = &quad->vertices[v];
            vertex->x *= scale;
            if (quad->door_set == 3 && ra_visible[cell->depth] > 0) {
                if (vertex->y < 1) vertex->y = 1 - ra_visible[cell->depth];
                else vertex->v = ra_top_v[cell->depth];
            }
            if (flip & 1) vertex->u = 1 - vertex->u;
            if (flip & 2) vertex->v = 1 - vertex->v;
        }
    }
}

static int prepare(
    const CSB_V1_RuntimeProfile *runtime, int width, int height,
    const CSB_V22_AtlasRect rects[CSB_V22_F31_SURFACE_COUNT],
    CSB_V22_WideScene *workspace, int full, const CSB_V1_F31DoorFrame *doors)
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
            read_door_set, runtime->dungeon_handle, &workspace->mesh))
        return 0;
    if (doors && (doors->level != runtime->current_level ||
                  doors->x != runtime->party_x || doors->y != runtime->party_y ||
                  doors->direction != runtime->party_dir)) doors = NULL;
    if (full) fit_center_panels(workspace, runtime->party_dir, doors);
    if (!(full ? csb_v22_wide_draw_packet_build(&workspace->mesh, rects,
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
    return prepare(runtime, width, height, rects, workspace, 0, NULL);
}

int csb_v22_wide_scene_prepare_full(
    const CSB_V1_RuntimeProfile *runtime, int width, int height,
    const CSB_V22_AtlasRect rects[CSB_V22_F31_SURFACE_COUNT],
    CSB_V22_WideScene *workspace)
{
    return prepare(runtime, width, height, rects, workspace, 1, NULL);
}

int csb_v22_wide_scene_prepare_frame(
    const CSB_V1_RuntimeProfile *runtime, int width, int height,
    const CSB_V22_AtlasRect rects[CSB_V22_F31_SURFACE_COUNT],
    CSB_V22_WideScene *workspace, const CSB_V1_F31DoorFrame *doors)
{
    return prepare(runtime, width, height, rects, workspace, 1, doors);
}
