#ifndef THERON_V1_SCENE_DIRECTION_BRIDGE_H
#define THERON_V1_SCENE_DIRECTION_BRIDGE_H
#include "theron_v1_scene_direction_follow.h"
#include "theron_v1_scene_direction_zero.h"
#include "theron_v1_scene_post_search.h"

typedef struct {
    TheronV1SceneDirectionFollowSource follow;
    TheronV1ScenePostSearchSource post;
    TheronV1SceneModeSource mode;
    TheronV1SceneTurnSource turn;
    bool ready;
} TheronV1SceneDirectionBridgeSource;
bool theron_v1_scene_direction_bridge_read(const uint8_t *,size_t,const char *,
    TheronV1SceneDirectionBridgeSource *);

/* Canonical source shadows. C8, CA and DB have no IRQ aliases. The zero
 * state owns $2911/$2912; the sub312 state owns $290E–$2910. The IRQ
 * owns pad, sprite 0 and the other listed zero-page bytes. */
typedef struct {
    TheronV1SceneLiveIrq *irq;
    TheronV1SceneDirectionZeroState *zero;
    TheronV1SceneDirectionSub312State *sub;
    uint8_t c8,ca,db;
} TheronV1SceneDirectionBridgeRam;

typedef enum {
    THERON_BRIDGE_INVALID=-1,
    THERON_BRIDGE_DONE,
    THERON_BRIDGE_CALL_D4EC,
    THERON_BRIDGE_CALL_D588,
    THERON_BRIDGE_CALL_SEARCH,
    THERON_BRIDGE_CALL_TAIL_SEARCH,
    THERON_BRIDGE_CALL_TURN, /* reserved for older callers */
    THERON_BRIDGE_POST_LOOKUP,
    THERON_BRIDGE_POST_RECHECK
} TheronV1SceneDirectionBridgeRoute;

/* Zero initialize and retain at a stable address through the invocation.
 * Live is the working view for existing source adapters. The canonical
 * RAM must be refreshed from external calls before resuming. */
typedef struct {
    TheronV1SceneDirectionBridgeRam *ram;
    TheronV1SceneDirectionFollowState live;
    TheronV1SceneDirectionSub312Continuation sub_call;
    TheronV1SceneDirectionFollow follow_call;
    TheronV1ScenePostSearch post;
    unsigned stage;
    uint8_t return_a; /* meaningful after DONE from follow/search */
} TheronV1SceneDirectionBridge;

/* Enter at the suspended $D2F9's $D312 call. DONE permits refresh_finish.
 * CALL_D4EC requests an external check, including a turn check. */
TheronV1SceneDirectionBridgeRoute theron_v1_scene_direction_bridge_begin(
    const TheronV1SceneDirectionBridgeSource *,TheronV1SceneDirectionBridgeRam *,
    TheronV1SceneDirectionBridge *);
/* Actual returned CPU flags are required. No flags are synthesized here. */
TheronV1SceneDirectionBridgeRoute theron_v1_scene_direction_bridge_check(
    const TheronV1SceneDirectionBridgeSource *,TheronV1SceneDirectionBridgeRam *,
    TheronV1SceneDirectionBridge *,uint8_t a,bool n,bool z);
TheronV1SceneDirectionBridgeRoute theron_v1_scene_direction_bridge_special(
    const TheronV1SceneDirectionBridgeSource *,TheronV1SceneDirectionBridgeRam *,
    TheronV1SceneDirectionBridge *,uint8_t a);
TheronV1SceneDirectionBridgeRoute theron_v1_scene_direction_bridge_search(
    const TheronV1SceneDirectionBridgeSource *,TheronV1SceneDirectionBridgeRam *,
    TheronV1SceneDirectionBridge *,uint8_t a,bool z);
/* A source adapter may operate on live during a requested external call.
 * Publish its writes before resuming. For direct canonical RAM writes,
 * skip publish; the resume functions reload canonical RAM. */
bool theron_v1_scene_direction_bridge_publish(TheronV1SceneDirectionBridgeRam *,
    TheronV1SceneDirectionBridge *);
/* Reload the working view from canonical RAM after external writes.
 * This never publishes the previous working view. */
bool theron_v1_scene_direction_bridge_reload(TheronV1SceneDirectionBridgeRam *,
    TheronV1SceneDirectionBridge *);
#endif
