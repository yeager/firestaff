#ifndef THERON_V1_SCENE_TURN_VALIDATE_H
#define THERON_V1_SCENE_TURN_VALIDATE_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef struct { bool ready,jp; } TheronV1SceneTurnSource;
bool theron_v1_scene_turn_source_read(const uint8_t *track,size_t size,
    const char *md5,TheronV1SceneTurnSource *out);

typedef struct {
    uint8_t aux_290e,mode_290d,saved_2910,zp_cb,zp_c7,zp_c8;
} TheronV1SceneTurnState;
typedef enum {
    THERON_TURN_INVALID=-1,
    THERON_TURN_NEEDS_CHECK, /* Call source $D4EC / $D4FA */
    THERON_TURN_RETRY,       /* $D372 / $D380 */
    THERON_TURN_RETURN,      /* $D419 / $D427 */
    THERON_TURN_RECHECK,     /* $D3BC / $D3CA */
    THERON_TURN_IDLE,        /* $D41A / $D428 */
    THERON_TURN_MODE         /* $D3AB / $D3B9 */
} TheronV1SceneTurnRoute;
typedef enum {
    THERON_CHECK_NEGATIVE, THERON_CHECK_NONZERO, THERON_CHECK_ZERO
} TheronV1SceneTurnCheck;

/* Enter at $D388 / $D396 after changing $290E. */
TheronV1SceneTurnRoute theron_v1_scene_turn_begin(
    const TheronV1SceneTurnSource *source,TheronV1SceneTurnState *state);
/* Enter only after NEEDS_CHECK and the caller-owned source-equivalent
 * check. State contains its post-call bytes. The check's N and Z flags
 * select the result. The mode-specific continuation remains caller-owned. */
TheronV1SceneTurnRoute theron_v1_scene_turn_finish(
    const TheronV1SceneTurnSource *source,TheronV1SceneTurnState *state,
    TheronV1SceneTurnCheck check);
#endif
