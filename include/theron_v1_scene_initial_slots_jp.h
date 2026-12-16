#ifndef THERON_V1_SCENE_INITIAL_SLOTS_JP_H
#define THERON_V1_SCENE_INITIAL_SLOTS_JP_H

#include "theron_v1_scene_initial_chain.h"
#include "theron_v1_scene_object_slot.h"

#define THERON_SCENE_INITIAL_SLOTS_WINDOW_SIZE 0x178u

typedef struct {
    TheronV1SceneObjectSlotSource slots;
    uint32_t tag;
} TheronV1SceneInitialSlotsSource;

/* Authenticate the JP $D54A direction-window clear and existing slot path. */
bool theron_v1_scene_initial_slots_read_jp(const uint8_t *track, size_t size,
    const char *md5, TheronV1SceneInitialSlotsSource *out);

/* Reconstruct one initial map-square chain in one direction. The caller
 * supplies the current contiguous window at $2C0B; other directions and
 * bytes are preserved. Only direct, unoccupied stage selections are
 * supported. The source chain must terminate at $FFFE after type-6 records.
 * This is initial map provenance, not a reconstruction of mutated lists.
 * Failure leaves the window and count unchanged. Count must not alias it. */
bool theron_v1_scene_initial_slots_jp(const TheronV1SceneInitialSlotsSource *source,
    const Theron_V1_World *world, int dungeon, int level, int x, int y,
    uint8_t direction, uint8_t *window, size_t window_size, unsigned *count);

#endif
