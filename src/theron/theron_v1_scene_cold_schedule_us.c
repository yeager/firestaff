#include "theron_v1_scene_cold_schedule_us.h"
#include "theron_v1_scene_draw_gate_source.h"

enum { IDLE, IN_4190, IN_4200, RETURNED_4190, FAILED };

typedef struct {
    TheronV1SceneColdScheduleUS *schedule;
    TheronV1SceneColdCallUS call;
    void *context;
} AllocatorCall;

static bool allocate(void *opaque)
{
    AllocatorCall *call=opaque;
    call->schedule->phase=IN_4200;
    bool result=call->call(call->context,call->schedule);
    call->schedule->phase=IN_4190;
    return result;
}

bool theron_v1_scene_cold_schedule_in_4200_us(const TheronV1SceneColdScheduleUS *s)
{
    return s && s->phase==IN_4200 && s->mode_2efc &&
        *s->mode_2efc==1u && theron_v1_scene_startup_in_4190(&s->startup);
}

bool theron_v1_scene_cold_schedule_allocator_us(
    TheronV1SceneColdScheduleUS *s,TheronV1SceneColdCallUS call,void *context)
{
    if (!s || s->phase!=IN_4190 || s->allocator_called || !s->mode_2efc ||
        *s->mode_2efc!=0u || !call || !theron_v1_scene_startup_in_4190(&s->startup))
        return false;
    s->allocator_called=true;
    AllocatorCall a={s,call,context};
    s->allocator_succeeded=theron_v1_scene_cold_allocate_source(s->mode_2efc,allocate,&a);
    return s->allocator_succeeded;
}

TheronV1SceneStartupWaitResult theron_v1_scene_cold_schedule_resume_us(
    const TheronV1SceneStartupSource *source,const TheronV1SceneVblankWaitSource *timer,
    TheronV1SceneColdScheduleUS *s,TheronV1SceneClock *clock,
    TheronV1SceneStartupWaitRam *ram,uint8_t *mode,bool *irq_enabled,
    TheronV1SceneColdCallUS call_4190,void *context)
{
    if (!source || source->tag!=UINT32_C(0x53544754) || source->region!=2u ||
        !timer || !timer->ready || timer->jp!=false ||
        !s || s->phase!=IDLE || s->mode_2efc ||
        s->allocator_called || s->allocator_succeeded ||
        !theron_v1_scene_startup_in_4190(&s->startup) ||
        s->startup.region!=2u || !clock || clock->irq.stage ||
        clock->phase!=THERON_SCENE_CLOCK_SEEDED || !ram || !mode || *mode ||
        !irq_enabled || !call_4190) return THERON_STARTUP_WAIT_INVALID;
    s->mode_2efc=mode;
    s->phase=IN_4190;
    if (!call_4190(context,s) || !s->allocator_called || !s->allocator_succeeded) {
        s->phase=FAILED;
        s->mode_2efc=NULL;
        return THERON_STARTUP_WAIT_INVALID;
    }
    s->phase=RETURNED_4190;
    s->mode_2efc=NULL;
    return theron_v1_scene_startup_wait_after_4190(timer,&s->startup,ram,irq_enabled);
}

TheronV1SceneStartupWaitResult theron_v1_scene_cold_schedule_start_us(
    const TheronV1SceneStartupSource *source,const TheronV1SceneVblankWaitSource *timer,
    TheronV1SceneColdScheduleUS *s,TheronV1SceneClock *clock,
    TheronV1SceneStartupWaitRam *ram,uint8_t *mode,bool *irq_enabled,
    TheronV1SceneColdCallUS call_4190,void *context)
{
    if (!source || source->region!=2u || !timer || timer->jp ||
        !s || s->phase!=IDLE || !clock || !ram || !mode || *mode ||
        !irq_enabled || !call_4190) return THERON_STARTUP_WAIT_INVALID;
    if (theron_v1_scene_startup_wait_begin(source,timer,&s->startup,clock,ram)
        !=THERON_STARTUP_CALL_4190) return THERON_STARTUP_WAIT_INVALID;
    return theron_v1_scene_cold_schedule_resume_us(source,timer,s,clock,ram,
        mode,irq_enabled,call_4190,context);
}
