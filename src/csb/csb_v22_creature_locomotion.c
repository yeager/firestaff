#include "csb_v22_creature_locomotion.h"

/* GROUP.C F0179 updates aspects independently of movement. Observe map and
 * occupied-cell changes instead of treating bitmap flips as footsteps. */
float csb_v22_creature_locomotion(CSB_V22_LocomotionTracker *tracker,
    uint32_t key, int level, int type, int x, int y, int cell, uint32_t tick)
{
    CSB_V22_LocomotionEntry *entry = 0, *oldest = 0;
    uint32_t oldest_age = 0;
    if (!tracker || cell < 0 || cell > 4 || type < 0 || type > 26) return 0;
    for (int i = 0; i < CSB_V22_LOCOMOTION_SLOTS; ++i) {
        CSB_V22_LocomotionEntry *p = &tracker->entries[i];
        if (p->valid && p->key == key && p->level == level && p->type == type) {
            entry = p;
            break;
        }
        if (!p->valid) {
            if (!oldest || oldest->valid) oldest = p;
        } else if (!oldest || (oldest->valid && tick - p->seen_tick > oldest_age)) {
            oldest = p;
            oldest_age = tick - p->seen_tick;
        }
    }
    if (!entry || tick - entry->seen_tick > 16u) {
        entry = entry ? entry : oldest;
        if (!entry) return 0;
        *entry = (CSB_V22_LocomotionEntry){key, tick, tick, level, type,
                                         x, y, cell, 1, 0};
        return 0;
    }
    if (tick != entry->seen_tick &&
        (entry->x != x || entry->y != y || entry->cell != cell)) {
        entry->moved_tick = tick;
        entry->moving = 1;
    }
    entry->x = x;
    entry->y = y;
    entry->cell = cell;
    entry->seen_tick = tick;
    uint32_t age = tick - entry->moved_tick;
    if (!entry->moving || age >= 6u) {
        entry->moving = 0;
        return 0;
    }
    return (6.0f - (float)age) / 6.0f;
}
