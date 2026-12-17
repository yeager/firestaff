#ifndef THERON_V1_SCENE_COLD_SCHEDULE_JP_H
#define THERON_V1_SCENE_COLD_SCHEDULE_JP_H
#include "theron_v1_scene_startup_wait.h"

typedef struct TheronV1SceneColdScheduleJP TheronV1SceneColdScheduleJP;
typedef bool (*TheronV1SceneColdCallJP)(void *context,
    TheronV1SceneColdScheduleJP *schedule);

/* Zero initialize. The source wait remains available for the existing
 * sample/poll/clear operations after start returns. */
struct TheronV1SceneColdScheduleJP {
    TheronV1SceneStartupWait startup;
    uint8_t *mode_2efb;
    unsigned phase;
    bool allocator_called, allocator_succeeded;
};

/* Enter $4190 after the seed reads. call_4190 executes the caller-owned
 * source work and invokes allocator_4200 at its actual nested boundary.
 * Upon return this executes the $4040 branch and $4526 wait entry.
 * Failure can leave live source effects in place. */
TheronV1SceneStartupWaitResult theron_v1_scene_cold_schedule_start_jp(
    const TheronV1SceneStartupSource *source,const TheronV1SceneVblankWaitSource *timer,
    TheronV1SceneColdScheduleJP *schedule,TheronV1SceneClock *clock,
    TheronV1SceneStartupWaitRam *ram,uint8_t *mode_2efb,bool *irq_enabled,
    TheronV1SceneColdCallJP call_4190,void *context);

/* Resume an already entered $4190 boundary, for example after
 * theron_v1_scene_seed_entry_to_4190 wrote schedule->startup. The
 * caller owns the source work within $4190 and its live IRQ delivery.
 * This avoids repeating the $4034/$4036 stores. */
TheronV1SceneStartupWaitResult theron_v1_scene_cold_schedule_resume_jp(
    const TheronV1SceneStartupSource *source,const TheronV1SceneVblankWaitSource *timer,
    TheronV1SceneColdScheduleJP *schedule,TheronV1SceneClock *clock,
    TheronV1SceneStartupWaitRam *ram,uint8_t *mode,bool *irq_enabled,
    TheronV1SceneColdCallJP call_4190,void *context);

/* Call only from call_4190 at $4200. The allocator runs with $2EFB
 * incremented and the startup owner still inside $4190. Its caller can
 * perform the initial gate, source scan and draw before returning.
 * The mode is cleared on return, including a reported failure. */
bool theron_v1_scene_cold_schedule_allocator_jp(
    TheronV1SceneColdScheduleJP *schedule,TheronV1SceneColdCallJP call_4200,
    void *context);
bool theron_v1_scene_cold_schedule_in_4200_jp(
    const TheronV1SceneColdScheduleJP *schedule);
#endif
