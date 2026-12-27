#include "dm2_v2_gpu_live_creatures.h"
#include "dm2_v2_live_door_batch.h"
#include "dm2_v2_gpu_creature.h"
#include "dm2_v2_gpu_rgba_material.h"
#include "dm2_v22_creature_volume.h"

#include <stdlib.h>
#include <string.h>

typedef struct {
    DM2_V1_CreatureAssetBlit key;
    CSB_V22_MummyMesh *mesh;
    SDL_GPUTexture *texture;
    uint64_t last_used;
} CreatureSlot;

#define DM2_CREATURE_FRAME_CACHE_SIZE 32

struct DM2_V2_GPULiveCreatures {
    DM2_V2_GPUCreature actor;
    const void *graphics_dat;
    uint8_t rgb8[256][3];
    uint64_t epoch;
    CreatureSlot slots[DM2_CREATURE_FRAME_CACHE_SIZE];
};

static int overlaps_wall(const DM2_V1_ViewportRect *r,
                         const DM2_V2_WallMaterialSnapshot *w)
{
    return r->x < (int)w->destination_x + w->destination_width &&
        r->x + r->w > w->destination_x &&
        r->y < (int)w->destination_y + w->destination_height &&
        r->y + r->h > w->destination_y;
}

int dm2_v2_gpu_live_scene_eligible_with_doors(const DM2_V2_LiveScene *scene,
    const DM2_V1_ViewportM11FrameReceipt *frame,
    const DM2_V1_RuntimeFrameOwnershipReceipt *ownership,
    const DM2_V2_LiveWallBatch *walls, const DM2_V2_LiveDoorBatch *doors)
{
    uint16_t door_mask = 0;
    if (!scene || !frame || !ownership || !walls || !frame->valid ||
        !ownership->valid || !frame->frame_generation ||
        scene->creature_blits.generation != frame->frame_generation ||
        walls->frame_generation != frame->frame_generation ||
        scene->creature_blits.count != ownership->creature_gdat_blits ||
        scene->creature_blits.count < 0 ||
        scene->creature_blits.count > DM2_MAX_CREATURES_PER_SQ) return 0;
    if (doors) {
        if (!doors->count || doors->generation != frame->frame_generation ||
            doors->plan_hash != frame->door_material_plan_hash ||
            !frame->door_material_plan_consumed ||
            doors->count != (unsigned)frame->door_material_plan_command_count ||
            scene->creature_blits.count || !scene->doors.count ||
            scene->doors.count > DM2_V2_SCENE_CELL_COUNT) return 0;
        for (unsigned i = 0; i < scene->doors.count; ++i) {
            unsigned cell = scene->doors.doors[i].cell_index;
            if (cell >= DM2_V2_SCENE_CELL_COUNT) return 0;
            door_mask |= (uint16_t)(1u << cell);
        }
    }
    /* Unsupported source passes apply even without visible creatures. */
    if (ownership->is_outdoor || (scene->mesh.unresolved_mask & ~door_mask) ||
        (!doors && (scene->doors.count || ownership->door_gdat_blits)) ||
        scene->doors.unresolved_mask || scene->doors.record_unresolved_mask ||
        scene->doors.gfx_unresolved_mask || scene->doors.panel_image_unresolved_mask ||
        ownership->wall_ornament_material_required_mask ||
        ownership->item_gdat_blits || ownership->projectile_gdat_blits ||
        ownership->live_missile_picst_gdat_blits ||
        ownership->source_teleporter_effect_gdat_blits ||
        walls->count > DM2_V2_LIVE_WALL_BATCH_MAX) return 0;
    if (!scene->creature_blits.count) return !frame->creature_material_plan_required;
    if (!frame->creature_material_plan_required ||
        !frame->creature_material_plan_consumed) return 0;
    for (int i = 0; i < scene->creature_blits.count; ++i) {
        const DM2_V1_CreatureAssetBlit *b = &scene->creature_blits.blits[i];
        if (b->dst_rect.w <= 0 || b->dst_rect.h <= 0 ||
            b->frame_w <= 0 || b->frame_h <= 0 ||
            b->source_pass < 0 || b->source_pass > 21 ||
            (b->flip_mirror & ~1) ||
            (i && b->draw_order <= scene->creature_blits.blits[i-1].draw_order))
            return 0;
        for (unsigned j = 0; j < walls->count; ++j) {
            const DM2_V2_WallMaterialSnapshot *w = walls->panels[j];
            if (!w) return 0;
            /* The V1 replay restores walls with render_step >= object_pass.
             * Require a proven pass for each intersecting wall. */
            if (overlaps_wall(&b->dst_rect, w)) {
                int wall_pass = dm2_v1_viewport_draw_dungeon_tiles_pass_for_cell(
                    w->skproject_cell);
                if (b->source_pass < 0 || wall_pass < 0) return 0;
            }
        }
    }
    return 1;
}

int dm2_v2_gpu_live_creatures_eligible(const DM2_V2_LiveScene *scene,
    const DM2_V1_ViewportM11FrameReceipt *frame,
    const DM2_V1_RuntimeFrameOwnershipReceipt *ownership,
    const DM2_V2_LiveWallBatch *walls)
{
    return dm2_v2_gpu_live_scene_eligible_with_doors(
        scene, frame, ownership, walls, NULL);
}

void dm2_v2_gpu_live_creatures_destroy(DM2_V2_GPULiveCreatures **cache)
{
    DM2_V2_GPULiveCreatures *c;
    if (!cache || !(c = *cache)) return;
    for (int i = 0; i < DM2_CREATURE_FRAME_CACHE_SIZE; ++i) {
        free(c->slots[i].mesh);
        if (c->slots[i].texture)
            SDL_ReleaseGPUTexture(c->actor.device, c->slots[i].texture);
    }
    dm2_v2_gpu_creature_destroy(&c->actor);
    free(c);
    *cache = NULL;
}

static int same_frame(const DM2_V1_CreatureAssetBlit *a,
                      const DM2_V1_CreatureAssetBlit *b)
{
    return a->gdat_index == b->gdat_index && a->frame_x == b->frame_x &&
        a->frame_y == b->frame_y && a->frame_w == b->frame_w &&
        a->frame_h == b->frame_h && a->flip_mirror == b->flip_mirror &&
        a->transparent_color == b->transparent_color &&
        a->src_stride == b->src_stride;
}

int dm2_v2_gpu_live_creatures_draw(DM2_V2_GPULiveCreatures **cache,
    DM2_V2_GPUFrameOwner *owner, DM2_V1_BootProfile *profile,
    const DM2_V2_LiveScene *scene, const DM2_V2_LiveWallBatch *walls,
    const uint8_t rgb8[256][3],
    const DM2_V2_GPUSceneFrame *lighting, const void *vertex, size_t vertex_size,
    const void *fragment, size_t fragment_size)
{
    DM2_V2_GPULiveCreatures *c;
    CreatureSlot *selected[DM2_MAX_CREATURES_PER_SQ] = {0};
    SDL_GPUCommandBuffer *commands = NULL;
    int count, ok = 0;
    if (!cache || !owner || !owner->device || !profile || !scene || !walls ||
        walls->count > DM2_V2_LIVE_WALL_BATCH_MAX ||
        !rgb8 || !lighting) return 0;
    count = scene->creature_blits.count;
    if (count < 0 || count > DM2_MAX_CREATURES_PER_SQ) return 0;
    if (!count) return 1;
    c = *cache;
    if (c && (c->actor.device != owner->device ||
              c->graphics_dat != profile->graphics_dat ||
              memcmp(c->rgb8, rgb8, sizeof(c->rgb8)))) {
        dm2_v2_gpu_live_creatures_destroy(cache);
        c = NULL;
    }
    if (!c) {
        c = calloc(1, sizeof(*c));
        if (!c) return 0;
        *cache = c;
        c->graphics_dat = profile->graphics_dat;
        memcpy(c->rgb8, rgb8, sizeof(c->rgb8));
        if (!dm2_v2_gpu_creature_init(&c->actor, &owner->scene, vertex,
                vertex_size, fragment, fragment_size)) goto done;
    }
    if (++c->epoch == 0) {
        for (int i = 0; i < DM2_CREATURE_FRAME_CACHE_SIZE; ++i)
            c->slots[i].last_used = 0;
        c->epoch = 1;
    }
    for (int i = 0; i < count; ++i) {
        const DM2_V1_CreatureAssetBlit *b = &scene->creature_blits.blits[i];
        CreatureSlot *slot = NULL, *victim = NULL;
        DM2_V22_CreatureVolumeReceipt receipt;
        uint8_t rgba[224 * 136 * 4];
        for (int j = 0; j < DM2_CREATURE_FRAME_CACHE_SIZE; ++j) {
            CreatureSlot *candidate = &c->slots[j];
            if (candidate->mesh && candidate->texture &&
                same_frame(&candidate->key, b)) {
                slot = candidate;
                break;
            }
            if (candidate->last_used != c->epoch &&
                (!victim || candidate->last_used < victim->last_used))
                victim = candidate;
        }
        if (slot) {
            slot->last_used = c->epoch;
            selected[i] = slot;
            continue;
        }
        if (!(slot = victim)) goto done;
        free(slot->mesh);
        slot->mesh = NULL;
        if (slot->texture) SDL_ReleaseGPUTexture(owner->device, slot->texture);
        slot->texture = NULL;
        slot->mesh = malloc(sizeof(*slot->mesh));
        if (!slot->mesh ||
            !dm2_v22_creature_volume_from_blit(profile, b, slot->mesh, &receipt) ||
            !dm2_v22_creature_blit_rgba(profile, b, rgb8, rgba, sizeof(rgba)))
            goto done;
        slot->texture = dm2_v2_gpu_rgba_material_upload(owner->device, rgba,
            (uint16_t)b->frame_w, (uint16_t)b->frame_h,
            (size_t)b->frame_w * b->frame_h * 4u);
        if (!slot->texture) goto done;
        slot->key = *b;
        slot->last_used = c->epoch;
        selected[i] = slot;
    }
    commands = SDL_AcquireGPUCommandBuffer(owner->device);
    if (!commands) goto done;
    for (int i = 0; i < count; ++i) {
        const DM2_V1_CreatureAssetBlit *b = &scene->creature_blits.blits[i];
        DM2_V1_ViewportRect rect = b->dst_rect;
        int scale = (int)owner->presentation_scale;
        rect.x *= scale;
        rect.y *= scale;
        rect.w *= scale;
        rect.h *= scale;
        if (!dm2_v2_gpu_creature_draw(&c->actor, &owner->scene, commands,
                owner->color, selected[i]->texture, selected[i]->mesh, &rect,
                0.45f * b->frame_w / b->frame_h, lighting)) goto done;
        /* Match dm2_v1_replay_nearer_walls(include_same_pass=1). The source
         * panel's alpha key preserves openings. Replay after each creature
         * so later source passes can still cover earlier walls. */
        for (unsigned j = 0; j < walls->count; ++j) {
            const DM2_V2_WallMaterialSnapshot *wall = walls->panels[j];
            DM2_V2_WallMaterialSnapshot panel;
            SDL_GPUTexture *texture;
            int pass;
            if (!wall) goto done;
            if (!overlaps_wall(&b->dst_rect, wall)) continue;
            pass = dm2_v1_viewport_draw_dungeon_tiles_pass_for_cell(
                wall->skproject_cell);
            if (pass < 0 || b->source_pass < 0) goto done;
            if (pass < b->source_pass) continue;
            texture = dm2_v2_gpu_rgba_cache_get_or_record(&owner->wall_cache,
                commands, wall->rgba, wall->width, wall->height,
                wall->rgba_size, owner->wall_epoch);
            if (!texture) goto done;
            panel = *wall;
            panel.destination_x *= scale;
            panel.destination_y *= scale;
            panel.destination_width *= scale;
            panel.destination_height *= scale;
            if (!dm2_v2_gpu_wall_panel_draw(&owner->wall_panel, commands,
                    owner->color, texture, &panel, owner->scene.width,
                    owner->scene.height, SDL_GPU_LOADOP_LOAD)) goto done;
        }
    }
    ok = SDL_SubmitGPUCommandBuffer(commands);
    commands = NULL;
done:
    if (commands) SDL_CancelGPUCommandBuffer(commands);
    if (!ok) {
        /* A canceled command buffer may contain a new wall upload. */
        dm2_v2_gpu_rgba_cache_clear(&owner->wall_cache);
        dm2_v2_gpu_rgba_cache_init(&owner->wall_cache, owner->device);
    }
    if (!ok) dm2_v2_gpu_live_creatures_destroy(cache);
    return ok;
}
