#include "theron_v1_scene_startup_wait.h"

enum { IDLE, CALL_4190, EXIT_PATH, SAMPLE, POLL, CLEAR, DONE };
bool theron_v1_scene_startup_in_4190(const TheronV1SceneStartupWait *wait)
{
    return wait && wait->phase==CALL_4190;
}
static bool matching_timer(const TheronV1SceneVblankWaitSource *timer,
    const TheronV1SceneStartupWait *wait)
{
    return timer && timer->ready && wait &&
        wait->region==(timer->jp?1u:2u);
}

TheronV1SceneStartupWaitResult theron_v1_scene_startup_wait_begin(
    const TheronV1SceneStartupSource *source,const TheronV1SceneVblankWaitSource *timer,
    TheronV1SceneStartupWait *wait,const TheronV1SceneClock *clock,
    TheronV1SceneStartupWaitRam *ram)
{
    if (!source || source->tag!=UINT32_C(0x53544754) || !timer || !timer->ready ||
        source->region!=(timer->jp?1u:2u) || !wait || wait->phase!=IDLE || !clock ||
        clock->irq.stage || clock->phase!=THERON_SCENE_CLOCK_SEEDED || !ram)
        return THERON_STARTUP_WAIT_INVALID;
    ram->zp_db=0;
    if (timer->jp) ram->ram_2e09=0;
    else ram->ram_2e0a=0;
    wait->region=source->region;
    wait->phase=CALL_4190;
    return THERON_STARTUP_CALL_4190;
}

TheronV1SceneStartupWaitResult theron_v1_scene_startup_wait_after_4190(
    const TheronV1SceneVblankWaitSource *timer,TheronV1SceneStartupWait *wait,
    TheronV1SceneStartupWaitRam *ram,bool *irq_enabled)
{
    if (!matching_timer(timer,wait) || wait->phase!=CALL_4190 || !ram || !irq_enabled)
        return THERON_STARTUP_WAIT_INVALID;
    if (ram->override_first&0x80u) {
        wait->phase=EXIT_PATH;
        return THERON_STARTUP_CALL_45DD_EXIT;
    }
    TheronV1SceneVblankWait next={0};
    if (theron_v1_scene_vblank_wait_enter(timer,&next,irq_enabled)!=THERON_VBLANK_WAIT_SAMPLE)
        return THERON_STARTUP_WAIT_INVALID;
    if (timer->jp) ram->ram_2ffc=ram->saved_42b4;
    else ram->ram_2ffd=ram->saved_42b7;
    wait->wait=next;
    wait->phase=SAMPLE;
    return THERON_STARTUP_WAIT_SAMPLE;
}

TheronV1SceneStartupWaitResult theron_v1_scene_startup_wait_sample(
    const TheronV1SceneVblankWaitSource *timer,TheronV1SceneStartupWait *wait,
    TheronV1SceneClock *clock)
{
    if (!matching_timer(timer,wait) || wait->phase!=SAMPLE || !clock ||
        clock->irq.stage || clock->phase!=THERON_SCENE_CLOCK_SEEDED)
        return THERON_STARTUP_WAIT_INVALID;
    TheronV1SceneVblankWait next=wait->wait;
    if (theron_v1_scene_vblank_wait_sample(timer,&next,clock)!=THERON_VBLANK_WAIT_PENDING ||
        !theron_v1_scene_clock_wait_begin(clock)) return THERON_STARTUP_WAIT_INVALID;
    wait->wait=next;
    wait->phase=POLL;
    return THERON_STARTUP_WAIT_PENDING;
}

TheronV1SceneStartupWaitResult theron_v1_scene_startup_wait_poll(
    const TheronV1SceneVblankWaitSource *timer,TheronV1SceneStartupWait *wait,
    TheronV1SceneClock *clock,bool *irq_enabled)
{
    if (!matching_timer(timer,wait) || wait->phase!=POLL || !clock ||
        clock->phase!=THERON_SCENE_CLOCK_WAIT || !irq_enabled)
        return THERON_STARTUP_WAIT_INVALID;
    TheronV1SceneVblankWait next=wait->wait;
    bool enabled=*irq_enabled;
    TheronV1SceneVblankWaitResult r=
        theron_v1_scene_vblank_wait_poll(timer,&next,clock,&enabled);
    if (r==THERON_VBLANK_WAIT_INVALID) return THERON_STARTUP_WAIT_INVALID;
    if (r==THERON_VBLANK_WAIT_DONE) {
        if (!theron_v1_scene_clock_wait_poll(clock)) return THERON_STARTUP_WAIT_INVALID;
        wait->phase=CLEAR;
    }
    wait->wait=next;
    *irq_enabled=enabled;
    return r==THERON_VBLANK_WAIT_DONE?THERON_STARTUP_WAIT_CLEAR:THERON_STARTUP_WAIT_PENDING;
}

TheronV1SceneStartupWaitResult theron_v1_scene_startup_wait_clear(
    TheronV1SceneStartupWait *wait,TheronV1SceneClock *clock)
{
    if (!wait || wait->phase!=CLEAR || !theron_v1_scene_clock_clear(clock))
        return THERON_STARTUP_WAIT_INVALID;
    wait->phase=DONE;
    return THERON_STARTUP_CONTINUE;
}
