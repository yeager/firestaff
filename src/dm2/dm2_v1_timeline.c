#include "dm2_v1_timeline.h"

#include <string.h>

static uint32_t timer_ticks(const DM2_V1_SourceTimer *timer)
{
    return timer->ticks_and_map & DM2_V1_SOURCE_TIMER_TICK_MASK;
}

static int source_slot_live(const DM2_V1_SourceTimerQueue *queue,
                            uint16_t source_index)
{
    size_t i;
    for (i = 0U; i < queue->count; ++i)
        if (queue->source_indices[i] == source_index) return 1;
    return 0;
}

static void source_slot_remove_free(DM2_V1_SourceTimerQueue *queue,
                                    uint16_t source_index)
{
    size_t i;
    for (i = 0U; i < queue->freed_source_slot_count; ++i) {
        if (queue->freed_source_slots[i] != source_index) continue;
        if (i + 1U < queue->freed_source_slot_count)
            memmove(&queue->freed_source_slots[i],
                    &queue->freed_source_slots[i + 1U],
                    (queue->freed_source_slot_count - i - 1U) *
                        sizeof(queue->freed_source_slots[0]));
        --queue->freed_source_slot_count;
        return;
    }
}

static void source_slot_record_free(DM2_V1_SourceTimerQueue *queue,
                                    uint16_t source_index)
{
    size_t i;
    if (source_index >= DM2_V1_SOURCE_TIMER_MAX ||
        queue->freed_source_slot_count >= DM2_V1_SOURCE_TIMER_MAX ||
        source_slot_live(queue, source_index)) return;
    for (i = 0U; i < queue->freed_source_slot_count; ++i)
        if (queue->freed_source_slots[i] == source_index) return;
    queue->freed_source_slots[queue->freed_source_slot_count++] = source_index;
}

/* The slot DM2_QUEUE_TIMER takes: the one that was freed last, else the
 * first that is free. */
static uint16_t source_slot_next(const DM2_V1_SourceTimerQueue *queue)
{
    size_t i;
    for (i = queue->freed_source_slot_count; i > 0U; --i)
        if (!source_slot_live(queue, queue->freed_source_slots[i - 1U]))
            return queue->freed_source_slots[i - 1U];
    for (i = 0U; i < DM2_V1_SOURCE_TIMER_MAX; ++i)
        if (!source_slot_live(queue, (uint16_t)i)) return (uint16_t)i;
    return UINT16_MAX;
}

void dm2_v1_source_timer_queue_init(DM2_V1_SourceTimerQueue *queue)
{
    if (queue != NULL) {
        memset(queue, 0, sizeof(*queue));
    }
}

int dm2_v1_source_timer_compare(const DM2_V1_SourceTimer *left,
                                uint16_t left_source_index,
                                const DM2_V1_SourceTimer *right,
                                uint16_t right_source_index)
{
    uint32_t left_ticks;
    uint32_t right_ticks;

    if (left == NULL || right == NULL) {
        return 0;
    }
    left_ticks = timer_ticks(left);
    right_ticks = timer_ticks(right);
    if (left_ticks != right_ticks) {
        return left_ticks < right_ticks ? -1 : 1;
    }
    if (left->type != right->type) {
        return left->type > right->type ? -1 : 1;
    }
    if (left->actor != right->actor) {
        return left->actor > right->actor ? -1 : 1;
    }
    if (left_source_index != right_source_index) {
        return left_source_index < right_source_index ? -1 : 1;
    }
    return 0;
}

DM2_V1_SourceTimerResult dm2_v1_source_timer_enqueue(
    DM2_V1_SourceTimerQueue *queue,
    const DM2_V1_SourceTimer *timer,
    uint16_t source_index)
{
    DM2_V1_SourceTimerResult result = DM2_V1_SOURCE_TIMER_DISPATCH_REJECTED;

    (void)dm2_v1_source_timer_enqueue_ticketed(queue, timer, source_index,
                                               &result);
    return result;
}

uint32_t dm2_v1_source_timer_enqueue_ticketed(
    DM2_V1_SourceTimerQueue *queue,
    const DM2_V1_SourceTimer *timer,
    uint16_t source_index,
    DM2_V1_SourceTimerResult *out_result)
{
    size_t position;
    uint32_t ticket;
    size_t i;

    if (out_result != NULL) {
        *out_result = DM2_V1_SOURCE_TIMER_DISPATCH_REJECTED;
    }
    if (queue == NULL || timer == NULL || timer->type == 0U) {
        return 0U;
    }
    if (queue->count == DM2_V1_SOURCE_TIMER_MAX) {
        if (out_result != NULL) {
            *out_result = DM2_V1_SOURCE_TIMER_FULL;
        }
        return 0U;
    }
    /* A timer that is queued again keeps its slot unless another one took it
     * in the meantime. Timers of a tick with the same type and actor run in
     * slot order, so no two may share one (c_timer.cpp DM2_cmp_timers). */
    if (source_index == DM2_V1_SOURCE_TIMER_ANY_SLOT ||
        source_slot_live(queue, source_index))
        source_index = source_slot_next(queue);
    /* Creature slots hold the ticket in 16 bits, where the source holds the
     * timer's array index (c_1c9a.cpp:5724-5728) and 0 and 0xffff mean no
     * timer. So the numbers start over, past those that are still in use. */
    do {
        ticket = queue->next_ticket >= 0xfffeU ? 1U : queue->next_ticket + 1U;
        queue->next_ticket = ticket;
        for (i = 0U; i < queue->count && queue->tickets[i] != ticket; ++i) {}
    } while (i < queue->count);
    position = queue->count;
    while (position > 0U &&
           dm2_v1_source_timer_compare(timer, source_index,
                                       &queue->timers[position - 1U],
                                       queue->source_indices[position - 1U]) < 0) {
        queue->timers[position] = queue->timers[position - 1U];
        queue->source_indices[position] = queue->source_indices[position - 1U];
        queue->tickets[position] = queue->tickets[position - 1U];
        --position;
    }
    queue->timers[position] = *timer;
    queue->source_indices[position] = source_index;
    queue->tickets[position] = ticket;
    ++queue->count;
    source_slot_remove_free(queue, source_index);
    if (out_result != NULL) {
        *out_result = DM2_V1_SOURCE_TIMER_OK;
    }
    return ticket;
}

DM2_V1_SourceTimerResult dm2_v1_source_timer_enqueue_allocated(
    DM2_V1_SourceTimerQueue *queue,
    const DM2_V1_SourceTimer *timer,
    uint16_t *out_source_index,
    uint32_t *out_ticket)
{
    uint16_t source_index;
    uint32_t ticket;
    DM2_V1_SourceTimerResult result;

    if (out_source_index) *out_source_index = UINT16_MAX;
    if (out_ticket) *out_ticket = 0U;
    if (!queue || !timer || timer->type == 0U)
        return DM2_V1_SOURCE_TIMER_DISPATCH_REJECTED;
    if (queue->count >= DM2_V1_SOURCE_TIMER_MAX)
        return DM2_V1_SOURCE_TIMER_FULL;

    source_index = source_slot_next(queue);
    if (source_index == UINT16_MAX)
        return DM2_V1_SOURCE_TIMER_FULL;
    ticket = dm2_v1_source_timer_enqueue_ticketed(
        queue, timer, source_index, &result);
    if (result != DM2_V1_SOURCE_TIMER_OK) return result;
    if (out_source_index) *out_source_index = source_index;
    if (out_ticket) *out_ticket = ticket;
    return DM2_V1_SOURCE_TIMER_OK;
}

int dm2_v1_source_timer_cancel(
    DM2_V1_SourceTimerQueue *queue,
    uint32_t ticket)
{
    size_t i;
    uint16_t freed_source_index;

    if (queue == NULL || ticket == 0U) {
        return 0;
    }
    for (i = 0U; i < queue->count; i++) {
        if (queue->tickets[i] == ticket) {
            freed_source_index = queue->source_indices[i];
            if (i + 1U < queue->count) {
                memmove(&queue->timers[i], &queue->timers[i + 1U],
                        (queue->count - 1U - i) * sizeof(queue->timers[0]));
                memmove(&queue->source_indices[i],
                        &queue->source_indices[i + 1U],
                        (queue->count - 1U - i) *
                            sizeof(queue->source_indices[0]));
                memmove(&queue->tickets[i], &queue->tickets[i + 1U],
                        (queue->count - 1U - i) *
                            sizeof(queue->tickets[0]));
            }
            --queue->count;
            source_slot_record_free(queue, freed_source_index);
            return 1;
        }
    }
    return 0;
}

int dm2_v1_source_timer_cancel_source_index(
    DM2_V1_SourceTimerQueue *queue,
    uint16_t source_index)
{
    size_t i;
    size_t match = 0U;
    int found = 0;

    if (queue == NULL)
        return 0;
    for (i = 0U; i < queue->count; ++i) {
        if (queue->source_indices[i] == source_index) {
            match = i;
            if (found)
                return 0; /* fail closed on a non-unique source owner */
            found = 1;
        }
    }
    if (!found)
        return 0;

    if (match + 1U < queue->count) {
        memmove(&queue->timers[match], &queue->timers[match + 1U],
                (queue->count - 1U - match) * sizeof(queue->timers[0]));
        memmove(&queue->source_indices[match],
                &queue->source_indices[match + 1U],
                (queue->count - 1U - match) *
                    sizeof(queue->source_indices[0]));
        memmove(&queue->tickets[match], &queue->tickets[match + 1U],
                (queue->count - 1U - match) * sizeof(queue->tickets[0]));
    }
    --queue->count;
    source_slot_record_free(queue, source_index);
    return 1;
}

int dm2_v1_source_timer_peek_ticket(
    const DM2_V1_SourceTimerQueue *queue,
    uint32_t ticket,
    DM2_V1_SourceTimer *out_timer)
{
    size_t i;

    if (queue == NULL || out_timer == NULL || ticket == 0U) {
        return 0;
    }
    for (i = 0U; i < queue->count; i++) {
        if (queue->tickets[i] == ticket) {
            *out_timer = queue->timers[i];
            return 1;
        }
    }
    return 0;
}

int dm2_v1_source_timer_update_payload(DM2_V1_SourceTimerQueue *queue,
                                       uint32_t ticket,
                                       int x, int y, int map)
{
    size_t i;

    if (queue == NULL || ticket == 0U) {
        return 0;
    }
    for (i = 0U; i < queue->count; i++) {
        if (queue->tickets[i] == ticket) {
            /* c_timer.h:82 setxyA + c_timer.h:66 setmticks(map,
             * getticks()): valueA lo/hi bytes = x/y, high byte = map,
             * low 24 tick bits preserved. */
            queue->timers[i].value_a =
                (int16_t)((x & 0xff) | ((y & 0xff) << 8));
            queue->timers[i].ticks_and_map =
                ((uint32_t)(map & 0xff) << 24) |
                (queue->timers[i].ticks_and_map &
                 DM2_V1_SOURCE_TIMER_TICK_MASK);
            return 1;
        }
    }
    return 0;
}

int dm2_v1_source_timer_update_due_tick(DM2_V1_SourceTimerQueue *queue,
                                        uint32_t ticket, int map,
                                        uint32_t tick)
{
    DM2_V1_SourceTimer timer;
    uint16_t source_index;
    size_t i, position;

    if (!queue || queue->count > DM2_V1_SOURCE_TIMER_MAX ||
        ticket == 0U || map < 0 || map > 0xff ||
        tick > DM2_V1_SOURCE_TIMER_TICK_MASK)
        return 0;
    for (i = 0U; i < queue->count; ++i)
        if (queue->tickets[i] == ticket) break;
    if (i == queue->count) return 0;

    timer = queue->timers[i];
    source_index = queue->source_indices[i];
    timer.ticks_and_map = ((uint32_t)map << 24) | tick;
    /* DM2_timer_3a15_05f7 re-heaps the changed source slot. Keep its
     * identity and reinsert under the same comparison key used by enqueue. */
    if (i + 1U < queue->count) {
        memmove(&queue->timers[i], &queue->timers[i + 1U],
                (queue->count - i - 1U) * sizeof(queue->timers[0]));
        memmove(&queue->source_indices[i], &queue->source_indices[i + 1U],
                (queue->count - i - 1U) * sizeof(queue->source_indices[0]));
        memmove(&queue->tickets[i], &queue->tickets[i + 1U],
                (queue->count - i - 1U) * sizeof(queue->tickets[0]));
    }
    --queue->count;
    position = queue->count;
    while (position > 0U &&
           dm2_v1_source_timer_compare(&timer, source_index,
               &queue->timers[position - 1U],
               queue->source_indices[position - 1U]) < 0) {
        queue->timers[position] = queue->timers[position - 1U];
        queue->source_indices[position] = queue->source_indices[position - 1U];
        queue->tickets[position] = queue->tickets[position - 1U];
        --position;
    }
    queue->timers[position] = timer;
    queue->source_indices[position] = source_index;
    queue->tickets[position] = ticket;
    ++queue->count;
    return 1;
}

static int dm2_v1_source_timer_destination_valid(
    int x, int y, int map, int direction)
{
    return x >= 0 && x < 32 && y >= 0 && y < 32 &&
           map >= 0 && map < 256 && direction >= 0 && direction < 4;
}

static void dm2_v1_source_timer_set_map(
    DM2_V1_SourceTimer *timer, int map)
{
    timer->ticks_and_map = ((uint32_t)map << 24) |
        (timer->ticks_and_map & DM2_V1_SOURCE_TIMER_TICK_MASK);
}

int dm2_v1_source_timer_update_missile_destination(
    DM2_V1_SourceTimerQueue *queue, uint16_t source_index,
    uint16_t missile_record, int x, int y, int map,
    int timer_direction, int record_direction)
{
    size_t match = 0u;
    size_t i;
    if (!queue || queue->count > DM2_V1_SOURCE_TIMER_MAX ||
        !dm2_v1_source_timer_destination_valid(
            x, y, map, timer_direction) ||
        record_direction < 0 || record_direction > 3)
        return 0;

    for (i = 0u; i < queue->count; ++i) {
        const DM2_V1_SourceTimer *timer = &queue->timers[i];
        if (queue->source_indices[i] != source_index ||
            (timer->type != 0x1du && timer->type != 0x1eu) ||
            (((uint16_t)timer->value_a & 0x3fffu) !=
             (missile_record & 0x3fffu)))
            continue;
        if (match != 0u) return 0;
        match = i + 1u;
    }
    if (match == 0u) return 0;
    {
        DM2_V1_SourceTimer *timer = &queue->timers[match - 1u];
        uint16_t action = (uint16_t)timer->value_b;
        uint16_t record = (uint16_t)(missile_record & 0x3fffu);
        action = (uint16_t)((action & 0xf000u) |
            (uint16_t)x | ((uint16_t)y << 5) |
            ((uint16_t)timer_direction << 10));
        timer->value_a = (int16_t)(record |
            ((uint16_t)record_direction << 14));
        timer->value_b = (int16_t)action;
        dm2_v1_source_timer_set_map(timer, map);
    }
    return 1;
}

int dm2_v1_source_timer_update_cloud_destinations(
    DM2_V1_SourceTimerQueue *queue, uint16_t cloud_record,
    int x, int y, int map, int record_direction)
{
    int updated = 0;
    size_t i;
    if (!queue || queue->count > DM2_V1_SOURCE_TIMER_MAX ||
        !dm2_v1_source_timer_destination_valid(x, y, map, 0) ||
        record_direction < 0 || record_direction > 3)
        return 0;

    for (i = 0u; i < queue->count; ++i) {
        DM2_V1_SourceTimer *timer = &queue->timers[i];
        if (timer->type != 0x19u ||
            (uint16_t)timer->value_b != cloud_record)
            continue;
        timer->value_a = (int16_t)((uint16_t)x | ((uint16_t)y << 8));
        timer->value_b = (int16_t)((cloud_record & 0x3fffu) |
            ((uint16_t)record_direction << 14));
        dm2_v1_source_timer_set_map(timer, map);
        ++updated;
    }
    return updated;
}

bool dm2_v1_source_timer_is_due(const DM2_V1_SourceTimerQueue *queue,
                                uint32_t game_tick)
{
    return queue != NULL && queue->count != 0U &&
           timer_ticks(&queue->timers[0]) <=
               (game_tick & DM2_V1_SOURCE_TIMER_TICK_MASK);
}

DM2_V1_SourceTimerResult dm2_v1_source_timer_pop_due(
    DM2_V1_SourceTimerQueue *queue,
    uint32_t game_tick,
    DM2_V1_SourceTimer *out_timer,
    uint16_t *out_source_index)
{
    uint16_t freed_source_index;
    if (queue == NULL || queue->count == 0U) {
        return DM2_V1_SOURCE_TIMER_EMPTY;
    }
    if (!dm2_v1_source_timer_is_due(queue, game_tick)) {
        return DM2_V1_SOURCE_TIMER_NOT_DUE;
    }
    if (out_timer != NULL) {
        *out_timer = queue->timers[0];
    }
    freed_source_index = queue->source_indices[0];
    if (out_source_index != NULL) {
        *out_source_index = queue->source_indices[0];
    }
    if (queue->count > 1U) {
        memmove(&queue->timers[0], &queue->timers[1],
                (queue->count - 1U) * sizeof(queue->timers[0]));
        memmove(&queue->source_indices[0], &queue->source_indices[1],
                (queue->count - 1U) * sizeof(queue->source_indices[0]));
        memmove(&queue->tickets[0], &queue->tickets[1],
                (queue->count - 1U) * sizeof(queue->tickets[0]));
    }
    --queue->count;
    source_slot_record_free(queue, freed_source_index);
    return DM2_V1_SOURCE_TIMER_OK;
}

DM2_V1_SourceTimerResult dm2_v1_source_timer_dispatch_due(
    DM2_V1_SourceTimerQueue *queue,
    uint32_t game_tick,
    DM2_V1_SourceTimerDispatch dispatch,
    void *context,
    size_t *out_dispatched_count)
{
    size_t dispatched = 0U;

    if (out_dispatched_count != NULL) {
        *out_dispatched_count = 0U;
    }
    if (dispatch == NULL) {
        return DM2_V1_SOURCE_TIMER_DISPATCH_UNAVAILABLE;
    }
    while (dm2_v1_source_timer_is_due(queue, game_tick)) {
        DM2_V1_SourceTimer timer;
        uint16_t source_index;

        (void)dm2_v1_source_timer_pop_due(queue, game_tick, &timer,
                                           &source_index);
        if (!dispatch(context, &timer, source_index)) {
            if (out_dispatched_count != NULL) {
                *out_dispatched_count = dispatched;
            }
            return DM2_V1_SOURCE_TIMER_DISPATCH_REJECTED;
        }
        ++dispatched;
    }
    if (out_dispatched_count != NULL) {
        *out_dispatched_count = dispatched;
    }
    return DM2_V1_SOURCE_TIMER_OK;
}

const char *dm2_v1_source_timer_source_evidence(void)
{
    return "skproject/SKULLWIN/c_timer.h defines c_tim as 12 bytes: "
           "low 24 bits tick, high byte map, then type, actor, A, B, and "
           "reserved; c_timer.cpp:31-47 DM2_cmp_timers orders tick ascending, "
           "type descending, actor descending, then timer-array address; "
           "c_timer.cpp:261-278 pops the heap head only when due; "
           "c_tim_proc.cpp:3980-4007 dequeues before changing map and "
           "type-specific dispatch.";
}
