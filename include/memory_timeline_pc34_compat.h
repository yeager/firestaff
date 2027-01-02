#ifndef REDMCSB_MEMORY_TIMELINE_PC34_COMPAT_H
#define REDMCSB_MEMORY_TIMELINE_PC34_COMPAT_H

/*
 * Timeline / turn scheduler data layer for ReDMCSB PC 3.4 — Phase 12 of M10.
 *
 * Pure queue primitives only: schedule, peek, pop, tick, serialise.
 * No event effects are executed in this phase.
 *
 * Event families referenced from original TIMELINE.C / DEFS.H include:
 *   - Door animation / destruction / square state updates
 *   - Group / creature movement and reactions
 *   - Projectile movement
 *   - Explosion advance / fluxcage removal
 *   - Party spell/status timers (light, invisibility, shields, poison,
 *     footprints, magic map)
 *   - Delayed sensor / actuator consequences
 */

#include <stdint.h>
#include "dm1_v1_event_timer_pc34_compat.h"

#define TIMELINE_EVENT_INVALID         (-1)
#define TIMELINE_EVENT_CREATURE_TICK    1
#define TIMELINE_EVENT_DOOR_ANIMATE     2
#define TIMELINE_EVENT_PROJECTILE_MOVE  3
#define TIMELINE_EVENT_EXPLOSION_ADVANCE 4
#define TIMELINE_EVENT_SPELL_TICK       5
#define TIMELINE_EVENT_HUNGER_THIRST    6
#define TIMELINE_EVENT_MAGIC_LIGHT_DECAY 7
#define TIMELINE_EVENT_MOVE_TIMER       8
#define TIMELINE_EVENT_SENSOR_DELAYED   9
#define TIMELINE_EVENT_DOOR_DESTRUCTION 10
#define TIMELINE_EVENT_SQUARE_STATE     11
#define TIMELINE_EVENT_GROUP_GENERATOR  12
#define TIMELINE_EVENT_STATUS_TIMEOUT   13
#define TIMELINE_EVENT_REMOVE_FLUXCAGE  14
#define TIMELINE_EVENT_PLAY_SOUND       15
#define TIMELINE_EVENT_WATCHDOG         16
#define TIMELINE_EVENT_MOVE_GROUP_SILENT 17
#define TIMELINE_EVENT_MOVE_GROUP_AUDIBLE 18
#define TIMELINE_EVENT_CREATURE_REACTION 19
#define TIMELINE_EVENT_VI_ALTAR_REBIRTH 20
#define TIMELINE_EVENT_CPSE_CHECK       21
#define TIMELINE_EVENT_ENABLE_CHAMPION_ACTION 22

#define TIMELINE_QUEUE_CAPACITY 256
/* Bounded in-memory ceiling; original PC34 derives G0369_EventMaximumCount
 * per dungeon (LOADSAVE.C:2040-2064) and allocates both arrays at exactly
 * that value (TIMELINE.C:F0233:65-66). The PC34 DM1 EN new-game data derives
 * 467 slots; legacy wire serialization remains fixed at 256 events. */
#define TIMELINE_QUEUE_STORAGE_CAPACITY 512
#define TIMELINE_EVENT_SERIALIZED_SIZE 44
#define TIMELINE_QUEUE_SERIALIZED_SIZE (8 + (TIMELINE_QUEUE_CAPACITY * TIMELINE_EVENT_SERIALIZED_SIZE))

#define TIMELINE_BACKEND_LEGACY_COMPAT 0
#define TIMELINE_BACKEND_PC34_NATIVE 1

struct TimelineEvent_Compat {
    int kind;
    uint32_t fireAtTick;
    int mapIndex;
    int mapX;
    int mapY;
    int cell;
    int aux0;
    int aux1;
    int aux2;
    int aux3;
    int aux4;
};

/* Native priority is stored in aux4's low byte for C29-C41 source events.
 * This marker authenticates that byte for the M11 ordering comparator while
 * preserving TimelineEvent_Compat's 44-byte in-memory and wire layouts. */
#define TIMELINE_AUX4_SOURCE_PRIORITY_VALID 0x400

struct TimelineQueue_Compat {
    uint32_t nowTick;
    int count;
    /* Zero preserves the legacy/default 256-slot interpretation for older
     * zero-initialized fixtures. PC34 new-game callers bind the dynamic
     * source capacity before scheduling. Physical storage remains bounded. */
    int capacity;
    /* Legacy payload records remain in this array. In native mode this same
     * array is the sidecar indexed by physical source EVENT slot. */
    struct TimelineEvent_Compat events[TIMELINE_QUEUE_STORAGE_CAPACITY];
    /* Appended to preserve the offsets of the legacy queue prefix above. */
    int backend;
    struct DM1_EventQueue_V1 nativePool;
};

int F0720_TIMELINE_Init_Compat(
    struct TimelineQueue_Compat* queue,
    uint32_t nowTick);

/* Set/read the effective queue capacity. A zero stored capacity means the
 * legacy 256-slot default; explicit capacities are limited to 1..512. */
int F0720b_TIMELINE_SetCapacity_Compat(
    struct TimelineQueue_Compat* queue,
    int capacity);
int F0720c_TIMELINE_GetCapacity_Compat(
    const struct TimelineQueue_Compat* queue);

int F0721_TIMELINE_Schedule_Compat(
    struct TimelineQueue_Compat* queue,
    const struct TimelineEvent_Compat* event);

int F0722_TIMELINE_Peek_Compat(
    const struct TimelineQueue_Compat* queue,
    struct TimelineEvent_Compat* outEvent);

int F0723_TIMELINE_Pop_Compat(
    struct TimelineQueue_Compat* queue,
    struct TimelineEvent_Compat* outEvent);

int F0724_TIMELINE_Tick_Compat(
    struct TimelineQueue_Compat* queue,
    uint32_t deltaTicks);

int F0725_TIMELINE_EventSerialize_Compat(
    const struct TimelineEvent_Compat* event,
    unsigned char* outBuf,
    int outBufSize);

int F0726_TIMELINE_EventDeserialize_Compat(
    struct TimelineEvent_Compat* event,
    const unsigned char* buf,
    int bufSize);

int F0727_TIMELINE_QueueSerialize_Compat(
    const struct TimelineQueue_Compat* queue,
    unsigned char* outBuf,
    int outBufSize);

int F0728_TIMELINE_QueueDeserialize_Compat(
    struct TimelineQueue_Compat* queue,
    const unsigned char* buf,
    int bufSize);

/* Opt-in PC34 native event-pool/C4 backend. The legacy F0720-F0728 entry
 * points keep their existing backend and 256-event wire contract. Native
 * scheduling requires an explicit source EVENT and a host payload; unknown
 * event-to-payload mappings are not inferred here. */
int F0729_TIMELINE_IsNativePC34_Compat(
    const struct TimelineQueue_Compat* queue);
/* Validate the complete pool/C4/free-chain before inspecting its slots.
 * Unlike a failed lookup, this also distinguishes a valid empty queue. */
int F0729a_TIMELINE_ValidateNativePC34_Compat(
    const struct TimelineQueue_Compat* queue);
int F0730_TIMELINE_InitNativePC34_Compat(
    struct TimelineQueue_Compat* queue,
    uint32_t nowTick,
    int sourceCapacity);
/* The same list with another edition's slot rule. */
int F0730E_TIMELINE_InitNativeWithPolicy_Compat(
    struct TimelineQueue_Compat* queue,
    uint32_t nowTick,
    int sourceCapacity,
    enum DM1_EventOrderPolicy_V1 policy);
/* Gives the event list the order of Theron's Quest, once. */
int F0730F_TIMELINE_UseTheronOrder_Compat(struct TimelineQueue_Compat* queue);
int F0731_TIMELINE_NativeSlotLookup_Compat(
    const struct TimelineQueue_Compat* queue,
    int physicalSlot,
    struct DM1_Event_V1* outSourceEvent,
    struct TimelineEvent_Compat* outPayload);
/* firstPhysicalSlot is inclusive; outPhysicalSlot receives the next occupied
 * slot in source pool order. */
int F0732_TIMELINE_NativeNextSlot_Compat(
    const struct TimelineQueue_Compat* queue,
    int firstPhysicalSlot,
    int* outPhysicalSlot,
    struct DM1_Event_V1* outSourceEvent,
    struct TimelineEvent_Compat* outPayload);
/* F0238 is evaluated transactionally on a copy. Authenticated C01/C02/C05-C10
 * collisions update or retire the matching source-slot sidecars under their
 * event-specific mapping rules; unsupported or mismatched mappings fail
 * without publishing the pool, heap, or sidecar changes. */
int F0733_TIMELINE_NativeSchedule_Compat(
    struct TimelineQueue_Compat* queue,
    const struct DM1_Event_V1* sourceEvent,
    const struct TimelineEvent_Compat* payload,
    int* outPhysicalSlot);
/* Removal outputs are optional for cancellation callers that only need the
 * F0237 side effect. */
int F0734_TIMELINE_NativeRemove_Compat(
    struct TimelineQueue_Compat* queue,
    int physicalSlot,
    struct DM1_Event_V1* outSourceEvent,
    struct TimelineEvent_Compat* outPayload);
int F0735_TIMELINE_NativePeek_Compat(
    const struct TimelineQueue_Compat* queue,
    int* outPhysicalSlot,
    struct DM1_Event_V1* outSourceEvent,
    struct TimelineEvent_Compat* outPayload);
/* Pop captures the C4 root slot before F0239 retires it, so callers may keep
 * the in-flight source event/slot for dispatch validation and rescheduling. */
int F0736_TIMELINE_NativePop_Compat(
    struct TimelineQueue_Compat* queue,
    int* outPhysicalSlot,
    struct DM1_Event_V1* outSourceEvent,
    struct TimelineEvent_Compat* outPayload);
/* Update raw source event and sidecar together; F0236 runs only when the
 * source caller explicitly requests repairPlacement. */
int F0737_TIMELINE_NativeUpdateSlot_Compat(
    struct TimelineQueue_Compat* queue,
    int physicalSlot,
    const struct DM1_Event_V1* sourceEvent,
    const struct TimelineEvent_Compat* payload,
    int repairPlacement);
int F0738_TIMELINE_NativeRepairPlacement_Compat(
    struct TimelineQueue_Compat* queue,
    int physicalSlot);
/* F0181 scans the physical EVENT pool in ascending slot order; this wrapper
 * applies that source cleanup and retires matching sidecar entries atomically. */
int F0739_TIMELINE_NativeDeleteGroupEventsF0181_Compat(
    struct TimelineQueue_Compat* queue,
    int currentMapIndex,
    int mapX,
    int mapY);

#endif
