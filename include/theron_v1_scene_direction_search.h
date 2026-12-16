#ifndef THERON_V1_SCENE_DIRECTION_SEARCH_H
#define THERON_V1_SCENE_DIRECTION_SEARCH_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef struct { bool ready,jp; } TheronV1SceneSearchSource;
bool theron_v1_scene_search_source_read(const uint8_t *track,size_t size,
    const char *md5,TheronV1SceneSearchSource *out);

/* Source-owned bytes. The caller supplies the effects of each $D4EC /
 * $D4FA call before resuming the search. */
typedef struct {
    uint8_t mode_290d,aux_290e,packed_2eba,coord_2e3a,zp_cd,zp_ce;
    uint8_t scratch_20cb,scratch_20cc;
    uint8_t phase,stack_distance;
} TheronV1SceneSearchState;
typedef enum {
    THERON_SEARCH_INVALID=-1,
    THERON_SEARCH_CHECK,
    THERON_SEARCH_ZERO,
    THERON_SEARCH_ONE,
    THERON_SEARCH_TAIL_CHECK,
    THERON_SEARCH_TAIL_RESULT
} TheronV1SceneSearchRoute;
typedef enum {
    THERON_SEARCH_NEGATIVE, THERON_SEARCH_NONZERO, THERON_SEARCH_IS_ZERO
} TheronV1SceneSearchCheck;

/* Enter $D479 / $D487. Each CHECK or TAIL_CHECK requests one
 * source-equivalent $D4EC / $D4FA call. The caller must bound execution.
 * ZERO and TAIL_RESULT forward the caller's check result. ONE returns
 * the source's LDA #1 result. TAIL_RESULT preserves the final check. */
TheronV1SceneSearchRoute theron_v1_scene_search_begin(
    const TheronV1SceneSearchSource *source,TheronV1SceneSearchState *state);
TheronV1SceneSearchRoute theron_v1_scene_search_resume(
    const TheronV1SceneSearchSource *source,TheronV1SceneSearchState *state,
    TheronV1SceneSearchCheck check);
#endif
