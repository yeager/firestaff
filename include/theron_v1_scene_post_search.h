#ifndef THERON_V1_SCENE_POST_SEARCH_H
#define THERON_V1_SCENE_POST_SEARCH_H
#include "theron_v1_scene_input_search.h"
#include "theron_v1_scene_direction_mode.h"
#include "theron_v1_scene_direction_default.h"

typedef struct { bool ready,jp; uint8_t offsets[8]; } TheronV1ScenePostSearchSource;
bool theron_v1_scene_post_search_read(const uint8_t *,size_t,const char *,
    TheronV1ScenePostSearchSource *);

typedef struct {
    uint8_t phase,index;
    bool fallback;
} TheronV1ScenePostSearch;

typedef struct {
    bool checked; /* recheck receipt is valid only when true */
    TheronV1SceneDirectionCheckReceipt check;
} TheronV1ScenePostSearchReceipt;

typedef enum {
    THERON_POST_SEARCH_INVALID=-1,
    THERON_POST_SEARCH_LOOKUP,  /* step the $D3F9 lookup */
    THERON_POST_SEARCH_RECHECK, /* step $D3E5/$D3EC */
    THERON_POST_SEARCH_SEARCH,   /* execute pending $D479 */
    THERON_POST_SEARCH_RETURN,   /* source returns A=1 */
    THERON_POST_SEARCH_IDLE      /* enter $D41A */
} TheronV1ScenePostSearchRoute;

/* Enter only at $D3C8/$D3D6 after the caller's source branch accepted
 * a zero search result. This entry is not used by every search caller.
 * Save the mode/aux pair and select the first lookup or fallback. */
TheronV1ScenePostSearchRoute theron_v1_scene_post_search_begin(
    const TheronV1ScenePostSearchSource *,const TheronV1SceneModeSource *,
    const TheronV1SceneInputSearchReceipt *,
    TheronV1SceneInputDispatchState *,TheronV1ScenePostSearch *);

/* Enter on the actual Z flag returned by $D479/$D487. This avoids
 * treating A as a substitute for the processor's returned Z flag. */
TheronV1ScenePostSearchRoute theron_v1_scene_post_search_begin_on_zero(
    const TheronV1ScenePostSearchSource *,const TheronV1SceneModeSource *,
    bool z,TheronV1SceneInputDispatchState *,TheronV1ScenePostSearch *);

/* Execute one lookup or fallback recheck. A live MPR3 view and optional
 * special context are needed only on RECHECK. The source may index beyond
 * the verified $D46D table; such cases are rejected without writes. */
TheronV1ScenePostSearchRoute theron_v1_scene_post_search_step(
    const TheronV1ScenePostSearchSource *,const TheronV1SceneModeSource *,
    const TheronV1SceneDirectionCheckSource *,
    const uint8_t *mpr3,size_t size,const TheronV1SceneDirectionSpecialInputs *,
    TheronV1SceneInputDispatchState *,TheronV1SceneDirectionSprite *,
    TheronV1SceneSearchState *,TheronV1ScenePostSearch *,
    TheronV1ScenePostSearchReceipt *);

/* Opt in to the $D4FE fallback for mode zero or mode >= $0D with
 * $DB zero. The caller supplies live inputs at each recheck. */
TheronV1ScenePostSearchRoute theron_v1_scene_post_search_step_with_default(
    const TheronV1ScenePostSearchSource *,const TheronV1SceneModeSource *,
    const TheronV1SceneDirectionCheckSource *,
    const uint8_t *,size_t,const TheronV1SceneDirectionSpecialInputs *,
    const TheronV1SceneDirectionDefaultInputs *,
    TheronV1SceneInputDispatchState *,TheronV1SceneDirectionSprite *,
    TheronV1SceneSearchState *,TheronV1ScenePostSearch *,
    TheronV1ScenePostSearchReceipt *);

/* Supply the terminal result of the nested search. A zero result repeats
 * the same lookup with the updated C7..CA; nonzero returns A=1. */
TheronV1ScenePostSearchRoute theron_v1_scene_post_search_resume(
    const TheronV1SceneInputSearchReceipt *,TheronV1ScenePostSearch *);
/* Supply the actual Z returned by the nested search. */
TheronV1ScenePostSearchRoute theron_v1_scene_post_search_resume_on_flags(
    const TheronV1SceneInputSearchReceipt *,bool z,TheronV1ScenePostSearch *);
#endif
