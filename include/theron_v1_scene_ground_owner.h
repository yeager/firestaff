#ifndef THERON_V1_SCENE_GROUND_OWNER_H
#define THERON_V1_SCENE_GROUND_OWNER_H
#include "theron_v1_scene_ground_return.h"
#include "theron_v1_scene_descriptor.h"

typedef struct {
    TheronV1SceneGroundReturnSource ret;
    TheronV1SceneGroundScanSource scan;
    uint32_t tag;
} TheronV1SceneGroundOwnerSource;

typedef struct {
    TheronV1SceneGroundScan scan;
    TheronV1SceneTileSetup setup;
    uint8_t saved_b6_bb[6];
    unsigned phase;
} TheronV1SceneGroundOwner;

typedef enum {
    THERON_GROUND_OWNER_INVALID=-1,
    THERON_GROUND_OWNER_FOLLOW,
    THERON_GROUND_OWNER_C1DF,
    THERON_GROUND_OWNER_HANDLERS,
    THERON_GROUND_OWNER_DIRECT_C1DF
} TheronV1SceneGroundOwnerAction;

typedef struct {
    uint16_t pc, return_pc, inline_address;
    uint8_t a,x,y;
    TheronV1SceneGroundDispatch dispatch;
} TheronV1SceneGroundOwnerCall;

bool theron_v1_scene_ground_owner_read(const uint8_t *,size_t,const char *,
    TheronV1SceneGroundOwnerSource *);

/* Begin after $5034 or the $5678 bridge, with live $36/$37, $00 and
 * MPR3. saved_b6_bb is captured before the gate's $5527 call.
 * The caller owns source CPU, stack, timing and other scratch effects. */
bool theron_v1_scene_ground_owner_begin(const TheronV1SceneGroundOwnerSource *,
    TheronV1SceneGroundOwner *,const TheronV1SceneTileSetup *,
    const Theron_V1_World *,const TheronV1SceneGateOwner *,
    const uint8_t saved_b6_bb[6],const uint8_t *ram,size_t,uint8_t mpr3,
    bool decimal);

/* One source iteration or the return/draw-entry transition. The caller
 * supplies live X/Y at $5705 if the scan ends. Bus and physical views
 * must describe the same live memory. On FOLLOW, the owner mirrors
 * $36/$37 and any $4D store and issues source MPR3 mappings. On C1DF,
 * the caller executes the returned call, using the supplied inline
 * descriptor when inline_address is nonzero. DIRECT_C1DF is the separate
 * zero-$47 route and remains caller-owned. HANDLERS contains the ordered
 * source handler addresses. Only listed RAM effects are projected. */
TheronV1SceneGroundOwnerAction theron_v1_scene_ground_owner_step(
    const TheronV1SceneGroundOwnerSource *,TheronV1SceneGroundOwner *,
    const Theron_V1_World *,const TheronV1SceneGateOwner *,uint8_t *ram,size_t,
    const TheronV1BitmapBlockBus *,TheronV1SceneMapMpr,
    TheronV1SceneGroundBankView,void *view_context,uint8_t mpr5,uint8_t x,
    uint8_t y,bool decimal,TheronV1SceneGroundOwnerCall *);

/* After the $AC24/$AC32 call to $C1DF returns, use live $47/$48
 * to select the inline handlers. The caller owns $C1DF and its effects. */
bool theron_v1_scene_ground_owner_resume(
    const TheronV1SceneGroundOwnerSource *,TheronV1SceneGroundOwner *,
    const Theron_V1_World *,const uint8_t *ram,size_t,
    TheronV1SceneGroundBankView,void *,TheronV1SceneGroundOwnerCall *);

#endif
