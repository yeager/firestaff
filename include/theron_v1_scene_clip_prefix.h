#ifndef THERON_V1_SCENE_CLIP_PREFIX_H
#define THERON_V1_SCENE_CLIP_PREFIX_H

#include "theron_v1_bitmap_blocks.h"
#include <stddef.h>

typedef struct {
    char track02_md5[33];
    uint32_t tag;
} TheronV1SceneClipSource;

typedef enum {
    THERON_CLIP_REJECT_RETURN, /* $C3F3 returns A=0 to $C1E5 */
    THERON_CLIP_CONTINUE_C2D2 /* $C3F6 stores A in $90, then JSR $C2D2 */
} TheronV1SceneClipAction;

typedef struct {
    TheronV1SceneClipAction action;
    uint8_t a, x, y;
} TheronV1SceneClipPrefixResult;

bool theron_v1_scene_clip_source_read(const uint8_t *track, size_t size,
    const char *md5, TheronV1SceneClipSource *out);

/* $C39E TAI $411D->$2062, length $20, then enter $C200.
 * Live code operands and bank mappings belong to the caller. $C200 and its
 * return are caller-owned. Ordinary ordered bus accesses are required. */
bool theron_v1_scene_clip_prepare(const TheronV1SceneClipSource *source,
    const TheronV1BitmapBlockBus *bus, bool decimal_mode);

/* Resume at $C3A8 after the caller has executed $C200. $A0/$A1 must be
 * its live descriptor pointer. Execute classification, $C2BF and the first
 * clipping decision. The continue action includes the $C3F6 STA $90 and
 * stops immediately before JSR $C2D2. The reject action returns at $C3F5.
 * CPU flags, stack and the remaining code are caller-owned. */
bool theron_v1_scene_clip_prefix(const TheronV1SceneClipSource *source,
    const TheronV1BitmapBlockBus *bus, uint8_t y, bool decimal_mode,
    TheronV1SceneClipPrefixResult *out);
#endif
