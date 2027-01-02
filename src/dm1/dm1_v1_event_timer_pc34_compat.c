/*
 * DM1 V1 Event Timer and Scheduler System — Implementation
 *
 * Source-locked to ReDMCSB TIMELINE.C. Key function mappings:
 *
 *   dm1v1_event_queue_init       ← F0233_TIMELINE_Initialize_CPSE
 *   dm1v1_event_is_before        ← F0234_TIMELINE_IsEventABeforeEventB
 *   dm1v1_event_get_timeline_index ← F0235_TIMELINE_GetIndex
 *   dm1v1_event_fix_placement    ← F0236_TIMELINE_FixPlacement
 *   dm1v1_event_delete           ← F0237_TIMELINE_DeleteEvent
 *   dm1v1_event_add              ← F0238_TIMELINE_AddEvent_GetEventIndex_CPSE
 *   dm1v1_event_extract_first    ← F0239_TIMELINE_ExtractFirstEvent
 *   dm1v1_event_is_first_expired ← F0240_TIMELINE_IsFirstEventExpired_CPSE
 *   dm1v1_event_dispatch_one     ← F0261_TIMELINE_Process_CPSEF (switch body)
 *   dm1v1_event_process_tick     ← F0261_TIMELINE_Process_CPSEF (loop)
 */

#include "dm1_v1_event_timer_pc34_compat.h"
#include <string.h>

/* ================================================================
 *  LE serialisation helpers
 * ================================================================ */

static void w_u32(unsigned char* p, uint32_t v) {
    p[0] = (unsigned char)(v & 0xFFu);
    p[1] = (unsigned char)((v >> 8) & 0xFFu);
    p[2] = (unsigned char)((v >> 16) & 0xFFu);
    p[3] = (unsigned char)((v >> 24) & 0xFFu);
}
static uint32_t r_u32(const unsigned char* p) {
    return (uint32_t)p[0]
         | ((uint32_t)p[1] << 8)
         | ((uint32_t)p[2] << 16)
         | ((uint32_t)p[3] << 24);
}
static void w_u16(unsigned char* p, uint16_t v) {
    p[0] = (unsigned char)(v & 0xFFu);
    p[1] = (unsigned char)((v >> 8) & 0xFFu);
}
static uint16_t r_u16(const unsigned char* p) {
    return (uint16_t)((uint16_t)p[0] | ((uint16_t)p[1] << 8));
}
static void w_i32(unsigned char* p, int32_t v) { w_u32(p, (uint32_t)v); }
static int32_t r_i32(const unsigned char* p) { return (int32_t)r_u32(p); }

/* ================================================================
 *  F0234 — IsEventABeforeEventB
 *
 *  Both source paths compare time first and then Type. MEDIA203 next uses
 *  the packed Type_Priority value and compares the address only for a full
 *  packed-value tie. PC34 MEDIA707 instead ORs the priority comparison with
 *  the address comparison after time and Type match. This means the PC34
 *  relation is non-strict and can be true in both directions when priority
 *  and physical slot order disagree; do not normalize it into a total sort.
 *
 *  Type_Priority is a uint16_t where Type is the high byte and
 *  Priority is the low byte on big-endian (original 68k layout).
 *  For comparison purposes: type > priority ordering means type
 *  is compared first (higher type = earlier), then priority.
 *
 *  Source: TIMELINE.C MEDIA203 path:
 *    return (TIME(A) < TIME(B)) ||
 *           (simultaneous && (A->Type_Priority > B->Type_Priority)) ||
 *           (simultaneous && (A->Type_Priority == B->Type_Priority) && (A <= B));
 *  Source: TIMELINE.C MEDIA707 PC34, F0234:149-151:
 *    same time and same type, then priority comparison OR (A <= B).
 * ================================================================ */

/* F31 MEDIA720 shares the linked allocator, but F0234 is MEDIA203. */
static int dm1v1_event_uses_free_chain(const struct DM1_EventQueue_V1 *queue)
{
    return queue && (queue->orderingPolicy == DM1_EVENT_ORDER_PC34_MEDIA707 ||
        queue->orderingPolicy == DM1_EVENT_ORDER_FMTOWNS_MEDIA203_CHAIN);
}

static int dm1v1_event_scans_slots(const struct DM1_EventQueue_V1 *queue)
{
    return dm1v1_event_uses_free_chain(queue) ||
        (queue && queue->orderingPolicy == DM1_EVENT_ORDER_THERON);
}

/* PROJEXPL.C F0212 and F0213 give C48, C49 and C25 priority 0. The CSB
 * runtime keeps the projectile or explosion slot in that byte, which must
 * not decide which of two simultaneous events comes first. */
static uint8_t dm1v1_event_source_priority(const struct DM1_Event_V1 *event)
{
    return event->type == DM1_EVENT_MOVE_PROJECTILE_IGNORE_IMPACTS ||
        event->type == DM1_EVENT_MOVE_PROJECTILE ||
        event->type == DM1_EVENT_EXPLOSION ? 0u : event->priority;
}

/* Theron's Quest numbers its events without gaps, and the number decides which
 * of two simultaneous events comes first. Square events and the groups' events
 * 29 to 41 keep Dungeon Master's numbers, so the others all come after the
 * groups there. Each number is the one stored at $2939 where the event is made:
 * program offsets 0xD8A9, 0xD684, 0xB0A2, 0x7158, 0x813B, 0x8094, 0xC126,
 * 0x99C3, 0x6C34, 0x66AF, 0x4874, 0x66BF, 0xD57A and 0x6BE3. */
static uint8_t dm1v1_event_theron_type(uint8_t type)
{
    switch (type) {
    case DM1_EVENT_ENABLE_CHAMPION_ACTION:           return 3;
    case DM1_EVENT_HIDE_DAMAGE_RECEIVED:             return 4;
    case DM1_EVENT_VI_ALTAR_REBIRTH:                 return 11;
    case DM1_EVENT_PLAY_SOUND:                       return 12;
    case DM1_EVENT_EXPLOSION:                        return 13;
    case DM1_EVENT_MOVE_PROJECTILE_IGNORE_IMPACTS:   return 14;
    case DM1_EVENT_MOVE_PROJECTILE:                  return 15;
    case DM1_EVENT_MOVE_GROUP_SILENT:                return 16;
    case DM1_EVENT_MOVE_GROUP_AUDIBLE:               return 17;
    case DM1_EVENT_ENABLE_GROUP_GENERATOR:           return 18;
    case DM1_EVENT_LIGHT:                            return 19;
    case DM1_EVENT_INVISIBILITY:                     return 20;
    case DM1_EVENT_CHAMPION_SHIELD:                  return 21;
    case DM1_EVENT_THIEVES_EYE:                      return 22;
    case DM1_EVENT_PARTY_SHIELD:                     return 23;
    case DM1_EVENT_POISON_CHAMPION:                  return 24;
    case DM1_EVENT_SPELLSHIELD:                      return 26;
    case DM1_EVENT_FIRESHIELD:                       return 27;
    case DM1_EVENT_FOOTPRINTS:                       return 28;
    default:                                         return type;
    }
}

static int dm1v1_event_is_before(
    const struct DM1_EventQueue_V1* queue,
    const struct DM1_Event_V1* a, int indexA,
    const struct DM1_Event_V1* b, int indexB)
{
    uint32_t timeA = DM1_MAP_TIME_TIME(a->map_time);
    uint32_t timeB = DM1_MAP_TIME_TIME(b->map_time);
    uint16_t tpA, tpB;

    if (timeA < timeB) return 1;
    if (timeA != timeB) return 0;

    if (queue && queue->orderingPolicy == DM1_EVENT_ORDER_THERON) {
        uint8_t typeA = dm1v1_event_theron_type(a->type);
        uint8_t typeB = dm1v1_event_theron_type(b->type);
        uint8_t priorityA = dm1v1_event_source_priority(a);
        uint8_t priorityB = dm1v1_event_source_priority(b);
        if (typeA != typeB) return typeA > typeB;
        if (priorityA != priorityB) return priorityA > priorityB;
        return indexA > indexB;
    }

    if (a->type > b->type) return 1;
    if (a->type < b->type) return 0;

    if (queue && queue->orderingPolicy == DM1_EVENT_ORDER_PC34_MEDIA707) {
        /* MEDIA707 F0234: address clause is gated by same Type, not by
         * priority equality. Keep the source's non-strict OR semantics. */
        return (a->priority > b->priority) || (indexA <= indexB);
    }

    /* Backward-compatible MEDIA203: compare the full Type_Priority word. */
    tpA = (uint16_t)((uint16_t)(a->type << 8) | dm1v1_event_source_priority(a));
    tpB = (uint16_t)((uint16_t)(b->type << 8) | dm1v1_event_source_priority(b));
    if (tpA > tpB) return 1;
    if (tpA < tpB) return 0;

    /* Last resort: lower index wins (mirrors memory address comparison) */
    return indexA <= indexB;
}

/* ================================================================
 *  F0236 — FixPlacement (binary heap sift)
 *
 *  The timeline is a binary min-heap where parent at index i has
 *  children at 2i+1 and 2i+2. "Min" means the earliest event is
 *  at index 0.
 *
 *  Sift up first (toward root), then sift down if no upward move.
 * ================================================================ */

static void dm1v1_event_fix_placement(
    struct DM1_EventQueue_V1* queue,
    int timelineIndex)
{
    int parentIndex;
    int childIndex;
    int halfIndex;
    int eventIndex;
    int placementFixed = 0;

    if (queue->eventCount <= 1) return;

    eventIndex = queue->timeline[timelineIndex];

    /* Sift up */
    while (timelineIndex > 0) {
        parentIndex = (timelineIndex - 1) >> 1;
        if (dm1v1_event_is_before(queue,
                &queue->events[eventIndex], eventIndex,
                &queue->events[queue->timeline[parentIndex]],
                queue->timeline[parentIndex])) {
            queue->timeline[timelineIndex] = queue->timeline[parentIndex];
            timelineIndex = parentIndex;
            placementFixed = 1;
        } else {
            break;
        }
    }

    if (placementFixed) {
        queue->timeline[timelineIndex] = (uint16_t)eventIndex;
        return;
    }

    /* Sift down */
    halfIndex = ((queue->eventCount - 1) - 1) >> 1;
    while (timelineIndex <= halfIndex) {
        childIndex = (timelineIndex << 1) + 1;  /* Left child */
        /* Pick the earlier child */
        if ((childIndex + 1) < queue->eventCount &&
            dm1v1_event_is_before(queue,
                &queue->events[queue->timeline[childIndex + 1]],
                queue->timeline[childIndex + 1],
                &queue->events[queue->timeline[childIndex]],
                queue->timeline[childIndex])) {
            childIndex++;
        }
        if (dm1v1_event_is_before(queue,
                &queue->events[queue->timeline[childIndex]],
                queue->timeline[childIndex],
                &queue->events[eventIndex], eventIndex)) {
            queue->timeline[timelineIndex] = queue->timeline[childIndex];
            timelineIndex = childIndex;
        } else {
            break;
        }
    }
    queue->timeline[timelineIndex] = (uint16_t)eventIndex;
}

/* ================================================================
 *  F0233 — Initialize
 * ================================================================ */

static void dm1v1_event_init_pc34_free_list(
    struct DM1_EventQueue_V1* queue)
{
    int i;
    if (!queue) return;
    for (i = 0; i < queue->maxEvents; ++i) {
        queue->pc34FreeNext[i] = i + 1 < queue->maxEvents
            ? (uint16_t)(i + 1) : (uint16_t)DM1_EVENT_FREE_SLOT_END;
    }
    queue->firstUnusedIndex = queue->maxEvents > 0 ? 0 : -1;
    queue->pc34FreeListValid = 1;
}

int dm1v1_event_queue_init(
    struct DM1_EventQueue_V1* queue,
    uint32_t initialGameTick)
{
    int i;
    if (!queue) return 0;
    memset(queue, 0, sizeof(*queue));
    queue->gameTick = initialGameTick;
    queue->maxEvents = DM1_EVENT_MAX_COUNT;
    queue->orderingPolicy = DM1_EVENT_ORDER_MEDIA203_STRICT;
    queue->eventCount = 0;
    queue->firstUnusedIndex = 0;
    queue->pc34FreeListValid = 0;
    queue->allocationHistoryPresent = 0;
    for (i = 0; i < DM1_EVENT_MAX_COUNT; i++) {
        queue->events[i].type = DM1_EVENT_NONE;
    }
    /* PC34's free chain is constructed only when its explicit policy is
     * bound. MEDIA203 remains on its original lowest-free scan. */
    return 1;
}

int dm1v1_event_queue_set_ordering_policy(
    struct DM1_EventQueue_V1* queue,
    enum DM1_EventOrderPolicy_V1 policy)
{
    int i;
    if (!queue || queue->eventCount != 0 || queue->allocationHistoryPresent ||
        queue->firstUnusedIndex != 0 || queue->maxEvents <= 0 ||
        queue->maxEvents > DM1_EVENT_MAX_COUNT) return 0;
    if (policy != DM1_EVENT_ORDER_MEDIA203_STRICT &&
        policy != DM1_EVENT_ORDER_PC34_MEDIA707 &&
        policy != DM1_EVENT_ORDER_FMTOWNS_MEDIA203_CHAIN) {
        return 0;
    }
    for (i = 0; i < queue->maxEvents; ++i) {
        if (queue->events[i].type != DM1_EVENT_NONE) return 0;
    }
    queue->orderingPolicy = (int)policy;
    if (dm1v1_event_uses_free_chain(queue)) {
        dm1v1_event_init_pc34_free_list(queue);
        queue->allocationHistoryPresent = 0;
    } else {
        queue->pc34FreeListValid = 0;
    }
    return 1;
}

int dm1v1_event_queue_use_theron_order(struct DM1_EventQueue_V1* queue)
{
    int slot;
    if (!queue || queue->maxEvents <= 0 ||
        queue->maxEvents > DM1_EVENT_MAX_COUNT) return 0;
    if (queue->orderingPolicy == DM1_EVENT_ORDER_THERON) return 1;
    queue->orderingPolicy = DM1_EVENT_ORDER_THERON;
    queue->pc34FreeListValid = 0;
    queue->eventCount = 0;
    queue->firstUnusedIndex = queue->maxEvents;
    for (slot = 0; slot < queue->maxEvents; ++slot) {
        queue->pc34FreeNext[slot] = DM1_EVENT_FREE_SLOT_END;
        if (queue->events[slot].type == DM1_EVENT_NONE) {
            if (queue->firstUnusedIndex == queue->maxEvents)
                queue->firstUnusedIndex = slot;
            continue;
        }
        queue->timeline[queue->eventCount] = (uint16_t)slot;
        queue->eventCount++;
        dm1v1_event_fix_placement(queue, queue->eventCount - 1);
    }
    queue->allocationHistoryPresent = 1;
    return 1;
}

/* ================================================================
 *  F0235 — GetIndex (find timeline index for an event index)
 * ================================================================ */

int dm1v1_event_get_timeline_index(
    const struct DM1_EventQueue_V1* queue,
    int eventIndex)
{
    int i;
    if (!queue) return -1;
    for (i = 0; i < queue->eventCount; i++) {
        if (queue->timeline[i] == (uint16_t)eventIndex) {
            return i;
        }
    }
    return -1;  /* Not found — error */
}

int dm1v1_event_fix_existing_placement(
    struct DM1_EventQueue_V1* queue,
    int eventIndex)
{
    int timelineIndex;

    if (!queue) return 0;
    timelineIndex = dm1v1_event_get_timeline_index(queue, eventIndex);
    if (timelineIndex < 0) return 0;
    dm1v1_event_fix_placement(queue, timelineIndex);
    return 1;
}

/* ================================================================
 *  F0237 — DeleteEvent
 * ================================================================ */

int dm1v1_event_delete(
    struct DM1_EventQueue_V1* queue,
    int eventIndex)
{
    int timelineIndex;
    int lastEventCount;

    if (!queue) return 0;
    if (eventIndex < 0 || eventIndex >= queue->maxEvents) return 0;
    if (queue->eventCount <= 0 ||
        queue->events[eventIndex].type == DM1_EVENT_NONE) return 0;

    /* F0237 still needs the old heap extent to find the event when it is
     * the final timeline entry. The prior order decremented eventCount
     * first, making that valid entry invisible to the lookup. */
    timelineIndex = dm1v1_event_get_timeline_index(queue, eventIndex);
    if (timelineIndex < 0) return 0;

    /* F0237 pushes a freed PC34 physical slot onto the unused-chain head.
     * An imported legacy helper image has no such chain; preserve that
     * unknown state and let F0238 fail closed rather than inventing links. */
    if (dm1v1_event_uses_free_chain(queue)) {
        if (queue->pc34FreeListValid) {
            queue->pc34FreeNext[eventIndex] =
                (uint16_t)queue->firstUnusedIndex;
            queue->firstUnusedIndex = eventIndex;
        }
        queue->allocationHistoryPresent = 1;
    } else {
        /* MEDIA203 keeps its existing lowest-free-index policy. */
        if (eventIndex < queue->firstUnusedIndex) {
            queue->firstUnusedIndex = eventIndex;
        }
        queue->allocationHistoryPresent = 1;
    }

    queue->events[eventIndex].type = DM1_EVENT_NONE;

    lastEventCount = --queue->eventCount;
    if (lastEventCount == 0) return 1;

    if (timelineIndex == lastEventCount) {
        /* Deleted event was last in timeline — no fix needed */
        return 1;
    }

    /* Replace deleted entry with last entry, then fix */
    queue->timeline[timelineIndex] = queue->timeline[lastEventCount];
    dm1v1_event_fix_placement(queue, timelineIndex);
    return 1;
}

/*
 * ReDMCSB GROUP.C F0181 lines 340-371.
 *
 * The original walks the allocated event array rather than the timeline
 * heap, deleting every C29..C41 event at the supplied square on G0272.
 * Deleting an event repairs the heap but does not move its event record, so
 * the increasing array index remains the source ordering contract.
 */
int dm1v1_group_delete_events_f0181(
    struct DM1_EventQueue_V1* queue,
    int currentMapIndex,
    int mapX,
    int mapY)
{
    int eventIndex;
    int deleted = 0;

    if (!queue || currentMapIndex < 0 || currentMapIndex > 0xff ||
        mapX < 0 || mapX > 0xff || mapY < 0 || mapY > 0xff) {
        return 0;
    }

    for (eventIndex = 0; eventIndex < queue->maxEvents; ++eventIndex) {
        const struct DM1_Event_V1* event = &queue->events[eventIndex];

        if (DM1_MAP_TIME_MAP(event->map_time) != currentMapIndex ||
            event->type < DM1_EVENT_GROUP_REACTION_DANGER_ON_SQUARE ||
            event->type > DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_3 ||
            event->b_mapX != mapX || event->b_mapY != mapY) {
            continue;
        }
        if (dm1v1_event_delete(queue, eventIndex)) {
            ++deleted;
        }
    }
    return deleted;
}

/* ================================================================
 *  F0238 — AddEvent (with door/corridor event merge)
 *
 *  ReDMCSB TIMELINE.C F0238: Before adding certain event types,
 *  scan existing events for merge opportunities:
 *
 *  1. Events C05..C10 (CORRIDOR..DOOR): if an existing C05..C10
 *     event has the same Map_Time and MapXY (and for WALL events,
 *     same Cell), merge by updating Effect. Also check for
 *     DOOR_ANIMATION conflict (toggle resolution).
 *
 *  2. DOOR_ANIMATION (C01): if existing DOOR event has same
 *     Map_Time+MapXY, resolve toggle; if existing DOOR_ANIMATION,
 *     merge Effect.
 *
 *  3. DOOR_DESTRUCTION (C02): delete conflicting DOOR_ANIMATION
 *     or DOOR events on same square.
 * ================================================================ */

int dm1v1_event_add(
    struct DM1_EventQueue_V1* queue,
    const struct DM1_Event_V1* event)
{
    int newIndex;
    int i;
    int scanCount;
    struct DM1_Event_V1 ev;

    if (!queue || !event) return -1;

    if (dm1v1_event_uses_free_chain(queue) &&
        !queue->pc34FreeListValid) {
        return -1;
    }

    ev = *event;
    if (ev.type == DM1_EVENT_NONE) return -1;
    /* New explosions and projectiles put the place back as it was (0x80B3,
     * 0x8036, by way of 0x45A5). */
    if (ev.type != DM1_EVENT_EXPLOSION &&
        ev.type != DM1_EVENT_MOVE_PROJECTILE_IGNORE_IMPACTS &&
        ev.type != DM1_EVENT_MOVE_PROJECTILE)
        queue->latestAddedPriority = ev.priority;
    queue->latestAddedType = ev.type;
    queue->latestAddedCell = ev.c_cell;

    if (queue->eventCount >= queue->maxEvents) return -1;

    /* --- Merge logic for corridor/wall/door square events (C05..C10) --- */
    if (ev.type >= DM1_EVENT_CORRIDOR && ev.type <= DM1_EVENT_DOOR) {
        scanCount = dm1v1_event_scans_slots(queue)
            ? queue->maxEvents : queue->eventCount;
        for (int ti = 0; ti < scanCount; ti++) {
            i = dm1v1_event_scans_slots(queue)
                ? ti : queue->timeline[ti];
            struct DM1_Event_V1* existing = &queue->events[i];
            if (existing->type == DM1_EVENT_NONE) continue;
            if (existing->type >= DM1_EVENT_CORRIDOR && existing->type <= DM1_EVENT_DOOR) {
                if (ev.map_time == existing->map_time &&
                    ev.b_mapX == existing->b_mapX &&
                    ev.b_mapY == existing->b_mapY &&
                    (existing->type != DM1_EVENT_WALL || existing->c_cell == ev.c_cell)) {
                    /* Merge: update effect, return existing index */
                    existing->c_effect = ev.c_effect;
                    return i;
                }
            } else if (existing->type == DM1_EVENT_DOOR_ANIMATION) {
                if (ev.map_time == existing->map_time &&
                    ev.b_mapX == existing->b_mapX &&
                    ev.b_mapY == existing->b_mapY) {
                    /* Toggle resolution */
                    if (ev.c_effect == DM1_EFFECT_TOGGLE) {
                        ev.c_effect = 1 - existing->c_effect;
                    }
                    dm1v1_event_delete(queue, i);
                    break;
                }
            }
        }
    }
    /* --- Merge logic for DOOR_ANIMATION (C01) --- */
    else if (ev.type == DM1_EVENT_DOOR_ANIMATION) {
        scanCount = dm1v1_event_scans_slots(queue)
            ? queue->maxEvents : queue->eventCount;
        for (int ti = 0; ti < scanCount; ti++) {
            i = dm1v1_event_scans_slots(queue)
                ? ti : queue->timeline[ti];
            struct DM1_Event_V1* existing = &queue->events[i];
            if (existing->type == DM1_EVENT_NONE) continue;
            /* Only consider DOOR and DOOR_ANIMATION events (ReDMCSB TIMELINE.C F0238) */
            if (existing->type != DM1_EVENT_DOOR &&
                existing->type != DM1_EVENT_DOOR_ANIMATION) {
                continue;
            }
            if (ev.map_time == existing->map_time &&
                ev.b_mapX == existing->b_mapX &&
                ev.b_mapY == existing->b_mapY) {
                if (existing->type == DM1_EVENT_DOOR) {
                    if (existing->c_effect == DM1_EFFECT_TOGGLE) {
                        existing->c_effect = 1 - ev.c_effect;
                    }
                    return i;
                }
                if (existing->type == DM1_EVENT_DOOR_ANIMATION) {
                    existing->c_effect = ev.c_effect;
                    return i;
                }
            }
        }
    }
    /* --- Merge logic for DOOR_DESTRUCTION (C02) --- */
    else if (ev.type == DM1_EVENT_DOOR_DESTRUCTION) {
        for (i = 0; i < queue->maxEvents; i++) {
            struct DM1_Event_V1* existing = &queue->events[i];
            if (ev.b_mapX == existing->b_mapX &&
                ev.b_mapY == existing->b_mapY &&
                DM1_MAP_TIME_MAP(ev.map_time) == DM1_MAP_TIME_MAP(existing->map_time)) {
                if (existing->type == DM1_EVENT_DOOR_ANIMATION ||
                    existing->type == DM1_EVENT_DOOR) {
                    dm1v1_event_delete(queue, i);
                }
            }
        }
    }

    /* F0238 pops the PC34 unused chain (LIFO). MEDIA203 retains its legacy
     * first-unused/lowest-free behavior. */
    if (dm1v1_event_uses_free_chain(queue)) {
        newIndex = queue->firstUnusedIndex;
        if (newIndex < 0 || newIndex >= queue->maxEvents ||
            queue->events[newIndex].type != DM1_EVENT_NONE) return -1;
        queue->firstUnusedIndex = queue->pc34FreeNext[newIndex];
        queue->pc34FreeNext[newIndex] = DM1_EVENT_FREE_SLOT_END;
    } else {
        newIndex = queue->firstUnusedIndex;
        if (newIndex < 0 || newIndex >= queue->maxEvents) return -1;
    }

    queue->events[newIndex] = ev;
    queue->allocationHistoryPresent = 1;

    if (!dm1v1_event_uses_free_chain(queue)) {
        /* Advance firstUnusedIndex to next free slot (legacy policy). */
        do {
            queue->firstUnusedIndex++;
            if (queue->firstUnusedIndex >= queue->maxEvents) break;
        } while (queue->events[queue->firstUnusedIndex].type != DM1_EVENT_NONE);
    }

    /* Insert into timeline heap (eventCount incremented BEFORE fix_placement,
     * matching ReDMCSB where F0236 reads the global G0372_ui_EventCount
     * which is already incremented by the G0372_ui_EventCount++ expression
     * in F0238) */
    {
        int insertPos = queue->eventCount;
        queue->timeline[insertPos] = (uint16_t)newIndex;
        queue->eventCount++;
        dm1v1_event_fix_placement(queue, insertPos);
    }

    return newIndex;
}

/* ================================================================
 *  F0239 — ExtractFirstEvent
 * ================================================================ */

int dm1v1_event_extract_first(
    struct DM1_EventQueue_V1* queue,
    struct DM1_Event_V1* outEvent)
{
    int eventIndex;
    if (!queue || !outEvent) return 0;
    if (queue->eventCount <= 0) return 0;

    eventIndex = queue->timeline[0];
    *outEvent = queue->events[eventIndex];
    dm1v1_event_delete(queue, eventIndex);
    return 1;
}

/* ================================================================
 *  F0240 — IsFirstEventExpired
 * ================================================================ */

int dm1v1_event_is_first_expired(
    const struct DM1_EventQueue_V1* queue)
{
    uint32_t eventTime;
    if (!queue) return 0;
    if (queue->eventCount <= 0) return 0;
    eventTime = DM1_MAP_TIME_TIME(queue->events[queue->timeline[0]].map_time);
    return eventTime <= queue->gameTick;
}

int dm1v1_f0265_build_move_group_event(
    uint32_t gameTime,
    uint8_t mapIndex,
    uint8_t mapX,
    uint8_t mapY,
    uint16_t groupThing,
    int audible,
    struct DM1_Event_V1* outEvent)
{
    if (!outEvent) return 0;

    /* MOVESENS.C F0265 writes the whole EVENT explicitly. C.Slot shares the
     * C.A.Cell/C.A.Effect bytes, so retain the original PC little-endian
     * Thing word instead of storing a host-only C04 index. */
    memset(outEvent, 0, sizeof(*outEvent));
    outEvent->map_time = DM1_MAP_TIME_MAKE(mapIndex, gameTime + 5u);
    outEvent->type = audible ? DM1_EVENT_MOVE_GROUP_AUDIBLE
                             : DM1_EVENT_MOVE_GROUP_SILENT;
    outEvent->priority = 0;
    outEvent->b_mapX = mapX;
    outEvent->b_mapY = mapY;
    outEvent->c_cell = (uint8_t)(groupThing & 0xffu);
    outEvent->c_effect = (uint8_t)(groupThing >> 8);
    return 1;
}

/* ================================================================
 *  Event type → dispatch kind classification
 *
 *  Based on F0261_TIMELINE_Process_CPSEF switch cases.
 * ================================================================ */

static int dm1v1_classify_event(int eventType)
{
    /* Group reactions and creature AI: C29..C41 */
    if (eventType >= DM1_EVENT_GROUP_REACTION_DANGER_ON_SQUARE &&
        eventType <= DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_3) {
        return DM1_DISPATCH_CREATURE_AI;
    }

    switch (eventType) {
    case DM1_EVENT_DOOR_ANIMATION:
        return DM1_DISPATCH_DOOR_ANIMATION;
    case DM1_EVENT_DOOR_DESTRUCTION:
        return DM1_DISPATCH_DOOR_DESTRUCTION;
    case DM1_EVENT_CORRIDOR:
    case DM1_EVENT_WALL:
    case DM1_EVENT_FAKEWALL:
    case DM1_EVENT_TELEPORTER:
    case DM1_EVENT_PIT:
    case DM1_EVENT_DOOR:
        return DM1_DISPATCH_SQUARE_EFFECT;
    case DM1_EVENT_ENABLE_CHAMPION_ACTION:
        return DM1_DISPATCH_CHAMPION_ACTION;
    case DM1_EVENT_HIDE_DAMAGE_RECEIVED:
        return DM1_DISPATCH_CHAMPION_ACTION;
    case DM1_EVENT_VI_ALTAR_REBIRTH:
        return DM1_DISPATCH_VI_ALTAR;
    case DM1_EVENT_PLAY_SOUND:
        return DM1_DISPATCH_SOUND;
    case DM1_EVENT_REMOVE_FLUXCAGE:
        return DM1_DISPATCH_FLUXCAGE;
    case DM1_EVENT_EXPLOSION:
        return DM1_DISPATCH_EXPLOSION;
    case DM1_EVENT_MOVE_PROJECTILE_IGNORE_IMPACTS:
    case DM1_EVENT_MOVE_PROJECTILE:
        return DM1_DISPATCH_PROJECTILE;
    case DM1_EVENT_WATCHDOG:
        return DM1_DISPATCH_WATCHDOG;
    case DM1_EVENT_MOVE_GROUP_SILENT:
    case DM1_EVENT_MOVE_GROUP_AUDIBLE:
        return DM1_DISPATCH_MOVE_GROUP;
    case DM1_EVENT_ENABLE_GROUP_GENERATOR:
        return DM1_DISPATCH_GENERATOR;
    case DM1_EVENT_LIGHT:
    case DM1_EVENT_INVISIBILITY:
    case DM1_EVENT_CHAMPION_SHIELD:
    case DM1_EVENT_THIEVES_EYE:
    case DM1_EVENT_PARTY_SHIELD:
    case DM1_EVENT_POISON_CHAMPION:
    case DM1_EVENT_SPELLSHIELD:
    case DM1_EVENT_FIRESHIELD:
    case DM1_EVENT_FOOTPRINTS:
        return DM1_DISPATCH_PARTY_SPELL;
    default:
        return DM1_DISPATCH_UNSUPPORTED;
    }
}

/* ================================================================
 *  F0261 — Process all expired events (event loop body)
 *
 *  This is the core tick dispatch. For each expired event:
 *  1. Extract it from the queue
 *  2. Classify by type
 *  3. Record in dispatch result for caller to act on
 *
 *  The actual side-effect execution (door state mutation, creature
 *  movement, etc.) is delegated to the caller via the dispatch
 *  records — this layer only handles queue management and
 *  classification, matching the pure-data approach of the
 *  existing Firestaff codebase.
 * ================================================================ */

int dm1v1_event_process_tick_limit(
    struct DM1_EventQueue_V1* queue,
    struct DM1_TickDispatchResult_V1* outResult, int limit)
{
    struct DM1_Event_V1 ev;
    struct DM1_DispatchRecord_V1* rec;
    int safetyLimit;

    if (!queue || !outResult) return 0;
    memset(outResult, 0, sizeof(*outResult));

    safetyLimit = DM1_EVENT_MAX_COUNT * 2;  /* prevent infinite loops */

    while (dm1v1_event_is_first_expired(queue) && safetyLimit > 0) {
        if (outResult->count >= DM1_DISPATCH_MAX_PER_TICK ||
            outResult->count >= limit) break;
        safetyLimit--;

        if (!dm1v1_event_extract_first(queue, &ev)) break;

        rec = &outResult->records[outResult->count];
        memset(rec, 0, sizeof(*rec));
        rec->eventType = ev.type;
        rec->mapIndex  = DM1_MAP_TIME_MAP(ev.map_time);
        rec->mapX      = ev.b_mapX;
        rec->mapY      = ev.b_mapY;
        rec->cell      = ev.c_cell;
        rec->effect    = ev.c_effect;
        rec->aux0      = ev.priority;
        rec->aux1      = 0;
        rec->dispatchKind = dm1v1_classify_event(ev.type);

        outResult->count++;
    }

    return outResult->count;
}

int dm1v1_event_process_tick(
    struct DM1_EventQueue_V1* queue,
    struct DM1_TickDispatchResult_V1* outResult)
{
    return dm1v1_event_process_tick_limit(queue, outResult,
                                         DM1_DISPATCH_MAX_PER_TICK);
}

/* ================================================================
 *  Advance game tick (corresponds to G0313_ul_GameTime++ in GAMELOOP.C)
 * ================================================================ */

void dm1v1_event_advance_tick(
    struct DM1_EventQueue_V1* queue)
{
    if (!queue) return;
    queue->gameTick++;
}

/* ================================================================
 *  Serialisation
 * ================================================================ */

int dm1v1_event_queue_serialize(
    const struct DM1_EventQueue_V1* queue,
    unsigned char* outBuf,
    int outBufSize)
{
    int i;
    int off = 0;
    unsigned char* p;

    if (!queue || !outBuf) return 0;
    if (outBufSize < DM1_EVENT_QUEUE_SERIALIZED_SIZE) return 0;

    memset(outBuf, 0, DM1_EVENT_QUEUE_SERIALIZED_SIZE);

    /* Header: gameTick(4), eventCount(4), firstUnusedIndex(4) */
    w_u32(outBuf + 0, queue->gameTick);
    w_i32(outBuf + 4, queue->eventCount);
    w_i32(outBuf + 8, queue->firstUnusedIndex);
    off = 12;

    /* Events array */
    for (i = 0; i < DM1_EVENT_MAX_COUNT; i++) {
        p = outBuf + off;
        w_u32(p + 0, queue->events[i].map_time);
        p[4] = queue->events[i].type;
        p[5] = queue->events[i].priority;
        p[6] = queue->events[i].b_mapX;
        p[7] = queue->events[i].b_mapY;
        p[8] = queue->events[i].c_cell;
        p[9] = queue->events[i].c_effect;
        /* 10-15: padding zeros */
        off += DM1_EVENT_SERIALIZED_SIZE;
    }

    /* Timeline array */
    for (i = 0; i < DM1_EVENT_MAX_COUNT; i++) {
        w_u16(outBuf + off, queue->timeline[i]);
        off += 2;
    }

    return 1;
}

int dm1v1_event_queue_deserialize(
    struct DM1_EventQueue_V1* queue,
    const unsigned char* buf,
    int bufSize)
{
    int i;
    int off = 0;
    const unsigned char* p;

    if (!queue || !buf) return 0;
    if (bufSize < DM1_EVENT_QUEUE_SERIALIZED_SIZE) return 0;

    memset(queue, 0, sizeof(*queue));
    queue->maxEvents = DM1_EVENT_MAX_COUNT;
    /* A serialized image has allocation history even when eventCount is
     * zero. The format does not preserve the PC34 unused-slot links. */
    queue->allocationHistoryPresent = 1;

    queue->gameTick = r_u32(buf + 0);
    queue->eventCount = r_i32(buf + 4);
    queue->firstUnusedIndex = r_i32(buf + 8);
    off = 12;

    if (queue->eventCount < 0 || queue->eventCount > DM1_EVENT_MAX_COUNT) return 0;
    if (queue->firstUnusedIndex < 0 || queue->firstUnusedIndex > DM1_EVENT_MAX_COUNT) return 0;

    for (i = 0; i < DM1_EVENT_MAX_COUNT; i++) {
        p = buf + off;
        queue->events[i].map_time  = r_u32(p + 0);
        queue->events[i].type      = p[4];
        queue->events[i].priority  = p[5];
        queue->events[i].b_mapX    = p[6];
        queue->events[i].b_mapY    = p[7];
        queue->events[i].c_cell    = p[8];
        queue->events[i].c_effect  = p[9];
        off += DM1_EVENT_SERIALIZED_SIZE;
    }

    for (i = 0; i < DM1_EVENT_MAX_COUNT; i++) {
        queue->timeline[i] = r_u16(buf + off);
        off += 2;
    }

    return 1;
}

int dm1v1_event_queue_deserialize_with_ordering_policy(
    struct DM1_EventQueue_V1* queue,
    const unsigned char* buf,
    int bufSize,
    enum DM1_EventOrderPolicy_V1 policy)
{
    if (policy != DM1_EVENT_ORDER_MEDIA203_STRICT &&
        policy != DM1_EVENT_ORDER_PC34_MEDIA707 &&
        policy != DM1_EVENT_ORDER_FMTOWNS_MEDIA203_CHAIN) {
        return 0;
    }
    if (!dm1v1_event_queue_deserialize(queue, buf, bufSize)) return 0;

    /* F0802/source save bytes carry the physical C4 array, not this host
     * profile. Bind the caller's known edition without reheapifying or
     * replacing the serialized slot-history order. */
    queue->orderingPolicy = (int)policy;
    if (dm1v1_event_uses_free_chain(queue)) {
        /* This helper wire has no NextUnusedEventIndex rows. */
        queue->pc34FreeListValid = 0;
        queue->allocationHistoryPresent = 1;
    }
    return 1;
}

/* ══════════════════════════════════════════════════════════════════════
 * Pass602 — Remaining TIMELINE.C function citations for parity
 *
 *   TIMELINE.C:1921 F0210_CPSE_P
 *   TIMELINE.C:43 F0256_TIMELINE_P
 *   TIMELINE.C:525 F0277_CPSE_I
 * ══════════════════════════════════════════════════════════════════════ */
