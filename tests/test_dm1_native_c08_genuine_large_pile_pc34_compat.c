/* Genuine native C08 large-list construction, derived from the public
 * square-transport case. All data/70 links precede F0196/F0730/F0195;
 * no ACTIVE/raw/clock/RNG repair after admission. */
#include "dm1_v1_resident_tp_fixture.h"
#include "dm1_pc34_door_square_native_timeline.h"
static ResidentTpFixture f;
static struct TickResult_Compat result;
static int queue_open_square(int type)
{
    struct TimelineEvent_Compat e;
    memset(&e,0,sizeof(e));e.kind=TIMELINE_EVENT_SQUARE_STATE;e.fireAtTick=100;
    e.mapX=e.mapY=1;e.aux0=type;e.aux1=DM1_EFFECT_SET;e.aux4=1;
    return F0890i_ORCH_ScheduleEventWithC14Rebase_Compat(&f.world,&e);
}
static int dispatch_transport(void)
{
    DM1RuntimeContext_Compat context;
    memset(&context,0,sizeof(context));context.leaderHandThing=THING_NONE;
    context.projectileSourceProfileBound=1;context.projectileSourceProfile=DM1_F0216_SOURCE_PC34;
    memset(&result,0,sizeof(result));
    return F0887_ORCH_DispatchTimelineEventsWithContext_Compat(&f.world,&result,&context);
}
static int large_pile_group_owners(int map, int x, int y)
{
    unsigned short thing = F0511_DUNGEON_GetSquareFirstThing_Compat(&f.dungeon, &f.things, map, x, y);
    int count = 0, steps = 0;
    while (thing != THING_NONE && thing != THING_ENDOFLIST && steps++ < (1 << 14)) {
        if (THING_GET_TYPE(thing) == THING_TYPE_GROUP && THING_GET_INDEX(thing) == 0) ++count;
        thing = F0512_DUNGEON_GetThingNext_Compat(&f.things, thing);
    }
    return steps < (1 << 14) ? count : -1;
}
static int test_actual_c08_large_floor_pile(void)
{
    enum { PILE_COUNT = 70, SOURCE_BARE_IDENTITIES = 1 << 14 };
    static struct DungeonJunk_Compat junk[PILE_COUNT];
    static unsigned char rawJunk[PILE_COUNT * 4];
    int owners[PILE_COUNT];
    struct RngState_Compat rng;
    RT_CHECK(rt_init(&f,0));
    /* The existing resident fixture supplies cold source data. Its legacy
     * AI scaffolding is discarded by actual F0196 below, never repaired. */
    RT_CHECK(f.tp.scope==3&&f.tp.targetMapIndex==0&&f.tp.targetMapX==1&&
        f.tp.targetMapY==0&&f.tp.rotation==1&&!f.tp.absoluteRotation);
    memset(junk, 0, sizeof(junk)); memset(rawJunk, 0, sizeof(rawJunk));
    memset(owners, 0, sizeof(owners));
    f.things.junks = junk; f.things.junkCount = PILE_COUNT;
    f.things.thingCounts[THING_TYPE_JUNK] = f.dungeon.header.thingCounts[THING_TYPE_JUNK] = PILE_COUNT;
    f.things.rawThingData[THING_TYPE_JUNK] = rawJunk;
    for (int i = 0; i < PILE_COUNT; ++i) {
        unsigned short thing = (THING_TYPE_JUNK << 10) | i | ((unsigned)(i & 3) << 14);
        junk[i].next = THING_ENDOFLIST; junk[i].type = 0;
        junk[i].chargeCount = (unsigned char)(i & 3);
        rt_word(rawJunk + i * 4, THING_ENDOFLIST);
        rt_word(rawJunk + i * 4 + 2, (unsigned)(i & 3) << 14);
        /* F0163 production linkage maintains raw/typed Next and the compact
         * SFT/column bases; the fixture never installs a fabricated chain. */
        RT_CHECK(F0514_DUNGEON_LinkThingToList_Compat(&f.dungeon, &f.things,
            thing, THING_ENDOFLIST, 0, 1, 1));
    }
    RT_CHECK(large_pile_group_owners(0, 1, 1) == 1);
    for (int i = 0; i < PILE_COUNT; ++i)
        RT_CHECK(rt_read(rawJunk + i * 4) == junk[i].next);
    /* Every object and source chain exists before real native admission. */
    RT_CHECK(F0859_LIFECYCLE_Init_Compat(&f.world.lifecycle,&f.world.party));
    RT_CHECK(F0196_DM1_GROUP_InitializeActiveGroups_Compat(&f.world));
    RT_CHECK(F0730_TIMELINE_InitNativePC34_Compat(&f.world.timeline,100,32));
    memset(&result,0,sizeof(result));
    RT_CHECK(F0195_DM1_GROUP_AddAllActiveGroupsWithResult_Compat(&f.world,&result)==1);
    RT_CHECK(rt_ai_owners(&f)==1&&f.world.pc34ActiveGroupSourceSlotValid[0]==1&&
        f.world.pc34ActiveGroupSourceSlot[0]>=0&&
        f.world.pc34ActiveGroupSourceSlot[0]<DM1_PC34_ACTIVE_GROUP_CAPACITY&&
        f.rawGroups[5]==f.world.pc34ActiveGroupSourceSlot[0]&&
        f.world.creatureAI[0].groupCells==f.groups[0].cells);
    rng = f.world.masterRng;
    RT_CHECK(queue_open_square(DM1_EVENT_TELEPORTER));
    {
        int rc = dispatch_transport();
        if (rc != 1 || f.world.pc34NativeTimelineFault)
            fprintf(stderr, "C08_LARGE_PILE rc%d fault%d count%d expectedObjects%d\n",
                rc, f.world.pc34NativeTimelineFault, f.world.timeline.count, PILE_COUNT);
        RT_CHECK(rc == 1 && !f.world.pc34NativeTimelineFault);
    }
    RT_CHECK(large_pile_group_owners(0, 1, 1) == 0 && large_pile_group_owners(0, 1, 0) == 1 &&
             f.groups[0].health[0] == 100 && rt_read(f.rawGroups + 6) == 100 && rt_ai_owners(&f) == 1);
    /* Enumerate every physical floor owner. The 14-bit bare identity, not
     * the 64-entry host diagnostic budget, bounds an intrusive source list. */
    for (int map = 0; map < 2; ++map) for (int x = 0; x < f.maps[map].width; ++x)
        for (int y = 0; y < f.maps[map].height; ++y) {
            unsigned short thing = F0511_DUNGEON_GetSquareFirstThing_Compat(
                &f.dungeon, &f.things, map, x, y);
            int steps = 0;
            while (thing != THING_NONE && thing != THING_ENDOFLIST && steps++ < SOURCE_BARE_IDENTITIES) {
                int type = THING_GET_TYPE(thing), index = THING_GET_INDEX(thing);
                if (type == THING_TYPE_JUNK) {
                    RT_CHECK(index >= 0 && index < PILE_COUNT && map == 0 && x == 1 && y == 0 &&
                             THING_GET_CELL(thing) == ((index + 1) & 3));
                    ++owners[index];
                }
                thing = F0512_DUNGEON_GetThingNext_Compat(&f.things, thing);
            }
            RT_CHECK(steps < SOURCE_BARE_IDENTITIES && thing == THING_ENDOFLIST);
        }
    for (int i = 0; i < PILE_COUNT; ++i)
        RT_CHECK(owners[i] == 1 && rt_read(rawJunk + i * 4) == junk[i].next &&
                 rt_read(rawJunk + i * 4 + 2) == (unsigned)((i & 3) << 14) &&
                 junk[i].type == 0 && junk[i].chargeCount == (i & 3));
    RT_CHECK(!memcmp(&rng, &f.world.masterRng, sizeof(rng)));
    puts("PASS native C08 large floor pile: group first, 70 source identities and rotated cells");
    return 1;
}
int main(void)
{
    return test_actual_c08_large_floor_pile()?0:1;
}
