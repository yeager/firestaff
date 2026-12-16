#ifndef THERON_V1_SCENE_DIRECTION_SELECT_H
#define THERON_V1_SCENE_DIRECTION_SELECT_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef struct { bool ready,jp; } TheronV1SceneDirectionSource;
bool theron_v1_scene_direction_source_read(const uint8_t *track,size_t size,
    const char *md5,TheronV1SceneDirectionSource *out);

/* Enter after the direction gate. C9 and CA must be supplied by the
 * source-equivalent preceding state reader. */
typedef struct {
    uint8_t input_28b8,zp_c9,zp_ca,aux_290e,zp_cb;
} TheronV1SceneDirectionSelect;
typedef enum {
    THERON_SELECT_INVALID=-1,
    THERON_SELECT_RECHECK,       /* $D3BC / $D3CA */
    THERON_SELECT_IDLE,          /* $D41A / $D428 */
    THERON_SELECT_MODE,          /* $D3AB / $D3B9 */
    THERON_SELECT_TURN_CHECK     /* $D388 / $D396 */
} TheronV1SceneDirectionSelection;
/* MODE stops before the source's mode-specific work. TURN_CHECK stops
 * before validation of the new orientation. No movement is committed. */
TheronV1SceneDirectionSelection theron_v1_scene_direction_select(
    const TheronV1SceneDirectionSource *source,TheronV1SceneDirectionSelect *state);
#endif
