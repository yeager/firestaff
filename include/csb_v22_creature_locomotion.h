#ifndef CSB_V22_CREATURE_LOCOMOTION_H
#define CSB_V22_CREATURE_LOCOMOTION_H

#include <stdint.h>

#define CSB_V22_LOCOMOTION_SLOTS 64

typedef struct CSB_V22_LocomotionEntry {
    uint32_t key, seen_tick, moved_tick;
    int level, type, x, y, cell;
    int valid, moving;
} CSB_V22_LocomotionEntry;

typedef struct CSB_V22_LocomotionTracker {
    CSB_V22_LocomotionEntry entries[CSB_V22_LOCOMOTION_SLOTS];
} CSB_V22_LocomotionTracker;

/* Observe a live group member in map coordinates, independent of the camera.
 * Returns a bounded cosmetic gait strength. A zero-initialized tracker is
 * ready for use. Cell is the source cell 0..3, or 4 for a centred creature. */
float csb_v22_creature_locomotion(CSB_V22_LocomotionTracker *tracker,
    uint32_t key, int level, int type, int x, int y, int cell, uint32_t tick);

#endif
