#include "theron_v1_boot_scene_initializing_jp.h"
#include "theron_v1_track02.h"
#include <string.h>

bool theron_v1_boot_scene_initializing_jp(const Theron_V1_BootProfile *profile,
    const Theron_V1_World *world,TheronV1BootSceneRuntime *runtime,
    const TheronV1SceneStartupWait *startup,TheronV1SceneClock *clock,
    const uint8_t override_267c[7],bool decimal_mode,
    TheronV1SceneRecordPayload *receipt)
{
    if (!profile || !world || !runtime || !clock || !override_267c || !receipt ||
        !theron_v1_scene_startup_in_4190(startup) || startup->region!=1u ||
        clock->irq.stage || clock->phase!=THERON_SCENE_CLOCK_SEEDED ||
        !profile->assets_verified ||
        !memchr(profile->graphics_md5,0,sizeof profile->graphics_md5) ||
        (strcmp(profile->graphics_md5,THERON_TRACK02_MD5_JP_BIN) &&
         strcmp(profile->graphics_md5,THERON_TRACK02_MD5_JP_ISO)) ||
        profile->scene_startup_source.region!=1u ||
        !profile->scene_cold_pose_source.ready || !profile->scene_cold_pose_source.jp)
        return false;
    const uint8_t *bytes=(const uint8_t *)runtime;
    for (size_t i=0;i<sizeof *runtime;++i) if (bytes[i]) return false;
    Theron_V1_RngState seeded;
    theron_v1_source_rng_seed_samples(&seeded,clock->seed_first,clock->seed_second);
    if (clock->rng.state_28b9!=seeded.state_28b9 ||
        clock->rng.state_28ba!=seeded.state_28ba ||
        clock->rng.state_28bb!=seeded.state_28bb) return false;
    TheronV1BootSceneGate gate={0};
    gate.first_timer_sample=clock->seed_first;
    gate.second_timer_sample=clock->seed_second;
    gate.gate_seed=(uint16_t)(seeded.state_28b9 | (uint16_t)seeded.state_28ba<<8u);
    memcpy(gate.override_267c,override_267c,sizeof gate.override_267c);
    gate.decimal_mode=decimal_mode;
    TheronV1BootSceneRuntime next={0};
    TheronV1SceneRecordPayload result;
    if (!theron_v1_boot_scene_begin_cold_at_gate(profile,world,&next,&gate,&result))
        return false;
    /* $4667 updates B9/BA. The seed copy at BB is unchanged. */
    clock->rng.state_28b9=(uint8_t)next.owner.jp.random_seed;
    clock->rng.state_28ba=(uint8_t)(next.owner.jp.random_seed>>8u);
    *runtime=next;
    *receipt=result;
    return true;
}
