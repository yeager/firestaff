/* Source-only constructed C09: F0187 between two F0191 falls.
 * No engine RNG/helper is used as the expected-value oracle. */
#include "dm1_v1_resident_tp_fixture.h"
#include "dm1_pc34_door_square_native_timeline.h"
#include <stdint.h>
static ResidentTpFixture f;
static struct DungeonMapDesc_Compat maps[3];
static struct DungeonMapTiles_Compat tiles[3];
static unsigned char squares[3][9];
static unsigned short columns[9];
static struct DungeonJunk_Compat junk[8];
static unsigned char rawJunk[32];
static struct DungeonExplosion_Compat c15[2];
static unsigned char raw15[8];
struct SourceOracle {uint32_t seed;unsigned short hp[4];int count,drops,cells[2];};
/* Original F0027 LCG; GROUP F0191 uses RANDOM(6), F0186 uses masks2/4.
 * The starting seed is a read-only snapshot AFTER genuine F0195. */
static unsigned literal_random(struct SourceOracle *o,unsigned modulus)
{
    o->seed=o->seed*UINT32_C(0xBB40E62D)+UINT32_C(11);
    return ((o->seed>>8)&UINT32_C(0xffff))%modulus;
}
static void literal_fall(struct SourceOracle *o)
{
    int oldCount=o->count;
    for(int i=oldCount;i>=0;i--){
        unsigned damage=17+literal_random(o,6);
        if(o->hp[i]<=damage){
            for(int j=i;j<o->count;j++)o->hp[j]=o->hp[j+1];
            --o->count; /* This declared fixture never kills its last member. */
        }else o->hp[i]=(unsigned short)(o->hp[i]-damage);
    }
}
static int literalCell=1;
static void literal_slice(struct SourceOracle *o)
{
    int cell=literalCell;
    if(literal_random(o,4)==0)cell=(int)literal_random(o,4);
    o->cells[o->drops++]=cell;
}
static void literal_f0187(struct SourceOracle *o)
{
    /* DUNGEON.C G0251:776–779: one guaranteed C33, one RANDOM_DROP C33.
     * GROUP.C F0186:611 random-drop test precedes allocation/cell draws. */
    literal_slice(o);
    if(literal_random(o,2)==0)literal_slice(o);
}
static int setup(void)
{
    RT_CHECK(rt_init(&f,0));
    for(int map=0;map<3;map++){
        maps[map]=f.maps[map?1:0];maps[map].level=(unsigned char)map;
        maps[map].allowedCreatureTypes[0]=6;
        memset(squares[map],DUNGEON_ELEMENT_CORRIDOR<<5,9);
        tiles[map].squareData=squares[map];tiles[map].squareCount=9;
    }
    squares[0][4]=(DUNGEON_ELEMENT_PIT<<5)|DUNGEON_SQUARE_MASK_THING_LIST;
    squares[1][4]=(DUNGEON_ELEMENT_PIT<<5)|8; /* Second actual fall. */
    for(int i=0;i<9;i++)columns[i]=(unsigned short)(i>=2);
    f.dungeon.maps=maps;f.dungeon.tiles=tiles;f.dungeon.header.mapCount=3;
    f.dungeon.columnsCumulativeSquareFirstThingCount=columns;f.dungeon.dungeonColumnCount=9;
    f.things.teleporterCount=f.things.thingCounts[1]=f.dungeon.header.thingCounts[1]=0;
    f.heads[0]=THING_TYPE_GROUP<<10;
    f.groups[0].creatureType=6;f.groups[0].count=3;f.groups[0].cells=0xe4;f.groups[0].direction=DIR_EAST;
    for(int i=0;i<4;i++)f.groups[0].health[i]=(unsigned short)(i==1?1:1000);
    rt_group_raw(&f,0);
    memset(junk,0,sizeof(junk));memset(rawJunk,0,sizeof(rawJunk));
    for(int i=0;i<8;i++){junk[i].next=THING_NONE;rt_word(rawJunk+4*i,THING_NONE);}
    f.things.junks=junk;f.things.junkCount=f.things.thingCounts[10]=f.dungeon.header.thingCounts[10]=8;
    f.things.rawThingData[10]=rawJunk; /* Last three remain source-reserved bones slots. */
    memset(c15,0,sizeof(c15));memset(raw15,0xff,sizeof(raw15));
    for(int i=0;i<2;i++){c15[i].next=THING_NONE;c15[i].type=127;c15[i].centered=1;c15[i].attack=255;}
    f.things.explosions=c15;f.things.explosionCount=f.things.thingCounts[15]=f.dungeon.header.thingCounts[15]=2;
    f.things.rawThingData[15]=raw15;
    f.world.party.mapX=f.world.party.mapY=0;f.world.party.champions[0].cell=0;
    f.world.party.champions[0].stamina.current=f.world.party.champions[0].stamina.maximum=500;
    f.world.party.champions[0].food=f.world.party.champions[0].water=1500;
    f.world.masterRng.seed=2;
    RT_CHECK(F0859_LIFECYCLE_Init_Compat(&f.world.lifecycle,&f.world.party));
    RT_CHECK(F0196_DM1_GROUP_InitializeActiveGroups_Compat(&f.world));
    RT_CHECK(F0730_TIMELINE_InitNativePC34_Compat(&f.world.timeline,100,32));
    struct TickResult_Compat result={0};
    RT_CHECK(F0195_DM1_GROUP_AddAllActiveGroupsWithResult_Compat(&f.world,&result)==1);
    RT_CHECK(f.rawGroups[5]==f.world.pc34ActiveGroupSourceSlot[0]&&
        f.world.pc34ActiveGroupSourceSlotValid[0]&&f.world.pc34ActiveGroupDirections[0]==0x55&&
        f.world.creatureAI[0].groupDirection==DIR_EAST&&f.world.creatureAI[0].groupCells==0xe4);
    return 1;
}
static int actual_per_landing_drop(void)
{
    struct SourceOracle expected={0},late={0};
    struct TimelineEvent_Compat event={0},payload;
    struct DM1_Event_V1 source;
    struct TickResult_Compat result={0};DM1RuntimeContext_Compat context={0};
    int physical=-1,wandering=0,owners[2]={0};
    RT_CHECK(setup());
    expected.seed=f.world.masterRng.seed;expected.count=3;
    for(int i=0;i<4;i++)expected.hp[i]=(unsigned short)(i==1?1:1000);
    late=expected;
    literal_fall(&expected);RT_CHECK(expected.count==2);
    literal_f0187(&expected);literal_fall(&expected);
    literal_fall(&late);literal_fall(&late);literal_f0187(&late);
    /* A fixed declared sequence must actually distinguish the two orders.
     * Failure here is fixture admission, never permission to search seeds. */
    RT_CHECK(memcmp(expected.hp,late.hp,sizeof(expected.hp))!=0);
    event.kind=TIMELINE_EVENT_SQUARE_STATE;event.fireAtTick=100;
    event.mapX=event.mapY=1;event.aux0=DM1_EVENT_PIT;event.aux1=DM1_EFFECT_SET;event.aux4=1;
    RT_CHECK(F0890i_ORCH_ScheduleEventWithC14Rebase_Compat(&f.world,&event));
    context.leaderHandThing=THING_NONE;
    RT_CHECK(F0887_ORCH_DispatchTimelineEventsWithContext_Compat(&f.world,&result,&context)>=1);
    fprintf(stderr,"PIT_F0187_ORDER T%u fault%d count%d cells%02x actualHP%u/%u/%u/%u sourceHP%u/%u/%u/%u lateHP%u/%u/%u/%u RNG%08x/source%08x drops%d\n",
        f.world.gameTick,f.world.pc34NativeTimelineFault,f.groups[0].count,f.groups[0].cells,
        f.groups[0].health[0],f.groups[0].health[1],f.groups[0].health[2],f.groups[0].health[3],
        expected.hp[0],expected.hp[1],expected.hp[2],expected.hp[3],late.hp[0],late.hp[1],late.hp[2],late.hp[3],
        f.world.masterRng.seed,expected.seed,expected.drops);
    RT_CHECK(!f.world.pc34NativeTimelineFault&&f.groups[0].count==2&&f.groups[0].cells==0x38&&
        rt_group_owners(&f,0,1,1)==0&&rt_group_owners(&f,1,1,1)==0&&rt_group_owners(&f,2,1,1)==1&&rt_ai_owners(&f)==0);
    RT_CHECK(!memcmp(f.groups[0].health,expected.hp,sizeof(expected.hp)));
    RT_CHECK(f.world.masterRng.seed==expected.seed);
    for(int i=0;i<4;i++)RT_CHECK(rt_read(f.rawGroups+6+2*i)==expected.hp[i]);
    RT_CHECK(f.rawGroups[5]==0x38&&f.groups[0].direction==DIR_EAST);
    for(int map=0;map<3;map++)for(int x=0;x<3;x++)for(int y=0;y<3;y++){
        unsigned short cursor=F0511_DUNGEON_GetSquareFirstThing_Compat(&f.dungeon,&f.things,map,x,y);int guard=0;
        while(cursor!=THING_NONE&&cursor!=THING_ENDOFLIST&&guard++<32){
            if(THING_GET_TYPE(cursor)==THING_TYPE_JUNK){
                int index=THING_GET_INDEX(cursor);
                RT_CHECK(index<expected.drops&&map==2&&x==1&&y==1&&THING_GET_CELL(cursor)==(unsigned)expected.cells[index]);
                ++owners[index];
            }
            cursor=F0512_DUNGEON_GetThingNext_Compat(&f.things,cursor);
        }
        RT_CHECK(cursor==THING_ENDOFLIST&&guard<32);
    }
    for(int i=0;i<8;i++){
        if(i<expected.drops)RT_CHECK(owners[i]==1&&junk[i].next!=THING_NONE&&junk[i].type==33&&
            rt_read(rawJunk+4*i)==junk[i].next&&(rawJunk[4*i+2]&127)==33);
        else RT_CHECK(junk[i].next==THING_NONE&&rt_read(rawJunk+4*i)==THING_NONE);
    }
    for(int first=0;F0732_TIMELINE_NativeNextSlot_Compat(&f.world.timeline,first,&physical,&source,&payload);first=physical+1)
        if(source.type==37&&payload.aux0==0){RT_CHECK(payload.mapIndex==2&&payload.mapX==1&&payload.mapY==1);++wandering;}
    RT_CHECK(wandering==1&&F0729a_TIMELINE_ValidateNativePC34_Compat(&f.world.timeline));
    return 1;
}
/* MOVESENS.C F0267:657-662: a lone creature that dies in the fall drops its
 * fixed possessions on the landing map through F0188, not through F0187.
 * The open pit there takes them one level further down.
 * F0145 takes the Cells byte there for cells, although it still holds the
 * ACTIVE_GROUP number 0: the creature stood in cell 2, its things lie in 0. */
static int actual_lone_death_drop(void)
{
    struct SourceOracle expected={0};
    struct TimelineEvent_Compat event={0};
    struct TickResult_Compat result={0};DM1RuntimeContext_Compat context={0};
    int found=0;
    RT_CHECK(setup());
    f.groups[0].count=0;f.groups[0].cells=2;f.groups[0].health[0]=1;
    f.world.creatureAI[0].groupCells=2;rt_group_raw(&f,0);
    f.rawGroups[5]=(unsigned char)f.world.pc34ActiveGroupSourceSlot[0];
    RT_CHECK(f.rawGroups[5]==0);
    expected.seed=f.world.masterRng.seed;
    (void)literal_random(&expected,6); /* F0191 */
    literalCell=0;literal_f0187(&expected);literalCell=1;
    event.kind=TIMELINE_EVENT_SQUARE_STATE;event.fireAtTick=100;
    event.mapX=event.mapY=1;event.aux0=DM1_EVENT_PIT;event.aux1=DM1_EFFECT_SET;event.aux4=1;
    RT_CHECK(F0890i_ORCH_ScheduleEventWithC14Rebase_Compat(&f.world,&event));
    context.leaderHandThing=THING_NONE;
    RT_CHECK(F0887_ORCH_DispatchTimelineEventsWithContext_Compat(&f.world,&result,&context)>=1);
    fprintf(stderr,"LONE_DEATH fault%d owners%d RNG%08x/source%08x drops%d\n",
        f.world.pc34NativeTimelineFault,rt_ai_owners(&f),f.world.masterRng.seed,expected.seed,expected.drops);
    RT_CHECK(!f.world.pc34NativeTimelineFault&&rt_ai_owners(&f)==0);
    for(int map=0;map<3;map++)RT_CHECK(rt_group_owners(&f,map,1,1)==0);
    RT_CHECK(f.world.masterRng.seed==expected.seed);
    for(unsigned short cursor=F0511_DUNGEON_GetSquareFirstThing_Compat(&f.dungeon,&f.things,2,1,1);
        cursor!=THING_NONE&&cursor!=THING_ENDOFLIST;cursor=F0512_DUNGEON_GetThingNext_Compat(&f.things,cursor)){
        if(THING_GET_TYPE(cursor)!=THING_TYPE_JUNK)continue;
        RT_CHECK((int)THING_GET_INDEX(cursor)==found&&found<expected.drops);
        RT_CHECK(THING_GET_CELL(cursor)==(unsigned)expected.cells[found]&&junk[found].type==33);
        ++found;
    }
    RT_CHECK(found==expected.drops&&found>=1);
    return 1;
}
int main(void)
{
    if(!actual_lone_death_drop())return 1;
    if(!actual_per_landing_drop())return 1;
    puts("PASS actual native C09 per-landing F0187 interleaving");return 0;
}
