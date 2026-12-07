/* Active same-map C37 physical-stage regression.
 * Synthetic raw PC34 fixture, not authentic campaign proof. Reuses coherent
 * raw C04 / compact SFT and stable ACTIVE sidecars without retiring the owner.
 * GROUP.C F0209:2173-2185; MOVESENS.C F0267:799-807/869-873,
 * F0276:1608-1654/F0268. Diagnostic pending list is not source gameplay state. */
#include "dm1_v1_resident_tp_fixture.h"
#include "dm1_v1_sound_pc34_compat.h"
#include <stdlib.h>
static ResidentTpFixture f;
static struct DungeonSensor_Compat plate;
static unsigned char rawPlate[8];
static int requests, bad;
static int sound_request(void *user, struct GameWorld_Compat *world,
                         const DM1SourceSoundRequest_Compat *request)
{
    if (user != &f || world != &f.world || request->gameTick != 200 ||
        request->partyMapIndex != 0 || request->partyX != 2 || request->partyY != 2)
        bad = 1;
    ++requests;
    return !bad;
}
static int run(int initialCount)
{
    struct TickResult_Compat result;
    DM1RuntimeContext_Compat context;
    DM1SourceSoundRuntime_Compat audio = {&f, sound_request, NULL};
    struct SensorEffectList_Compat before;
    int continuations = 0, remote = 0, moved = 0;
    RT_CHECK(initialCount == SENSOR_EFFECT_LIST_MAX_COUNT - 1 ||
             initialCount == SENSOR_EFFECT_LIST_MAX_COUNT);
    RT_CHECK(rt_init(&f, 0));
    /* Remove only the teleporter, not the group or its ACTIVE admission. */
    RT_CHECK(F0515_DUNGEON_UnlinkThingFromList_Compat(
        &f.dungeon, &f.things, THING_TYPE_TELEPORTER << 10,
        THING_ENDOFLIST, 0, 1, 1));
    for (int i = 0; i < 9; ++i)
        f.squares[0][i] = (unsigned char)((DUNGEON_ELEMENT_CORRIDOR << 5) |
            (f.squares[0][i] & DUNGEON_SQUARE_MASK_THING_LIST));
    f.groups[0].creatureType = CREATURE_TYPE_TROLIN;
    f.groups[0].behavior = DM1_BEHAVIOR_WANDER;
    rt_group_raw(&f, 0);
    f.world.creatureAI[0].creatureType = CREATURE_TYPE_TROLIN;
    for (int m = 0; m < 2; ++m)
        f.maps[m].allowedCreatureTypes[0] = CREATURE_TYPE_TROLIN;
    memset(&plate, 0, sizeof(plate)); memset(rawPlate, 0, sizeof(rawPlate));
    plate.next = THING_ENDOFLIST;
    plate.sensorType = DM1_SENSOR_FLOOR_CREATURE;
    plate.effect = DM1_EFFECT_HOLD;
    plate.audible = 1;
    plate.value = 5;
    plate.targetMapX = 2; plate.targetMapY = 0;
    rt_word(rawPlate, plate.next);
    rt_word(rawPlate + 2, plate.sensorType);
    rt_word(rawPlate + 4, (plate.effect << 3) | (1 << 6) | (plate.value << 7));
    rt_word(rawPlate + 6, plate.targetMapX << 6);
    f.things.sensors = &plate;
    f.things.sensorCount = f.things.thingCounts[THING_TYPE_SENSOR] =
        f.dungeon.header.thingCounts[THING_TYPE_SENSOR] = 1;
    f.things.rawThingData[THING_TYPE_SENSOR] = rawPlate;
    RT_CHECK(F0514_DUNGEON_LinkThingToList_Compat(
        &f.dungeon, &f.things, THING_TYPE_SENSOR << 10,
        THING_ENDOFLIST, 0, 1, 1));
    f.world.pendingSensorEffects.count = initialCount;
    /* Valid legacy remote-effect receipts, deliberately nonzero/distinct.
     * This serialized observation precondition installs no timeline event. */
    for (int i = 0; i < initialCount; ++i) {
        struct SensorEffect_Compat *effect = &f.world.pendingSensorEffects.effects[i];
        effect->kind = SENSOR_EFFECT_TOGGLE_REMOTE;
        effect->sensorType = DM1_EVENT_CORRIDOR;
        effect->destMapIndex = -1;
        effect->destMapX = i % 3;
        effect->destMapY = (i / 3) % 3;
        effect->destCell = i & 3;
        effect->textIndex = (i & 1) ? DM1_EFFECT_SET : DM1_EFFECT_CLEAR;
    }
    before = f.world.pendingSensorEffects;
    RT_CHECK(rt_reaction(&f, 200, 37, 1, 1,
        0x100 | TIMELINE_AUX4_SOURCE_PRIORITY_VALID | (255 - 13)));
    memset(&context, 0, sizeof(context));
    context.projectileSourceProfileBound = 1;
    context.projectileSourceProfile = DM1_F0216_SOURCE_PC34;
    context.sourceSoundRuntime = &audio;
    requests = bad = 0;
    f.world.gameTick = f.world.timeline.nowTick = 200;
    memset(&result, 0, sizeof(result));
    int dispatched = F0887_ORCH_DispatchTimelineEventsWithContext_Compat(
        &f.world, &result, &context);
    fprintf(stderr, "observed initial%d dispatched%d pending%d AI%d,%d physicalOld%d timeline%d requests%d bad%d emissions%d rng%08x\n",
        initialCount, dispatched, f.world.pendingSensorEffects.count,
        f.world.creatureAI[0].groupMapX, f.world.creatureAI[0].groupMapY,
        rt_group_owners(&f, 0, 1, 1), f.world.timeline.count, requests, bad,
        result.emissionCount, (unsigned)f.world.masterRng.seed);
    for (int i = 0; i < f.world.timeline.count; ++i) {
        const struct TimelineEvent_Compat *e = f.world.timeline.events + i;
        fprintf(stderr, "event kind%d type%d due%u map%d xy%d,%d group%d\n",
            e->kind, e->aux2, e->fireAtTick, e->mapIndex, e->mapX, e->mapY, e->aux0);
    }
    RT_CHECK(dispatched == 1);
    RT_CHECK(!bad && requests >= 1);
    RT_CHECK(f.world.creatureAICount == 1 && rt_ai_owners(&f) == 1 &&
             f.world.pc34ActiveGroupSourceSlotValid[0] &&
             f.world.pc34ActiveGroupSourceSlot[0] == 3);
    int x = f.world.creatureAI[0].groupMapX;
    int y = f.world.creatureAI[0].groupMapY;
    RT_CHECK(f.world.creatureAI[0].groupMapIndex == 0 && abs(x - 1) + abs(y - 1) == 1);
    RT_CHECK(rt_group_owners(&f, 0, x, y) == 1 && !rt_group_owners(&f, 0, 1, 1));
    RT_CHECK(rt_read(f.rawGroups) == f.groups[0].next &&
             rt_read(f.rawGroups + 6) == f.groups[0].health[0]);
    for (int i = 0; i < f.world.timeline.count; ++i) {
        const struct TimelineEvent_Compat *e = f.world.timeline.events + i;
        if (e->kind == TIMELINE_EVENT_CREATURE_REACTION && e->aux0 == 0) {
            ++continuations;
            RT_CHECK(e->aux2 == 37 && e->mapIndex == 0 && e->mapX == x && e->mapY == y &&
                     e->fireAtTick > 200 && (e->aux4 & 0x100));
        }
        remote += e->kind == TIMELINE_EVENT_SQUARE_STATE && e->fireAtTick == 205 &&
            e->mapIndex == 0 && e->mapX == 2 && e->mapY == 0 && e->aux0 == DM1_EVENT_CORRIDOR;
    }
    for (int i = 0; i < result.emissionCount; ++i)
        moved += result.emissions[i].kind == EMIT_CREATURE_MOVED;
    RT_CHECK(continuations == 1 && remote == 1 && moved == 1);
    RT_CHECK(f.world.pendingSensorEffects.count == SENSOR_EFFECT_LIST_MAX_COUNT);
    RT_CHECK(!memcmp(before.effects, f.world.pendingSensorEffects.effects,
                     (size_t)initialCount * sizeof(before.effects[0])));
    return 1;
}
int main(int argc, char **argv)
{
    if (argc == 2 && !strcmp(argv[1], "room7"))
        return run(SENSOR_EFFECT_LIST_MAX_COUNT - 1) ? 0 : 1;
    if (argc == 2 && !strcmp(argv[1], "full8"))
        return run(SENSOR_EFFECT_LIST_MAX_COUNT) ? 0 : 1;
    return run(SENSOR_EFFECT_LIST_MAX_COUNT - 1) && run(SENSOR_EFFECT_LIST_MAX_COUNT) ? 0 : 1;
}
