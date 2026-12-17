#include "theron_v1_boot_scene_draw_gate.h"
#include <string.h>

static bool current_cold_scene(const Theron_V1_BootProfile *profile,
    const Theron_V1_World *world,const TheronV1BootSceneRuntime *runtime,
    const TheronV1SceneClock *clock,unsigned region)
{
    return profile && world && runtime && clock && profile->assets_verified &&
        profile->scene_startup_source.region==region && runtime->region==region &&
        memchr(profile->graphics_md5,0,sizeof profile->graphics_md5) &&
        memchr(runtime->track02_md5,0,sizeof runtime->track02_md5) &&
        !strcmp(profile->graphics_md5,runtime->track02_md5) &&
        world->current_dungeon==runtime->dungeon && world->current_level==runtime->level &&
        world->party.leader_x==runtime->world_x &&
        world->party.leader_y==runtime->world_y &&
        world->party.leader_dir==runtime->world_direction &&
        runtime->x>=0 && runtime->x<=255 && runtime->y>=0 && runtime->y<=255 &&
        runtime->direction>=0 && runtime->direction<4 &&
        clock->phase==THERON_SCENE_CLOCK_SEEDED && !clock->irq.stage;
}

static bool dispatch(uint8_t mode,uint8_t count,uint8_t busy,uint8_t x,
    uint8_t y,uint8_t direction,bool decimal_mode,TheronV1BootSceneDrawDispatch *out)
{
    if (!out || mode!=1u || count!=1u || busy!=1u || direction>=4u) return false;
    TheronV1BootSceneDrawDispatch result={0};
    result.gate.mode=mode; result.gate.count_00da=count; result.gate.busy=busy;
    result.gate.x_0040=x; result.gate.y_0041=y; result.gate.direction_003f=direction;
    if (!theron_v1_scene_draw_gate_source(&result.gate,decimal_mode,&result.call) ||
        result.call.route!=THERON_SCENE_DRAW_GATE_CALL_50AF) return false;
    *out=result;
    return true;
}

bool theron_v1_boot_scene_draw_gate_jp(const Theron_V1_BootProfile *profile,
    const Theron_V1_World *world,TheronV1BootSceneRuntime *runtime,
    const TheronV1SceneColdScheduleJP *schedule,const TheronV1SceneClock *clock,
    bool decimal_mode,TheronV1BootSceneDrawDispatch *out)
{
    if (!theron_v1_scene_cold_schedule_in_4200_jp(schedule) ||
        !current_cold_scene(profile,world,runtime,clock,1u) ||
        runtime->owner.jp.enabled!=1u ||
        runtime->owner.jp.direction!=(uint8_t)runtime->direction ||
        !dispatch(*schedule->mode_2efb,runtime->owner.jp.active_count,
            runtime->owner.jp.busy,(uint8_t)runtime->x,(uint8_t)runtime->y,
            runtime->owner.jp.direction,decimal_mode,out)) return false;
    runtime->owner.jp.busy=out->gate.busy;
    return true;
}

bool theron_v1_boot_scene_draw_gate_us(const Theron_V1_BootProfile *profile,
    const Theron_V1_World *world,TheronV1BootSceneRuntime *runtime,
    const TheronV1SceneColdScheduleUS *schedule,const TheronV1SceneClock *clock,
    bool decimal_mode,TheronV1BootSceneDrawDispatch *out)
{
    if (!theron_v1_scene_cold_schedule_in_4200_us(schedule) ||
        !current_cold_scene(profile,world,runtime,clock,2u) ||
        runtime->owner.us.enabled!=1u ||
        runtime->owner.us.direction!=(uint8_t)runtime->direction ||
        !dispatch(*schedule->mode_2efc,runtime->owner.us.active_count,
            runtime->owner.us.busy,(uint8_t)runtime->x,(uint8_t)runtime->y,
            runtime->owner.us.direction,decimal_mode,out)) return false;
    runtime->owner.us.busy=out->gate.busy;
    return true;
}
