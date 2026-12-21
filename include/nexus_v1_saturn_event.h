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

typedef enum {
    NEXUS_V1_MAGIC_DISPATCH_INVALID = -1,
    NEXUS_V1_MAGIC_DISPATCH_IGNORE = 0,
    NEXUS_V1_MAGIC_DISPATCH_ENTER = 1,
    NEXUS_V1_MAGIC_DISPATCH_EXIT = 2
} Nexus_V1_MagicDispatch;

/* Resolve the EV_GO_SPELL case using the retail enable word and active
 * value. Execute the requested handler before setting or clearing bit 7
 * in the caller's context flags. Other events are ignored here. */
Nexus_V1_MagicDispatch nexus_v1_saturn_magic_dispatch(
    const Nexus_V1_SaturnEvent *event, uint16_t enable_word, uint32_t active);

/* Projection of the five observed window globals. Addresses are Saturn
 * addresses. The caller supplies the object returned by the entry routine
 * and the exit auxiliary flag. Other handler calls and writes are separate. */
typedef struct {
    uint32_t mode;
    uint32_t flags;
    uint32_t saved_mode;
    uint32_t object_address;
    uint32_t active;
} Nexus_V1_MagicWindowState;

/* Apply the observed global writes for EV_GO_SPELL. Return 1 when applied,
 * 0 for an ignored event, and -1 for invalid arguments. */
int nexus_v1_saturn_magic_window_apply(
    Nexus_V1_MagicWindowState *state, const Nexus_V1_SaturnEvent *event,
    uint16_t enable_word, uint32_t entry_object, uint32_t exit_auxiliary);

/* Apply the same writes to a verified Saturn high-WRAM image. The caller
 * supplies the object returned by the entry handler. Context flag updates
 * remain caller-owned. Invalid or ignored events leave memory unchanged. */
int nexus_v1_saturn_magic_window_apply_ram(uint8_t *high, size_t size, int verified,
    const Nexus_V1_SaturnEvent *event, uint32_t entry_object);

/* Apply the dispatcher case, its context flag byte at R8 + 3, and the two
 * observed entry-object stores. context_address is the verified Saturn
 * address of R8. Object allocation and other handler calls remain caller-owned.
 * Invalid or ignored events leave memory unchanged. */
int nexus_v1_saturn_magic_dispatch_ram(uint8_t *high, size_t size, int verified,
    const Nexus_V1_SaturnEvent *event, uint32_t context_address, uint32_t entry_object);

/* Execute the window callback at 0602a0f4. It requests EV_GO_SPELL with
 * arguments 1 and 0 and returns 1. queued reports whether the queue accepted
 * the request. Invalid arguments return -1 without changes. */
int nexus_v1_saturn_magic_window_callback(Nexus_V1_SaturnEventQueue *queue, int *queued);

/* Resolve the relative case target in the early retail dispatcher.
 * The caller must authenticate DM.BIN before use. The result is a file
 * offset, and does not establish the behavior of the target routine.
 * Return 1 on success and 0 for an invalid image, ID or output pointer. */
int nexus_v1_saturn_event_route(const uint8_t *dm_bin, size_t size,
                                int32_t event_id, uint32_t *target_offset);

#endif
