#ifndef THERON_V1_SCENE_CLIP_FINISH_H
#define THERON_V1_SCENE_CLIP_FINISH_H

#include "theron_v1_bitmap_blocks.h"
#include <stddef.h>

typedef struct {
    char track02_md5[33];
    bool jp;
    uint32_t tag;
} TheronV1SceneClipFinishSource;

typedef enum {
    THERON_CLIP_FINISH_REJECT,
    THERON_CLIP_FINISH_DRAW
} TheronV1SceneClipFinishAction;

bool theron_v1_scene_clip_finish_source_read(const uint8_t *track, size_t size,
    const char *md5, TheronV1SceneClipFinishSource *out);

/* Resume after the prefix's $C3F6 STA $90, at $C3F8. Execute the remaining
 * $C39E clipping and $C364 setup. DRAW means $C39E returns A=1; REJECT
 * means A=0. Live bus memory must include the source tables and ordinary scratch.
 * $C4E4 operand patches belong to the subsequent $C515/$C4AB path.
 * CPU flags, stack, timing, $C1DF and $C515 remain caller-owned. Binary
 * arithmetic is required. Invalid arguments leave the bus unchanged. */
bool theron_v1_scene_clip_finish(const TheronV1SceneClipFinishSource *source,
    const TheronV1BitmapBlockBus *bus, bool decimal_mode,
    TheronV1SceneClipFinishAction *action);
#endif
