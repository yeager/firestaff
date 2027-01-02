/* TIMELINE.C F0249: a pit opens under two Things. Both fall. With a Wizard Eye
 * above the pit the last one stays: F0249 counts the Things after the group,
 * but its walk begins at the group and spends one step on it. */
#include "dm1_v1_resident_tp_fixture.h"

static ResidentTpFixture f;
static struct DungeonJunk_Compat junk[2];
static unsigned char rawJunk[8];

static int junk_on(int map, int index)
{
    unsigned short thing = F0511_DUNGEON_GetSquareFirstThing_Compat(&f.dungeon, &f.things, map, 1, 1);
    for (int i = 0; i < 32 && thing != THING_ENDOFLIST && thing != THING_NONE; ++i) {
        if (THING_GET_TYPE(thing) == THING_TYPE_JUNK && THING_GET_INDEX(thing) == index) return 1;
        thing = F0512_DUNGEON_GetThingNext_Compat(&f.things, thing);
    }
    return 0;
}

static int open_pit(int flying)
{
    struct TickResult_Compat result;
    struct TimelineEvent_Compat event;
    const unsigned short first = THING_TYPE_JUNK << 10;
    RT_CHECK(rt_init(&f, 0));
    f.things.teleporterCount = f.things.thingCounts[1] = f.dungeon.header.thingCounts[1] = 0;
    f.maps[1].level = 1;
    f.squares[0][4] = (DUNGEON_ELEMENT_PIT << 5) | DUNGEON_SQUARE_MASK_THING_LIST;
    memset(junk, 0, sizeof(junk));
    memset(rawJunk, 0, sizeof(rawJunk));
    junk[0].next = (unsigned short)(first | 1);
    junk[1].next = THING_ENDOFLIST;
    for (int i = 0; i < 2; ++i) {
        junk[i].type = 6; /* COPPER COIN */
        rt_word(rawJunk + 4 * i, junk[i].next);
        rawJunk[4 * i + 2] = 6;
    }
    f.things.junks = junk;
    f.things.rawThingData[THING_TYPE_JUNK] = rawJunk;
    f.things.junkCount = f.things.thingCounts[THING_TYPE_JUNK] =
        f.dungeon.header.thingCounts[THING_TYPE_JUNK] = 2;
    if (flying) {
        f.heads[0] = THING_TYPE_GROUP << 10;
        f.groups[0].next = first;
        rt_group_raw(&f, 0);
    } else {
        f.heads[0] = first;
        f.groups[0].next = THING_NONE;
        rt_group_raw(&f, 0);
        f.world.creatureAICount = f.world.pc34ActiveGroupSourceCount = 0;
    }
    memset(&event, 0, sizeof(event));
    event.kind = TIMELINE_EVENT_SQUARE_STATE;
    event.fireAtTick = 101;
    event.mapX = event.mapY = 1;
    event.aux0 = DM1_EVENT_PIT;
    event.aux1 = DM1_EFFECT_SET;
    RT_CHECK(F0721_TIMELINE_Schedule_Compat(&f.world.timeline, &event));
    RT_CHECK(rt_dispatch(&f, 101, &result) == 1);
    RT_CHECK(rt_group_owners(&f, 0, 1, 1) == flying);
    RT_CHECK(!junk_on(0, 0) && junk_on(1, 0));
    RT_CHECK(junk_on(0, 1) == flying && junk_on(1, 1) == !flying);
    return 1;
}

int main(void)
{
    if (!open_pit(0) || !open_pit(1)) return 1;
    puts("PASS the last Thing stays over a pit that opens under a flying group");
    return 0;
}
