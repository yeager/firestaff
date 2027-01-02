/*
 * DM1 V1 Event Timer and Scheduler System
 * =========================================
 *
 * Source-locked implementation of the DM1 V1 event queue, matching the
 * original binary min-heap from ReDMCSB TIMELINE.C / DEFS.H / GAMELOOP.C.
 *
 * ReDMCSB source audit (primary references):
 *
 *   DEFS.H:880-920    — EVENT struct (Map_Time, Type+Priority, Location, Cell+Effect)
 *   DEFS.H:922-979    — Event type constants (C00_EVENT_NONE .. C83_EVENT_MAGIC_MAP)
 *   DEFS.H:4266       — UNUSED_EVENT struct
 *   DEFS.H:886        — Type_Priority union for comparison ordering
 *   TIMELINE.C:1-30   — Global variables: G0370_ps_Events, G0371_pui_Timeline,
 *                        G0372_ui_EventCount, G0373_ui_FirstUnusedEventIndex
 *   TIMELINE.C:F0233  — Initialize: allocate events + timeline arrays, zero all types
 *   TIMELINE.C:F0234  — IsEventABeforeEventB: time first, then platform-specific
 *                        Type/Priority/address ordering
 *   TIMELINE.C:F0236  — FixPlacement: binary heap sift-up then sift-down
 *   TIMELINE.C:F0237  — DeleteEvent: mark NONE, decrements count, fixes heap
 *   TIMELINE.C:F0238  — AddEvent: merge door/corridor duplicates, insert into heap
 *   TIMELINE.C:F0239  — ExtractFirstEvent: copy timeline[0] event, delete it
 *   TIMELINE.C:F0240  — IsFirstEventExpired: TIME(events[timeline[0]]) <= GameTime
 *   TIMELINE.C:F0261  — Process: while expired, extract + dispatch by type
 *   GAMELOOP.C:F0002  — GameLoop: calls F0261 each tick, then GameTime++
 *
 * Architecture:
 *   - Binary min-heap in timeline[] (indices into events[])
 *   - Separate events[] array with free-slot tracking
 *   - Event comparison is instance-policy controlled. MEDIA203 strict
 *     ordering remains the backward-compatible default; PC34 MEDIA707 keeps
 *     its non-strict address clause after matching time and type.
 *   - Original DM1 V1 event types preserved as constants
 *   - Merge logic for door/corridor/wall events matching original
 */

#ifndef DM1_V1_EVENT_TIMER_PC34_COMPAT_H
#define DM1_V1_EVENT_TIMER_PC34_COMPAT_H

#include <stdint.h>

/* ================================================================
 *  Event type constants (ReDMCSB DEFS.H:932-979)
 * ================================================================ */

#define DM1_EVENT_NONE                              0
#define DM1_EVENT_DOOR_ANIMATION                    1
#define DM1_EVENT_DOOR_DESTRUCTION                  2
#define DM1_EVENT_CORRIDOR                          5
#define DM1_EVENT_WALL                              6
#define DM1_EVENT_FAKEWALL                          7
#define DM1_EVENT_TELEPORTER                        8
#define DM1_EVENT_PIT                               9
#define DM1_EVENT_DOOR                             10
#define DM1_EVENT_ENABLE_CHAMPION_ACTION           11
#define DM1_EVENT_HIDE_DAMAGE_RECEIVED             12
#define DM1_EVENT_VI_ALTAR_REBIRTH                 13
#define DM1_EVENT_PLAY_SOUND                       20
#define DM1_EVENT_CPSE                             22
#define DM1_EVENT_REMOVE_FLUXCAGE                  24
#define DM1_EVENT_EXPLOSION                        25
#define DM1_EVENT_GROUP_REACTION_DANGER_ON_SQUARE  29
#define DM1_EVENT_GROUP_REACTION_HIT_BY_PROJECTILE 30
#define DM1_EVENT_GROUP_REACTION_PARTY_IS_ADJACENT 31
#define DM1_EVENT_UPDATE_ASPECT_GROUP              32
#define DM1_EVENT_UPDATE_ASPECT_CREATURE_0         33
#define DM1_EVENT_UPDATE_ASPECT_CREATURE_1         34
#define DM1_EVENT_UPDATE_ASPECT_CREATURE_2         35
#define DM1_EVENT_UPDATE_ASPECT_CREATURE_3         36
#define DM1_EVENT_UPDATE_BEHAVIOR_GROUP            37
#define DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_0       38
#define DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_1       39
#define DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_2       40
#define DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_3       41
#define DM1_EVENT_MOVE_PROJECTILE_IGNORE_IMPACTS   48
#define DM1_EVENT_MOVE_PROJECTILE                  49
#define DM1_EVENT_WATCHDOG                         53
#define DM1_EVENT_MOVE_GROUP_SILENT                60
#define DM1_EVENT_MOVE_GROUP_AUDIBLE               61
#define DM1_EVENT_ENABLE_GROUP_GENERATOR           65
#define DM1_EVENT_LIGHT                            70
#define DM1_EVENT_INVISIBILITY                     71
#define DM1_EVENT_CHAMPION_SHIELD                  72
#define DM1_EVENT_THIEVES_EYE                      73
#define DM1_EVENT_PARTY_SHIELD                     74
#define DM1_EVENT_POISON_CHAMPION                  75
#define DM1_EVENT_SPELLSHIELD                      77
#define DM1_EVENT_FIRESHIELD                       78
#define DM1_EVENT_FOOTPRINTS                       79

/* Sensor/effect constants (DEFS.H:1286-1291) */
#define DM1_EFFECT_SET     0
#define DM1_EFFECT_CLEAR   1
#define DM1_EFFECT_TOGGLE  2
#define DM1_EFFECT_HOLD    3

/* ================================================================
 *  Capacities
 * ================================================================ */

/* PC 3.4 saves retain the allocated event table, not merely the live
 * entries.  Real original saves can exceed the earlier 256-row host cap. */
#define DM1_EVENT_MAX_COUNT   512
#define DM1_EVENT_SERIALIZED_SIZE  16
#define DM1_EVENT_FREE_SLOT_END 0xffffu

/* F0234 differs between the generic MEDIA203 path and PC34 MEDIA707. */
enum DM1_EventOrderPolicy_V1 {
    DM1_EVENT_ORDER_MEDIA203_STRICT = 0,
    DM1_EVENT_ORDER_PC34_MEDIA707 = 1,
    /* F31/Amiga F0234 uses Type_Priority, F0237/F0238 use a free chain. */
    DM1_EVENT_ORDER_FMTOWNS_MEDIA203_CHAIN = 2,
    /* Theron's Quest, program offset 0xA9EF: as MEDIA203, but of two equal
     * events the one in the higher slot comes first. */
    DM1_EVENT_ORDER_THERON = 3
};

/* ================================================================
 *  DM1_Event_V1 — matches ReDMCSB EVENT struct (DEFS.H:880-920)
 * ================================================================ */

struct DM1_Event_V1 {
    uint32_t map_time;      /* bits 31-24: mapIndex, bits 23-0: time */
    uint8_t  type;          /* event type (0..83) */
    uint8_t  priority;      /* priority within same time+type */
    uint8_t  b_mapX;
    uint8_t  b_mapY;
    uint8_t  c_cell;
    uint8_t  c_effect;
};

/* ================================================================
 *  DM1_EventQueue_V1 — Binary min-heap event queue
 * ================================================================ */

struct DM1_EventQueue_V1 {
    uint32_t gameTick;
    int      eventCount;
    int      firstUnusedIndex;
    int      maxEvents;
    int      orderingPolicy; /* enum DM1_EventOrderPolicy_V1 */
    /* PC34 F0237/F0238 allocator sidecar. The source free chain is LIFO and
     * lives in unused EVENT rows; keep it outside DM1_Event_V1 so the event
     * record/wire shape stays unchanged. `pc34FreeListValid` is false after
     * the legacy helper serializer/importer because that wire carries no chain.
     * A full PC34 queue may also exceed this helper wire's firstUnused range;
     * source-save import/export remains deferred. */
    int      pc34FreeListValid;
    int      allocationHistoryPresent;
    /* Priority of the latest event handed to dm1v1_event_add, or -1 when the
     * caller has cleared it. Theron's Quest builds every event in one fixed
     * place in memory, so a priority can be left over from another event. */
    int      latestAddedPriority;
    uint8_t  latestAddedType, latestAddedCell;
    uint16_t pc34FreeNext[DM1_EVENT_MAX_COUNT];
    struct DM1_Event_V1  events[DM1_EVENT_MAX_COUNT];
    uint16_t timeline[DM1_EVENT_MAX_COUNT];
};

/* ================================================================
 *  Dispatch result
 * ================================================================ */

#define DM1_DISPATCH_NONE             0
#define DM1_DISPATCH_DOOR_ANIMATION   1
#define DM1_DISPATCH_DOOR_DESTRUCTION 2
#define DM1_DISPATCH_SQUARE_EFFECT    3
#define DM1_DISPATCH_MOVE_GROUP       4
#define DM1_DISPATCH_PROJECTILE       5
#define DM1_DISPATCH_EXPLOSION        6
#define DM1_DISPATCH_CHAMPION_ACTION  7
#define DM1_DISPATCH_PARTY_SPELL      8
#define DM1_DISPATCH_SOUND            9
#define DM1_DISPATCH_CREATURE_AI     10
#define DM1_DISPATCH_GENERATOR       11
#define DM1_DISPATCH_FLUXCAGE        12
#define DM1_DISPATCH_WATCHDOG        13
#define DM1_DISPATCH_VI_ALTAR        14
#define DM1_DISPATCH_UNSUPPORTED     15

#define DM1_DISPATCH_MAX_PER_TICK    64

struct DM1_DispatchRecord_V1 {
    int  dispatchKind;
    int  eventType;
    int  mapIndex;
    int  mapX;
    int  mapY;
    int  cell;
    int  effect;
    int  aux0;
    int  aux1;
};

struct DM1_TickDispatchResult_V1 {
    int count;
    struct DM1_DispatchRecord_V1 records[DM1_DISPATCH_MAX_PER_TICK];
};

/* ================================================================
 *  Map_Time macros (DEFS.H:928-932)
 * ================================================================ */

#define DM1_MAP_TIME_MAP(mt)          ((uint8_t)((mt) >> 24))
#define DM1_MAP_TIME_TIME(mt)         ((mt) & 0x00FFFFFFu)
#define DM1_MAP_TIME_SET_MAP(mt, m)   ((mt) = (((mt) & 0x00FFFFFFu) | ((uint32_t)(m) << 24)))
#define DM1_MAP_TIME_SET_TIME(mt, t)  ((mt) = (((mt) & 0xFF000000u) | ((t) & 0x00FFFFFFu)))
#define DM1_MAP_TIME_MAKE(m, t)       (((uint32_t)(m) << 24) | ((t) & 0x00FFFFFFu))

/* ================================================================
 *  API — Queue management
 * ================================================================ */

int dm1v1_event_queue_init(
    struct DM1_EventQueue_V1* queue,
    uint32_t initialGameTick);

/* Bind F0234 and F0238/F0237 policy before the first queue mutation. PC34
 * uses physical-slot merge scans and a LIFO free chain. A policy change is
 * rejected once allocation/deletion history exists. The legacy helper wire
 * does not contain the PC34 unused-slot chain or source capacity. Partial
 * profile imports can be inspected/extracted, but F0238 allocation fails
 * closed until a source-aware importer supplies that history. Full PC34
 * helper-wire round trips are not guaranteed and source-save parity is deferred. */
int dm1v1_event_queue_set_ordering_policy(
    struct DM1_EventQueue_V1* queue,
    enum DM1_EventOrderPolicy_V1 policy);

/* Gives a list, empty or not, the order of Theron's Quest. */
int dm1v1_event_queue_use_theron_order(struct DM1_EventQueue_V1* queue);

/* Explicit-profile import for callers that know the source edition. This
 * preserves serialized C4 order and binds the policy without rebuilding the
 * heap. Since the helper wire omits PC34's free-chain links and capacity, a
 * PC34 import is not allowed to allocate until a source-aware importer
 * restores that history. The legacy importer remains MEDIA203-default. */
int dm1v1_event_queue_deserialize_with_ordering_policy(
    struct DM1_EventQueue_V1* queue,
    const unsigned char* buf,
    int bufSize,
    enum DM1_EventOrderPolicy_V1 policy);

int dm1v1_event_add(
    struct DM1_EventQueue_V1* queue,
    const struct DM1_Event_V1* event);

int dm1v1_event_delete(
    struct DM1_EventQueue_V1* queue,
    int eventIndex);

/* ReDMCSB GROUP.C F0181: delete only the C29..C41 group-event family
 * belonging to one square on the current map. Returns deleted events. */
int dm1v1_group_delete_events_f0181(
    struct DM1_EventQueue_V1* queue,
    int currentMapIndex,
    int mapX,
    int mapY);

int dm1v1_event_extract_first(
    struct DM1_EventQueue_V1* queue,
    struct DM1_Event_V1* outEvent);

int dm1v1_event_is_first_expired(
    const struct DM1_EventQueue_V1* queue);

int dm1v1_event_get_timeline_index(
    const struct DM1_EventQueue_V1* queue,
    int eventIndex);

int dm1v1_event_fix_existing_placement(
    struct DM1_EventQueue_V1* queue,
    int eventIndex);

/* ReDMCSB MOVESENS.C F0265:169-192. Build the native C60/C61 retry
 * event: Map_Time is (mapIndex, gameTime + 5), Priority is zero,
 * B.Location is the requested destination and C.Slot is the exact C04 Thing
 * word in PC little-endian byte order. The caller owns C04 validation. */
int dm1v1_f0265_build_move_group_event(
    uint32_t gameTime,
    uint8_t mapIndex,
    uint8_t mapX,
    uint8_t mapY,
    uint16_t groupThing,
    int audible,
    struct DM1_Event_V1* outEvent);

/* ================================================================
 *  API — Timer tick processing
 * ================================================================ */

int dm1v1_event_process_tick_limit(
    struct DM1_EventQueue_V1* queue,
    struct DM1_TickDispatchResult_V1* outResult, int limit);

int dm1v1_event_process_tick(
    struct DM1_EventQueue_V1* queue,
    struct DM1_TickDispatchResult_V1* outResult);

void dm1v1_event_advance_tick(
    struct DM1_EventQueue_V1* queue);

/* ================================================================
 *  API — Serialisation
 * ================================================================ */

#define DM1_EVENT_QUEUE_SERIALIZED_SIZE \
    (12 + DM1_EVENT_MAX_COUNT * DM1_EVENT_SERIALIZED_SIZE + DM1_EVENT_MAX_COUNT * 2)

int dm1v1_event_queue_serialize(
    const struct DM1_EventQueue_V1* queue,
    unsigned char* outBuf,
    int outBufSize);

int dm1v1_event_queue_deserialize(
    struct DM1_EventQueue_V1* queue,
    const unsigned char* buf,
    int bufSize);

#endif /* DM1_V1_EVENT_TIMER_PC34_COMPAT_H */
