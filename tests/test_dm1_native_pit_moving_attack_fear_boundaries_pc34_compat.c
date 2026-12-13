/* Separate cold genuine ATTACK controls: successful fear/delay and fear15.
 * No runtime seed search, state repair or runtime expected-value planner. */
#include "dm1_v1_resident_tp_fixture.h"
#include "dm1_pc34_door_square_native_timeline.h"
#include "dm1_v1_c15_layout_pc34_compat.h"
#include "dm1_v1_movement_edition_policy_pc34_compat.h"
static ResidentTpFixture f;
static struct DungeonExplosion_Compat smokePool[2];
static unsigned char rawSmoke[8];
struct FearOracle { uint32_t seed; unsigned short hp[4]; int count,gate,delay,flee; };
/* GROUP.C F0191:958-965 and F0190:887-903; no runtime planner oracle. */
static unsigned literal_random(struct FearOracle* o,unsigned modulus)
{
    o->seed=o->seed*UINT32_C(0xBB40E62D)+UINT32_C(11);
    return ((o->seed>>8)&UINT32_C(0xffff))%modulus;
}
static void literal_fall(struct FearOracle* o,int includeFear,unsigned fear)
{
    for(int lane=3;lane>=0;--lane){
        unsigned damage=17+literal_random(o,6);
        if(o->hp[lane]<=damage){
            /* GROUP.C887: fear15 short-circuits BEFORE any RNG. */
            if(includeFear&&fear!=15u){
                unsigned adjusted=fear+(unsigned)o->count-1u;
                o->gate=(int)literal_random(o,16);
                if(adjusted<(unsigned)o->gate){
                    o->flee=1;o->delay=(int)literal_random(o,100u-4u*adjusted)+20;
                }
            }
            for(int j=lane;j<o->count;++j)o->hp[j]=o->hp[j+1];
            --o->count;
        }else o->hp[lane]=(unsigned short)(o->hp[lane]-damage);
    }
}
struct ColdCase { int type; unsigned properties; uint32_t seed; int success; };
static const struct ColdCase cases[2]={{10,0x5497,3074u,1},{18,0x7aff,2u,0}};
static int setup(const struct ColdCase* cold)
{
    struct TickResult_Compat result={0};
    RT_CHECK(rt_init(&f,0));
    /* Replace the cold C01->C04 source chain by the loaded C04 alone.
     * These are fixture declarations before F0196/F0195, not repairs. */
    f.things.teleporterCount=f.things.thingCounts[1]=f.dungeon.header.thingCounts[1]=0;
    f.heads[0]=THING_TYPE_GROUP<<10;
    f.squares[0][4]=(DUNGEON_ELEMENT_PIT<<5)|DUNGEON_SQUARE_MASK_THING_LIST;
    f.maps[0].level=0;f.maps[1].level=1;
    f.maps[0].allowedCreatureTypes[0]=f.maps[1].allowedCreatureTypes[0]=(unsigned char)cold->type;
    f.groups[0].creatureType=(unsigned char)cold->type;f.groups[0].count=3;
    f.groups[0].cells=0xe4;f.groups[0].direction=DIR_EAST;
    for(int i=0;i<4;i++)f.groups[0].health[i]=(unsigned short)(i==1?1:1000);
    rt_group_raw(&f,0);
    f.squares[0][7]=DUNGEON_ELEMENT_CORRIDOR<<5; /* Actual east sight/party tile. */
    f.world.party.mapX=2;f.world.party.mapY=1;
    f.world.party.champions[0].cell=0;
    f.world.party.champions[0].stamina.current=f.world.party.champions[0].stamina.maximum=500;
    f.world.party.champions[0].food=f.world.party.champions[0].water=1500;
    f.world.masterRng.seed=cold->seed;
    /* Armour18 fixed list has no random-drop flags. No C05/C06 rows:
     * each F0186 allocation fails before cell RNG (GROUP.C611-635). */
    RT_CHECK(!f.things.weaponCount&&!f.things.armourCount&&
        !f.things.thingCounts[5]&&!f.things.thingCounts[6]);
    /* Declared source-family policy before admission; this is a component
     * policy control, not an original-edition media/startup claim. */
    f.dungeon.dm1MoveExplosionLevitationPolicy=DM1_MOVE_EXPLOSION_LATER_LEVITATES;
    /* Genuine free C15 source rows, declared before native admission. */
    memset(smokePool,0,sizeof(smokePool));memset(rawSmoke,0xff,sizeof(rawSmoke));
    for(int i=0;i<2;i++){
        smokePool[i].next=THING_NONE;smokePool[i].type=127;
        smokePool[i].centered=1;smokePool[i].attack=255;
    }
    f.things.explosions=smokePool;f.things.rawThingData[15]=rawSmoke;
    f.things.explosionCount=f.things.thingCounts[15]=f.dungeon.header.thingCounts[15]=2;
    RT_CHECK(F0859_LIFECYCLE_Init_Compat(&f.world.lifecycle,&f.world.party));
    RT_CHECK(F0196_DM1_GROUP_InitializeActiveGroups_Compat(&f.world));
    RT_CHECK(F0730_TIMELINE_InitNativePC34_Compat(&f.world.timeline,100,32));
    memset(&result,0,sizeof(result));
    RT_CHECK(F0195_DM1_GROUP_AddAllActiveGroupsWithResult_Compat(&f.world,&result)==1);
    RT_CHECK(f.rawGroups[5]==0&&f.world.pc34ActiveGroupDirections[0]==0x55&&
        f.world.creatureAI[0].groupDirection==DIR_EAST&&f.world.creatureAI[0].groupCells==0xe4);
    return 1;
}
static int actual_attack_partial_death(const struct ColdCase* cold)
{
    struct TickInput_Compat input={0};struct TickResult_Compat result={0};
    DM1RuntimeContext_Compat context={0};
    struct DM1_Event_V1 source,smokeSource={0};struct TimelineEvent_Compat payload,event={0},smokeEvent={0};
    struct TimelineQueue_Compat before;
    struct FearOracle expected={0},withoutFear={0};
    uint32_t checkpointSeed=0;
    int physical=-1,laneEvents[4]={0},killedEvents=0,killedPhysical=-1,c09Physical=-1;
    int expectedSmokePhysical=-1,smokePhysical=-1,smokes=0;
    RT_CHECK(setup(cold));context.leaderHandThing=THING_NONE;input.command=CMD_NONE;
    /* Real GAMELOOP input phase advances100->101; no direct clock store.
     * Then actual C37 sees the adjacent party and owns ATTACK/fanout. */
    RT_CHECK(F0884_ORCH_ApplySourceFrameCommand_Compat(&f.world,&input,&result)==ORCH_OK);
    RT_CHECK(F0884_ORCH_EndSourceInputPhaseWithContext_Compat(&f.world,&result,NULL,NULL,NULL,&context)==ORCH_OK);
    RT_CHECK(f.world.gameTick==101&&f.world.timeline.nowTick==101);
    memset(&result,0,sizeof(result));
    RT_CHECK(F0887_ORCH_DispatchTimelineEventsWithContext_Compat(&f.world,&result,&context)==1);
    RT_CHECK(!f.world.pc34NativeTimelineFault&&f.groups[0].behavior==DM1_BEHAVIOR_ATTACK&&
        f.world.creatureAI[0].stateKind==AI_STATE_ATTACK&&f.rawGroups[5]==f.world.pc34ActiveGroupSourceSlot[0]);
    /* Require real future per-creature events, not fabricated source rows.
     * F0208 may choose aspect33..36 or behavior38..41 by actual deadlines. */
    for(int first=0;F0732_TIMELINE_NativeNextSlot_Compat(&f.world.timeline,first,&physical,&source,&payload);first=physical+1){
        if(source.type<33||source.type>41)continue;
        RT_CHECK(source.type!=37&&payload.kind==TIMELINE_EVENT_CREATURE_REACTION&&payload.aux0==0&&
            payload.mapIndex==0&&payload.mapX==1&&payload.mapY==1&&payload.fireAtTick>101);
        int lane=source.type<37?(int)source.type-33:(int)source.type-38;
        RT_CHECK(lane>=0&&lane<4);++laneEvents[lane];
        if(lane==1){++killedEvents;killedPhysical=physical;}
    }
    for(int lane=0;lane<4;lane++)RT_CHECK(laneEvents[lane]==1);
    RT_CHECK(killedEvents==1&&killedPhysical>=0);
    /* Read-only checkpoint after the real C37/fanout, before C09.
     * Properties are source data, checked independently of fear planners. */
    const struct CreatureBehaviorProfile_Compat* creature=
        F0890e_ORCH_GetCreatureProfileForWorld_Compat(&f.world,cold->type);
    RT_CHECK(creature&&(unsigned)creature->properties==cold->properties&&
        (creature->attributes&3)==0);
    checkpointSeed=expected.seed=f.world.masterRng.seed;expected.count=3;
    for(int lane=0;lane<4;++lane)expected.hp[lane]=f.groups[0].health[lane];
    withoutFear=expected;
    literal_fall(&expected,1,(cold->properties>>4)&15u);
    literal_fall(&withoutFear,0,(cold->properties>>4)&15u);
    RT_CHECK(expected.count==2);
    if(cold->success){
        /* Seed2+3*1024 preserves prefix RANDOM2/4 branches; source22
         * pre-fall draws yield1b9af4a0, gate15 and delay21 literally. */
        RT_CHECK(checkpointSeed==UINT32_C(0x1b9af4a0));
        RT_CHECK(expected.gate==15&&expected.flee==1&&expected.delay==21&&
            expected.seed!=withoutFear.seed);
    }else{
        RT_CHECK(((cold->properties>>4)&15u)==15u&&!expected.flee&&
            expected.delay==0&&expected.seed==withoutFear.seed&&
            !memcmp(expected.hp,withoutFear.hp,sizeof(expected.hp)));
    }
    before=f.world.timeline;
    event.kind=TIMELINE_EVENT_SQUARE_STATE;event.fireAtTick=101;event.mapIndex=0;
    event.mapX=event.mapY=1;event.aux0=DM1_EVENT_PIT;event.aux1=DM1_EFFECT_SET;event.aux4=1;
    RT_CHECK(F0890i_ORCH_ScheduleEventWithC14Rebase_Compat(&f.world,&event));
    for(int first=0;F0732_TIMELINE_NativeNextSlot_Compat(&f.world.timeline,first,&physical,&source,&payload);first=physical+1)
        if(source.type==DM1_EVENT_PIT){RT_CHECK(c09Physical<0&&payload.fireAtTick==101);c09Physical=physical;}
    RT_CHECK(c09Physical>=0&&c09Physical!=killedPhysical);
    /* Literal original algorithm: popC09 frees its physical row first;
     * GROUP.C861..884 then scans ascending source EVENT rows and frees
     * the dead lane's rows. Last actual deletion is the next LIFO birth. */
    expectedSmokePhysical=c09Physical;
    for(int slot=0;slot<before.capacity;slot++){
        const struct DM1_Event_V1* old=&before.nativePool.events[slot];
        if(old->type<=32||old->type>41||DM1_MAP_TIME_MAP(old->map_time)!=0||old->b_mapX!=1||old->b_mapY!=1)continue;
        unsigned lane=old->type<37?(unsigned)old->type-33u:(unsigned)old->type-38u;
        if(lane==1u)expectedSmokePhysical=slot;
    }
    RT_CHECK(expectedSmokePhysical==killedPhysical);
    memset(&result,0,sizeof(result));
    RT_CHECK(F0887_ORCH_DispatchTimelineEventsWithContext_Compat(&f.world,&result,&context)==1);
    RT_CHECK(!f.world.pc34NativeTimelineFault&&f.groups[0].count==2&&f.groups[0].cells==0x38&&
        f.rawGroups[5]==0x38&&rt_group_owners(&f,0,1,1)==0&&rt_group_owners(&f,1,1,1)==1&&rt_ai_owners(&f)==0);
    fprintf(stderr,"PIT_ATTACK_FEAR_BOUNDARY checkpoint%08x actual%08x expected%08x omitted%08x gate%d flee%d delay%d HP%u/%u/%u/%u expectedHP%u/%u/%u/%u\n",
        checkpointSeed,f.world.masterRng.seed,expected.seed,withoutFear.seed,
        expected.gate,expected.flee,expected.delay,f.groups[0].health[0],f.groups[0].health[1],f.groups[0].health[2],f.groups[0].health[3],
        expected.hp[0],expected.hp[1],expected.hp[2],expected.hp[3]);
    for(int lane=0;lane<4;++lane)RT_CHECK(f.groups[0].health[lane]==expected.hp[lane]);
    RT_CHECK(f.world.masterRng.seed==expected.seed);
    /* GROUP.C F0184:479-480 maps BOTH ATTACK6 and FLEE5 (>=4)
     * to WANDER on departure. Retired ACTIVE delay is not an endpoint. */
    RT_CHECK(f.groups[0].behavior==DM1_BEHAVIOR_WANDER);
    RT_CHECK((rt_read(f.rawGroups+14)&15u)==f.groups[0].behavior);
    RT_CHECK(f.groups[0].health[3]==f.groups[0].health[2]);
    for(int lane=0;lane<4;lane++)RT_CHECK(rt_read(f.rawGroups+6+2*lane)==f.groups[0].health[lane]);
    for(int first=0;F0732_TIMELINE_NativeNextSlot_Compat(&f.world.timeline,first,&physical,&source,&payload);first=physical+1)
        if(source.type==DM1_EVENT_EXPLOSION){smokePhysical=physical;smokeSource=source;smokeEvent=payload;++smokes;}
    fprintf(stderr,"PIT_ATTACK_EVENT_SLICE T%u fault%d killedPhysical%d C09physical%d sourceExpectedSmoke%d actualSmoke%d count%d\n",
        f.world.gameTick,f.world.pc34NativeTimelineFault,killedPhysical,c09Physical,expectedSmokePhysical,smokePhysical,smokes);
    RT_CHECK(smokes==1&&smokePhysical==expectedSmokePhysical);
    unsigned short thing=(unsigned short)(smokeSource.c_cell|((unsigned)smokeSource.c_effect<<8));
    int index=THING_GET_INDEX(thing),runtime=smokeEvent.aux0,owners=0;
    RT_CHECK(!smokeSource.priority&&smokeSource.map_time==DM1_MAP_TIME_MAKE(0,102)&&
        smokeSource.b_mapX==1&&smokeSource.b_mapY==1&&THING_GET_TYPE(thing)==THING_TYPE_EXPLOSION&&index<2&&THING_GET_CELL(thing)==1);
    RT_CHECK(smokeEvent.kind==TIMELINE_EVENT_EXPLOSION_ADVANCE&&smokeEvent.mapIndex==0&&smokeEvent.mapX==1&&smokeEvent.mapY==1&&
        smokeEvent.fireAtTick==102&&smokeEvent.cell==1&&smokeEvent.aux1==C040_EXPLOSION_SMOKE&&smokeEvent.aux2==110);
    RT_CHECK(smokePool[index].next!=THING_NONE&&smokePool[index].type==C040_EXPLOSION_SMOKE&&smokePool[index].attack==110&&
        !smokePool[index].centered&&rt_read(rawSmoke+4*index)==smokePool[index].next&&rawSmoke[4*index+2]==C040_EXPLOSION_SMOKE&&rawSmoke[4*index+3]==110);
    RT_CHECK(runtime>=0&&runtime<EXPLOSION_LIST_CAPACITY);
    const struct ExplosionInstance_Compat* live=&f.world.explosions.entries[runtime];
    RT_CHECK(live->reserved0&&live->explosionType==C040_EXPLOSION_SMOKE&&live->mapIndex==0&&live->mapX==1&&live->mapY==1&&
        live->cell==1&&!live->centered&&live->attack==110&&live->scheduledAtTick==102&&
        live->sourceC15Fingerprint==dm1_v1_c15_layout_fingerprint_pc34(rawSmoke+4*index,4u)&&
        (uint32_t)smokeEvent.aux3==live->sourceC15Fingerprint);
    for(int map=0;map<2;map++)for(int x=0;x<3;x++)for(int y=0;y<3;y++){
        unsigned short cursor=F0511_DUNGEON_GetSquareFirstThing_Compat(&f.dungeon,&f.things,map,x,y);int guard=0;
        while(cursor!=THING_NONE&&cursor!=THING_ENDOFLIST&&guard++<32){
            if((cursor&0x3fffu)==(thing&0x3fffu)){RT_CHECK(map==0&&x==1&&y==1&&cursor==thing);++owners;}
            cursor=F0512_DUNGEON_GetThingNext_Compat(&f.things,cursor);
        }
        RT_CHECK(cursor==THING_ENDOFLIST&&guard<32);
    }
    RT_CHECK(owners==1&&F0729a_TIMELINE_ValidateNativePC34_Compat(&f.world.timeline));
    return 1;
}
int main(void)
{
    for(int i=0;i<2;++i)if(!actual_attack_partial_death(&cases[i]))return 1;
    puts("PASS native moving ATTACK fear success and immunity controls");return 0;
}
