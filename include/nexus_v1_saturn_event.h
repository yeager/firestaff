#ifndef NEXUS_V1_SATURN_EVENT_H
#define NEXUS_V1_SATURN_EVENT_H

#include <stdint.h>
#include <stddef.h>

#define NEXUS_V1_SATURN_EVENT_CAPACITY 8

/* The retail queue stores three 32-bit words per record. Event dispatch
 * remains separate from this storage and ordering behavior. */
typedef struct {
    int32_t id;
    int32_t argument1;
    int32_t argument2;
} Nexus_V1_SaturnEvent;

typedef struct {
    Nexus_V1_SaturnEvent records[NEXUS_V1_SATURN_EVENT_CAPACITY];
    uint32_t read_cursor;
    uint32_t count;
} Nexus_V1_SaturnEventQueue;

/* Zero initialization establishes an empty queue. Return 1 on success,
 * 0 for full or empty, and -1 for an invalid queue. A null output discards
 * the next record. Output must not overlap the queue. */
int nexus_v1_saturn_event_push(Nexus_V1_SaturnEventQueue *queue,
                               Nexus_V1_SaturnEvent event);
int nexus_v1_saturn_event_pop(Nexus_V1_SaturnEventQueue *queue,
                              Nexus_V1_SaturnEvent *output);

/* Queue the observed gameplay EV_GO_SPELL on a Saturn Y press edge.
 * Pad words are active low. The caller admits the gameplay context.
 * Return values follow nexus_v1_saturn_event_push. */
int nexus_v1_saturn_magic_open(Nexus_V1_SaturnEventQueue *queue,
                                uint16_t previous_pad, uint16_t current_pad);

/* Resolve the relative case target in the early retail dispatcher.
 * The caller must authenticate DM.BIN before use. The result is a file
 * offset, and does not establish the behavior of the target routine.
 * Return 1 on success and 0 for an invalid image, ID or output pointer. */
int nexus_v1_saturn_event_route(const uint8_t *dm_bin, size_t size,
                                int32_t event_id, uint32_t *target_offset);

#endif
