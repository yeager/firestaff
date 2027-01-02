#include "dm2_v2_live_door_batch.h"
#include "dm2_v2_door_material_rgba.h"
#include "dm2_v2_live_door_leaf_material.h"
#include "dm2_v22_door_mesh.h"

#include <stdlib.h>
#include <string.h>

static int door_painter_rank(unsigned kind)
{
    switch (kind) {
    case DM2_V1_GDAT_DOOR_PANEL: return 0;
    case DM2_V1_GDAT_DOOR_OVERLAY_ORNATE: return 1;
    case DM2_V1_GDAT_DOOR_OVERLAY_DESTROYED_MASK: return 2;
    case DM2_V1_GDAT_DOOR_FRAME: return 3;
    case DM2_V1_GDAT_DOOR_SIDE_FRAME_LEFT: return 4;
    case DM2_V1_GDAT_DOOR_SIDE_FRAME_RIGHT: return 5;
    case DM2_V1_GDAT_DOOR_BUTTON: return 6;
    default: return -1;
    }
}

void dm2_v2_live_door_batch_destroy(DM2_V2_LiveDoorBatch *batch)
{
    if (!batch) return;
    for (unsigned i = 0; i < batch->count; ++i)
        dm2_v2_wall_material_snapshot_free(batch->panels[i]);
    memset(batch, 0, sizeof(*batch));
}

int dm2_v2_live_door_batch_capture(const DM2_V1_ViewportM11FrameReceipt *frame,
    uint8_t scene_colorkey, const uint8_t rgb8[256][3],
    const uint8_t *viewport, size_t stride, DM2_V2_LiveDoorBatch *out)
{
    DM2_V2_LiveDoorBatch batch = {0};
    int ranks[DM2_V1_GDAT_DOOR_OVERLAY_M11_COMMAND_MAX];
    int squares[DM2_V1_GDAT_DOOR_OVERLAY_M11_COMMAND_MAX];
    size_t bytes = 0;
    if (!frame || !rgb8 || !viewport || stride < 224u || !out || out->count || out->generation ||
        !frame->valid || !frame->frame_generation ||
        !frame->door_material_plan_consumed || !frame->door_material_plan_hash ||
        frame->door_material_plan_command_count <= 0 ||
        frame->door_material_plan_command_count >
            DM2_V1_GDAT_DOOR_OVERLAY_M11_COMMAND_MAX) return 0;
    batch.generation = frame->frame_generation;
    batch.plan_hash = frame->door_material_plan_hash;
    for (int i = 0; i < frame->door_material_plan_command_count; ++i) {
        DM2_V1_RuntimeDoorPanelCopy *copy =
            dm2_v1_runtime_copy_last_door_overlay_command(frame, (unsigned)i);
        DM2_V2_DoorMaterialSnapshot *door = NULL;
        DM2_V2_WallMaterialSnapshot *panel = NULL;
        int rank, square, pos, volume, kind;
        if (!copy) goto fail;
        kind = copy->command.kind;
        volume = copy->command.kind == DM2_V1_GDAT_DOOR_PANEL &&
            copy->command.door_state >= 1u && copy->command.door_state <= 4u;
        rank = door_painter_rank(copy->command.kind);
        square = copy->command.view_square;
        if (rank < 0 || square < 0 ||
            (square >= DM2_SQ_COUNT && square != DM2_SQ_D3L2 &&
             square != DM2_SQ_D3R2) ||
            copy->command.rect_x < 0 || copy->command.rect_y < 0 ||
            !copy->command.rect_width || !copy->command.rect_height ||
            (unsigned)copy->command.rect_x + copy->command.rect_width > 224u ||
            (unsigned)copy->command.rect_y + copy->command.rect_height > 136u ||
            copy->command.mirror_flip > 3u) {
            dm2_v1_runtime_free_door_panel_copy(copy);
            goto fail;
        }
        /* Side jambs use the scene key, unlike the panel's GDAT key and
         * the full-rect overlays' V1 transparent color. */
        if (copy->command.kind == DM2_V1_GDAT_DOOR_SIDE_FRAME_LEFT ||
            copy->command.kind == DM2_V1_GDAT_DOOR_SIDE_FRAME_RIGHT)
            copy->command.color_key = scene_colorkey;
        door = dm2_v2_door_material_snapshot_create(&copy->command, rgb8);
        if (door && door->rgba_size <= 32u * 1024u * 1024u - bytes)
            panel = calloc(1, sizeof(*panel));
        if (!door || !panel) {
            dm2_v2_door_material_snapshot_free(door);
            dm2_v1_runtime_free_door_panel_copy(copy);
            goto fail;
        }
        bytes += door->rgba_size;
        panel->rgba = door->rgba;
        door->rgba = NULL;
        panel->rgba_size = door->rgba_size;
        panel->width = door->width;
        panel->height = door->height;
        panel->source_x = door->source_x;
        panel->source_y = door->source_y;
        panel->source_width = door->source_width;
        panel->source_height = door->source_height;
        panel->destination_x = (uint16_t)door->rect_x;
        panel->destination_y = (uint16_t)door->rect_y;
        panel->destination_width = door->rect_width;
        panel->destination_height = door->rect_height;
        panel->mirror_flip = copy->command.kind == DM2_V1_GDAT_DOOR_PANEL
            ? 0u : copy->command.mirror_flip;
        dm2_v2_door_material_snapshot_free(door);
        dm2_v1_runtime_free_door_panel_copy(copy);
        /* V1 interleaves doors with nearer wall passes. Retain only source
         * texels visible in the accepted indexed frame. Expand the crop to
         * destination resolution so the GPU cannot restore occluded texels. */
        {
            const unsigned w = panel->destination_width, h = panel->destination_height;
            uint8_t *visible = calloc((size_t)w * h, 4u);
            if (!visible) { dm2_v2_wall_material_snapshot_free(panel); goto fail; }
            for (unsigned y = 0; y < h; ++y) for (unsigned x = 0; x < w; ++x) {
                unsigned sx = x * panel->source_width / w;
                unsigned sy = y * panel->source_height / h;
                const uint8_t *src;
                if (panel->mirror_flip & 1u) sx = panel->source_width - 1u - sx;
                if (panel->mirror_flip & 2u) sy = panel->source_height - 1u - sy;
                src = panel->rgba + ((size_t)(panel->source_y + sy) * panel->width +
                                     panel->source_x + sx) * 4u;
                if (src[3] && memcmp(src, rgb8[viewport[
                    (size_t)(panel->destination_y + y) * stride +
                    panel->destination_x + x]], 3u) == 0)
                    memcpy(visible + ((size_t)y * w + x) * 4u, src, 4u);
            }
            free(panel->rgba);
            panel->rgba = visible;
            panel->rgba_size = (size_t)w * h * 4u;
            panel->width = panel->source_width = (uint16_t)w;
            panel->height = panel->source_height = (uint16_t)h;
            panel->source_x = panel->source_y = 0;
            panel->mirror_flip = 0;
        }
        /* The command plan places the button before side jambs. V1 paints
         * it afterward, within the same door. Preserve split-panel order. */
        pos = (int)batch.count;
        while (pos > 0 && squares[pos - 1] == square && ranks[pos - 1] > rank) {
            batch.panels[pos] = batch.panels[pos - 1];
            batch.volume_panel[pos] = batch.volume_panel[pos - 1];
            batch.kind[pos] = batch.kind[pos - 1];
            batch.view_square[pos] = batch.view_square[pos - 1];
            ranks[pos] = ranks[pos - 1];
            squares[pos] = squares[pos - 1];
            --pos;
        }
        batch.panels[pos] = panel;
        batch.volume_panel[pos] = (unsigned char)volume;
        batch.kind[pos] = (unsigned char)kind;
        batch.view_square[pos] = (unsigned char)square;
        ranks[pos] = rank;
        squares[pos] = square;
        ++batch.count;
    }
    *out = batch;
    return 1;
fail:
    dm2_v2_live_door_batch_destroy(&batch);
    return 0;
}

int dm2_v2_gpu_draw_door_batch_with_volume(DM2_V2_GPUFrameOwner *owner,
    const DM2_V2_LiveDoorBatch *batch, DM2_V2_GPUCreature *volume,
    const DM2_V2_GPUSceneFrame *lighting)
{
    SDL_GPUCommandBuffer *commands;
    if (!owner || !owner->device || !owner->color || !owner->wall_epoch ||
        !owner->wall_panel.pipeline || !batch || !batch->generation ||
        !batch->count || batch->count > DM2_V1_GDAT_DOOR_OVERLAY_M11_COMMAND_MAX)
        return 0;
    commands = SDL_AcquireGPUCommandBuffer(owner->device);
    if (!commands) return 0;
    for (unsigned i = 0; i < batch->count; ++i) {
        const DM2_V2_WallMaterialSnapshot *source = batch->panels[i];
        DM2_V2_WallMaterialSnapshot panel;
        SDL_GPUTexture *texture;
        if (!source) goto fail;
        texture = dm2_v2_gpu_rgba_cache_get_or_record(&owner->wall_cache,
            commands, source->rgba, source->width, source->height,
            source->rgba_size, owner->wall_epoch);
        if (!texture) goto fail;
        panel = *source;
        panel.destination_x *= owner->presentation_scale;
        panel.destination_y *= owner->presentation_scale;
        panel.destination_width *= owner->presentation_scale;
        panel.destination_height *= owner->presentation_scale;
        if (volume && batch->volume_panel[i]) {
            CSB_V22_MummyMesh mesh;
            DM2_V1_ViewportRect rect = {
                panel.destination_x, panel.destination_y,
                panel.destination_width, panel.destination_height
            };
            float half_width = 0.45f * rect.w / rect.h;
            if (!lighting || !dm2_v22_door_mesh_build(half_width, &mesh) ||
                !dm2_v2_gpu_creature_draw(volume, &owner->scene, commands,
                    owner->color, texture, &mesh, &rect, half_width, lighting))
                goto fail;
        } else if (!dm2_v2_gpu_wall_panel_draw(&owner->wall_panel, commands,
                owner->color, texture, &panel, owner->scene.width,
                owner->scene.height, SDL_GPU_LOADOP_LOAD)) goto fail;
    }
    if (SDL_SubmitGPUCommandBuffer(commands)) return 1;
    goto clear;
fail:
    SDL_CancelGPUCommandBuffer(commands);
clear:
    dm2_v2_gpu_rgba_cache_clear(&owner->wall_cache);
    dm2_v2_gpu_rgba_cache_init(&owner->wall_cache, owner->device);
    return 0;
}

int dm2_v2_gpu_draw_door_batch(DM2_V2_GPUFrameOwner *owner,
    const DM2_V2_LiveDoorBatch *batch)
{
    return dm2_v2_gpu_draw_door_batch_with_volume(owner, batch, NULL, NULL);
}

static int door_square_forward(unsigned square)
{
    switch (square) {
    case DM2_SQ_D0C: return 0;
    case DM2_SQ_D1C: return 1;
    case DM2_SQ_D2C: return 2;
    case DM2_SQ_D3C: return 3;
    default: return -1;
    }
}

int dm2_v2_gpu_draw_door_batch_with_world_leaves(DM2_V2_GPUFrameOwner *owner,
    const DM2_V2_LiveDoorBatch *batch, DM2_V2_GPUDoorPanel *panel,
    const DM2_V1_AssetLoader *loader, const DM2_V2_SceneDoors *doors,
    const DM2_V1_ViewportM11FrameReceipt *frame, const uint8_t rgb8[256][3],
    const DM2_V2_GPUSceneFrame *projection)
{
    DM2_V2_DoorMaterialSnapshot *materials[4] = {0};
    DM2_V2_SceneDoorLeaves leaves[4] = {0};
    int drawn[4] = {0};
    SDL_GPUCommandBuffer *commands = NULL;
    uint64_t epoch = 0u;
    int ok = 0;
    if (!owner || !owner->device || !owner->color || !owner->scene.depth ||
        !owner->wall_panel.pipeline || !owner->wall_epoch ||
        !panel || !panel->pipeline || panel->device != owner->device ||
        panel->depth_format != SDL_GPU_TEXTUREFORMAT_D32_FLOAT ||
        !batch || !batch->count || batch->count >
            DM2_V1_GDAT_DOOR_OVERLAY_M11_COMMAND_MAX ||
        !frame || !frame->valid || batch->generation != frame->frame_generation ||
        batch->plan_hash != frame->door_material_plan_hash ||
        !loader || !doors || doors->count > DM2_V2_SCENE_CELL_COUNT ||
        doors->unresolved_mask || doors->record_unresolved_mask ||
        doors->gfx_unresolved_mask || doors->panel_image_unresolved_mask ||
        !rgb8 || !projection) return 0;

    /* Resolve every world leaf before recording any GPU commands. The
     * accepted V1 command list, not the presence of a raw door tile, owns
     * visibility. A missing or ambiguous identity retains the V1 frame. */
    for (unsigned i = 0; i < batch->count; ++i) {
        const DM2_V2_SceneDoor *door = NULL;
        int forward;
        if (!batch->panels[i]) goto done;
        if (batch->kind[i] != DM2_V1_GDAT_DOOR_PANEL) continue;
        forward = door_square_forward(batch->view_square[i]);
        if (forward < 0) goto done;
        if (materials[forward]) continue;
        for (unsigned j = 0; j < doors->count; ++j) {
            const DM2_V2_SceneDoor *candidate = &doors->doors[j];
            if (candidate->right || candidate->forward != forward) continue;
            if (door) goto done;
            door = candidate;
        }
        if (!door || !dm2_v2_scene_door_leaf_poses(door, &leaves[forward]) ||
            !leaves[forward].count ||
            !(materials[forward] = dm2_v2_live_door_leaf_material_capture(
                loader, door, frame, rgb8))) goto done;
    }
    commands = SDL_AcquireGPUCommandBuffer(owner->device);
    if (!commands) goto done;
    epoch = ++owner->wall_epoch;
    if (!epoch) epoch = ++owner->wall_epoch;
    for (unsigned i = 0; i < batch->count; ++i) {
        const DM2_V2_WallMaterialSnapshot *source = batch->panels[i];
        SDL_GPUTexture *texture;
        if (batch->kind[i] == DM2_V1_GDAT_DOOR_PANEL) {
            int forward = door_square_forward(batch->view_square[i]);
            if (forward < 0 || !materials[forward]) goto done;
            if (drawn[forward]) continue;
            texture = dm2_v2_gpu_rgba_cache_get_or_record(&owner->wall_cache,
                commands, materials[forward]->rgba, materials[forward]->width,
                materials[forward]->height, materials[forward]->rgba_size,
                epoch);
            if (!texture) goto done;
            for (unsigned j = 0; j < leaves[forward].count; ++j)
                if (!dm2_v2_gpu_door_leaf_draw(panel, commands, owner->color,
                        owner->scene.depth, texture, materials[forward],
                        projection->view_projection, &leaves[forward].leaves[j]))
                    goto done;
            drawn[forward] = 1;
        } else {
            DM2_V2_WallMaterialSnapshot overlay = *source;
            texture = dm2_v2_gpu_rgba_cache_get_or_record(&owner->wall_cache,
                commands, source->rgba, source->width, source->height,
                source->rgba_size, epoch);
            if (!texture) goto done;
            overlay.destination_x *= owner->presentation_scale;
            overlay.destination_y *= owner->presentation_scale;
            overlay.destination_width *= owner->presentation_scale;
            overlay.destination_height *= owner->presentation_scale;
            if (!dm2_v2_gpu_wall_panel_draw(&owner->wall_panel, commands,
                    owner->color, texture, &overlay, owner->scene.width,
                    owner->scene.height, SDL_GPU_LOADOP_LOAD)) goto done;
        }
    }
    ok = SDL_SubmitGPUCommandBuffer(commands);
    commands = NULL;
done:
    if (commands) SDL_CancelGPUCommandBuffer(commands);
    if (!ok && epoch)
        dm2_v2_gpu_rgba_cache_rollback_epoch(&owner->wall_cache, epoch);
    for (unsigned i = 0; i < 4u; ++i)
        dm2_v2_door_material_snapshot_free(materials[i]);
    return ok;
}
