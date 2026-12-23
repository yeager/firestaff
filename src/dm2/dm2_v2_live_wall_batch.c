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

void dm2_v2_live_wall_batch_cache_destroy(
    DM2_V2_LiveWallBatchCache *cache)
{
    if (!cache) return;
    dm2_v2_live_wall_batch_destroy(&cache->batch);
    memset(cache, 0, sizeof(*cache));
}

static uint32_t dm2_v2_wall_batch_rgb_hash(const uint8_t rgb8[256][3])
{
    const uint8_t *bytes = (const uint8_t *)rgb8;
    uint32_t hash = UINT32_C(2166136261);
    for (size_t i = 0u; i < 256u * 3u; ++i) {
        hash ^= bytes[i];
        hash *= UINT32_C(16777619);
    }
    return hash;
}

static int dm2_v2_wall_batch_panel_matches(
    const DM2_V1_ViewportM11FrameReceipt *frame,
    const DM2_V2_WallMaterialSnapshot *panel)
{
    DM2_V1_RuntimeWallPanelIdentity identity = {0};
    const DM2_V1_GdatWallM11Command *command;
    if (!panel || !dm2_v1_runtime_last_wall_panel_identity(
            frame, panel->skproject_cell, &identity)) return 0;
    command = &identity.command;
    return identity.frame_generation == frame->frame_generation &&
        identity.frame_map_load_token == frame->map_load_token &&
        identity.frame_wall_plan_hash == frame->wall_material_plan_hash &&
        identity.frame_palette_hash == frame->palette_hash &&
        identity.pixel_count == (size_t)panel->width * panel->height &&
        command->skproject_cell == panel->skproject_cell &&
        command->field == panel->field &&
        command->mirror_flip == panel->mirror_flip &&
        command->decoded_hash == panel->decoded_hash &&
        command->palette_hash == panel->palette_hash &&
        command->geometry_hash == panel->geometry_hash &&
        command->width == panel->width &&
        command->height == panel->height &&
        command->source_x == panel->source_x &&
        command->source_y == panel->source_y &&
        command->source_width == panel->source_width &&
        command->source_height == panel->source_height &&
        command->destination_x == panel->destination_x &&
        command->destination_y == panel->destination_y &&
        command->destination_width == panel->destination_width &&
        command->destination_height == panel->destination_height;
}

int dm2_v2_live_wall_batch_cache_capture(
    DM2_V2_LiveWallBatchCache *cache,
    const DM2_V1_ViewportM11FrameReceipt *frame,
    const DM2_V1_RuntimeFrameOwnershipReceipt *ownership,
    const uint8_t rgb8[256][3], int *out_reused)
{
    DM2_V2_LiveWallBatch candidate = {0};
    DM2_V2_LiveWallBatch *batch;
    int map, party_x, party_y, party_dir;
    int reuse = 0;
    if (out_reused) *out_reused = 0;
    if (!cache || !frame || !ownership || !rgb8) return 0;
    batch = &cache->batch;
    if (batch->count && batch->count <= DM2_V2_LIVE_WALL_BATCH_MAX &&
        frame->valid && frame->m11_consume_frame &&
        frame->gdat_wall_material_plan_consumed &&
        ownership->valid && !ownership->is_outdoor &&
        ownership->gdat_scene_colorkey <= 255u &&
        ownership->wall_source_cell_consumed_mask &&
        ownership->wall_source_cell_consumed_mask ==
            ownership->wall_source_cell_required_mask &&
        batch->mask == ownership->wall_source_cell_consumed_mask &&
        batch->map_load_token == frame->map_load_token &&
        batch->palette_hash == frame->palette_hash &&
        batch->wall_plan_hash == frame->wall_material_plan_hash &&
        cache->rgb8_valid &&
        memcmp(cache->rgb8, rgb8, sizeof(cache->rgb8)) == 0 &&
        batch->rgb8_hash == dm2_v2_wall_batch_rgb_hash(rgb8) &&
        dm2_v1_runtime_get_party_pose(
            &map, &party_x, &party_y, &party_dir)) {
        reuse = 1;
        for (unsigned i = 0u; i < batch->count; ++i) {
            if (!batch->panels[i] ||
                batch->panels[i]->color_key !=
                    (uint8_t)ownership->gdat_scene_colorkey ||
                batch->panels[i]->rgb8_hash != batch->rgb8_hash ||
                !dm2_v2_wall_batch_panel_matches(frame, batch->panels[i])) {
                reuse = 0;
                break;
            }
        }
        if (reuse) {
            batch->frame_generation = frame->frame_generation;
            batch->map = (int16_t)map;
            batch->party_x = (int16_t)party_x;
            batch->party_y = (int16_t)party_y;
            batch->party_dir = (uint8_t)party_dir;
            batch->pose_valid = 1u;
            ++cache->reuse_count;
            if (out_reused) *out_reused = 1;
            return 1;
        }
    }
    if (!dm2_v2_live_wall_batch_capture(
            frame, ownership, rgb8, &candidate)) {
        dm2_v2_live_wall_batch_destroy(batch);
        cache->rgb8_valid = 0u;
        return 0;
    }
    dm2_v2_live_wall_batch_destroy(batch);
    *batch = candidate;
    memcpy(cache->rgb8, rgb8, sizeof(cache->rgb8));
    cache->rgb8_valid = 1u;
    ++cache->rebuild_count;
    return 1;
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
