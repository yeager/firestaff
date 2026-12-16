#ifndef THERON_V1_SCENE_STAGE_TEXT_SOURCE_H
#define THERON_V1_SCENE_STAGE_TEXT_SOURCE_H

#include "theron_v1_scene_assets.h"
#include "theron_v1_compact_font.h"

typedef struct {
    bool ready;
    uint16_t text_pointer[4], auxiliary_pointer[4];
    uint8_t x[4];
} TheronV1SceneStageTextSource;

typedef struct {
    uint16_t text_pointer, auxiliary_pointer;
    uint16_t tile_word, row_stride;
    uint8_t x_offset, y_offset, color, advance;
} TheronV1SceneStageTextCursor;

/* Retain the source-owned $5D97/$C750 tables from an authenticated image.
 * The text pointers refer to live RAM and are never dereferenced here. */
bool theron_v1_scene_stage_text_source_read(const uint8_t *track, size_t size,
    const char *md5, TheronV1SceneStageTextSource *out);

/* Model the bounded $C75C/$A47D cursor for stages 0..3 on surface 8.
 * The caller resolves the selected pointer against live RAM and owns its
 * contents. This does not execute $5D97's auxiliary processing. */
bool theron_v1_scene_stage_text_cursor(const TheronV1SceneStageTextSource *source,
    const TheronV1SceneSurfaces *surfaces, uint8_t stage,
    TheronV1SceneStageTextCursor *out);

/* Resolve the source cursor and draw caller-owned, terminated live text.
 * The caller resolves text_pointer against the current RAM contents. */
bool theron_v1_scene_stage_text_draw(Theron_V1_VdcDevice *device,
    const TheronV1SceneStageTextSource *source,
    const TheronV1SceneSurfaces *surfaces, const TheronV1CompactFont *font,
    uint8_t stage, const uint8_t *text, size_t capacity);

#endif
