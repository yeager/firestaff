#ifndef THERON_V1_SCENE_MESSAGE_LAYOUT_H
#define THERON_V1_SCENE_MESSAGE_LAYOUT_H
#include "theron_v1_scene_record_stream.h"

/* Original $C2DC text layout tables, retained from authenticated media. */
typedef struct {
    bool ready, jp;
    uint8_t x[15], y[8], x_count, y_count, row_step;
} TheronV1SceneMessageLayout;

typedef struct {
    uint16_t text_pointer;
    uint8_t x, y, glyphs;
} TheronV1SceneMessageLine;

typedef struct {
    uint8_t scratch[256], line_count, bb_after;
    TheronV1SceneMessageLine lines[7];
} TheronV1SceneMessagePlan;

bool theron_v1_scene_message_layout_read(const uint8_t *track, size_t size,
    const char *md5, TheronV1SceneMessageLayout *out);

/* Model $C300..C36A after the caller has selected and decoded the text.
 * The caller owns proof that $C2DC is the live consumer. Only lookups in
 * the identified coordinate tables are admitted. Failure leaves out unchanged. */
bool theron_v1_scene_message_plan(const TheronV1SceneMessageLayout *layout,
    const TheronV1SceneRecordStreams *streams, unsigned index,
    TheronV1SceneMessagePlan *out);
#endif
