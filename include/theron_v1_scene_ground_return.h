#ifndef THERON_V1_SCENE_GROUND_RETURN_H
#define THERON_V1_SCENE_GROUND_RETURN_H

#include "theron_v1_scene_gate_owner.h"
#include "theron_v1_scene_ground_dispatch.h"
#include "theron_v1_scene_ground_scan.h"

typedef struct {
    TheronV1SceneGroundDispatchSource dispatch;
    uint32_t tag;
} TheronV1SceneGroundReturnSource;

typedef struct {
    uint16_t next_pc, return_pc;
    uint8_t a,x,y;
} TheronV1SceneGroundReturnCall;

bool theron_v1_scene_ground_return_read(const uint8_t *,size_t,const char *,
    TheronV1SceneGroundReturnSource *);

/* Execute $5705/$5707, the outer $5527/$5529 scratch restore and the
 * selected $B09E/$B121 entry through the JSR to $C1DF or $AC24.
 * scan must have just returned DONE and $36/$37 must match its handle.
 * saved_b6_bb is the six-byte ascending snapshot taken immediately
 * before $5527. The caller supplies live X/Y at $5705, work RAM with
 * MPR1 alias, the pending gate, and the live patched MPR5 code window.
 * Only the listed RAM effects are projected. CPU stack, flags, timing,
 * trampoline scratch/self-modification, JSR and subsequent work remain
 * caller-owned. Failure leaves RAM and out unchanged. */
bool theron_v1_scene_ground_return(
    const TheronV1SceneGroundReturnSource *,const Theron_V1_World *,
    const TheronV1SceneGateOwner *,const TheronV1SceneGroundScan *,
    const uint8_t saved_b6_bb[6],uint8_t *ram,size_t ram_size,
    const TheronV1BitmapBlockBus *,uint8_t mpr5,uint8_t x,uint8_t y,
    bool decimal,TheronV1SceneGroundReturnCall *out);

#endif
