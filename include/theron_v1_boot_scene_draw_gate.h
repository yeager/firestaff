#ifndef THERON_V1_BOOT_SCENE_DRAW_GATE_H
#define THERON_V1_BOOT_SCENE_DRAW_GATE_H
#include "theron_v1_boot_scene_runtime.h"
#include "theron_v1_scene_cold_schedule_jp.h"
#include "theron_v1_scene_cold_schedule_us.h"
#include "theron_v1_scene_draw_gate_source.h"

typedef struct {
    TheronV1SceneDrawGate gate; /* post-dispatch $BB/$BA and busy */
    TheronV1SceneDrawGateCall call; /* next source call */
} TheronV1BootSceneDrawDispatch;

/* At the actual $6A:CC9A/$CCAD dispatch inside the nested $4200
 * allocator, derive the cold gate from the live initialized scene owner.
 * The caller owns entry into this source boundary, IRQ delivery and the
 * returned $50AF/$50B4 call. The $CD8C/$CD9F busy clear is committed to
 * runtime. The clock is checked for a completed IRQ and seeded startup phase;
 * its timer and RNG are never advanced here. Failure is atomic.
 *
 * The stored $40/$41 pose must still be the live source pose at this cold
 * boundary. The native world snapshot must remain unchanged. This bounded
 * route excludes later dispatches and does not execute the scan or draw. */
bool theron_v1_boot_scene_draw_gate_jp(const Theron_V1_BootProfile *,
    const Theron_V1_World *,TheronV1BootSceneRuntime *,
    const TheronV1SceneColdScheduleJP *,const TheronV1SceneClock *,bool,
    TheronV1BootSceneDrawDispatch *);
bool theron_v1_boot_scene_draw_gate_us(const Theron_V1_BootProfile *,
    const Theron_V1_World *,TheronV1BootSceneRuntime *,
    const TheronV1SceneColdScheduleUS *,const TheronV1SceneClock *,bool,
    TheronV1BootSceneDrawDispatch *);
#endif
