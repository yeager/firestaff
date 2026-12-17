#ifndef THERON_V1_SCENE_DIRECTION_FOLLOW_H
#define THERON_V1_SCENE_DIRECTION_FOLLOW_H

#include "theron_v1_scene_direction_sub312.h"
#include "theron_v1_scene_input_search.h"

typedef struct {
    TheronV1SceneDirectionSub312Source sub312;
    TheronV1SceneInputDispatchSource dispatch;
    bool ready,jp;
} TheronV1SceneDirectionFollowSource;

bool theron_v1_scene_direction_follow_read(const uint8_t *,size_t,const char *,
    TheronV1SceneDirectionFollowSource *);

/* Additional live source bytes. Sprite and input-dispatch shadows must
 * agree on sprite Y. The caller owns the zero-page $DB byte. */
typedef struct {
    TheronV1SceneInputDispatchState input;
    TheronV1SceneDirectionSprite sprite;
    uint8_t zp_db;
} TheronV1SceneDirectionFollowState;

typedef enum {
    THERON_FOLLOW_INVALID=-1,
    THERON_FOLLOW_CALL_D4EC,
    THERON_FOLLOW_CALL_D588,
    THERON_FOLLOW_SEARCH,
    THERON_FOLLOW_TAIL_SEARCH,
    THERON_FOLLOW_POST_SEARCH,
    THERON_FOLLOW_RETURN
} TheronV1SceneDirectionFollowRoute;

typedef struct {
    TheronV1SceneDirectionFollowState *state;
    unsigned stage;
    uint8_t return_a;
} TheronV1SceneDirectionFollow;

/* Enter after input_dispatch returns CHECK_CURRENT or IDLE, or after
 * sub312 returns CONTINUE_D3BC. The latter also enters CHECK_CURRENT.
 * Zero initialize the continuation. */
TheronV1SceneDirectionFollowRoute theron_v1_scene_direction_follow_current(
    const TheronV1SceneDirectionFollowSource *,TheronV1SceneDirectionFollowState *,
    TheronV1SceneDirectionFollow *);
TheronV1SceneDirectionFollowRoute theron_v1_scene_direction_follow_idle(
    const TheronV1SceneDirectionFollowSource *,TheronV1SceneDirectionFollowState *,
    TheronV1SceneDirectionFollow *);

/* Publish the actual $D4EC/$D4FA effects first. N and Z are the returned
 * processor flags. The result can request an idle path or $D479/$D487. */
TheronV1SceneDirectionFollowRoute theron_v1_scene_direction_follow_check(
    const TheronV1SceneDirectionFollowSource *,TheronV1SceneDirectionFollowState *,
    TheronV1SceneDirectionFollow *,uint8_t a,bool n,bool z);

/* Execute $D588/$D596 with X=$18 before calling. This entry does not
 * assume the X=$0C special-helper contract. Supply the returned A. */
TheronV1SceneDirectionFollowRoute theron_v1_scene_direction_follow_special(
    const TheronV1SceneDirectionFollowSource *,TheronV1SceneDirectionFollowState *,
    TheronV1SceneDirectionFollow *,uint8_t a);

/* After the requested search returns, publish its live writes and supply
 * its actual A and Z. POST_SEARCH enters $D3C8/$D3D6 on Z; TAIL_SEARCH
 * always returns to the original caller. RETURN exposes return_a. */
TheronV1SceneDirectionFollowRoute theron_v1_scene_direction_follow_search(
    const TheronV1SceneDirectionFollowSource *,TheronV1SceneDirectionFollowState *,
    TheronV1SceneDirectionFollow *,uint8_t a,bool z);
#endif
