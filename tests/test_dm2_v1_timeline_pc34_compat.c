#include "dm2_v1_timeline.h"

#include <assert.h>
#include <string.h>

#if !defined(__STDC_VERSION__) || __STDC_VERSION__ < 201112L
#error "This test requires C11 or later."
#endif

typedef struct {
    unsigned int call_count;
    uint8_t types[DM2_V1_SOURCE_TIMER_MAX];
    uint16_t source_indices[DM2_V1_SOURCE_TIMER_MAX];
    int reject_type;
} dispatch_capture;

static DM2_V1_SourceTimer make_timer(uint32_t tick, uint8_t type,
                                     uint8_t actor)
{
    DM2_V1_SourceTimer timer = { 0U, type, actor, 0, 0, 0 };

    timer.ticks_and_map = tick & DM2_V1_SOURCE_TIMER_TICK_MASK;
    return timer;
}

static __attribute__((unused)) DM2_V1_SourceTimerResult enqueue_timer(DM2_V1_SourceTimerQueue *queue,
                                               uint32_t tick, uint8_t type,
                                               uint8_t actor,
                                               uint16_t source_index)
{
    DM2_V1_SourceTimer timer = make_timer(tick, type, actor);

    return dm2_v1_source_timer_enqueue(queue, &timer, source_index);
}

static __attribute__((unused)) bool capture_dispatch(void *context, const DM2_V1_SourceTimer *timer,
                             uint16_t source_index)
{
    dispatch_capture *capture = context;

    capture->types[capture->call_count] = timer->type;
    capture->source_indices[capture->call_count] = source_index;
    ++capture->call_count;
    return capture->reject_type != (int)timer->type;
}

static void check_source_slot_allocation(void)
{
    DM2_V1_SourceTimerQueue queue;
    DM2_V1_SourceTimer timer = make_timer(8U, 0x0cU, 0U);
    uint16_t slot = UINT16_MAX;
    uint32_t first_ticket = 0U, second_ticket = 0U;
    uint32_t ticket = 0U;
    unsigned int i;

    /* REARRANGE_TIMERLIST chains unused save slots in ascending order. */
    dm2_v1_source_timer_queue_init(&queue);
    assert(dm2_v1_source_timer_enqueue(&queue, &timer, 0U) ==
           DM2_V1_SOURCE_TIMER_OK);
    assert(dm2_v1_source_timer_enqueue(&queue, &timer, 2U) ==
           DM2_V1_SOURCE_TIMER_OK);
    assert(dm2_v1_source_timer_enqueue_allocated(
               &queue, &timer, &slot, &first_ticket) ==
           DM2_V1_SOURCE_TIMER_OK && slot == 1U && first_ticket != 0U);
    assert(dm2_v1_source_timer_enqueue_allocated(
               &queue, &timer, &slot, &second_ticket) ==
           DM2_V1_SOURCE_TIMER_OK && slot == 3U &&
           second_ticket != first_ticket);

    /* DELETE_TIMER puts each released slot at the head of the free chain. */
    assert(dm2_v1_source_timer_cancel(&queue, first_ticket));
    assert(dm2_v1_source_timer_cancel(&queue, second_ticket));
    assert(dm2_v1_source_timer_enqueue_allocated(
               &queue, &timer, &slot, &ticket) ==
           DM2_V1_SOURCE_TIMER_OK && slot == 3U);
    assert(dm2_v1_source_timer_enqueue_allocated(
               &queue, &timer, &slot, &ticket) ==
           DM2_V1_SOURCE_TIMER_OK && slot == 1U);

    /* A caller-supplied import may have duplicate indices. The allocator
     * must wait until the last owner releases such a slot. */
    dm2_v1_source_timer_queue_init(&queue);
    for (i = 0U; i < 10U; ++i)
        assert(dm2_v1_source_timer_enqueue(&queue, &timer, (uint16_t)i) ==
               DM2_V1_SOURCE_TIMER_OK);
    ticket = dm2_v1_source_timer_enqueue_ticketed(
        &queue, &timer, 9U, NULL);
    assert(ticket != 0U);
    assert(dm2_v1_source_timer_cancel(&queue, ticket));
    assert(dm2_v1_source_timer_enqueue_allocated(
               &queue, &timer, &slot, &ticket) ==
           DM2_V1_SOURCE_TIMER_OK && slot == 10U);
    assert(dm2_v1_source_timer_cancel_source_index(&queue, 9U));
    assert(dm2_v1_source_timer_enqueue_allocated(
               &queue, &timer, &slot, &ticket) ==
           DM2_V1_SOURCE_TIMER_OK && slot == 9U);

    /* A due timer releases its source slot; an explicit owner reclaiming
     * that slot removes it from the allocator's free chain. */
    dm2_v1_source_timer_queue_init(&queue);
    assert(dm2_v1_source_timer_enqueue(&queue, &timer, 4U) ==
           DM2_V1_SOURCE_TIMER_OK);
    assert(dm2_v1_source_timer_pop_due(&queue, 8U, NULL, &slot) ==
           DM2_V1_SOURCE_TIMER_OK && slot == 4U);
    assert(dm2_v1_source_timer_enqueue(&queue, &timer, 4U) ==
           DM2_V1_SOURCE_TIMER_OK);
    assert(dm2_v1_source_timer_enqueue_allocated(
               &queue, &timer, &slot, &ticket) ==
           DM2_V1_SOURCE_TIMER_OK && slot == 0U);
}

int main(void)
{
    DM2_V1_SourceTimerQueue queue;
    DM2_V1_SourceTimer timer;
    (void)timer;
    uint16_t source_index = 0U;
    (void)source_index;
    dispatch_capture capture = { 0U, { 0U }, { 0U }, -1 };
    size_t dispatched = 0U;
    (void)dispatched;

    assert(sizeof(DM2_V1_SourceTimer) == DM2_V1_SOURCE_TIMER_SIZE);
    dm2_v1_source_timer_queue_init(&queue);
    assert(enqueue_timer(&queue, 4U, 1U, 1U, 9U) ==
           DM2_V1_SOURCE_TIMER_OK);
    assert(enqueue_timer(&queue, 3U, 1U, 1U, 5U) ==
           DM2_V1_SOURCE_TIMER_OK);
    assert(enqueue_timer(&queue, 3U, 4U, 1U, 7U) ==
           DM2_V1_SOURCE_TIMER_OK);
    assert(enqueue_timer(&queue, 3U, 4U, 7U, 6U) ==
           DM2_V1_SOURCE_TIMER_OK);
    assert(enqueue_timer(&queue, 3U, 4U, 7U, 2U) ==
           DM2_V1_SOURCE_TIMER_OK);
    assert(!dm2_v1_source_timer_is_due(&queue, 2U));
    assert(dm2_v1_source_timer_pop_due(&queue, 2U, NULL, NULL) ==
           DM2_V1_SOURCE_TIMER_NOT_DUE);

    assert(dm2_v1_source_timer_pop_due(&queue, 3U, &timer, &source_index) ==
           DM2_V1_SOURCE_TIMER_OK);
    assert(timer.type == 4U && timer.actor == 7U && source_index == 2U);
    assert(dm2_v1_source_timer_pop_due(&queue, 3U, &timer, &source_index) ==
           DM2_V1_SOURCE_TIMER_OK);
    assert(timer.type == 4U && timer.actor == 7U && source_index == 6U);
    assert(dm2_v1_source_timer_pop_due(&queue, 3U, &timer, &source_index) ==
           DM2_V1_SOURCE_TIMER_OK);
    assert(timer.type == 4U && timer.actor == 1U && source_index == 7U);
    assert(dm2_v1_source_timer_pop_due(&queue, 3U, &timer, &source_index) ==
           DM2_V1_SOURCE_TIMER_OK);
    assert(timer.type == 1U && timer.actor == 1U && source_index == 5U);
    assert(dm2_v1_source_timer_pop_due(&queue, 3U, NULL, NULL) ==
           DM2_V1_SOURCE_TIMER_NOT_DUE);

    assert(dm2_v1_source_timer_dispatch_due(&queue, 4U, NULL, &capture,
                                             &dispatched) ==
           DM2_V1_SOURCE_TIMER_DISPATCH_UNAVAILABLE);
    assert(queue.count == 1U && dispatched == 0U);
    assert(dm2_v1_source_timer_dispatch_due(&queue, 4U, capture_dispatch,
                                             &capture, &dispatched) ==
           DM2_V1_SOURCE_TIMER_OK);
    assert(dispatched == 1U && capture.call_count == 1U &&
           capture.types[0] == 1U && capture.source_indices[0] == 9U);

    /* DB14 bytes 6-7 refer to the source timerarray slot, not the additive
     * queue ticket.  A slot that is taken is never handed out twice, so each
     * index names one timer. */
    dm2_v1_source_timer_queue_init(&queue);
    assert(enqueue_timer(&queue, 6U, 0x1eU, 0U, 12U) ==
           DM2_V1_SOURCE_TIMER_OK);
    assert(enqueue_timer(&queue, 7U, 0x1dU, 0U, 13U) ==
           DM2_V1_SOURCE_TIMER_OK);
    assert(dm2_v1_source_timer_cancel_source_index(&queue, 12U) == 1);
    assert(queue.count == 1U && queue.source_indices[0] == 13U);
    assert(dm2_v1_source_timer_cancel_source_index(&queue, 12U) == 0);
    assert(enqueue_timer(&queue, 8U, 0x1eU, 0U, 13U) ==
           DM2_V1_SOURCE_TIMER_OK);
    assert(queue.count == 2U && queue.source_indices[1] == 12U);
    assert(dm2_v1_source_timer_cancel_source_index(&queue, 13U) == 1);
    assert(queue.count == 1U && queue.source_indices[0] == 12U);

    /* Creature slots keep tickets in 16 bits: numbers start over before
     * 0xffff and pass by those in use. */
    dm2_v1_source_timer_queue_init(&queue);
    {
        DM2_V1_SourceTimer think = make_timer(9U, 0x21U, 0U);
        assert(dm2_v1_source_timer_enqueue_ticketed(
                   &queue, &think, DM2_V1_SOURCE_TIMER_ANY_SLOT, NULL) == 1U);
        queue.next_ticket = 0xfffdU;
        assert(dm2_v1_source_timer_enqueue_ticketed(
                   &queue, &think, DM2_V1_SOURCE_TIMER_ANY_SLOT, NULL) ==
               0xfffeU);
        assert(dm2_v1_source_timer_enqueue_ticketed(
                   &queue, &think, DM2_V1_SOURCE_TIMER_ANY_SLOT, NULL) == 2U);
        assert(queue.source_indices[0] == 0U && queue.source_indices[1] == 1U &&
               queue.source_indices[2] == 2U);
    }

    /* Refreshing a live hero damage timer preserves its slot identity but
     * changes dispatch order, as sktimer.cpp::DM2_timer_3a15_05f7 does. */
    {
        DM2_V1_SourceTimerResult result = DM2_V1_SOURCE_TIMER_OK;
        DM2_V1_SourceTimer first = make_timer(2U, 0x0cU, 0U);
        DM2_V1_SourceTimer second = make_timer(4U, 0x0cU, 1U);
        DM2_V1_SourceTimer third = make_timer(6U, 0x0cU, 2U);
        uint32_t first_ticket, second_ticket, third_ticket;
        dm2_v1_source_timer_queue_init(&queue);
        first_ticket = dm2_v1_source_timer_enqueue_ticketed(
            &queue, &first, 4U, &result);
        assert(first_ticket != 0U && result == DM2_V1_SOURCE_TIMER_OK);
        second_ticket = dm2_v1_source_timer_enqueue_ticketed(
            &queue, &second, 5U, &result);
        third_ticket = dm2_v1_source_timer_enqueue_ticketed(
            &queue, &third, 6U, &result);
        assert(second_ticket != 0U && third_ticket != 0U);
        assert(dm2_v1_source_timer_update_due_tick(
            &queue, first_ticket, 2, 5U));
        assert(queue.count == 3U && queue.tickets[0] == second_ticket &&
               queue.tickets[1] == first_ticket &&
               queue.tickets[2] == third_ticket &&
               queue.source_indices[1] == 4U &&
               dm2_v1_source_timer_tick(&queue.timers[1]) == 5U &&
               (queue.timers[1].ticks_and_map >> 24) == 2U);
        assert(dm2_v1_source_timer_update_due_tick(
            &queue, first_ticket, 1, 1U));
        assert(queue.tickets[0] == first_ticket &&
               queue.source_indices[0] == 4U &&
               dm2_v1_source_timer_tick(&queue.timers[0]) == 1U);
        assert(!dm2_v1_source_timer_update_due_tick(
            &queue, first_ticket, 256, 2U));
        assert(!dm2_v1_source_timer_update_due_tick(
            &queue, UINT32_MAX, 0, 2U));
        assert(queue.count == 3U && queue.tickets[0] == first_ticket);
        assert(dm2_v1_source_timer_pop_due(&queue, 1U, &timer,
                                           &source_index) ==
               DM2_V1_SOURCE_TIMER_OK);
        assert(timer.type == 0x0cU && source_index == 4U &&
               (timer.ticks_and_map >> 24) == 1U);
    }

    dm2_v1_source_timer_queue_init(&queue);
    capture.reject_type = 2;
    assert(enqueue_timer(&queue, 5U, 2U, 0U, 1U) ==
           DM2_V1_SOURCE_TIMER_OK);
    assert(dm2_v1_source_timer_dispatch_due(&queue, 5U, capture_dispatch,
                                             &capture, &dispatched) ==
           DM2_V1_SOURCE_TIMER_DISPATCH_REJECTED);
    assert(dispatched == 0U && queue.count == 0U);
    assert(enqueue_timer(&queue, 1U, 0U, 0U, 0U) ==
           DM2_V1_SOURCE_TIMER_DISPATCH_REJECTED);
    assert(strstr(dm2_v1_source_timer_source_evidence(),
                  "DM2_cmp_timers") != NULL);
    check_source_slot_allocation();
    return 0;
}
