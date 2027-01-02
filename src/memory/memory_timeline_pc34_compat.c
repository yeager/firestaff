/*
 * Timeline / turn scheduler data layer for ReDMCSB PC 3.4 — Phase 12 of M10.
 */

#include <string.h>
#include "dm1_v1_event_timer_pc34_compat.h"
#include "memory_timeline_pc34_compat.h"
#include "dm1_v1_sound_pc34_compat.h"
#include "dm1_v1_c25_owner_receipt_pc34_compat.h"

static void write_i32_le(unsigned char* p, int value) {
    unsigned int u = (unsigned int)value;
    p[0] = (unsigned char)(u & 0xFF);
    p[1] = (unsigned char)((u >> 8) & 0xFF);
    p[2] = (unsigned char)((u >> 16) & 0xFF);
    p[3] = (unsigned char)((u >> 24) & 0xFF);
}

static int read_i32_le(const unsigned char* p) {
    unsigned int u =
        ((unsigned int)p[0]) |
        ((unsigned int)p[1] << 8) |
        ((unsigned int)p[2] << 16) |
        ((unsigned int)p[3] << 24);
    return (int)u;
}

static int timeline_event_is_valid(const struct TimelineEvent_Compat* event) {
    return event != 0;
}

static int timeline_queue_has_valid_count(const struct TimelineQueue_Compat* queue) {
    int capacity;
    if (!queue || queue->backend != TIMELINE_BACKEND_LEGACY_COMPAT) return 0;
    capacity = queue->capacity == 0
        ? TIMELINE_QUEUE_CAPACITY : queue->capacity;
    return capacity >= 1 && capacity <= TIMELINE_QUEUE_STORAGE_CAPACITY &&
           queue->count >= 0 && queue->count <= capacity;
}

static int timeline_native_queue_is_valid(
    const struct TimelineQueue_Compat* queue)
{
    unsigned char heapSlots[TIMELINE_QUEUE_STORAGE_CAPACITY] = {0};
    unsigned char freeSlots[TIMELINE_QUEUE_STORAGE_CAPACITY] = {0};
    int slot, occupied = 0, freeCount = 0;
    int freeHead;

    if (!queue || queue->backend != TIMELINE_BACKEND_PC34_NATIVE ||
        queue->capacity < 1 ||
        queue->capacity > TIMELINE_QUEUE_STORAGE_CAPACITY ||
        queue->nativePool.maxEvents != queue->capacity ||
        (queue->nativePool.orderingPolicy == DM1_EVENT_ORDER_PC34_MEDIA707 ||
         queue->nativePool.orderingPolicy ==
             DM1_EVENT_ORDER_FMTOWNS_MEDIA203_CHAIN
            ? !queue->nativePool.pc34FreeListValid
            : queue->nativePool.orderingPolicy != DM1_EVENT_ORDER_MEDIA203_STRICT &&
              queue->nativePool.orderingPolicy != DM1_EVENT_ORDER_THERON) ||
        queue->nativePool.gameTick != queue->nowTick ||
        queue->count != queue->nativePool.eventCount || queue->count < 0 ||
        queue->count > queue->capacity) return 0;

    /* Check physical occupancy and that C4 names every occupied EVENT slot
     * exactly once. Do not impose a generic heap ordering: MEDIA707 uses the
     * source's non-strict comparison and its placement history. */
    for (slot = 0; slot < queue->capacity; ++slot) {
        if (queue->nativePool.events[slot].type != DM1_EVENT_NONE) {
            ++occupied;
            if (queue->nativePool.pc34FreeListValid &&
                queue->nativePool.pc34FreeNext[slot] !=
                DM1_EVENT_FREE_SLOT_END) return 0;
        }
    }
    if (occupied != queue->count) return 0;
    for (slot = 0; slot < queue->count; ++slot) {
        int physical = queue->nativePool.timeline[slot];
        if (physical >= queue->capacity ||
            heapSlots[physical] ||
            queue->nativePool.events[physical].type == DM1_EVENT_NONE) return 0;
        heapSlots[physical] = 1;
    }
    for (slot = 0; slot < queue->capacity; ++slot) {
        if ((queue->nativePool.events[slot].type != DM1_EVENT_NONE) !=
            (heapSlots[slot] != 0)) return 0;
    }

    /* The older editions take the lowest free slot (F0238). */
    if (!queue->nativePool.pc34FreeListValid) {
        for (slot = 0; slot < queue->capacity &&
             queue->nativePool.events[slot].type != DM1_EVENT_NONE; ++slot) {}
        return queue->nativePool.firstUnusedIndex == slot;
    }

    /* The LIFO unused chain must be acyclic, disjoint from active EVENTs,
     * and cover every free physical slot. */
    freeHead = queue->nativePool.firstUnusedIndex;
    while (freeHead != (int)DM1_EVENT_FREE_SLOT_END) {
        if (freeHead < 0 || freeHead >= queue->capacity ||
            freeSlots[freeHead] ||
            queue->nativePool.events[freeHead].type != DM1_EVENT_NONE) return 0;
        freeSlots[freeHead] = 1;
        ++freeCount;
        freeHead = queue->nativePool.pc34FreeNext[freeHead];
    }
    if (freeCount != queue->capacity - queue->count) return 0;
    for (slot = 0; slot < queue->capacity; ++slot) {
        if ((queue->nativePool.events[slot].type == DM1_EVENT_NONE) !=
            (freeSlots[slot] != 0)) return 0;
    }
    return 1;
}

static int timeline_native_event_fields_equal(
    const struct DM1_Event_V1* a,
    const struct DM1_Event_V1* b)
{
    return a && b && a->map_time == b->map_time && a->type == b->type &&
           a->priority == b->priority && a->b_mapX == b->b_mapX &&
           a->b_mapY == b->b_mapY && a->c_cell == b->c_cell &&
           a->c_effect == b->c_effect;
}

static int timeline_native_source_event_is_square_merge_type(int type)
{
    return type >= DM1_EVENT_CORRIDOR && type <= DM1_EVENT_DOOR;
}

static int timeline_native_host_matches_source_merge_event(
    const struct DM1_Event_V1* source,
    const struct TimelineEvent_Compat* payload)
{
    int mapIndex;
    uint32_t tick;
    if (!source || !payload) return 0;
    mapIndex = DM1_MAP_TIME_MAP(source->map_time);
    tick = DM1_MAP_TIME_TIME(source->map_time);
    if (payload->mapIndex != mapIndex || payload->fireAtTick != tick ||
        payload->mapX != source->b_mapX || payload->mapY != source->b_mapY ||
        payload->aux4 != source->priority) return 0;

    if (source->type == DM1_EVENT_DOOR_ANIMATION) {
        return payload->kind == TIMELINE_EVENT_DOOR_ANIMATE &&
               payload->cell == 0 && source->c_effect <= DM1_EFFECT_CLEAR &&
               payload->aux1 == source->c_effect;
    }
    if (source->type == DM1_EVENT_DOOR_DESTRUCTION) {
        /* F0243 consumes B.Location; C02 has no C effect union arm. Keep
         * projectile attack/cell metadata in the host sidecar untouched. */
        return payload->kind == TIMELINE_EVENT_DOOR_DESTRUCTION &&
               source->priority == 0;
    }
    if (timeline_native_source_event_is_square_merge_type(source->type)) {
        return (payload->kind == TIMELINE_EVENT_SQUARE_STATE ||
                payload->kind == TIMELINE_EVENT_SENSOR_DELAYED) &&
               source->c_effect <= DM1_EFFECT_TOGGLE &&
               payload->aux0 == source->type &&
               payload->aux1 == source->c_effect &&
               (source->type != DM1_EVENT_WALL ||
                payload->cell == source->c_cell);
    }
    return 0;
}

static int timeline_native_source_same_except_effect(
    const struct DM1_Event_V1* before,
    const struct DM1_Event_V1* after)
{
    return before && after && before->map_time == after->map_time &&
           before->type == after->type && before->priority == after->priority &&
           before->b_mapX == after->b_mapX && before->b_mapY == after->b_mapY &&
           before->c_cell == after->c_cell;
}

static int timeline_events_same_square_time(
    const struct TimelineEvent_Compat* a,
    const struct TimelineEvent_Compat* b)
{
    return a->fireAtTick == b->fireAtTick &&
           a->mapIndex == b->mapIndex &&
           a->mapX == b->mapX &&
           a->mapY == b->mapY;
}

static int timeline_try_merge_event(
    struct TimelineQueue_Compat* queue,
    const struct TimelineEvent_Compat* event)
{
    int i;
    if (event->kind != TIMELINE_EVENT_DOOR_ANIMATE) return 0;

    for (i = 0; i < queue->count; ++i) {
        struct TimelineEvent_Compat* prior = &queue->events[i];
        if (prior->kind == TIMELINE_EVENT_DOOR_ANIMATE &&
            timeline_events_same_square_time(prior, event)) {
            /* ReDMCSB: TIMELINE.C F0652_MergeEvent lines 3883-3895
             * updates an existing C01_EVENT_DOOR_ANIMATION at the same
             * Map_Time/MapXY instead of queueing a duplicate retrigger. */
            prior->aux1 = event->aux1;
            return 1;
        }
    }
    return 0;
}

/* ReDMCSB TIMELINE.C F0234 compares same-time events by source type and
 * priority before using the source event-pool address as its final key.
 * M11 has authenticated source type/priority for C05-C10 square events and
 * partial priority receipts for C29-C41 reactions, but no source event-pool
 * slots. Equal or unknown priorities retain stable insertion order. */
static int timeline_source_order_fields(
    const struct TimelineEvent_Compat* event,
    int* out_type, int* out_priority_valid, int* out_priority)
{
    if (!event || !out_type || !out_priority_valid || !out_priority)
        return 0;
    if(event->kind==TIMELINE_EVENT_PROJECTILE_MOVE){
        /* PROJEXPL.C F0212:80-92 / F0219:755-762: only explicit native
         * B.Slot/type/priority metadata admits C48/C49. Generic host owner
         * ordinals, old aux4=48 import markers and unknowns stay stable. */
        unsigned thing=(unsigned)event->aux1;
        if((event->aux2!=DM1_EVENT_MOVE_PROJECTILE_IGNORE_IMPACTS&&
            event->aux2!=DM1_EVENT_MOVE_PROJECTILE)||
           thing>0xffffu||((thing>>10)&15)!=14||event->aux0<0||
           event->aux0>=1024||(thing&1023)!=(unsigned)event->aux0||
           event->cell<0||event->cell>3||(thing>>14)!=(unsigned)event->cell||
           event->aux4<0||event->aux4>255)return 0;
        *out_type=event->aux2;*out_priority_valid=1;*out_priority=event->aux4;
        return 1;
    }
    if(event->kind==TIMELINE_EVENT_PLAY_SOUND) {
        /* SAME canonical carrier predicate as the existing C20 consumer:
         * preserve mixed hurt/thud order, not only0/4. Producer sound
         * admission is unchanged; untyped legacy C20 remains unordered. */
        int priority=-1,semantic=DM1_AtariSoundReceipt(event->aux1,&priority);
        if(semantic<0||priority<0||event->aux0!=semantic||event->aux2!=DM1_EVENT_PLAY_SOUND||
           event->aux3!=DM1_ATARI_C20_RECEIPT||event->aux4!=priority||event->cell!=0||
           event->mapIndex<0||event->mapIndex>255||event->mapX<0||event->mapX>255||
           event->mapY<0||event->mapY>255)return 0;
        *out_type=DM1_EVENT_PLAY_SOUND;*out_priority_valid=1;*out_priority=priority;return 1;
    }
    if (event->kind == TIMELINE_EVENT_EXPLOSION_ADVANCE) {
        unsigned short nativeThing;
        unsigned char priority;
        /* TIMELINE.C F0234:145-151 MEDIA707 I34E/I34M compares type,
         * then priority at equal time. Only an explicit native C15/C25
         * receipt supplies C25; a legacy host explosion/priority is unknown.
         * No original event-pool index is invented for equal keys. */
        if (!dm1_v1_c25_owner_receipt_unpack_pc34(
                event->aux4,&nativeThing,&priority)) return 0;
        *out_type = DM1_EVENT_EXPLOSION;
        *out_priority_valid = 1;
        *out_priority = priority;
        return 1;
    }
    if (event->kind == TIMELINE_EVENT_CREATURE_REACTION &&
        event->aux2 >= DM1_EVENT_GROUP_REACTION_DANGER_ON_SQUARE &&
        event->aux2 <= DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_3) {
        *out_type = event->aux2;
        *out_priority_valid =
            (event->aux4 & TIMELINE_AUX4_SOURCE_PRIORITY_VALID) != 0;
        *out_priority = event->aux4 & 0xff;
        return 1;
    }
    if ((event->kind == TIMELINE_EVENT_SQUARE_STATE ||
         event->kind == TIMELINE_EVENT_SENSOR_DELAYED) &&
        event->aux0 >= DM1_EVENT_CORRIDOR &&
        event->aux0 <= DM1_EVENT_DOOR) {
        *out_type = event->aux0;
        *out_priority_valid = 1;
        *out_priority = event->aux4 & 0xff;
        return 1;
    }
    return 0;
}

static int timeline_event_precedes_same_tick(
    const struct TimelineEvent_Compat* a,
    const struct TimelineEvent_Compat* b)
{
    int aType, bType;
    int aPriorityValid, bPriorityValid;
    int aPriority, bPriority;
    if (!timeline_source_order_fields(a, &aType, &aPriorityValid,
                                      &aPriority) ||
        !timeline_source_order_fields(b, &bType, &bPriorityValid,
                                      &bPriority)) {
        return 0;
    }
    if (aType != bType) return aType > bType;
    if (aPriorityValid != bPriorityValid) return aPriorityValid;
    if (aPriorityValid && aPriority != bPriority) {
        return aPriority > bPriority;
    }
    return 0;
}

/* Sort only admitted source type/priority events within one time bucket.
 * Other event kinds remain in their original slots, so source comparisons
 * can cross an untyped event without changing the relative order of those
 * untyped events. */
static void timeline_insert_source_ordered_event(
    struct TimelineQueue_Compat* queue,
    int first,
    int eventIndex)
{
    int slots[TIMELINE_QUEUE_STORAGE_CAPACITY];
    int slotCount = 0;
    int index;
    int insertion;
    const struct TimelineEvent_Compat moving = queue->events[eventIndex];

    {
        int type, priority_valid, priority;
        if (!timeline_source_order_fields(&moving, &type,
                                          &priority_valid, &priority))
            return;
    }

    for (index = first; index < eventIndex; ++index) {
        const struct TimelineEvent_Compat* event = &queue->events[index];
        {
            int type, priority_valid, priority;
            if (timeline_source_order_fields(event, &type,
                                             &priority_valid, &priority)) {
                slots[slotCount++] = index;
            }
        }
    }
    slots[slotCount++] = eventIndex;

    insertion = slotCount - 1;
    for (index = 0; index < slotCount - 1; ++index) {
        if (timeline_event_precedes_same_tick(
                &moving, &queue->events[slots[index]])) {
            insertion = index;
            break;
        }
    }
    if (insertion < slotCount - 1) {
        for (index = slotCount - 1; index > insertion; --index) {
            queue->events[slots[index]] = queue->events[slots[index - 1]];
        }
        queue->events[slots[insertion]] = moving;
    }
}

int F0720_TIMELINE_Init_Compat(
    struct TimelineQueue_Compat* queue,
    uint32_t nowTick)
{
    if (queue == 0) return 0;
    memset(queue, 0, sizeof(*queue));
    queue->nowTick = nowTick;
    queue->capacity = TIMELINE_QUEUE_CAPACITY;
    queue->backend = TIMELINE_BACKEND_LEGACY_COMPAT;
    return 1;
}

int F0720b_TIMELINE_SetCapacity_Compat(
    struct TimelineQueue_Compat* queue,
    int capacity)
{
    if (!queue || queue->backend != TIMELINE_BACKEND_LEGACY_COMPAT ||
        capacity < 1 ||
        capacity > TIMELINE_QUEUE_STORAGE_CAPACITY ||
        queue->count < 0 || queue->count > capacity) return 0;
    queue->capacity = capacity;
    return 1;
}

int F0720c_TIMELINE_GetCapacity_Compat(
    const struct TimelineQueue_Compat* queue)
{
    int capacity;
    if (!queue) return 0;
    if (queue->backend == TIMELINE_BACKEND_PC34_NATIVE)
        return timeline_native_queue_is_valid(queue) ? queue->capacity : 0;
    if (queue->backend != TIMELINE_BACKEND_LEGACY_COMPAT) return 0;
    capacity = queue->capacity == 0
        ? TIMELINE_QUEUE_CAPACITY : queue->capacity;
    if (capacity < 1 || capacity > TIMELINE_QUEUE_STORAGE_CAPACITY ||
        queue->count < 0 || queue->count > capacity) return 0;
    return capacity;
}

int F0729_TIMELINE_IsNativePC34_Compat(
    const struct TimelineQueue_Compat* queue)
{
    return queue && queue->backend == TIMELINE_BACKEND_PC34_NATIVE;
}

int F0729a_TIMELINE_ValidateNativePC34_Compat(
    const struct TimelineQueue_Compat* queue)
{
    return timeline_native_queue_is_valid(queue);
}

int F0730_TIMELINE_InitNativePC34_Compat(
    struct TimelineQueue_Compat* queue,
    uint32_t nowTick,
    int sourceCapacity)
{
    return F0730E_TIMELINE_InitNativeWithPolicy_Compat(
        queue, nowTick, sourceCapacity, DM1_EVENT_ORDER_PC34_MEDIA707);
}

int F0730E_TIMELINE_InitNativeWithPolicy_Compat(
    struct TimelineQueue_Compat* queue,
    uint32_t nowTick,
    int sourceCapacity,
    enum DM1_EventOrderPolicy_V1 policy)
{
    if (!queue || sourceCapacity < 1 ||
        sourceCapacity > TIMELINE_QUEUE_STORAGE_CAPACITY) return 0;

    memset(queue, 0, sizeof(*queue));
    if (!dm1v1_event_queue_init(&queue->nativePool, nowTick)) {
        memset(queue, 0, sizeof(*queue));
        return 0;
    }
    queue->nativePool.maxEvents = sourceCapacity;
    if (!dm1v1_event_queue_set_ordering_policy(
            &queue->nativePool, policy)) {
        memset(queue, 0, sizeof(*queue));
        return 0;
    }
    queue->nowTick = nowTick;
    queue->count = 0;
    queue->capacity = sourceCapacity;
    queue->backend = TIMELINE_BACKEND_PC34_NATIVE;
    return timeline_native_queue_is_valid(queue);
}

int F0730F_TIMELINE_UseTheronOrder_Compat(struct TimelineQueue_Compat* queue)
{
    if (!F0729_TIMELINE_IsNativePC34_Compat(queue)) return 0;
    return dm1v1_event_queue_use_theron_order(&queue->nativePool);
}

int F0731_TIMELINE_NativeSlotLookup_Compat(
    const struct TimelineQueue_Compat* queue,
    int physicalSlot,
    struct DM1_Event_V1* outSourceEvent,
    struct TimelineEvent_Compat* outPayload)
{
    /* An empty slot is 0 either way. Callers walk all 467 slots several
     * times per tick, so settle that before validating the whole queue. */
    if (!queue || !outSourceEvent || !outPayload ||
        physicalSlot < 0 || physicalSlot >= queue->capacity ||
        physicalSlot >= TIMELINE_QUEUE_STORAGE_CAPACITY ||
        queue->nativePool.events[physicalSlot].type == DM1_EVENT_NONE ||
        !timeline_native_queue_is_valid(queue)) return 0;
    *outSourceEvent = queue->nativePool.events[physicalSlot];
    *outPayload = queue->events[physicalSlot];
    return 1;
}

int F0732_TIMELINE_NativeNextSlot_Compat(
    const struct TimelineQueue_Compat* queue,
    int firstPhysicalSlot,
    int* outPhysicalSlot,
    struct DM1_Event_V1* outSourceEvent,
    struct TimelineEvent_Compat* outPayload)
{
    int slot;
    /* A walk starts at slot zero and is checked as a whole there. Checking
     * the 467 slots again for every event made each tick many times slower. */
    if (!queue || queue->backend != TIMELINE_BACKEND_PC34_NATIVE ||
        queue->capacity < 1 ||
        queue->capacity > TIMELINE_QUEUE_STORAGE_CAPACITY ||
        firstPhysicalSlot < 0 || firstPhysicalSlot >= queue->capacity ||
        !outPhysicalSlot || !outSourceEvent || !outPayload ||
        (firstPhysicalSlot == 0 && !timeline_native_queue_is_valid(queue))) return 0;
    for (slot = firstPhysicalSlot; slot < queue->capacity; ++slot) {
        if (queue->nativePool.events[slot].type == DM1_EVENT_NONE) continue;
        *outPhysicalSlot = slot;
        *outSourceEvent = queue->nativePool.events[slot];
        *outPayload = queue->events[slot];
        return 1;
    }
    return 0;
}

static int timeline_native_source_is_c01_or_c10(int type)
{
    return type == DM1_EVENT_DOOR_ANIMATION || type == DM1_EVENT_DOOR;
}

static int timeline_native_c02_conflicts_with_source(
    const struct DM1_Event_V1* incoming,
    const struct DM1_Event_V1* existing)
{
    return incoming && existing &&
           (existing->type == DM1_EVENT_DOOR_ANIMATION ||
            existing->type == DM1_EVENT_DOOR) &&
           DM1_MAP_TIME_MAP(incoming->map_time) ==
               DM1_MAP_TIME_MAP(existing->map_time) &&
           incoming->b_mapX == existing->b_mapX &&
           incoming->b_mapY == existing->b_mapY;
}

static int timeline_native_c05_c10_replaces_c01(
    const struct DM1_Event_V1* incoming,
    const struct DM1_Event_V1* existing)
{
    return incoming && existing &&
           timeline_native_source_event_is_square_merge_type(incoming->type) &&
           existing->type == DM1_EVENT_DOOR_ANIMATION &&
           incoming->map_time == existing->map_time &&
           incoming->b_mapX == existing->b_mapX &&
           incoming->b_mapY == existing->b_mapY;
}

static int timeline_native_square_merge_matches_existing(
    const struct DM1_Event_V1* incoming,
    const struct DM1_Event_V1* existing)
{
    return incoming && existing &&
           timeline_native_source_event_is_square_merge_type(incoming->type) &&
           timeline_native_source_event_is_square_merge_type(existing->type) &&
           incoming->map_time == existing->map_time &&
           incoming->b_mapX == existing->b_mapX &&
           incoming->b_mapY == existing->b_mapY &&
           (existing->type != DM1_EVENT_WALL ||
            existing->c_cell == incoming->c_cell);
}

static int timeline_native_door_animation_merge_matches_existing(
    const struct DM1_Event_V1* incoming,
    const struct DM1_Event_V1* existing)
{
    return incoming && existing &&
           incoming->type == DM1_EVENT_DOOR_ANIMATION &&
           timeline_native_source_is_c01_or_c10(existing->type) &&
           incoming->map_time == existing->map_time &&
           incoming->b_mapX == existing->b_mapX &&
           incoming->b_mapY == existing->b_mapY;
}

static int timeline_native_source_matches_new_insert(
    const struct DM1_Event_V1* incoming,
    const struct DM1_Event_V1* inserted)
{
    if (!incoming || !inserted || incoming->type != inserted->type ||
        incoming->map_time != inserted->map_time ||
        incoming->priority != inserted->priority ||
        incoming->b_mapX != inserted->b_mapX ||
        incoming->b_mapY != inserted->b_mapY ||
        incoming->c_cell != inserted->c_cell) return 0;
    if (incoming->type == DM1_EVENT_DOOR_ANIMATION ||
        timeline_native_source_event_is_square_merge_type(incoming->type)) {
        return inserted->c_effect <= DM1_EFFECT_TOGGLE;
    }
    return incoming->c_effect == inserted->c_effect;
}

/* F0238 runs on a private copy. Publish its EVENT/C4 changes and matching
 * sidecar changes together only for the authenticated PC34 C01/C02/C05-C10
 * collision rules; all other source events still require one exact insert. */
int F0733_TIMELINE_NativeSchedule_Compat(
    struct TimelineQueue_Compat* queue,
    const struct DM1_Event_V1* sourceEvent,
    const struct TimelineEvent_Compat* payload,
    int* outPhysicalSlot)
{
    struct DM1_EventQueue_V1 stagedPool;
    struct TimelineEvent_Compat stagedPayloads[TIMELINE_QUEUE_STORAGE_CAPACITY];
    int slot;
    int addedSlot;
    int addedCount = 0;
    int removedCount = 0;
    int effectMergeCount = 0;
    int replacementCount = 0;
    int beforeCount;
    int isDoorAnimation, isDoorDestruction, isSquareState;

    if (outPhysicalSlot) *outPhysicalSlot = -1;
    if (!timeline_native_queue_is_valid(queue) || !sourceEvent || !payload ||
        !outPhysicalSlot || sourceEvent->type == DM1_EVENT_NONE) return 0;

    isDoorAnimation = sourceEvent->type == DM1_EVENT_DOOR_ANIMATION;
    isDoorDestruction = sourceEvent->type == DM1_EVENT_DOOR_DESTRUCTION;
    isSquareState = timeline_native_source_event_is_square_merge_type(
        sourceEvent->type);
    if ((isDoorAnimation || isDoorDestruction || isSquareState) &&
        !timeline_native_host_matches_source_merge_event(sourceEvent, payload))
        return 0;

    beforeCount = queue->count;
    stagedPool = queue->nativePool;
    addedSlot = dm1v1_event_add(&stagedPool, sourceEvent);
    if (addedSlot < 0) return 0;
    memcpy(stagedPayloads, queue->events, sizeof(stagedPayloads));

    for (slot = 0; slot < queue->capacity; ++slot) {
        const struct DM1_Event_V1* before =
            &queue->nativePool.events[slot];
        const struct DM1_Event_V1* after = &stagedPool.events[slot];
        int beforePresent = before->type != DM1_EVENT_NONE;
        int afterPresent = after->type != DM1_EVENT_NONE;

        if (!beforePresent && !afterPresent) continue;
        if (before->type != DM1_EVENT_NONE) {
            if (!afterPresent) {
                if (!timeline_native_host_matches_source_merge_event(
                        before, &queue->events[slot])) return 0;
                if (isDoorDestruction) {
                    if (!timeline_native_c02_conflicts_with_source(
                            sourceEvent, before)) return 0;
                } else if (isSquareState) {
                    if (!timeline_native_c05_c10_replaces_c01(
                            sourceEvent, before)) return 0;
                } else {
                    return 0;
                }
                memset(&stagedPayloads[slot], 0, sizeof(stagedPayloads[slot]));
                ++removedCount;
                continue;
            }
            if (timeline_native_event_fields_equal(before, after)) continue;

            if (timeline_native_source_same_except_effect(before, after) &&
                (before->type == DM1_EVENT_DOOR_ANIMATION ||
                 timeline_native_source_event_is_square_merge_type(before->type)) &&
                (isDoorAnimation || isSquareState)) {
                if (!timeline_native_host_matches_source_merge_event(
                        before, &queue->events[slot]) || slot != addedSlot)
                    return 0;
                stagedPayloads[slot] = queue->events[slot];
                stagedPayloads[slot].aux1 = after->c_effect;
                if (!timeline_native_host_matches_source_merge_event(
                        after, &stagedPayloads[slot])) return 0;
                ++effectMergeCount;
                continue;
            }

            /* F0238 may delete C01 and immediately reuse that LIFO slot for
             * incoming C05-C10, or C02 may replace one of several deleted
             * C01/C10 records. These are one physical slot but both a source
             * retirement and a new insertion. */
            if (slot == addedSlot &&
                ((isSquareState && timeline_native_c05_c10_replaces_c01(
                      sourceEvent, before)) ||
                 (isDoorDestruction && timeline_native_c02_conflicts_with_source(
                      sourceEvent, before))) &&
                timeline_native_source_matches_new_insert(sourceEvent, after)) {
                if (!timeline_native_host_matches_source_merge_event(
                        before, &queue->events[slot])) return 0;
                stagedPayloads[slot] = *payload;
                if ((isDoorAnimation || isSquareState) &&
                    stagedPayloads[slot].aux1 != after->c_effect) {
                    if (sourceEvent->c_effect != DM1_EFFECT_TOGGLE ||
                        after->c_effect > DM1_EFFECT_CLEAR) return 0;
                    stagedPayloads[slot].aux1 = after->c_effect;
                }
                if (!timeline_native_host_matches_source_merge_event(
                        after, &stagedPayloads[slot])) return 0;
                ++removedCount;
                ++addedCount;
                ++replacementCount;
                continue;
            }
            return 0;
        }

        if (afterPresent) {
            if (slot != addedSlot ||
                !timeline_native_source_matches_new_insert(sourceEvent, after))
                return 0;
            stagedPayloads[slot] = *payload;
            if ((isDoorAnimation || isSquareState) &&
                stagedPayloads[slot].aux1 != after->c_effect) {
                if (sourceEvent->c_effect != DM1_EFFECT_TOGGLE ||
                    after->c_effect > DM1_EFFECT_CLEAR) return 0;
                stagedPayloads[slot].aux1 = after->c_effect;
            }
            if ((isDoorAnimation || isDoorDestruction || isSquareState) &&
                !timeline_native_host_matches_source_merge_event(
                    after, &stagedPayloads[slot])) return 0;
            ++addedCount;
        }
    }

    if (addedCount > 1 || removedCount > queue->count ||
        stagedPool.eventCount != beforeCount - removedCount + addedCount ||
        (replacementCount && (replacementCount != 1 || addedCount != 1)) ||
        (addedCount == 1 && addedSlot < 0) ||
        (addedCount == 0 && (removedCount != 0 || effectMergeCount > 1 ||
                             addedSlot < 0 || addedSlot >= queue->capacity ||
                             queue->nativePool.events[addedSlot].type ==
                                 DM1_EVENT_NONE))) return 0;
    if (addedCount == 0 && effectMergeCount == 0) {
        const struct DM1_Event_V1* existing =
            &queue->nativePool.events[addedSlot];
        int mergeMatches = isDoorAnimation
            ? timeline_native_door_animation_merge_matches_existing(
                  sourceEvent, existing)
            : (isSquareState && timeline_native_square_merge_matches_existing(
                  sourceEvent, existing));
        if (!mergeMatches ||
            !timeline_native_host_matches_source_merge_event(
                existing, &queue->events[addedSlot])) return 0;
    }
    if (!timeline_native_queue_is_valid(&(struct TimelineQueue_Compat){
            .nowTick = queue->nowTick,
            .count = stagedPool.eventCount,
            .capacity = queue->capacity,
            .backend = TIMELINE_BACKEND_PC34_NATIVE,
            .nativePool = stagedPool
        })) return 0;

    /* No-op and effect-only merges must preserve heap order and allocator
     * history. Add/delete/replacement paths were already performed by the
     * source helper on the clone and passed the full structural validation. */
    if (!addedCount &&
        (memcmp(queue->nativePool.timeline, stagedPool.timeline,
                (size_t)queue->count * sizeof(queue->nativePool.timeline[0])) ||
         queue->nativePool.firstUnusedIndex != stagedPool.firstUnusedIndex ||
         memcmp(queue->nativePool.pc34FreeNext, stagedPool.pc34FreeNext,
                (size_t)queue->capacity * sizeof(queue->nativePool.pc34FreeNext[0]))))
        return 0;

    queue->nativePool = stagedPool;
    memcpy(queue->events, stagedPayloads, sizeof(stagedPayloads));
    queue->count = stagedPool.eventCount;
    queue->nowTick = stagedPool.gameTick;
    *outPhysicalSlot = addedSlot;
    return 1;
}

int F0734_TIMELINE_NativeRemove_Compat(
    struct TimelineQueue_Compat* queue,
    int physicalSlot,
    struct DM1_Event_V1* outSourceEvent,
    struct TimelineEvent_Compat* outPayload)
{
    struct DM1_EventQueue_V1 savedPool;
    struct DM1_Event_V1 removedSource;
    struct TimelineEvent_Compat removedPayload;
    int savedCount;

    if (!timeline_native_queue_is_valid(queue) ||
        physicalSlot < 0 || physicalSlot >= queue->capacity ||
        queue->nativePool.events[physicalSlot].type == DM1_EVENT_NONE ||
        dm1v1_event_get_timeline_index(&queue->nativePool,
                                       physicalSlot) < 0) return 0;

    removedSource = queue->nativePool.events[physicalSlot];
    removedPayload = queue->events[physicalSlot];
    savedPool = queue->nativePool;
    savedCount = queue->count;
    if (!dm1v1_event_delete(&queue->nativePool, physicalSlot)) return 0;
    memset(&queue->events[physicalSlot], 0,
           sizeof(queue->events[physicalSlot]));
    queue->count = queue->nativePool.eventCount;
    if (!timeline_native_queue_is_valid(queue)) {
        queue->nativePool = savedPool;
        queue->events[physicalSlot] = removedPayload;
        queue->count = savedCount;
        return 0;
    }
    if (outSourceEvent) *outSourceEvent = removedSource;
    if (outPayload) *outPayload = removedPayload;
    return 1;
}

int F0735_TIMELINE_NativePeek_Compat(
    const struct TimelineQueue_Compat* queue,
    int* outPhysicalSlot,
    struct DM1_Event_V1* outSourceEvent,
    struct TimelineEvent_Compat* outPayload)
{
    int slot;
    if (!timeline_native_queue_is_valid(queue) || queue->count <= 0 ||
        !outPhysicalSlot || !outSourceEvent || !outPayload) return 0;
    slot = queue->nativePool.timeline[0];
    if (slot < 0 || slot >= queue->capacity ||
        queue->nativePool.events[slot].type == DM1_EVENT_NONE) return 0;
    *outPhysicalSlot = slot;
    *outSourceEvent = queue->nativePool.events[slot];
    *outPayload = queue->events[slot];
    return 1;
}

int F0736_TIMELINE_NativePop_Compat(
    struct TimelineQueue_Compat* queue,
    int* outPhysicalSlot,
    struct DM1_Event_V1* outSourceEvent,
    struct TimelineEvent_Compat* outPayload)
{
    struct DM1_EventQueue_V1 savedPool;
    struct TimelineEvent_Compat savedPayload;
    struct DM1_Event_V1 poppedSource;
    struct TimelineEvent_Compat poppedPayload;
    int savedCount;
    int slot;

    if (!timeline_native_queue_is_valid(queue) || queue->count <= 0 ||
        !outPhysicalSlot || !outSourceEvent || !outPayload) return 0;
    slot = queue->nativePool.timeline[0];
    if (slot < 0 || slot >= queue->capacity ||
        queue->nativePool.events[slot].type == DM1_EVENT_NONE) return 0;
    poppedSource = queue->nativePool.events[slot];
    poppedPayload = queue->events[slot];
    savedPool = queue->nativePool;
    savedPayload = queue->events[slot];
    savedCount = queue->count;
    if (!dm1v1_event_extract_first(&queue->nativePool, &poppedSource))
        return 0;
    memset(&queue->events[slot], 0, sizeof(queue->events[slot]));
    queue->count = queue->nativePool.eventCount;
    if (!timeline_native_queue_is_valid(queue)) {
        queue->nativePool = savedPool;
        queue->events[slot] = savedPayload;
        queue->count = savedCount;
        return 0;
    }
    *outPhysicalSlot = slot;
    *outSourceEvent = poppedSource;
    *outPayload = poppedPayload;
    return 1;
}

int F0737_TIMELINE_NativeUpdateSlot_Compat(
    struct TimelineQueue_Compat* queue,
    int physicalSlot,
    const struct DM1_Event_V1* sourceEvent,
    const struct TimelineEvent_Compat* payload,
    int repairPlacement)
{
    struct DM1_EventQueue_V1 savedPool;
    struct TimelineEvent_Compat oldPayload;
    if (!timeline_native_queue_is_valid(queue) ||
        physicalSlot < 0 || physicalSlot >= queue->capacity ||
        !sourceEvent || sourceEvent->type == DM1_EVENT_NONE || !payload ||
        (repairPlacement != 0 && repairPlacement != 1) ||
        queue->nativePool.events[physicalSlot].type == DM1_EVENT_NONE ||
        dm1v1_event_get_timeline_index(&queue->nativePool,
                                       physicalSlot) < 0) return 0;

    oldPayload = queue->events[physicalSlot];
    savedPool = queue->nativePool;
    queue->nativePool.events[physicalSlot] = *sourceEvent;
    queue->events[physicalSlot] = *payload;
    if ((repairPlacement &&
         !dm1v1_event_fix_existing_placement(&queue->nativePool,
                                             physicalSlot)) ||
        !timeline_native_queue_is_valid(queue)) {
        queue->nativePool = savedPool;
        queue->events[physicalSlot] = oldPayload;
        return 0;
    }
    return 1;
}

int F0738_TIMELINE_NativeRepairPlacement_Compat(
    struct TimelineQueue_Compat* queue,
    int physicalSlot)
{
    struct DM1_EventQueue_V1 savedPool;
    if (!timeline_native_queue_is_valid(queue) ||
        physicalSlot < 0 || physicalSlot >= queue->capacity ||
        queue->nativePool.events[physicalSlot].type == DM1_EVENT_NONE) return 0;
    savedPool = queue->nativePool;
    if (!dm1v1_event_fix_existing_placement(&queue->nativePool,
                                             physicalSlot) ||
        !timeline_native_queue_is_valid(queue)) {
        queue->nativePool = savedPool;
        return 0;
    }
    return 1;
}

int F0739_TIMELINE_NativeDeleteGroupEventsF0181_Compat(
    struct TimelineQueue_Compat* queue,
    int currentMapIndex,
    int mapX,
    int mapY)
{
    struct TimelineQueue_Compat staged;
    int deleted;
    int slot;

    if (!timeline_native_queue_is_valid(queue)) return 0;
    staged = *queue;
    deleted = dm1v1_group_delete_events_f0181(
        &staged.nativePool, currentMapIndex, mapX, mapY);
    if (deleted <= 0) return deleted;

    for (slot = 0; slot < queue->capacity; ++slot) {
        if (queue->nativePool.events[slot].type != DM1_EVENT_NONE &&
            staged.nativePool.events[slot].type == DM1_EVENT_NONE) {
            memset(&staged.events[slot], 0, sizeof(staged.events[slot]));
        }
    }
    staged.count = staged.nativePool.eventCount;
    if (!timeline_native_queue_is_valid(&staged)) return 0;
    *queue = staged;
    return deleted;
}

int F0721_TIMELINE_Schedule_Compat(
    struct TimelineQueue_Compat* queue,
    const struct TimelineEvent_Compat* event)
{
    int insertIndex;
    int first;
    if (queue == 0 || !timeline_event_is_valid(event)) return 0;
    if (!timeline_queue_has_valid_count(queue)) return 0;
    if (timeline_try_merge_event(queue, event)) return 1;
    if (queue->count >= F0720c_TIMELINE_GetCapacity_Compat(queue)) return 0;

    insertIndex = queue->count;
    while (insertIndex > 0) {
        const struct TimelineEvent_Compat* prior = &queue->events[insertIndex - 1];
        if (prior->fireAtTick <= event->fireAtTick) break;
        queue->events[insertIndex] = queue->events[insertIndex - 1];
        insertIndex--;
    }
    queue->events[insertIndex] = *event;
    queue->count++;

    first = insertIndex;
    while (first > 0 &&
           queue->events[first - 1].fireAtTick == event->fireAtTick) {
        --first;
    }
    timeline_insert_source_ordered_event(queue, first, insertIndex);
    return 1;
}

int F0722_TIMELINE_Peek_Compat(
    const struct TimelineQueue_Compat* queue,
    struct TimelineEvent_Compat* outEvent)
{
    if (queue == 0 || outEvent == 0) return 0;
    if (!timeline_queue_has_valid_count(queue)) return 0;
    if (queue->count <= 0) {
        memset(outEvent, 0, sizeof(*outEvent));
        outEvent->kind = TIMELINE_EVENT_INVALID;
        return 0;
    }
    *outEvent = queue->events[0];
    return 1;
}

int F0723_TIMELINE_Pop_Compat(
    struct TimelineQueue_Compat* queue,
    struct TimelineEvent_Compat* outEvent)
{
    int i;
    if (queue == 0 || outEvent == 0) return 0;
    if (!timeline_queue_has_valid_count(queue)) return 0;
    if (queue->count <= 0) {
        memset(outEvent, 0, sizeof(*outEvent));
        outEvent->kind = TIMELINE_EVENT_INVALID;
        return 0;
    }
    *outEvent = queue->events[0];
    for (i = 1; i < queue->count; i++) {
        queue->events[i - 1] = queue->events[i];
    }
    memset(&queue->events[queue->count - 1], 0, sizeof(queue->events[queue->count - 1]));
    queue->count--;
    return 1;
}

int F0724_TIMELINE_Tick_Compat(
    struct TimelineQueue_Compat* queue,
    uint32_t deltaTicks)
{
    if (queue == 0) return 0;
    if (queue->backend == TIMELINE_BACKEND_PC34_NATIVE) {
        if (!timeline_native_queue_is_valid(queue)) return 0;
        queue->nowTick += deltaTicks;
        queue->nativePool.gameTick = queue->nowTick;
        return 1;
    }
    if (!timeline_queue_has_valid_count(queue)) return 0;
    queue->nowTick += deltaTicks;
    return 1;
}

int F0725_TIMELINE_EventSerialize_Compat(
    const struct TimelineEvent_Compat* event,
    unsigned char* outBuf,
    int outBufSize)
{
    if (!timeline_event_is_valid(event) || outBuf == 0) return 0;
    if (outBufSize < TIMELINE_EVENT_SERIALIZED_SIZE) return 0;

    write_i32_le(outBuf +  0, event->kind);
    write_i32_le(outBuf +  4, (int)event->fireAtTick);
    write_i32_le(outBuf +  8, event->mapIndex);
    write_i32_le(outBuf + 12, event->mapX);
    write_i32_le(outBuf + 16, event->mapY);
    write_i32_le(outBuf + 20, event->cell);
    write_i32_le(outBuf + 24, event->aux0);
    write_i32_le(outBuf + 28, event->aux1);
    write_i32_le(outBuf + 32, event->aux2);
    write_i32_le(outBuf + 36, event->aux3);
    write_i32_le(outBuf + 40, event->aux4);
    return 1;
}

int F0726_TIMELINE_EventDeserialize_Compat(
    struct TimelineEvent_Compat* event,
    const unsigned char* buf,
    int bufSize)
{
    if (event == 0 || buf == 0) return 0;
    if (bufSize < TIMELINE_EVENT_SERIALIZED_SIZE) return 0;

    event->kind = read_i32_le(buf +  0);
    event->fireAtTick = (uint32_t)read_i32_le(buf +  4);
    event->mapIndex = read_i32_le(buf +  8);
    event->mapX = read_i32_le(buf + 12);
    event->mapY = read_i32_le(buf + 16);
    event->cell = read_i32_le(buf + 20);
    event->aux0 = read_i32_le(buf + 24);
    event->aux1 = read_i32_le(buf + 28);
    event->aux2 = read_i32_le(buf + 32);
    event->aux3 = read_i32_le(buf + 36);
    event->aux4 = read_i32_le(buf + 40);
    return 1;
}

int F0727_TIMELINE_QueueSerialize_Compat(
    const struct TimelineQueue_Compat* queue,
    unsigned char* outBuf,
    int outBufSize)
{
    int i;
    if (queue == 0 || outBuf == 0) return 0;
    if (!timeline_queue_has_valid_count(queue)) return 0;
    if (F0720c_TIMELINE_GetCapacity_Compat(queue) !=
            TIMELINE_QUEUE_CAPACITY ||
        queue->count > TIMELINE_QUEUE_CAPACITY) return 0;
    if (outBufSize < TIMELINE_QUEUE_SERIALIZED_SIZE) return 0;

    memset(outBuf, 0, TIMELINE_QUEUE_SERIALIZED_SIZE);
    write_i32_le(outBuf + 0, (int)queue->nowTick);
    write_i32_le(outBuf + 4, queue->count);
    for (i = 0; i < TIMELINE_QUEUE_CAPACITY; i++) {
        unsigned char* slot = outBuf + 8 + (i * TIMELINE_EVENT_SERIALIZED_SIZE);
        if (i < queue->count) {
            F0725_TIMELINE_EventSerialize_Compat(&queue->events[i], slot, TIMELINE_EVENT_SERIALIZED_SIZE);
        }
    }
    return 1;
}

int F0728_TIMELINE_QueueDeserialize_Compat(
    struct TimelineQueue_Compat* queue,
    const unsigned char* buf,
    int bufSize)
{
    int i;
    if (queue == 0 || buf == 0) return 0;
    if (bufSize < TIMELINE_QUEUE_SERIALIZED_SIZE) return 0;

    memset(queue, 0, sizeof(*queue));
    queue->nowTick = (uint32_t)read_i32_le(buf + 0);
    queue->count = read_i32_le(buf + 4);
    if (queue->count < 0 || queue->count > TIMELINE_QUEUE_CAPACITY) return 0;
    queue->capacity = TIMELINE_QUEUE_CAPACITY;
    if (!timeline_queue_has_valid_count(queue)) return 0;
    for (i = 0; i < queue->count; i++) {
        const unsigned char* slot = buf + 8 + (i * TIMELINE_EVENT_SERIALIZED_SIZE);
        F0726_TIMELINE_EventDeserialize_Compat(&queue->events[i], slot, TIMELINE_EVENT_SERIALIZED_SIZE);
    }
    return 1;
}
