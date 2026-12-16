#ifndef THERON_V1_SCENE_DIRECTION_CHECK_H
#define THERON_V1_SCENE_DIRECTION_CHECK_H

#include "theron_v1_scene_direction_dispatch.h"
#include "theron_v1_scene_direction_search.h"
#include "theron_v1_scene_turn_validate.h"

typedef struct {
    TheronV1SceneDirectionDispatchSource dispatch;
    TheronV1SceneSearchSource search;
    TheronV1SceneTurnSource turn;
    bool ready;
} TheronV1SceneDirectionCheckSource;

bool theron_v1_scene_direction_check_read(const uint8_t *track,size_t size,
    const char *md5,TheronV1SceneDirectionCheckSource *out);

typedef struct {
    uint16_t pointer; /* $C5/$C6 */
    uint8_t c7, c8;
    TheronV1SceneDirectionDispatch cpu;
} TheronV1SceneDirectionCheckReceipt;

/* Execute the direct $D4EC/$D4FA -> $D515 route for live mode $290D
 * in 1..12. The caller supplies the currently mapped MPR3 bank and $290E.
 * The $D588 special case and other entry modes remain unsupported.
 * On failure sprite and receipt are unchanged. No party movement occurs. */
bool theron_v1_scene_direction_check(const TheronV1SceneDirectionCheckSource *,
    const uint8_t *mpr3,size_t size,uint8_t mode,uint8_t aux,
    TheronV1SceneDirectionSprite *sprite,TheronV1SceneDirectionCheckReceipt *out);

/* Call at a pending search check. Search's sprite shadows must match sprite
 * on entry. Execute the direct check, propagate the live shadow writes and
 * resume the existing search with the returned N/Z outcome. */
TheronV1SceneSearchRoute theron_v1_scene_direction_search_check(
    const TheronV1SceneDirectionCheckSource *,const uint8_t *mpr3,size_t size,
    TheronV1SceneSearchState *state,TheronV1SceneDirectionSprite *sprite,
    TheronV1SceneDirectionCheckReceipt *out);

/* Call only after THERON_TURN_NEEDS_CHECK. Resume turn validation using
 * the returned N/Z and the actual C7/C8 written by $D515. */
TheronV1SceneTurnRoute theron_v1_scene_direction_turn_check(
    const TheronV1SceneDirectionCheckSource *,const uint8_t *mpr3,size_t size,
    TheronV1SceneTurnState *state,TheronV1SceneDirectionSprite *sprite,
    TheronV1SceneDirectionCheckReceipt *out);
#endif
