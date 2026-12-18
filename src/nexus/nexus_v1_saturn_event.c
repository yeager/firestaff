#include "nexus_v1_saturn_event.h"

static int queue_valid(const Nexus_V1_SaturnEventQueue *queue) {
    return queue && queue->read_cursor < NEXUS_V1_SATURN_EVENT_CAPACITY &&
           queue->count <= NEXUS_V1_SATURN_EVENT_CAPACITY;
}

int nexus_v1_saturn_event_push(Nexus_V1_SaturnEventQueue *queue,
                               Nexus_V1_SaturnEvent event) {
    uint32_t index;
    if (!queue_valid(queue)) return -1;
    if (queue->count == NEXUS_V1_SATURN_EVENT_CAPACITY) return 0;
    index = (queue->read_cursor + queue->count) %
            NEXUS_V1_SATURN_EVENT_CAPACITY;
    ++queue->count;
    queue->records[index] = event;
    return 1;
}

int nexus_v1_saturn_event_pop(Nexus_V1_SaturnEventQueue *queue,
                              Nexus_V1_SaturnEvent *output) {
    if (!queue_valid(queue)) return -1;
    if (!queue->count) return 0;
    if (output) *output = queue->records[queue->read_cursor];
    --queue->count;
    queue->read_cursor = (queue->read_cursor + 1) %
                         NEXUS_V1_SATURN_EVENT_CAPACITY;
    return 1;
}
