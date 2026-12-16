#include "theron_v1_boot_scene_runtime.h"
#include "theron_v1_scene_pose.h"
#include "theron_v1_scene_pose_us.h"
#include "theron_v1_track02.h"

#include <string.h>

static bool profile_region(const Theron_V1_BootProfile *profile, uint8_t *region)
{
    if (!profile || !region || !profile->assets_verified ||
        !memchr(profile->graphics_md5, 0, sizeof profile->graphics_md5) ||
        !profile->scene_assets.ready || !profile->scene_stage_text_source.ready ||
        !profile->compact_font.ready ||
        !memchr(profile->scene_assets.track02_md5, 0,
                sizeof profile->scene_assets.track02_md5) ||
        strcmp(profile->graphics_md5, profile->scene_assets.track02_md5))
        return false;
    const char *md5 = profile->graphics_md5;
    if (!strcmp(md5, THERON_TRACK02_MD5_JP_BIN) ||
        !strcmp(md5, THERON_TRACK02_MD5_JP_ISO)) *region = 1u;
    else if (!strcmp(md5, THERON_TRACK02_MD5_US_BIN) ||
             !strcmp(md5, THERON_TRACK02_MD5_US_ISO)) *region = 2u;
    else return false;
    return profile->scene_startup_source.region == *region &&
        (*region == 1u ? profile->scene_stage_text_names_jp.ready :
                         profile->scene_stage_text_names_us.ready);
}

static bool begin_at_pose(const Theron_V1_BootProfile *profile,
    const Theron_V1_World *world, TheronV1BootSceneRuntime *runtime,
    const TheronV1BootSceneGate *gate, TheronV1SceneRecordPayload *receipt,
    const TheronV1ScenePoseProbe *pose)
{
    uint8_t region;
    TheronV1BootSceneRuntime next;
    TheronV1SceneRecordPayload result;
    if (!world || !runtime || !gate || !receipt || runtime->region ||
        !profile_region(profile, &region))
        return false;
    if (!pose || pose->direction >= 4u) return false;
    bool valid;
    next = *runtime;
    if (region == 1u) {
        next.owner.jp.direction = pose->direction;
        valid = theron_v1_scene_startup_prepare_jp(
            &profile->scene_startup_source, &next.owner.jp,
            &profile->scene_record_payload_jp, world, world->current_dungeon,
            world->current_level, pose->x, pose->y, gate->first_timer_sample,
            gate->second_timer_sample, gate->gate_seed, gate->override_267c,
            gate->decimal_mode, &result);
    } else {
        next.owner.us.direction = pose->direction;
        valid = theron_v1_scene_startup_prepare_us(
            &profile->scene_startup_source, &next.owner.us,
            &profile->scene_stage_source_us, world, world->current_dungeon,
            world->current_level, pose->x, pose->y, gate->first_timer_sample,
            gate->second_timer_sample, gate->gate_seed, gate->override_267c,
            gate->decimal_mode, &result);
    }
    if (!valid) return false;
    /* $D56B copies the selected JP record fields into the stage RAM. */
    if (region == 1u && !theron_v1_scene_stage_text_ram_write_jp(
            &profile->scene_stage_text_names_jp, &result, &next.text_ram_jp))
        return false;
    if (region == 2u && !theron_v1_scene_stage_text_ram_write_us(
            &profile->scene_stage_text_names_us, &result, &next.text_ram_us))
        return false;
    next.region = region;
    memcpy(next.track02_md5, profile->graphics_md5, sizeof next.track02_md5);
    next.dungeon = world->current_dungeon;
    next.level = world->current_level;
    next.x = pose->x; next.y = pose->y; next.direction = pose->direction;
    next.world_x = world->party.leader_x;
    next.world_y = world->party.leader_y;
    next.world_direction = world->party.leader_dir;
    *runtime = next;
    *receipt = result;
    return true;
}


bool theron_v1_boot_scene_begin(const Theron_V1_BootProfile *profile,
    const Theron_V1_World *world, TheronV1BootSceneRuntime *runtime,
    const TheronV1BootSceneGate *gate, TheronV1SceneRecordPayload *receipt)
{
    uint8_t region;
    TheronV1ScenePoseProbe pose;
    if (!world || !profile_region(profile, &region)) return false;
    bool valid = region == 1u
        ? theron_v1_scene_pose_probe_jp(world, profile->graphics_md5, 0, &pose)
        : theron_v1_scene_pose_probe_us(world, profile->graphics_md5, 0, &pose);
    return valid && begin_at_pose(profile, world, runtime, gate, receipt, &pose);
}

static bool gate_from_clock(const TheronV1SceneClock *clock,
    const uint8_t override_267c[7], bool decimal_mode, TheronV1BootSceneGate *out)
{
    Theron_V1_RngState seeded;
    TheronV1BootSceneGate gate = {0};
    if (!clock || !override_267c || !out || clock->irq.stage ||
        clock->phase != THERON_SCENE_CLOCK_RUNNING)
        return false;
    theron_v1_source_rng_seed_samples(&seeded, clock->seed_first, clock->seed_second);
    if (clock->rng.state_28b9 != seeded.state_28b9 ||
        clock->rng.state_28ba != seeded.state_28ba ||
        clock->rng.state_28bb != seeded.state_28bb)
        return false;
    gate.first_timer_sample = clock->seed_first;
    gate.second_timer_sample = clock->seed_second;
    gate.gate_seed = (uint16_t)(clock->rng.state_28b9 |
        (uint16_t)clock->rng.state_28ba << 8u);
    memcpy(gate.override_267c, override_267c, sizeof gate.override_267c);
    gate.decimal_mode = decimal_mode;
    *out = gate;
    return true;
}

bool theron_v1_boot_scene_begin_clock(const Theron_V1_BootProfile *profile,
    const Theron_V1_World *world, TheronV1BootSceneRuntime *runtime,
    const TheronV1SceneClock *clock, const uint8_t override_267c[7],
    bool decimal_mode, TheronV1SceneRecordPayload *receipt)
{
    TheronV1BootSceneGate gate;
    return gate_from_clock(clock, override_267c, decimal_mode, &gate) &&
        theron_v1_boot_scene_begin(profile, world, runtime, &gate, receipt);
}

bool theron_v1_boot_scene_begin_cold_at_gate(const Theron_V1_BootProfile *profile,
    const Theron_V1_World *world, TheronV1BootSceneRuntime *runtime,
    const TheronV1BootSceneGate *gate, TheronV1SceneRecordPayload *receipt)
{
    uint8_t region;
    TheronV1SceneColdPose cold;
    TheronV1ScenePoseProbe pose = {0};
    if (!world || world->current_level != 0 ||
        world->current_dungeon < 1 || world->current_dungeon > THERON_DUNGEON_COUNT ||
        !profile_region(profile, &region) ||
        profile->scene_cold_pose_source.jp != (region == 1u) ||
        !theron_v1_scene_cold_pose_project(&profile->scene_cold_pose_source, &cold) ||
        !gate)
        return false;
    const Theron_V1_Level *level = &world->levels[world->current_dungeon - 1][0];
    if (!world->level_loaded[world->current_dungeon - 1][0] ||
        level->start_pose_provenance != (region == 1u
            ? THERON_START_POSE_PROVENANCE_JP_INITIALIZER_ROUTE
            : THERON_START_POSE_PROVENANCE_US_INITIALIZER_ROUTE) ||
        world->party.leader_x != level->start_x ||
        world->party.leader_y != level->start_y ||
        world->party.leader_dir != level->start_dir)
        return false;
    pose.x = cold.x;
    pose.y = cold.y;
    pose.direction = cold.direction;
    return begin_at_pose(profile, world, runtime, gate, receipt, &pose);
}

bool theron_v1_boot_scene_begin_cold(const Theron_V1_BootProfile *profile,
    const Theron_V1_World *world, TheronV1BootSceneRuntime *runtime,
    const TheronV1SceneClock *clock, const uint8_t override_267c[7],
    bool decimal_mode, TheronV1SceneRecordPayload *receipt)
{
    TheronV1BootSceneGate gate;
    return gate_from_clock(clock, override_267c, decimal_mode, &gate) &&
        theron_v1_boot_scene_begin_cold_at_gate(profile, world, runtime, &gate, receipt);
}

bool theron_v1_boot_scene_publish(const Theron_V1_BootProfile *profile,
    const Theron_V1_World *world, const TheronV1BootSceneRuntime *runtime,
    Theron_V1_Viewport *viewport, Theron_V1_VdcDevice *vdc,
    const TheronV1VcePalettePorts *vce,
    uint8_t *previous_stage, uint8_t stage, uint8_t flags[6],
    uint8_t direction, const uint8_t rows[16])
{
    uint8_t region, count;
    const TheronV1SceneStageSlot *slots;
    if (!world || !runtime || !viewport || !vdc || !vce ||
        !viewport->initialized || !viewport->fb.data || viewport->vram_trace_loaded ||
        !profile_region(profile, &region) || runtime->region != region ||
        !memchr(runtime->track02_md5, 0, sizeof runtime->track02_md5) ||
        strcmp(runtime->track02_md5, profile->graphics_md5) ||
        world->current_dungeon != runtime->dungeon ||
        world->current_level != runtime->level ||
        world->party.leader_x != runtime->world_x ||
        world->party.leader_y != runtime->world_y ||
        world->party.leader_dir != runtime->world_direction)
        return false;
    const uint8_t *text;
    size_t capacity;
    if (region == 1u) {
        TheronV1SceneStageTextMeasure measure;
        if (!theron_v1_scene_stage_text_measure_jp(&profile->scene_stage_text_source,
                &runtime->text_ram_jp, stage, &measure)) return false;
        text = runtime->text_ram_jp.bytes + 8u * stage;
        capacity = 8u;
        slots = runtime->owner.jp.slots; count = runtime->owner.jp.active_count;
    } else {
        TheronV1SceneStageTextMeasureUS measure;
        if (!theron_v1_scene_stage_text_measure_us(&profile->scene_stage_text_source,
                &runtime->text_ram_us, stage, &measure)) return false;
        text = runtime->text_ram_us.bytes + 8u * stage;
        capacity = 8u;
        slots = runtime->owner.us.slots; count = runtime->owner.us.active_count;
    }
    if (!theron_v1_scene_initial_draw_with_text_to_vdc(vdc,
            &profile->scene_assets, &profile->compact_font,
            &profile->scene_stage_text_source, text, capacity, slots, count,
            previous_stage, stage, flags, direction, rows))
        return false;
    return theron_vp_publish_native_display_start(viewport, vdc, vce);
}
