#include "dm2_v2_live_wall_batch.h"
#include "dm2_v1_viewport_renderer.h"
#include <string.h>

void dm2_v2_live_wall_batch_destroy(DM2_V2_LiveWallBatch *batch)
{
    if (!batch) return;
    for (unsigned i = 0; i < batch->count &&
            i < DM2_V2_LIVE_WALL_BATCH_MAX; ++i)
        dm2_v2_wall_material_snapshot_free(batch->panels[i]);
    memset(batch, 0, sizeof(*batch));
}

int dm2_v2_live_wall_batch_capture(
    const DM2_V1_ViewportM11FrameReceipt *frame,
    const DM2_V1_RuntimeFrameOwnershipReceipt *ownership,
    const uint8_t rgb8[256][3], DM2_V2_LiveWallBatch *out)
{
    DM2_V2_LiveWallBatch candidate = {0};
    int passes[DM2_V2_LIVE_WALL_BATCH_MAX] = {0};
    int map, party_x, party_y, party_dir;
    size_t total_rgba = 0u;
    if (!out || out->count || out->mask || out->frame_generation ||
        out->pose_valid ||
        !frame || !ownership || !rgb8 ||
        !frame->valid ||
        !frame->m11_consume_frame || !frame->frame_generation ||
        !frame->map_load_token || !frame->palette_hash ||
        !frame->wall_material_plan_hash ||
        !frame->gdat_wall_material_plan_consumed ||
        !dm2_v1_runtime_get_party_pose(
            &map, &party_x, &party_y, &party_dir) ||
        !ownership->valid || ownership->is_outdoor ||
        ownership->gdat_scene_colorkey > 255u ||
        !ownership->wall_source_cell_consumed_mask ||
        ownership->wall_source_cell_consumed_mask !=
            ownership->wall_source_cell_required_mask)
        return 0;
    /* SKProject c_gui_vp.cpp::DM2_DRAW_DUNGEON_TILES walks
     * dm2data.cpp::table1d7029; preserve its draw pass, not cell number. */
    for (unsigned cell = 0; cell < 32u; ++cell) {
        DM2_V1_RuntimeWallPanelCopy *copy;
        DM2_V2_WallMaterialSnapshot *snapshot;
        int pass;
        unsigned pos;
        if (!(ownership->wall_source_cell_consumed_mask &
              (UINT32_C(1) << cell))) continue;
        if (candidate.count >= DM2_V2_LIVE_WALL_BATCH_MAX) goto fail;
        pass = dm2_v1_viewport_draw_dungeon_tiles_pass_for_cell((int)cell);
        if (pass < 0) goto fail;
        copy = dm2_v1_runtime_copy_last_wall_panel_command(frame, cell);
        if (!copy) goto fail;
        snapshot = dm2_v2_wall_material_snapshot_create(&copy->command,
            (uint8_t)ownership->gdat_scene_colorkey, rgb8);
        dm2_v1_runtime_free_wall_panel_copy(copy);
        if (!snapshot) goto fail;
        if (snapshot->rgba_size > 32u * 1024u * 1024u - total_rgba) {
            dm2_v2_wall_material_snapshot_free(snapshot);
            goto fail;
        }
        total_rgba += snapshot->rgba_size;
        if ((unsigned)snapshot->destination_x +
                snapshot->destination_width > 224u ||
            (unsigned)snapshot->destination_y +
                snapshot->destination_height > 136u) {
            dm2_v2_wall_material_snapshot_free(snapshot);
            goto fail;
        }
        pos = candidate.count;
        while (pos && passes[pos - 1u] > pass) {
            passes[pos] = passes[pos - 1u];
            candidate.panels[pos] = candidate.panels[pos - 1u];
            --pos;
        }
        if ((pos && passes[pos - 1u] == pass) ||
            (pos < candidate.count && passes[pos] == pass)) {
            dm2_v2_wall_material_snapshot_free(snapshot);
            goto fail;
        }
        passes[pos] = pass;
        candidate.panels[pos] = snapshot;
        ++candidate.count;
        candidate.mask |= UINT32_C(1) << cell;
    }
    if (!candidate.count || candidate.mask !=
            ownership->wall_source_cell_required_mask) goto fail;
    candidate.frame_generation = frame->frame_generation;
    candidate.map = (int16_t)map;
    candidate.party_x = (int16_t)party_x;
    candidate.party_y = (int16_t)party_y;
    candidate.party_dir = (uint8_t)party_dir;
    candidate.pose_valid = 1u;
    candidate.map_load_token = frame->map_load_token;
    candidate.palette_hash = frame->palette_hash;
    candidate.wall_plan_hash = frame->wall_material_plan_hash;
    candidate.rgb8_hash = candidate.panels[0]->rgb8_hash;
    *out = candidate;
    return 1;
fail:
    dm2_v2_live_wall_batch_destroy(&candidate);
    return 0;
}
