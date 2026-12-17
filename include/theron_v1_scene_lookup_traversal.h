#ifndef THERON_V1_SCENE_LOOKUP_TRAVERSAL_H
#define THERON_V1_SCENE_LOOKUP_TRAVERSAL_H
#include "theron_v1_scene_ground_chain.h"
#include "theron_v1_scene_ground_scan.h"
#include "theron_v1_scene_descriptor.h"
typedef struct { uint32_t tag; bool jp; } TheronV1SceneLookupTraversalSource;
typedef struct { bool active; } TheronV1SceneLookupTraversal;
typedef enum {
    THERON_LOOKUP_TRAVERSAL_INVALID=-1,
    THERON_LOOKUP_TRAVERSAL_UNSUPPORTED,
    THERON_LOOKUP_TRAVERSAL_NEXT,
    THERON_LOOKUP_TRAVERSAL_A686
} TheronV1SceneLookupTraversalAction;
typedef struct {
    uint16_t handle, next_handle, pointer;
    uint8_t type, bank;
} TheronV1SceneLookupTraversalStep;

bool theron_v1_scene_lookup_traversal_read(const uint8_t *,size_t,const char *,
    TheronV1SceneLookupTraversalSource *);
/* After $A61D saved X/Y to $57/$58 and its inline byte to $52.
 * Admit $57<8, ($57|$58)!=0 and a non-$FFFE $4B/$4C. Project
 * $A282/$A2D3 to $A63F into the live 8 KiB work page. */
TheronV1SceneLookupTraversalAction theron_v1_scene_lookup_traversal_begin(
    const TheronV1SceneLookupTraversalSource *,uint8_t *ram,size_t size,
    bool decimal_mode,TheronV1SceneLookupTraversal *);
/* One $A63F..$A685 iteration. The caller owns MPR3 mapping, CPU flags,
 * stack, timing and scratch $14..$1D used by $5142/$59B9. The mapping
 * callback must apply immediately. Only paths that do not call $A979
 * are admitted. A686 yields the remaining continuation to the caller.
 * Binary arithmetic mode is required. A bank view must remain stable
 * and may alias the work page. */
TheronV1SceneLookupTraversalAction theron_v1_scene_lookup_traversal_step(
    const TheronV1SceneLookupTraversalSource *,TheronV1SceneLookupTraversal *,
    uint8_t *ram,size_t size,bool decimal_mode,TheronV1SceneGroundBankView,TheronV1SceneMapMpr,
    void *context,TheronV1SceneLookupTraversalStep *);
#endif
