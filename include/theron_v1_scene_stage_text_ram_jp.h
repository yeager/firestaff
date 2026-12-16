#ifndef THERON_V1_SCENE_STAGE_TEXT_RAM_JP_H
#define THERON_V1_SCENE_STAGE_TEXT_RAM_JP_H

#include "theron_v1_scene_record_payload_jp.h"
#include "theron_v1_scene_stage_text_source.h"
#include "theron_v1_scene_stage_text.h"

typedef struct {
    bool ready;
    uint8_t valid[17], name_size[17], auxiliary_size[17];
    uint16_t packed[17];
    uint8_t names[17][8], auxiliary[17][20];
} TheronV1SceneStageTextNamesJP;

/* Source RAM window $2D14..$2D83. Initialize from the caller's live
 * state when only some stages have been written. */
typedef struct { uint8_t bytes[112]; } TheronV1SceneStageTextRamJP;

typedef struct {
    uint16_t text_pointer, auxiliary_pointer;
    uint8_t name_length, name_width, auxiliary_length, auxiliary_width;
} TheronV1SceneStageTextMeasure;

/* Retain the bounded first three fields of supported authenticated
 * JP type-2 records. Records that exceed the source RAM slots are excluded. */
bool theron_v1_scene_stage_text_names_read_jp(const uint8_t *track, size_t size,
    const char *md5, TheronV1SceneStageTextNamesJP *out);

/* Model the final RAM effects of $D56B..$D594 for a resolved record
 * and stage. Only bytes
 * actually written by the source are changed. The receipt must originate
 * from the same authenticated media. Failure leaves RAM unchanged. */
bool theron_v1_scene_stage_text_ram_write_jp(
    const TheronV1SceneStageTextNamesJP *names,
    const TheronV1SceneRecordPayload *record, TheronV1SceneStageTextRamJP *ram);

/* Model $DDB3..$DDF0 in binary arithmetic mode after the pointer tables
 * have been read. Widths are six times the byte lengths. The caller owns
 * other CPU state. Unterminated or unsupported slots leave output unchanged. */
bool theron_v1_scene_stage_text_measure_jp(
    const TheronV1SceneStageTextSource *source,
    const TheronV1SceneStageTextRamJP *ram, uint8_t stage,
    TheronV1SceneStageTextMeasure *out);

/* Model $D4BA for four bytes in the admitted $41..$50 range. */
bool theron_v1_scene_stage_hex_word(const uint8_t digits[4], uint16_t *out);

/* Resolve the measured live name slot and draw it with the regional cursor.
 * The RAM, source tables, surfaces and font must describe the same edition. */
bool theron_v1_scene_stage_text_ram_draw_jp(Theron_V1_VdcDevice *device,
    const TheronV1SceneStageTextSource *source,
    const TheronV1SceneSurfaces *surfaces, const TheronV1CompactFont *font,
    const TheronV1SceneStageTextRamJP *ram, uint8_t stage);

#endif
