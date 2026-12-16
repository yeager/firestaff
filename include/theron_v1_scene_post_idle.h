#ifndef THERON_V1_SCENE_POST_IDLE_H
#define THERON_V1_SCENE_POST_IDLE_H
#include "theron_v1_scene_post_search.h"
#include "theron_v1_scene_idle_dispatch.h"

/* Enter only after the post-search continuation returns IDLE.
 * The caller supplies live $DB and visibility and owns subsequent IRQs.
 * RETURN has applied the idle sprite/mode writes. SEARCH has also
 * initialized $D479/$D487, even for mode 0 or $FF. The tail search
 * returns to the original caller, not to the completed post-search.
 * Failure is atomic.
 * No check, collision or movement is executed. */
TheronV1ScenePostSearchRoute theron_v1_scene_post_idle(
    TheronV1ScenePostSearchRoute,
    const TheronV1SceneIdleDispatchSource *,const TheronV1SceneSearchSource *,
    uint8_t zp_db,uint8_t visibility,TheronV1SceneInputDispatchState *,
    TheronV1SceneDirectionSprite *,TheronV1SceneSearchState *);
#endif
