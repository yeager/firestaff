#ifndef THERON_V1_SCENE_STARTUP_WAIT_H
#define THERON_V1_SCENE_STARTUP_WAIT_H
#include "theron_v1_scene_startup_transition.h"
#include "theron_v1_scene_vblank_wait.h"

/* Relevant live RAM at the cold startup continuation. */
typedef struct {
    uint8_t zp_db,ram_2e09,saved_42b4,ram_2ffc,override_first;
    uint8_t ram_2e0a,saved_42b7,ram_2ffd;
} TheronV1SceneStartupWaitRam;
typedef struct {
    unsigned phase;
    TheronV1SceneVblankWait wait;
    uint8_t region;
} TheronV1SceneStartupWait;
typedef enum {
    THERON_STARTUP_WAIT_INVALID=-1,
    THERON_STARTUP_CALL_4190,
    THERON_STARTUP_CALL_45DD_EXIT,
    THERON_STARTUP_WAIT_SAMPLE,
    THERON_STARTUP_WAIT_PENDING,
    THERON_STARTUP_WAIT_CLEAR,
    THERON_STARTUP_CONTINUE
} TheronV1SceneStartupWaitResult;

/* Regional cold path after the two source seed reads. The caller executes
 * $4190 before resuming. Zero initialize wait. */
TheronV1SceneStartupWaitResult theron_v1_scene_startup_wait_begin(
    const TheronV1SceneStartupSource *source,const TheronV1SceneVblankWaitSource *timer,
    TheronV1SceneStartupWait *wait,const TheronV1SceneClock *clock,
    TheronV1SceneStartupWaitRam *ram);
/* True only while the caller owns the synchronous $4190 call. */
bool theron_v1_scene_startup_in_4190(const TheronV1SceneStartupWait *wait);
/* Resume after $4190. A negative $267C takes the regional bank-call return.
 * Otherwise copy the regional display byte ($42B4->$2FFC JP,
 * $42B7->$2FFD US) and enter the IRQ-enabled timer wait. */
TheronV1SceneStartupWaitResult theron_v1_scene_startup_wait_after_4190(
    const TheronV1SceneVblankWaitSource *timer,TheronV1SceneStartupWait *wait,
    TheronV1SceneStartupWaitRam *ram,bool *irq_enabled);
TheronV1SceneStartupWaitResult theron_v1_scene_startup_wait_sample(
    const TheronV1SceneVblankWaitSource *timer,TheronV1SceneStartupWait *wait,
    TheronV1SceneClock *clock);
TheronV1SceneStartupWaitResult theron_v1_scene_startup_wait_poll(
    const TheronV1SceneVblankWaitSource *timer,TheronV1SceneStartupWait *wait,
    TheronV1SceneClock *clock,bool *irq_enabled);
/* The separate $4053 timer clear follows PLP/RTS. */
TheronV1SceneStartupWaitResult theron_v1_scene_startup_wait_clear(
    TheronV1SceneStartupWait *wait,TheronV1SceneClock *clock);
#endif
