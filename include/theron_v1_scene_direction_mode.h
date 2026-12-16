#ifndef THERON_V1_SCENE_DIRECTION_MODE_H
#define THERON_V1_SCENE_DIRECTION_MODE_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef struct {
    bool ready,jp;
    uint8_t direction_to_row[16],row_to_index[8];
} TheronV1SceneModeSource;
bool theron_v1_scene_mode_source_read(const uint8_t *track,size_t size,
    const char *md5,TheronV1SceneModeSource *out);

typedef struct {
    uint8_t mode_290d,aux_290e,saved_290f,saved_2910,input_28b8;
} TheronV1SceneModeState;
typedef enum {
    THERON_MODE_INVALID=-1,
    THERON_MODE_DEFER_FIVE,
    THERON_MODE_CHECK,
    THERON_MODE_RETURN,
    THERON_MODE_FIRST_INDEX,
    THERON_MODE_FALLBACK
} TheronV1SceneModeRoute;
/* Enter at $D3AB / $D3B9 with the selected nonzero mode.
 * Mode 5 is deliberately deferred without mutating state. */
TheronV1SceneModeRoute theron_v1_scene_mode_begin(
    const TheronV1SceneModeSource *source,TheronV1SceneModeState *state,uint8_t mode);
/* Enter after the caller-owned $D479 / $D487 check. Its Z flag and
 * post-call state must be supplied. FIRST_INDEX and FALLBACK return
 * the X value to use at the next source-owned operation. */
TheronV1SceneModeRoute theron_v1_scene_mode_finish(
    const TheronV1SceneModeSource *source,TheronV1SceneModeState *state,
    bool check_zero,uint8_t *index);
#endif
