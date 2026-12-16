#ifndef THERON_V1_SCENE_POSE_LOOKUP_H
#define THERON_V1_SCENE_POSE_LOOKUP_H

#include "theron_v1_scene_pose_loop.h"

typedef struct {
    TheronV1ScenePoseLoopSource loop;
    uint32_t tag;
} TheronV1ScenePoseLookupSource;

bool theron_v1_scene_pose_lookup_read(const uint8_t *,size_t,const char *,
    TheronV1ScenePoseLookupSource *);

typedef struct {
    uint16_t ordinal, reference_address, handle;
    uint8_t reference_bank;
} TheronV1ScenePoseLookup;

/* Project the successful $502F/$5034 coordinate lookup through $503B.
 * The caller supplies live $2D/$2E bounds, the actual column for X, and
 * the live word at $34+2*X. The bank view supplies the live reference table.
 * Only references wholly within MPR3 are supported. $00 must be $68 and
 * arithmetic must be binary. No bank or RAM is written. Other scratch
 * effects remain caller-owned. Failure leaves out unchanged. */
bool theron_v1_scene_pose_lookup(const TheronV1ScenePoseLookupSource *,
    uint8_t base_0000,uint8_t x,uint8_t y,uint8_t width,uint8_t height,
    const uint8_t *column,size_t column_size,uint16_t column_prefix,
    TheronV1SceneGroundBankView view,void *context,TheronV1ScenePoseLookup *out);
#endif
