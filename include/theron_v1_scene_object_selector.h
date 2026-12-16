#ifndef THERON_V1_SCENE_OBJECT_SELECTOR_H
#define THERON_V1_SCENE_OBJECT_SELECTOR_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define THERON_SCENE_OBJECT_SELECTOR_ENTRIES 128u

/* Retained JP descriptor bytes indexed by the low seven bits of record[2].
 * Entries whose descriptor crosses the mapped bank are unavailable. */
typedef struct {
    uint8_t table_values[THERON_SCENE_OBJECT_SELECTOR_ENTRIES];
    uint8_t selectors[THERON_SCENE_OBJECT_SELECTOR_ENTRIES];
    uint8_t descriptors[THERON_SCENE_OBJECT_SELECTOR_ENTRIES][5];
    uint16_t slot_masks[5]; /* slots 2, 3, 4, 5 and 10 */
    uint8_t available[THERON_SCENE_OBJECT_SELECTOR_ENTRIES];
    uint32_t tag;
} TheronV1SceneObjectSelectorSource;

typedef struct {
    uint16_t descriptor_address;
    uint8_t table_index;
    uint8_t selector;
    uint8_t descriptor[5];
} TheronV1SceneObjectSelector;

/* Authenticate the complete JP BIN or ISO and retain the source tables. */
bool theron_v1_scene_object_selector_read(const uint8_t *track, size_t size,
    const char *md5, TheronV1SceneObjectSelectorSource *out);

/* Bounded ordinary type-6 path of $68:53EF/$5BE4. The caller supplies
 * byte 2 of the current object record addressed by handle. Special selectors
 * require additional live state and are rejected. Failure leaves out intact. */
bool theron_v1_scene_object_selector_resolve(
    const TheronV1SceneObjectSelectorSource *source, uint16_t handle,
    uint8_t record_byte2, TheronV1SceneObjectSelector *out);

/* $6A:CC52–CC61 reads descriptor bytes 3 and 4. For the type-6
 * dispatch at $CCB7, select the first matching mask in slots 2–5,
 * then slot 10. $CC82 also requires the current $BA stage slot to
 * be empty. The caller owns the $CC40 facing/type gates and the
 * $CB8A stage-slot observation. Failure leaves out unchanged. */
bool theron_v1_scene_object_selector_slot(
    const TheronV1SceneObjectSelectorSource *source,
    const TheronV1SceneObjectSelector *resolved, bool stage_slot_empty,
    uint8_t *out);

#endif
