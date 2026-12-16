#ifndef THERON_V1_SCENE_SLOT_H
#define THERON_V1_SCENE_SLOT_H

#include "theron_v1_scene_stage_candidate.h"

typedef struct {
    TheronV1SceneStageSource stages;
    uint32_t tag;
} TheronV1SceneSlotSource;

typedef struct {
    uint8_t stage, next_cursor, index;
} TheronV1SceneSlotSelection;

typedef enum {
    THERON_SCENE_SLOT_INVALID,
    THERON_SCENE_SLOT_SELECTED,
    THERON_SCENE_SLOT_EXHAUSTED
} TheronV1SceneSlotResult;

/* Authenticate the JP or US stage and slot control flow. */
bool theron_v1_scene_slot_read(const uint8_t *track, size_t size,
    const char *md5, TheronV1SceneSlotSource *out);

/* Resolve $CC82/$CD1B/$CD36 using a stable snapshot of the two slot
 * memory windows ($2C0B and $2C83). Each window must cover 256
 * bytes and may overlap the other window in the original address space.
 * No writes are made to those windows.
 * The caller supplies live descriptor bytes, direction $BA and cursor
 * $B9. A slot is empty only when both bytes are $FF.
 * EXHAUSTED means the source retry loop would not terminate with this
 * snapshot. Output is unchanged unless SELECTED. */
TheronV1SceneSlotResult theron_v1_scene_slot_select(
    const TheronV1SceneSlotSource *source, const uint8_t *descriptor,
    size_t descriptor_length, uint8_t direction, uint8_t cursor,
    const uint8_t *low, const uint8_t *high, size_t slot_count,
    TheronV1SceneSlotSelection *out);

#endif
