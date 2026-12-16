#ifndef THERON_V1_SCENE_DIRECTION_CHECK_H
#define THERON_V1_SCENE_DIRECTION_CHECK_H

#include "theron_v1_scene_direction_dispatch.h"
#include "theron_v1_scene_direction_special.h"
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
 * The $D588 special case and other entry modes remain unsupported here.
 * On failure sprite and receipt are unchanged. No party movement occurs. */
bool theron_v1_scene_direction_check(const TheronV1SceneDirectionCheckSource *,
    const uint8_t *mpr3,size_t size,uint8_t mode,uint8_t aux,
    TheronV1SceneDirectionSprite *sprite,TheronV1SceneDirectionCheckReceipt *out);

/* Optional live inputs at $D530. The table is the currently mapped
 * $D5A7/$D5B5 code table, and sprite_x must match the sprite shadow.
 * visibility is the live $2E1C/$2E1D byte, used only if the helper reads it.
 * The regional source must be authenticated separately. */
typedef struct {
    const TheronV1SceneDirectionSpecialSource *source;
    const uint8_t *live_table;
    size_t table_size;
    uint8_t sprite_x, visibility;
} TheronV1SceneDirectionSpecialInputs;

/* Opt in to the $FE path. Other paths behave like the original API.
 * Missing, inconsistent or unsupported special inputs fail without writes.
 * C8 in the receipt is the actual $D530 result, not the $FE marker. */
bool theron_v1_scene_direction_check_with_special(
    const TheronV1SceneDirectionCheckSource *,const uint8_t *mpr3,size_t size,
    uint8_t mode,uint8_t aux,const TheronV1SceneDirectionSpecialInputs *,
    TheronV1SceneDirectionSprite *sprite,TheronV1SceneDirectionCheckReceipt *out);

/* Call at a pending search check. Search's sprite shadows must match sprite
 * on entry. Execute the direct check, propagate the live shadow writes and
 * resume the existing search with the returned N/Z outcome. */
TheronV1SceneSearchRoute theron_v1_scene_direction_search_check(
    const TheronV1SceneDirectionCheckSource *,const uint8_t *mpr3,size_t size,
    TheronV1SceneSearchState *state,TheronV1SceneDirectionSprite *sprite,
    TheronV1SceneDirectionCheckReceipt *out);

/* The caller supplies current $D530 inputs for this individual check.
 * Refresh sprite_x after any preceding check that wrote the sprite.
 * Invalid inputs leave state, sprite and receipt unchanged. */
TheronV1SceneSearchRoute theron_v1_scene_direction_search_check_with_special(
    const TheronV1SceneDirectionCheckSource *,const uint8_t *mpr3,size_t size,
    const TheronV1SceneDirectionSpecialInputs *,TheronV1SceneSearchState *state,
    TheronV1SceneDirectionSprite *sprite,TheronV1SceneDirectionCheckReceipt *out);

/* Call only after THERON_TURN_NEEDS_CHECK. Resume turn validation using
 * the returned N/Z and the actual C7/C8 written by $D515. */
TheronV1SceneTurnRoute theron_v1_scene_direction_turn_check(
    const TheronV1SceneDirectionCheckSource *,const uint8_t *mpr3,size_t size,
    TheronV1SceneTurnState *state,TheronV1SceneDirectionSprite *sprite,
    TheronV1SceneDirectionCheckReceipt *out);
/* The same opt-in live inputs apply to the turn's individual check.
 * The original wrapper continues to reject $FE. */
TheronV1SceneTurnRoute theron_v1_scene_direction_turn_check_with_special(
    const TheronV1SceneDirectionCheckSource *,const uint8_t *mpr3,size_t size,
    const TheronV1SceneDirectionSpecialInputs *,TheronV1SceneTurnState *state,
    TheronV1SceneDirectionSprite *sprite,TheronV1SceneDirectionCheckReceipt *out);
#endif
