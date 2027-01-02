#include "dm1_pc34_c11_native_timeline.h"

#include "memory_tick_orchestrator_pc34_compat.h"

#include <string.h>

#define C11_SOURCE_TYPE DM1_EVENT_ENABLE_CHAMPION_ACTION
#define C11_THROW_SLOT_ORDINAL 2
#define C11_TIME_MASK UINT32_C(0x00ffffff)

typedef struct C11OwnerScan {
    int count;
    int physicalSlot;
    struct DM1_Event_V1 source;
    struct TimelineEvent_Compat payload;
} C11OwnerScan;

static int c11_party_owner_is_live(
    const struct GameWorld_Compat *world, int championIndex)
{
    return world && championIndex >= 0 &&
           world->party.championCount >= 0 &&
           world->party.championCount <= CHAMPION_MAX_PARTY &&
           championIndex < CHAMPION_MAX_PARTY &&
           championIndex < world->party.championCount &&
           world->party.champions[championIndex].present;
}

/* C11 owns only Map_Time, Type, Priority, and B.SlotOrdinal. The other B/C
 * bytes are preserved as opaque imported data, not treated as coordinates. */
static int c11_binding_matches(
    const struct DM1_Event_V1 *source,
    const struct TimelineEvent_Compat *payload)
{
    return source && payload && source->type == C11_SOURCE_TYPE &&
           payload->kind == TIMELINE_EVENT_ENABLE_CHAMPION_ACTION &&
           payload->aux0 == C11_SOURCE_TYPE &&
           payload->aux1 == source->b_mapX &&
           payload->aux2 == C11_SOURCE_TYPE &&
           payload->aux4 == source->priority &&
           payload->mapIndex == (int)DM1_MAP_TIME_MAP(source->map_time) &&
           payload->fireAtTick == DM1_MAP_TIME_TIME(source->map_time) &&
           payload->mapX == source->b_mapY &&
           payload->mapY == source->c_cell &&
           payload->cell == source->c_effect &&
           (source->b_mapX == 0u ||
            source->b_mapX == C11_THROW_SLOT_ORDINAL);
}

static int c11_event_relevant_to_owner(
    const struct DM1_Event_V1 *source,
    const struct TimelineEvent_Compat *payload,
    int championIndex,
    int *outRelevant)
{
    int sourceC11, payloadC11;
    if (!source || !payload || !outRelevant) return 0;
    sourceC11 = source->type == C11_SOURCE_TYPE;
    payloadC11 = payload->kind == TIMELINE_EVENT_ENABLE_CHAMPION_ACTION &&
                 payload->aux0 == C11_SOURCE_TYPE &&
                 payload->aux2 == C11_SOURCE_TYPE;
    *outRelevant = (sourceC11 || payloadC11) &&
                   (source->priority == (unsigned int)championIndex ||
                    payload->aux4 == championIndex);
    if (!*outRelevant) return 1;
    return sourceC11 && payloadC11 &&
           c11_binding_matches(source, payload);
}

/* Scan physical EVENT slots. A sidecar claiming this champion while its raw
 * Priority names someone else is a corrupt binding and fails closed too. */
static int c11_scan_owner(
    const struct TimelineQueue_Compat *queue,
    int championIndex,
    C11OwnerScan *out)
{
    C11OwnerScan scan;
    int first = 0;
    int visited = 0;
    if (!queue || !F0729_TIMELINE_IsNativePC34_Compat(queue)) return 0;
    memset(&scan, 0, sizeof(scan));
    scan.physicalSlot = -1;
    for (;;) {
        int physical;
        struct DM1_Event_V1 source;
        struct TimelineEvent_Compat payload;
        int relevant;
        if (!F0732_TIMELINE_NativeNextSlot_Compat(
                queue, first, &physical, &source, &payload)) break;
        if (physical < 0 || physical >= queue->capacity) return 0;
        first = physical + 1;
        ++visited;
        if (!c11_event_relevant_to_owner(
                &source, &payload, championIndex, &relevant)) return 0;
        if (!relevant) continue;
        ++scan.count;
        if (scan.count == 1) {
            scan.physicalSlot = physical;
            scan.source = source;
            scan.payload = payload;
        }
    }
    if (visited != queue->count) return 0;
    if (out) *out = scan;
    return 1;
}

static int c11_native_world_valid(const struct GameWorld_Compat *world)
{
    return world &&
           F0729_TIMELINE_IsNativePC34_Compat(&world->timeline) &&
           world->party.championCount >= 0 &&
           world->party.championCount <= CHAMPION_MAX_PARTY &&
           world->gameTick <= C11_TIME_MASK &&
           world->timeline.nowTick == world->gameTick &&
           world->party.mapIndex >= 0 && world->party.mapIndex <= 255 &&
           world->partyMapIndex >= 0 && world->partyMapIndex <= 255 &&
           /* MENU.C F0407's tail runs F0330 after CLIMB DOWN's F0267 but
            * before GAMELOOP.C:58-63 enters the pending map (G0327). */
           (world->partyMapIndex == world->party.mapIndex ||
            world->newPartyMapIndex == world->party.mapIndex);
}

static int c11_commit(
    struct GameWorld_Compat *world,
    const struct TimelineQueue_Compat *staged)
{
    return F0890j_ORCH_CommitNonProjectileTimeline_Compat(world, staged);
}

/* ReDMCSB CHAMPION.C F0330:2233-2251 creates one C11 per champion. When an
 * old EnableActionEventIndex exists, F0330 computes the half-distance time,
 * deletes that EVENT with F0237, then inserts the replacement with F0238. */
int DM1_PC34_C11_Schedule(
    struct GameWorld_Compat *world, int championIndex, int ticks)
{
    C11OwnerScan previous;
    struct TimelineQueue_Compat staged;
    struct DM1_Event_V1 source;
    struct TimelineEvent_Compat payload;
    uint32_t now, target;
    int physical;

    if (!c11_native_world_valid(world) ||
        !c11_party_owner_is_live(world, championIndex) || ticks <= 0 ||
        (uint32_t)ticks > C11_TIME_MASK - world->gameTick ||
        world->party.championCount > CHAMPION_MAX_PARTY ||
        !c11_scan_owner(&world->timeline, championIndex, &previous) ||
        previous.count > 1) return 0;

    now = world->gameTick;
    target = now + (uint32_t)ticks;
    if (previous.count == 1) {
        uint32_t current = DM1_MAP_TIME_TIME(previous.source.map_time);
        if (current < now) return 0;
        if (target >= current) {
            target += (current - now) >> 1;
        } else {
            target = current + ((uint32_t)ticks >> 1);
        }
        /* Theron's Quest (0xD8C0-0xD8C8) reads the waiting event's time and
         * then adds half of the new ticks instead. */
        if (world->timeline.nativePool.orderingPolicy == DM1_EVENT_ORDER_THERON)
            target = now + (uint32_t)ticks + ((uint32_t)ticks >> 1);
        if (target > C11_TIME_MASK) return 0;
    }

    staged = world->timeline;
    if (previous.count == 1 &&
        !F0734_TIMELINE_NativeRemove_Compat(
            &staged, previous.physicalSlot, NULL, NULL)) return 0;

    memset(&source, 0, sizeof(source));
    /* F0330:2250 stamps G0309, still the departure map during a handoff. */
    source.map_time = DM1_MAP_TIME_MAKE(world->partyMapIndex, target);
    source.type = C11_SOURCE_TYPE;
    source.priority = (unsigned char)championIndex;
    source.b_mapX = 0; /* F0330 initializes B.SlotOrdinal to zero. */

    memset(&payload, 0, sizeof(payload));
    payload.kind = TIMELINE_EVENT_ENABLE_CHAMPION_ACTION;
    payload.fireAtTick = target;
    payload.mapIndex = world->partyMapIndex;
    payload.aux0 = C11_SOURCE_TYPE;
    payload.aux1 = 0;
    payload.aux2 = C11_SOURCE_TYPE;
    payload.aux4 = championIndex;

    if (!F0733_TIMELINE_NativeSchedule_Compat(
            &staged, &source, &payload, &physical)) return 0;
    return c11_commit(world, &staged);
}

/* ReDMCSB MENU.C F0407:1613-1617 changes the C11 created by F0328 only
 * after an accepted throw, setting B.SlotOrdinal to C01's ordinal two. */
int DM1_PC34_C11_MarkActionHand(
    struct GameWorld_Compat *world, int championIndex)
{
    C11OwnerScan owner;
    struct TimelineQueue_Compat staged;
    struct TimelineEvent_Compat payload;
    struct DM1_Event_V1 source;

    if (!c11_native_world_valid(world) ||
        !c11_party_owner_is_live(world, championIndex) ||
        !c11_scan_owner(&world->timeline, championIndex, &owner) ||
        owner.count != 1 || owner.payload.aux1 != 0 ||
        DM1_MAP_TIME_TIME(owner.source.map_time) < world->gameTick) return 0;

    source = owner.source;
    payload = owner.payload;
    source.b_mapX = C11_THROW_SLOT_ORDINAL;
    payload.aux1 = C11_THROW_SLOT_ORDINAL;
    staged = world->timeline;
    if (!F0737_TIMELINE_NativeUpdateSlot_Compat(
            &staged, owner.physicalSlot, &source, &payload, 0)) return 0;
    return c11_commit(world, &staged);
}

/* ReDMCSB TIMELINE.C C11 dispatch uses Priority as the champion index.
 * A removed party owner must not leave a receipt that can act on a later
 * champion occupying the same slot. Preserve physical EVENT identities. */
int DM1_PC34_C11_ClearRemovedOwner(
    struct GameWorld_Compat *world, int championIndex)
{
    C11OwnerScan owner;
    struct TimelineQueue_Compat staged;
    int first = 0;
    int removed = 0;
    int visited = 0;
    int initialCount;

    if (!c11_native_world_valid(world) || championIndex < 0 ||
        championIndex >= CHAMPION_MAX_PARTY ||
        c11_party_owner_is_live(world, championIndex) ||
        !c11_scan_owner(&world->timeline, championIndex, &owner)) return 0;
    if (owner.count == 0) return 1;
    if (owner.count != 1) return 0;

    staged = world->timeline;
    initialCount = staged.count;
    for (;;) {
        int physical;
        struct DM1_Event_V1 source;
        struct TimelineEvent_Compat payload;
        int relevant;
        if (!F0732_TIMELINE_NativeNextSlot_Compat(
                &staged, first, &physical, &source, &payload)) break;
        first = physical + 1;
        ++visited;
        if (!c11_event_relevant_to_owner(
                &source, &payload, championIndex, &relevant)) return 0;
        if (!relevant) continue;
        if (!F0734_TIMELINE_NativeRemove_Compat(
                &staged, physical, NULL, NULL)) return 0;
        ++removed;
    }
    if (visited != initialCount || removed != owner.count ||
        removed == 0) return 0;
    return c11_commit(world, &staged);
}
