#ifndef THERON_V1_SCENE_OBJECT_SLOT_H
#define THERON_V1_SCENE_OBJECT_SLOT_H

#include "theron_v1_scene_object_selector.h"
#include "theron_v1_scene_slot.h"
#include <stddef.h>

#define THERON_SCENE_OBJECT_SLOT_RAM_SIZE 0x178u

typedef struct {
    TheronV1SceneObjectSelectorSource selectors;
    TheronV1SceneSlotSource slots;
    uint32_t tag;
} TheronV1SceneObjectSlotSource;

typedef struct {
    TheronV1SceneObjectSelector selector;
    uint16_t handle;
    uint8_t stage, index, next_cursor;
} TheronV1SceneObjectSlotReceipt;

/* Authenticate the JP selector, slot control flow and $D7D7 store. */
bool theron_v1_scene_object_slot_read_jp(const uint8_t *track, size_t size,
    const char *md5, TheronV1SceneObjectSlotSource *out);

/* Model the ordinary type-6 path through $CC40/$CC82/$D7D7 up to the
 * first two slot stores. The caller supplies the current handle, record
 * byte 2, $BA direction, $B9 cursor, and the contiguous RAM window
 * beginning at $2C0B. The two 256-byte occupancy windows overlap.
 * No drawing or subsequent $D7D7 effects are performed. On failure,
 * RAM and receipt are unchanged. Receipt must not alias RAM. */
bool theron_v1_scene_object_slot_store_jp(
    const TheronV1SceneObjectSlotSource *source, uint16_t handle,
    uint8_t record_byte2, uint8_t direction, uint8_t cursor,
    uint8_t *ram, size_t ram_size, TheronV1SceneObjectSlotReceipt *receipt);

#endif
