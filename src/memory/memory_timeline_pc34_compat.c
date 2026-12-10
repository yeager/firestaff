/*
 * Timeline / turn scheduler data layer for ReDMCSB PC 3.4 — Phase 12 of M10.
 */

#include <string.h>
#include "dm1_v1_event_timer_pc34_compat.h"
#include "memory_timeline_pc34_compat.h"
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
    if (!queue) return 0;
    capacity = queue->capacity == 0
        ? TIMELINE_QUEUE_CAPACITY : queue->capacity;
    return capacity >= 1 && capacity <= TIMELINE_QUEUE_STORAGE_CAPACITY &&
           queue->count >= 0 && queue->count <= capacity;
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
    return 1;
}

int F0720b_TIMELINE_SetCapacity_Compat(
    struct TimelineQueue_Compat* queue,
    int capacity)
{
    if (!queue || capacity < 1 ||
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
    capacity = queue->capacity == 0
        ? TIMELINE_QUEUE_CAPACITY : queue->capacity;
    if (capacity < 1 || capacity > TIMELINE_QUEUE_STORAGE_CAPACITY ||
        queue->count < 0 || queue->count > capacity) return 0;
    return capacity;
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
