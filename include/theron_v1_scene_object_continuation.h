#ifndef THERON_V1_SCENE_OBJECT_CONTINUATION_H
#define THERON_V1_SCENE_OBJECT_CONTINUATION_H

#include "theron_v1_scene_object_selector.h"

typedef struct {
    TheronV1SceneObjectSelectorSource selectors;
    uint8_t geometry[128][3];
    uint32_t tag;
} TheronV1SceneObjectContinuationSource;

typedef struct {
    uint16_t pointer_before, pointer_after;
    uint8_t displacement, selector, direction;
} TheronV1SceneObjectContinuation;

/* Authenticate the JP $D663/$D821 continuation and its separate geometry table. */
bool theron_v1_scene_object_continuation_read_jp(const uint8_t *track,
    size_t size, const char *md5, TheronV1SceneObjectContinuationSource *out);

/* Model the ordinary type-6 $D663 addition to $29BF,X/$29C3,X,
 * followed by the $D821..$D82D selector state. The caller supplies
 * current pointer bytes, $BA direction and $DB. The $5B97 special
 * branch is unsupported and fails before writing. Outputs and pointer
 * bytes must not alias each other or the source. No drawing is performed. */
bool theron_v1_scene_object_continue_jp(
    const TheronV1SceneObjectContinuationSource *source,
    uint16_t handle, uint8_t record_byte2, uint8_t direction, uint8_t db,
    uint8_t low[4], uint8_t high[4], TheronV1SceneObjectContinuation *out);

#endif
