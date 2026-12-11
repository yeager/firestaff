/* Focused contract tests for the opt-in PC34 physical EVENT/C4 backend. */

#include "memory_timeline_pc34_compat.h"

#include <stdio.h>
#include <string.h>

#define CHECK(condition, message) do { \
    if (!(condition)) { \
        fprintf(stderr, "FAIL [%s:%d]: %s\n", __FILE__, __LINE__, message); \
        return 0; \
    } \
} while (0)

static struct DM1_Event_V1 source_event(
    int type, unsigned int tick, int priority, int x, int y)
{
    struct DM1_Event_V1 event;
    memset(&event, 0, sizeof(event));
    event.map_time = DM1_MAP_TIME_MAKE(0, tick);
    event.type = (uint8_t)type;
    event.priority = (uint8_t)priority;
    event.b_mapX = (uint8_t)x;
    event.b_mapY = (uint8_t)y;
    return event;
}

static struct TimelineEvent_Compat host_payload(
    int kind, unsigned int tick, int x, int y, int tag)
{
    struct TimelineEvent_Compat event;
    memset(&event, 0, sizeof(event));
    event.kind = kind;
    event.fireAtTick = tick;
    event.mapIndex = 0;
    event.mapX = x;
    event.mapY = y;
    event.aux0 = tag;
    return event;
}

static int test_pc34_slot_reuse_and_payload_lifecycle(void)
{
    struct TimelineQueue_Compat queue;
    struct DM1_Event_V1 source0, source1, source2, sourceC11, sourceC20;
    struct DM1_Event_V1 observedSource;
    struct TimelineEvent_Compat payload0, payload1, payload2;
    struct TimelineEvent_Compat payloadC11, payloadC20, observedPayload;
    int slot0, slot1, slot2;
    int nextSlot;

    CHECK(F0730_TIMELINE_InitNativePC34_Compat(&queue, 0, 2),
          "native PC34 initialization succeeds with bounded source capacity");
    CHECK(F0729_TIMELINE_IsNativePC34_Compat(&queue) &&
              F0720c_TIMELINE_GetCapacity_Compat(&queue) == 2 &&
              queue.nativePool.orderingPolicy ==
                  DM1_EVENT_ORDER_PC34_MEDIA707,
          "native backend binds MEDIA707 before first event");

    source0 = source_event(DM1_EVENT_MOVE_PROJECTILE, 100, 0, 4, 5);
    payload0 = host_payload(TIMELINE_EVENT_PROJECTILE_MOVE, 100, 4, 5, 10);
    source1 = source_event(DM1_EVENT_MOVE_PROJECTILE, 100, 2, 4, 5);
    payload1 = host_payload(TIMELINE_EVENT_PROJECTILE_MOVE, 100, 4, 5, 20);
    CHECK(F0733_TIMELINE_NativeSchedule_Compat(
              &queue, &source0, &payload0, &slot0) && slot0 == 0,
          "first native EVENT occupies physical slot zero");
    CHECK(F0733_TIMELINE_NativeSchedule_Compat(
              &queue, &source1, &payload1, &slot1) && slot1 == 1,
          "second native EVENT occupies physical slot one");
    CHECK(queue.count == 2 && queue.nativePool.timeline[0] == 1,
          "source priority initially promotes slot one in C4");

    CHECK(F0732_TIMELINE_NativeNextSlot_Compat(
              &queue, 0, &nextSlot, &observedSource, &observedPayload) &&
              nextSlot == 0 && observedSource.priority == 0 &&
              observedPayload.aux0 == 10,
          "physical iteration begins at the lowest occupied source slot");
    CHECK(F0732_TIMELINE_NativeNextSlot_Compat(
              &queue, 1, &nextSlot, &observedSource, &observedPayload) &&
              nextSlot == 1 && observedSource.priority == 2 &&
              observedPayload.aux0 == 20,
          "physical iteration is independent of C4 heap order");
    CHECK(!F0732_TIMELINE_NativeNextSlot_Compat(
              &queue, 2, &nextSlot, &observedSource, &observedPayload),
          "physical iteration stops at admitted capacity");
    CHECK(F0735_TIMELINE_NativePeek_Compat(
              &queue, &nextSlot, &observedSource, &observedPayload) &&
              nextSlot == 1 && observedSource.priority == 2 &&
              observedPayload.aux0 == 20,
          "heap peek returns root slot, raw EVENT, and matching payload");

    CHECK(!F0721_TIMELINE_Schedule_Compat(&queue, &payload0) &&
              !F0722_TIMELINE_Peek_Compat(&queue, &observedPayload) &&
              !F0723_TIMELINE_Pop_Compat(&queue, &observedPayload),
          "legacy compact APIs fail closed on a native backend");
    CHECK(!F0720b_TIMELINE_SetCapacity_Compat(&queue, 3),
          "legacy capacity setter cannot mutate native pool bounds");

    source2 = source_event(DM1_EVENT_MOVE_PROJECTILE, 101, 0, 6, 7);
    payload2 = host_payload(TIMELINE_EVENT_PROJECTILE_MOVE, 101, 6, 7, 99);
    CHECK(!F0733_TIMELINE_NativeSchedule_Compat(
              &queue, &source2, &payload2, &slot2) && slot2 == -1 &&
              queue.count == 2 && queue.nativePool.timeline[0] == 1,
          "full native pool rejects overflow without changing heap or count");

    CHECK(F0734_TIMELINE_NativeRemove_Compat(
              &queue, slot0, &observedSource, &observedPayload) &&
              observedSource.priority == 0 && observedPayload.aux0 == 10 &&
              queue.count == 1,
          "F0237 removal returns and clears the matching physical sidecar");
    CHECK(!F0731_TIMELINE_NativeSlotLookup_Compat(
              &queue, slot0, &observedSource, &observedPayload),
          "removed physical slot is no longer visible");

    source2 = source_event(DM1_EVENT_MOVE_PROJECTILE, 100, 1, 4, 5);
    payload2 = host_payload(TIMELINE_EVENT_PROJECTILE_MOVE, 100, 4, 5, 30);
    CHECK(F0733_TIMELINE_NativeSchedule_Compat(
              &queue, &source2, &payload2, &slot2) && slot2 == 0 &&
              queue.nativePool.timeline[0] == 0,
          "F0238 reuses slot zero and MEDIA707 F0234 restores it to C4 root");
    CHECK(F0736_TIMELINE_NativePop_Compat(
              &queue, &nextSlot, &observedSource, &observedPayload) &&
              nextSlot == 0 && observedSource.priority == 1 &&
              observedPayload.aux0 == 30 && queue.count == 1,
          "F0239 pop returns the captured root slot and its own payload");
    CHECK(F0735_TIMELINE_NativePeek_Compat(
              &queue, &nextSlot, &observedSource, &observedPayload) &&
              nextSlot == 1 && observedSource.priority == 2 &&
              observedPayload.aux0 == 20,
          "slot one remains stable after slot zero is reused and popped");
    CHECK(F0734_TIMELINE_NativeRemove_Compat(&queue, slot1, NULL, NULL) &&
              queue.count == 0,
          "cancellation may use F0237 without requesting removed payloads");

    sourceC20 = source_event(DM1_EVENT_PLAY_SOUND, 120, 0, 0, 0);
    payloadC20 = host_payload(TIMELINE_EVENT_PLAY_SOUND, 120, 0, 0, 60);
    CHECK(F0733_TIMELINE_NativeSchedule_Compat(
              &queue, &sourceC20, &payloadC20, &slot2) && slot2 == 1 &&
              F0731_TIMELINE_NativeSlotLookup_Compat(
                  &queue, slot2, &observedSource, &observedPayload) &&
              observedSource.type == DM1_EVENT_PLAY_SOUND &&
              observedPayload.aux0 == 60,
          "native C20 uses explicit raw type and its sidecar payload");
    CHECK(F0734_TIMELINE_NativeRemove_Compat(&queue, slot2, NULL, NULL) &&
              queue.count == 0,
          "C20 cancellation retires its physical slot without compact shifting");

    sourceC11 = source_event(DM1_EVENT_ENABLE_CHAMPION_ACTION, 130, 0, 0, 0);
    payloadC11 = host_payload(TIMELINE_EVENT_ENABLE_CHAMPION_ACTION,
                              130, 0, 0, 61);
    CHECK(F0733_TIMELINE_NativeSchedule_Compat(
              &queue, &sourceC11, &payloadC11, &slot2) && slot2 == 1 &&
              F0731_TIMELINE_NativeSlotLookup_Compat(
                  &queue, slot2, &observedSource, &observedPayload) &&
              observedSource.type == DM1_EVENT_ENABLE_CHAMPION_ACTION &&
              observedPayload.aux0 == 61,
          "native C11 keeps its explicit source identity beside payload");
    CHECK(F0734_TIMELINE_NativeRemove_Compat(&queue, slot2, NULL, NULL) &&
              queue.count == 0,
          "C11 cancellation retires a sparse physical slot");

    CHECK(!F0727_TIMELINE_QueueSerialize_Compat(
              &queue, (unsigned char[ TIMELINE_QUEUE_SERIALIZED_SIZE ]){0},
              TIMELINE_QUEUE_SERIALIZED_SIZE),
          "legacy 256-entry wire serializer rejects native pool state");
    return 1;
}

static int test_source_controlled_placement_repair(void)
{
    struct TimelineQueue_Compat queue;
    struct DM1_Event_V1 first, second, updated;
    struct DM1_Event_V1 observedSource;
    struct TimelineEvent_Compat firstPayload, secondPayload, updatedPayload;
    struct TimelineEvent_Compat observedPayload;
    int slot0, slot1, rootSlot;

    CHECK(F0730_TIMELINE_InitNativePC34_Compat(&queue, 7, 4),
          "native repair fixture initializes");
    first = source_event(DM1_EVENT_MOVE_PROJECTILE, 200, 0, 1, 1);
    second = source_event(DM1_EVENT_MOVE_PROJECTILE, 300, 0, 2, 2);
    firstPayload = host_payload(TIMELINE_EVENT_PROJECTILE_MOVE, 200, 1, 1, 1);
    secondPayload = host_payload(TIMELINE_EVENT_PROJECTILE_MOVE, 300, 2, 2, 2);
    CHECK(F0733_TIMELINE_NativeSchedule_Compat(
              &queue, &first, &firstPayload, &slot0) && slot0 == 0 &&
              F0733_TIMELINE_NativeSchedule_Compat(
                  &queue, &second, &secondPayload, &slot1) && slot1 == 1,
          "two native events are scheduled in physical slots");

    updated = second;
    updated.map_time = DM1_MAP_TIME_MAKE(0, 150);
    updatedPayload = host_payload(TIMELINE_EVENT_PROJECTILE_MOVE, 150, 2, 2, 22);
    CHECK(F0737_TIMELINE_NativeUpdateSlot_Compat(
              &queue, slot1, &updated, &updatedPayload, 0),
          "source event and sidecar can update without implicit F0236");
    CHECK(F0735_TIMELINE_NativePeek_Compat(
              &queue, &rootSlot, &observedSource, &observedPayload) &&
              rootSlot == slot0 && observedSource.map_time == first.map_time,
          "payload/raw update alone does not invent a heap repair");
    CHECK(F0738_TIMELINE_NativeRepairPlacement_Compat(&queue, slot1),
          "explicit source-controlled F0236 repairs the changed key");
    CHECK(F0735_TIMELINE_NativePeek_Compat(
              &queue, &rootSlot, &observedSource, &observedPayload) &&
              rootSlot == slot1 && observedSource.map_time == updated.map_time &&
              observedPayload.aux0 == 22,
          "explicit repair promotes the updated slot with its payload");

    updated.map_time = DM1_MAP_TIME_MAKE(0, 400);
    updatedPayload = host_payload(TIMELINE_EVENT_PROJECTILE_MOVE, 400, 2, 2, 23);
    CHECK(F0737_TIMELINE_NativeUpdateSlot_Compat(
              &queue, slot1, &updated, &updatedPayload, 1),
          "combined update performs F0236 only when requested");
    CHECK(F0735_TIMELINE_NativePeek_Compat(
              &queue, &rootSlot, &observedSource, &observedPayload) &&
              rootSlot == slot0 && observedSource.map_time == first.map_time,
          "requested demotion restores the earlier source event to root");
    CHECK(F0724_TIMELINE_Tick_Compat(&queue, 5) && queue.nowTick == 12 &&
              queue.nativePool.gameTick == 12,
          "native tick and source game time remain synchronized");
    return 1;
}

static struct TimelineEvent_Compat square_payload(
    const struct DM1_Event_V1* source, int kind, int tag)
{
    struct TimelineEvent_Compat payload = host_payload(
        kind, DM1_MAP_TIME_TIME(source->map_time), source->b_mapX,
        source->b_mapY, tag);
    payload.mapIndex = DM1_MAP_TIME_MAP(source->map_time);
    payload.cell = source->type == DM1_EVENT_FAKEWALL ? 0 : source->c_cell;
    payload.aux0 = source->type;
    payload.aux1 = source->c_effect;
    payload.aux4 = source->priority;
    return payload;
}

static struct TimelineEvent_Compat door_animation_payload(
    const struct DM1_Event_V1* source, int tag)
{
    struct TimelineEvent_Compat payload = host_payload(
        TIMELINE_EVENT_DOOR_ANIMATE, DM1_MAP_TIME_TIME(source->map_time),
        source->b_mapX, source->b_mapY, tag);
    payload.mapIndex = DM1_MAP_TIME_MAP(source->map_time);
    payload.cell = 0;
    payload.aux1 = source->c_effect;
    payload.aux4 = source->priority;
    return payload;
}

static struct TimelineEvent_Compat door_destruction_payload(
    const struct DM1_Event_V1* source, int tag)
{
    struct TimelineEvent_Compat payload = host_payload(
        TIMELINE_EVENT_DOOR_DESTRUCTION, DM1_MAP_TIME_TIME(source->map_time),
        source->b_mapX, source->b_mapY, tag);
    payload.mapIndex = DM1_MAP_TIME_MAP(source->map_time);
    payload.cell = 2; /* Host projectile cell; C02 dispatch consumes B only. */
    payload.aux0 = 37; /* Retained combat receipt, not a C02 C-union value. */
    payload.aux1 = 11;
    payload.aux2 = 9;
    payload.aux3 = 10;
    payload.aux4 = source->priority;
    return payload;
}

static int test_native_authenticated_merges(void)
{
    struct TimelineQueue_Compat queue, before;
    struct DM1_Event_V1 existing, incoming, observedSource;
    struct TimelineEvent_Compat oldPayload, newPayload, observedPayload;
    int slot, outSlot;

    CHECK(F0730_TIMELINE_InitNativePC34_Compat(&queue, 0, 8),
          "native merge fixture initializes");
    existing = source_event(DM1_EVENT_WALL, 500, 0, 8, 9);
    existing.c_cell = 1;
    existing.c_effect = DM1_EFFECT_SET;
    oldPayload = square_payload(&existing, TIMELINE_EVENT_SQUARE_STATE, 41);
    CHECK(F0733_TIMELINE_NativeSchedule_Compat(
              &queue, &existing, &oldPayload, &slot) && slot == 0,
          "first square event obtains a physical slot");

    incoming = existing;
    incoming.c_effect = DM1_EFFECT_CLEAR;
    newPayload = square_payload(&incoming, TIMELINE_EVENT_SQUARE_STATE, 99);
    CHECK(F0733_TIMELINE_NativeSchedule_Compat(
              &queue, &incoming, &newPayload, &outSlot) && outSlot == slot &&
              queue.count == 1,
          "C05-C10 effect merge reuses the source event without growing C4");
    CHECK(F0731_TIMELINE_NativeSlotLookup_Compat(
              &queue, slot, &observedSource, &observedPayload) &&
              observedSource.c_effect == DM1_EFFECT_CLEAR &&
              observedPayload.kind == TIMELINE_EVENT_SQUARE_STATE &&
              observedPayload.aux0 == DM1_EVENT_WALL &&
              observedPayload.aux1 == DM1_EFFECT_CLEAR &&
              observedPayload.aux4 == oldPayload.aux4 &&
              observedPayload.aux2 == oldPayload.aux2 &&
              observedPayload.aux3 == oldPayload.aux3,
          "square merge preserves old owner metadata and couples only effect");

    CHECK(F0730_TIMELINE_InitNativePC34_Compat(&queue, 0, 8),
          "C01-to-C10 merge fixture initializes");
    existing = source_event(DM1_EVENT_DOOR, 510, 0, 6, 7);
    existing.c_effect = DM1_EFFECT_TOGGLE;
    oldPayload = square_payload(&existing, TIMELINE_EVENT_SQUARE_STATE, 73);
    CHECK(F0733_TIMELINE_NativeSchedule_Compat(
              &queue, &existing, &oldPayload, &slot),
          "C10 source door is scheduled");
    incoming = source_event(DM1_EVENT_DOOR_ANIMATION, 510, 0, 6, 7);
    incoming.c_effect = DM1_EFFECT_SET;
    newPayload = door_animation_payload(&incoming, 84);
    CHECK(F0733_TIMELINE_NativeSchedule_Compat(
              &queue, &incoming, &newPayload, &outSlot) && outSlot == slot &&
              F0731_TIMELINE_NativeSlotLookup_Compat(
                  &queue, slot, &observedSource, &observedPayload) &&
              observedSource.type == DM1_EVENT_DOOR &&
              observedSource.c_effect == DM1_EFFECT_CLEAR &&
              observedPayload.kind == TIMELINE_EVENT_SQUARE_STATE &&
              observedPayload.aux0 == DM1_EVENT_DOOR &&
              observedPayload.aux1 == DM1_EFFECT_CLEAR &&
              observedPayload.aux0 == oldPayload.aux0 &&
              observedPayload.aux3 == oldPayload.aux3,
          "C01 toggles matching C10 effect but keeps existing host event owner");

    CHECK(F0730_TIMELINE_InitNativePC34_Compat(&queue, 0, 8),
          "C05 replacement fixture initializes");
    existing = source_event(DM1_EVENT_DOOR_ANIMATION, 520, 0, 4, 5);
    existing.c_effect = DM1_EFFECT_SET;
    oldPayload = door_animation_payload(&existing, 111);
    CHECK(F0733_TIMELINE_NativeSchedule_Compat(
              &queue, &existing, &oldPayload, &slot),
          "C01 animation is scheduled before square-state replacement");
    incoming = source_event(DM1_EVENT_FAKEWALL, 520, 0, 4, 5);
    incoming.c_effect = DM1_EFFECT_TOGGLE;
    incoming.c_cell = 3; /* C07 does not consume Cell; host uses canonical 0. */
    newPayload = square_payload(&incoming, TIMELINE_EVENT_SENSOR_DELAYED, 222);
    CHECK(F0733_TIMELINE_NativeSchedule_Compat(
              &queue, &incoming, &newPayload, &outSlot) && outSlot == slot &&
              F0731_TIMELINE_NativeSlotLookup_Compat(
                  &queue, slot, &observedSource, &observedPayload) &&
              observedSource.type == DM1_EVENT_FAKEWALL &&
              observedSource.c_effect == DM1_EFFECT_CLEAR &&
              observedPayload.kind == TIMELINE_EVENT_SENSOR_DELAYED &&
              observedPayload.aux0 == DM1_EVENT_FAKEWALL &&
              observedPayload.aux1 == DM1_EFFECT_CLEAR &&
              observedPayload.cell == 0,
          "C05-C10 toggle against C01 retires and LIFO-reuses its slot");

    CHECK(F0730_TIMELINE_InitNativePC34_Compat(&queue, 0, 8),
          "C02 conflict fixture initializes");
    {
        struct DM1_Event_V1 c01a, c10, otherMap, square;
        struct TimelineEvent_Compat p01a, p10, pOther, pSquare;
        c01a = source_event(DM1_EVENT_DOOR_ANIMATION, 20, 0, 3, 4);
        c01a.map_time = DM1_MAP_TIME_MAKE(1, 20);
        c01a.c_effect = DM1_EFFECT_SET;
        c10 = source_event(DM1_EVENT_DOOR, 91, 0, 3, 4);
        c10.map_time = DM1_MAP_TIME_MAKE(1, 91);
        c10.c_effect = DM1_EFFECT_CLEAR;
        otherMap = source_event(DM1_EVENT_DOOR, 92, 0, 3, 4);
        otherMap.map_time = DM1_MAP_TIME_MAKE(2, 92);
        otherMap.c_effect = DM1_EFFECT_SET;
        square = source_event(DM1_EVENT_WALL, 22, 0, 3, 4);
        square.map_time = DM1_MAP_TIME_MAKE(1, 22);
        square.c_cell = 2;
        square.c_effect = DM1_EFFECT_SET;
        p01a = door_animation_payload(&c01a, 31);
        p10 = square_payload(&c10, TIMELINE_EVENT_SQUARE_STATE, 32);
        pOther = square_payload(&otherMap, TIMELINE_EVENT_SQUARE_STATE, 33);
        pSquare = square_payload(&square, TIMELINE_EVENT_SQUARE_STATE, 34);
        CHECK(F0733_TIMELINE_NativeSchedule_Compat(&queue, &c01a, &p01a, &slot) && slot == 0 &&
              F0733_TIMELINE_NativeSchedule_Compat(&queue, &c10, &p10, &slot) && slot == 1 &&
              F0733_TIMELINE_NativeSchedule_Compat(&queue, &otherMap, &pOther, &slot) && slot == 2 &&
              F0733_TIMELINE_NativeSchedule_Compat(&queue, &square, &pSquare, &slot) && slot == 3,
              "C02 fixture places two conflicts and two retained events");
        incoming = source_event(DM1_EVENT_DOOR_DESTRUCTION, 100, 0, 3, 4);
        incoming.map_time = DM1_MAP_TIME_MAKE(1, 100);
        incoming.c_cell = 0x5a; /* F0243 does not read the C union. */
        incoming.c_effect = 0xa5;
        newPayload = door_destruction_payload(&incoming, 55);
        CHECK(F0733_TIMELINE_NativeSchedule_Compat(
                  &queue, &incoming, &newPayload, &outSlot) && outSlot == 1 &&
              queue.count == 3 &&
              !F0731_TIMELINE_NativeSlotLookup_Compat(
                  &queue, 0, &observedSource, &observedPayload) &&
              F0731_TIMELINE_NativeSlotLookup_Compat(
                  &queue, 1, &observedSource, &observedPayload) &&
              observedSource.map_time == incoming.map_time &&
              observedSource.type == incoming.type &&
              observedSource.priority == incoming.priority &&
              observedSource.b_mapX == incoming.b_mapX &&
              observedSource.b_mapY == incoming.b_mapY &&
              observedSource.c_cell == incoming.c_cell &&
              observedSource.c_effect == incoming.c_effect &&
              observedPayload.kind == newPayload.kind &&
              observedPayload.fireAtTick == newPayload.fireAtTick &&
              observedPayload.mapIndex == newPayload.mapIndex &&
              observedPayload.mapX == newPayload.mapX &&
              observedPayload.mapY == newPayload.mapY &&
              observedPayload.cell == newPayload.cell &&
              observedPayload.aux0 == newPayload.aux0 &&
              observedPayload.aux1 == newPayload.aux1 &&
              observedPayload.aux2 == newPayload.aux2 &&
              observedPayload.aux3 == newPayload.aux3 &&
              observedPayload.aux4 == newPayload.aux4 &&
              F0731_TIMELINE_NativeSlotLookup_Compat(
                  &queue, 2, &observedSource, &observedPayload) &&
              observedSource.type == DM1_EVENT_DOOR &&
              DM1_MAP_TIME_MAP(observedSource.map_time) == 2 &&
              F0731_TIMELINE_NativeSlotLookup_Compat(
                  &queue, 3, &observedSource, &observedPayload) &&
              observedSource.type == DM1_EVENT_WALL &&
              observedPayload.aux0 == DM1_EVENT_WALL,
              "C02 deletes all same-map C01/C10 regardless of tick and preserves C05/other maps");
    }

    CHECK(F0730_TIMELINE_InitNativePC34_Compat(&queue, 0, 3),
          "full-capacity merge fixture initializes");
    existing = source_event(DM1_EVENT_DOOR_ANIMATION, 600, 0, 10, 11);
    existing.c_effect = DM1_EFFECT_SET;
    oldPayload = door_animation_payload(&existing, 61);
    CHECK(F0733_TIMELINE_NativeSchedule_Compat(&queue, &existing, &oldPayload, &slot),
          "full-capacity C01 fixture starts");
    {
        struct DM1_Event_V1 filler = source_event(DM1_EVENT_PLAY_SOUND, 700, 0, 0, 0);
        struct TimelineEvent_Compat fillerPayload = host_payload(TIMELINE_EVENT_PLAY_SOUND, 700, 0, 0, 62);
        CHECK(F0733_TIMELINE_NativeSchedule_Compat(&queue, &filler, &fillerPayload, &outSlot) && outSlot == 1 &&
              F0733_TIMELINE_NativeSchedule_Compat(&queue, &filler, &fillerPayload, &outSlot) && outSlot == 2,
              "filler events saturate the physical pool");
    }
    incoming = existing;
    incoming.c_effect = DM1_EFFECT_CLEAR;
    newPayload = door_animation_payload(&incoming, 62);
    before = queue;
    CHECK(queue.count == queue.capacity &&
              !F0733_TIMELINE_NativeSchedule_Compat(
                  &queue, &incoming, &newPayload, &outSlot) && outSlot == -1 &&
              !memcmp(&queue, &before, sizeof(queue)),
          "F0238 checks full capacity before merge and rejects atomically");

    CHECK(F0730_TIMELINE_InitNativePC34_Compat(&queue, 0, 4),
          "invalid-coupling fixture initializes");
    existing = source_event(DM1_EVENT_WALL, 650, 0, 1, 2);
    existing.c_cell = 1;
    existing.c_effect = DM1_EFFECT_SET;
    oldPayload = square_payload(&existing, TIMELINE_EVENT_SQUARE_STATE, 63);
    CHECK(F0733_TIMELINE_NativeSchedule_Compat(&queue, &existing, &oldPayload, &slot),
          "valid source/sidecar pair is scheduled");
    incoming = existing;
    incoming.c_effect = DM1_EFFECT_CLEAR;
    newPayload = square_payload(&incoming, TIMELINE_EVENT_SQUARE_STATE, 64);
    newPayload.aux1 = DM1_EFFECT_SET;
    before = queue;
    CHECK(!F0733_TIMELINE_NativeSchedule_Compat(
              &queue, &incoming, &newPayload, &outSlot) && outSlot == -1 &&
              !memcmp(&queue, &before, sizeof(queue)),
          "mismatched incoming source/effect sidecar is rejected atomically");
    queue.events[slot].aux1 = DM1_EFFECT_CLEAR;
    before = queue;
    newPayload = square_payload(&incoming, TIMELINE_EVENT_SQUARE_STATE, 65);
    CHECK(!F0733_TIMELINE_NativeSchedule_Compat(
              &queue, &incoming, &newPayload, &outSlot) && outSlot == -1 &&
              !memcmp(&queue, &before, sizeof(queue)),
          "stale existing source/effect sidecar blocks merge atomically");
    return 1;
}

static int test_native_structural_validation(void)
{
    struct TimelineQueue_Compat queue, validQueue, before;
    struct DM1_Event_V1 source, observedSource;
    struct TimelineEvent_Compat payload, observedPayload;
    int slot0, slot1;

    CHECK(F0730_TIMELINE_InitNativePC34_Compat(&queue, 0, 4),
          "structural validation fixture initializes");
    source = source_event(DM1_EVENT_PLAY_SOUND, 10, 0, 0, 0);
    payload = host_payload(TIMELINE_EVENT_PLAY_SOUND, 10, 0, 0, 70);
    CHECK(F0733_TIMELINE_NativeSchedule_Compat(&queue, &source, &payload, &slot0),
          "first structural event scheduled");
    source = source_event(DM1_EVENT_CPSE, 11, 0, 0, 0);
    payload = host_payload(TIMELINE_EVENT_CPSE_CHECK, 11, 0, 0, 71);
    CHECK(F0733_TIMELINE_NativeSchedule_Compat(&queue, &source, &payload, &slot1),
          "second structural event scheduled");

    validQueue = queue;
    queue.nativePool.timeline[1] = queue.nativePool.timeline[0];
    before = queue;
    CHECK(!F0731_TIMELINE_NativeSlotLookup_Compat(
              &queue, slot0, &observedSource, &observedPayload) &&
              !F0733_TIMELINE_NativeSchedule_Compat(
                  &queue, &source, &payload, &slot0) &&
              !memcmp(&queue, &before, sizeof(queue)),
          "duplicate C4 physical slot invalidates public native operations");

    queue = validQueue;
    queue.nativePool.pc34FreeNext[2] = 2;
    before = queue;
    CHECK(!F0731_TIMELINE_NativeSlotLookup_Compat(
              &queue, slot0, &observedSource, &observedPayload) &&
              !F0734_TIMELINE_NativeRemove_Compat(&queue, slot0, NULL, NULL) &&
              !memcmp(&queue, &before, sizeof(queue)),
          "cyclic/free-list mismatch invalidates public native operations");
    return 1;
}

static int test_native_f0181_physical_pool_cleanup(void)
{
    struct TimelineQueue_Compat queue;
    struct DM1_Event_V1 groupA, groupB, otherSquare;
    struct DM1_Event_V1 observedSource;
    struct TimelineEvent_Compat payloadA, payloadB, payloadOther;
    struct TimelineEvent_Compat observedPayload;
    int slotA, slotB, slotOther;

    CHECK(F0730_TIMELINE_InitNativePC34_Compat(&queue, 0, 4),
          "native F0181 fixture initializes");
    groupA = source_event(DM1_EVENT_GROUP_REACTION_DANGER_ON_SQUARE,
                          100, 0, 3, 4);
    groupB = source_event(DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_3,
                          110, 0, 3, 4);
    otherSquare = source_event(DM1_EVENT_UPDATE_BEHAVIOR_GROUP,
                               105, 0, 3, 5);
    payloadA = host_payload(TIMELINE_EVENT_CREATURE_REACTION, 100, 3, 4, 51);
    payloadB = host_payload(TIMELINE_EVENT_CREATURE_REACTION, 110, 3, 4, 52);
    payloadOther = host_payload(TIMELINE_EVENT_CREATURE_REACTION, 105, 3, 5, 53);
    CHECK(F0733_TIMELINE_NativeSchedule_Compat(
              &queue, &groupA, &payloadA, &slotA) && slotA == 0 &&
              F0733_TIMELINE_NativeSchedule_Compat(
                  &queue, &groupB, &payloadB, &slotB) && slotB == 1 &&
              F0733_TIMELINE_NativeSchedule_Compat(
                  &queue, &otherSquare, &payloadOther, &slotOther) &&
              slotOther == 2,
          "group source events receive stable physical slots");

    CHECK(F0739_TIMELINE_NativeDeleteGroupEventsF0181_Compat(
              &queue, 0, 3, 4) == 2 && queue.count == 1,
          "F0181 retires only matching map/square group records");
    CHECK(!F0731_TIMELINE_NativeSlotLookup_Compat(
              &queue, slotA, &observedSource, &observedPayload) &&
              !F0731_TIMELINE_NativeSlotLookup_Compat(
                  &queue, slotB, &observedSource, &observedPayload),
          "removed group slots are no longer occupied");
    CHECK(F0731_TIMELINE_NativeSlotLookup_Compat(
              &queue, slotOther, &observedSource, &observedPayload) &&
              observedSource.type == DM1_EVENT_UPDATE_BEHAVIOR_GROUP &&
              observedPayload.aux0 == 53 &&
              queue.nativePool.timeline[0] == slotOther,
          "unmatched physical slot and its sidecar survive cleanup");
    return 1;
}

int main(void)
{
    int passed = 0;
    int failed = 0;

    if (test_pc34_slot_reuse_and_payload_lifecycle()) {
        ++passed;
        puts("PASS: native PC34 slot reuse and payload lifecycle");
    } else {
        ++failed;
    }
    if (test_source_controlled_placement_repair()) {
        ++passed;
        puts("PASS: native source-controlled placement repair");
    } else {
        ++failed;
    }
    if (test_native_authenticated_merges()) {
        ++passed;
        puts("PASS: native authenticated F0238 sidecar merges");
    } else {
        ++failed;
    }
    if (test_native_structural_validation()) {
        ++passed;
        puts("PASS: native structural validation");
    } else {
        ++failed;
    }
    if (test_native_f0181_physical_pool_cleanup()) {
        ++passed;
        puts("PASS: native physical-pool F0181 cleanup");
    } else {
        ++failed;
    }

    printf("Native timeline backend: %d passed, %d failed\n", passed, failed);
    return failed == 0 ? 0 : 1;
}
