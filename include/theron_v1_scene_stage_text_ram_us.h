#ifndef THERON_V1_SCENE_STAGE_TEXT_RAM_US_H
#define THERON_V1_SCENE_STAGE_TEXT_RAM_US_H

#include "theron_v1_scene_record_payload_us.h"
#include "theron_v1_scene_stage_text_source.h"

typedef struct {
    bool ready;
    uint8_t valid[17], name_size[17], auxiliary_size[17];
    uint16_t packed[17];
    uint8_t names[17][8], auxiliary[17][20];
} TheronV1SceneStageTextNamesUS;

/* Source RAM window $2D15..$2D84. Initialize from live state when only
 * some stages have been written. */
typedef struct { uint8_t bytes[112]; } TheronV1SceneStageTextRamUS;

typedef struct {
    uint16_t text_pointer, auxiliary_pointer;
    uint8_t name_length, name_width, auxiliary_length, auxiliary_width;
} TheronV1SceneStageTextMeasureUS;

/* Retain bounded fields from authenticated US type-2 records. */
bool theron_v1_scene_stage_text_names_read_us(const uint8_t *track, size_t size,
    const char *md5, TheronV1SceneStageTextNamesUS *out);

/* Model final $D56B..$D594 writes. The receipt must belong to the same
 * authenticated media. Failure leaves RAM unchanged. */
bool theron_v1_scene_stage_text_ram_write_us(
    const TheronV1SceneStageTextNamesUS *names,
    const TheronV1SceneRecordPayload *record, TheronV1SceneStageTextRamUS *ram);

/* Model $6E:DDC9..DDEF in binary mode. Unterminated slots fail unchanged. */
bool theron_v1_scene_stage_text_measure_us(
    const TheronV1SceneStageTextSource *source,
    const TheronV1SceneStageTextRamUS *ram, uint8_t stage,
    TheronV1SceneStageTextMeasureUS *out);
#endif
