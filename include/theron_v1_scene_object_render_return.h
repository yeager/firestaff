#ifndef THERON_V1_SCENE_OBJECT_RENDER_RETURN_H
#define THERON_V1_SCENE_OBJECT_RENDER_RETURN_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef struct {
    uint32_t tag;
} TheronV1SceneObjectRenderReturnSource;

bool theron_v1_scene_object_render_return_read_jp(const uint8_t *track,
    size_t size, const char *md5, TheronV1SceneObjectRenderReturnSource *out);

/* Bounded $D83E/$D8CB return path for observed object stages 2..5.
 * bounds is $2977+direction/$297B+direction, b8 is the value after
 * $CF91 returns. Only the $D69C early return is admitted. On success
 * increment $2926 modulo 256. No drawing or other RAM is updated. */
bool theron_v1_scene_object_render_return_jp(
    const TheronV1SceneObjectRenderReturnSource *source,
    uint8_t stage, uint8_t direction, uint8_t db, uint16_t bounds,
    uint8_t b8, uint8_t *redraw_counter);
#endif
