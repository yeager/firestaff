/* Synthetic native owner contracts; no original-media parity claim. */
#include "dm1_v1_resident_tp_fixture.h"
#include "dm1_v1_f0267_group_physical_pc34_compat.h"
#include "dm1_v1_sound_pc34_compat.h"
static ResidentTpFixture f;
static struct TickResult_Compat result;
static DM1RuntimeContext_Compat context;
static DM1SourceSoundRuntime_Compat audio;
static int requests;
static int source_sound(void *owner,struct GameWorld_Compat *world,const DM1SourceSoundRequest_Compat *request)
{
    RT_CHECK(owner==&f&&world==&f.world&&request->gameTick==world->gameTick);
    ++requests;return 1;
}
static int move_to(int x,int y,int *native)
{
    DM1_F0267GroupPhysicalRequestPc34 in;
    memset(&in,0,sizeof(in));memset(&result,0,sizeof(result));
    in.groupThing=THING_TYPE_GROUP<<10;in.sourceMapX=in.sourceMapY=1;
    in.destinationMapX=x;in.destinationMapY=y;
    return F0267_DM1_GROUP_MovePhysicalWithContext_Compat(&f.world,&in,&result,context.sourceSoundRuntime?&context:NULL,native);
}
static int ordinary(void)
{
    int native=-1;struct RngState_Compat rng;
    RT_CHECK(rt_init(&f,0));rng=f.world.masterRng;
    RT_CHECK(move_to(1,0,&native));RT_CHECK(native==0);
    RT_CHECK(rt_group_owners(&f,0,1,1)==0&&rt_group_owners(&f,0,1,0)==1);
    RT_CHECK(f.world.creatureAI[0].groupMapX==1&&f.world.creatureAI[0].groupMapY==0);
    RT_CHECK(f.world.pc34ActiveGroupHistory[0].lastMoveTime==40);
    (void)F0732_COMBAT_RngRandom_Compat(&rng,65536); /* MOVESENS.C F0266:273 */
    RT_CHECK(f.world.timeline.count==0&&!memcmp(&f.world.masterRng,&rng,sizeof(rng)));
    RT_CHECK(F0180_DM1_GROUP_StartWanderingOnLoadedChain_Compat(&f.world,THING_TYPE_GROUP<<10,0,1,0));
    RT_CHECK(rt_reactions(&f,0,1,0)==1);
    RT_CHECK(f.world.timeline.events[0].fireAtTick==101);
    return 1;
}
static int occupied(void)
{
    int native=-1;
    RT_CHECK(rt_init(&f,0));f.world.party.mapX=1;f.world.party.mapY=0;
    RT_CHECK(rt_reaction(&f,110,DM1_EVENT_UPDATE_BEHAVIOR_GROUP,1,1,0));
    RT_CHECK(move_to(1,0,&native));RT_CHECK(native==1);
    RT_CHECK(rt_group_owners(&f,0,1,1)==0&&rt_group_owners(&f,0,1,0)==0);
    RT_CHECK(rt_ai_owners(&f)==0&&rt_reactions(&f,0,1,1)==0);
    RT_CHECK(f.world.timeline.count==1);
    RT_CHECK(f.world.timeline.events[0].kind==TIMELINE_EVENT_MOVE_GROUP_SILENT);
    RT_CHECK(f.world.timeline.events[0].fireAtTick==105);
    RT_CHECK(f.world.timeline.events[0].mapX==1&&f.world.timeline.events[0].mapY==0);
    RT_CHECK(f.groups[0].next==THING_ENDOFLIST&&rt_read(f.rawGroups)==THING_ENDOFLIST);
    return 1;
}
static int attacking_tp(void)
{
    int native=-1;
    RT_CHECK(rt_init(&f,0));
    /* Open the real source C01: requested destination is its own source
     * square, final owner is the actual TP destination (1,0). */
    f.squares[0][4]|=8;f.groups[0].behavior=DM1_BEHAVIOR_ATTACK;
    f.world.creatureAI[0].aspect[0]=0x92;rt_group_raw(&f,0);
    RT_CHECK(rt_reaction(&f,110,DM1_EVENT_UPDATE_BEHAVIOR_GROUP,1,1,0));
    RT_CHECK(move_to(1,1,&native));RT_CHECK(native==1);
    RT_CHECK(rt_group_owners(&f,0,1,0)==1&&rt_group_owners(&f,0,1,1)==0);
    RT_CHECK(!(f.world.creatureAI[0].aspect[0]&0x80));
    RT_CHECK(f.groups[0].behavior==DM1_BEHAVIOR_WANDER&&rt_reactions(&f,0,1,1)==0);
    RT_CHECK(rt_reactions(&f,0,1,0)==1);
    return 1;
}
static ResidentTpFixture beforeInvalid;
static int rejects_unchanged(void)
{
    int native=99;beforeInvalid=f;
    RT_CHECK(!move_to(1,0,&native)&&native==-1);
    RT_CHECK(!memcmp(&beforeInvalid,&f,sizeof(f)));return 1;
}
static int invalid_owner(void)
{
    RT_CHECK(rt_init(&f,0));f.world.pc34ActiveGroupSourceSlotValid[0]=0;RT_CHECK(rejects_unchanged());
    RT_CHECK(rt_init(&f,0));f.world.pc34ActiveGroupSourceSlot[0]=DM1_PC34_ACTIVE_GROUP_CAPACITY;RT_CHECK(rejects_unchanged());
    RT_CHECK(rt_init(&f,0));f.world.creatureAICount=GAMEWORLD_CREATURE_AI_CAPACITY+1;RT_CHECK(rejects_unchanged());
    RT_CHECK(rt_init(&f,0));f.world.creatureAICount=f.world.pc34ActiveGroupSourceCount=2;
    f.world.creatureAI[1]=f.world.creatureAI[0];f.world.pc34ActiveGroupSourceSlotValid[1]=1;
    f.world.pc34ActiveGroupSourceSlot[1]=3;RT_CHECK(rejects_unchanged());
    RT_CHECK(rt_init(&f,0));f.dungeon.columnsCumulativeSquareFirstThingCount=NULL;RT_CHECK(rejects_unchanged());
    RT_CHECK(rt_init(&f,0));f.columns[2]++;RT_CHECK(rejects_unchanged());
    RT_CHECK(rt_init(&f,0));f.dungeon.header.squareFirstThingCount--;RT_CHECK(rejects_unchanged());
    RT_CHECK(rt_init(&f,0));f.dungeon.tilesLoaded=0;RT_CHECK(rejects_unchanged());
    RT_CHECK(rt_init(&f,0));f.tiles[0].squareCount=1;RT_CHECK(rejects_unchanged());
    RT_CHECK(rt_init(&f,0));f.rawGroups[6]++;RT_CHECK(rejects_unchanged());
    /* Malformed source: F0175 must not select a different C04 than the
     * explicit request. This does not reject a legitimate occupied DEST. */
    RT_CHECK(rt_init(&f,0));f.groups[1]=f.groups[0];rt_group_raw(&f,1);
    f.things.groupCount=f.things.thingCounts[4]=f.dungeon.header.thingCounts[4]=2;
    RT_CHECK(F0514_DUNGEON_LinkThingToList_Compat(&f.dungeon,&f.things,(THING_TYPE_GROUP<<10)|1,THING_ENDOFLIST,0,1,1));
    RT_CHECK(rejects_unchanged());
    return 1;
}
static struct DungeonSensor_Compat sensors[2];
static unsigned char rawSensors[16];
static void sensor_raw(int i)
{
    const struct DungeonSensor_Compat *s=sensors+i;unsigned char *r=rawSensors+8*i;
    rt_word(r,s->next);rt_word(r+2,s->sensorType|((unsigned)s->sensorData<<7));
    rt_word(r+4,(s->effect<<3)|(s->audible<<6)|(s->value<<7));
    rt_word(r+6,(s->targetMapX<<6)|(s->targetMapY<<11));
}
static int sensor_fixture(void)
{
    RT_CHECK(rt_init(&f,0));memset(&context,0,sizeof(context));
    f.groups[0].creatureType=CREATURE_TYPE_TROLIN;rt_group_raw(&f,0);
    f.world.creatureAI[0].creatureType=CREATURE_TYPE_TROLIN;
    for(int m=0;m<2;m++)f.maps[m].allowedCreatureTypes[0]=CREATURE_TYPE_TROLIN;
    f.squares[0][1]=DUNGEON_ELEMENT_CORRIDOR<<5;
    memset(sensors,0,sizeof(sensors));memset(rawSensors,0,sizeof(rawSensors));
    f.things.sensors=sensors;f.things.sensorCount=f.things.thingCounts[3]=f.dungeon.header.thingCounts[3]=2;
    f.things.rawThingData[3]=rawSensors;
    for(int i=0;i<2;i++){
        sensors[i].next=THING_ENDOFLIST;sensors[i].sensorType=DM1_SENSOR_FLOOR_CREATURE;
        sensors[i].effect=DM1_EFFECT_HOLD;sensors[i].audible=1;sensors[i].value=3;
        sensors[i].targetMapY=i;sensor_raw(i);
        RT_CHECK(F0514_DUNGEON_LinkThingToList_Compat(&f.dungeon,&f.things,
            (THING_TYPE_SENSOR<<10)|i,THING_ENDOFLIST,0,1,1-i));
    }
    requests=0;audio.user=&f;audio.request=source_sound;
    context.sourceSoundRuntime=&audio;
    context.projectileSourceProfileBound=1;context.projectileSourceProfile=DM1_F0216_SOURCE_PC34;
    return 1;
}
static int sensors_and_sound(void)
{
    int native=-1,found[2]={0};struct RngState_Compat rng;
    RT_CHECK(sensor_fixture());rng=f.world.masterRng;
    RT_CHECK(move_to(1,0,&native)&&native==0);
    RT_CHECK(rt_group_owners(&f,0,1,0)==1&&requests>=2);
    for(int i=0;i<f.world.timeline.count;i++){
        const struct TimelineEvent_Compat *e=f.world.timeline.events+i;
        if(e->kind==TIMELINE_EVENT_SQUARE_STATE&&e->fireAtTick==103&&e->mapX==0&&e->mapY>=0&&e->mapY<=1){
            RT_CHECK(e->aux1==(e->mapY?DM1_EFFECT_SET:DM1_EFFECT_CLEAR));++found[e->mapY];
        }
    }
    RT_CHECK(found[0]==1&&found[1]==1);
    (void)F0732_COMBAT_RngRandom_Compat(&rng,65536); /* F0266:273 */
    RT_CHECK(!memcmp(&rng,&f.world.masterRng,sizeof(rng)));
    memset(&context,0,sizeof(context));return 1;
}
/* Imported native pending timer fixture. F0212 creates the complete physical,
 * raw/decoded/runtime C14 owner. Only its initial loaded due-time is chosen
 * below, consistently in queue+runtime; no expected post-move state is set. */
static int pending_c14(void)
{
    int i;RT_CHECK(rt_launch(&f));i=rt_c49_index(&f);RT_CHECK(i==0);
    f.world.timeline.events[i].fireAtTick=120;
    f.world.projectiles.entries[0].scheduledAtTick=120;
    RT_CHECK(f.c14.eventIndex==0&&rt_read(f.rawC14+6)==0);
    return 1;
}
typedef struct {
    struct DungeonProjectile_Compat typed;
    struct ProjectileList_Compat runtime;
    struct TimelineEvent_Compat event;
    unsigned char raw[8];
    struct RngState_Compat master;
    unsigned tick;
} C14Before;
static int c14_owners(void)
{
    int count=0;
    for(int m=0;m<f.dungeon.header.mapCount;m++)for(int x=0;x<f.maps[m].width;x++)for(int y=0;y<f.maps[m].height;y++){
        unsigned short t=F0511_DUNGEON_GetSquareFirstThing_Compat(&f.dungeon,&f.things,m,x,y);int steps=0;
        while(t!=THING_NONE&&t!=THING_ENDOFLIST&&steps++<64){
            if(THING_GET_TYPE(t)==THING_TYPE_PROJECTILE&&THING_GET_INDEX(t)==0)++count;
            t=F0512_DUNGEON_GetThingNext_Compat(&f.things,t);
        }
        if(steps>=64)return -1;
    }
    return count;
}
static int c14_snapshot(C14Before *b)
{
    int i=rt_c49_index(&f);RT_CHECK(i>=0&&c14_owners()==1);
    RT_CHECK(f.c14.eventIndex==i&&rt_read(f.rawC14+6)==(unsigned)i);
    b->typed=f.c14;b->runtime=f.world.projectiles;b->event=f.world.timeline.events[i];
    memcpy(b->raw,f.rawC14,8);b->master=f.world.masterRng;b->tick=f.world.gameTick;return 1;
}
static int c14_preserved(const C14Before *b,int expectedIndex)
{
    struct DungeonProjectile_Compat expected=b->typed;unsigned char raw[8];
    expected.eventIndex=(unsigned short)expectedIndex;memcpy(raw,b->raw,8);rt_word(raw+6,(unsigned)expectedIndex);
    RT_CHECK(rt_c49_index(&f)==expectedIndex&&c14_owners()==1);
    RT_CHECK(!memcmp(&expected,&f.c14,sizeof(expected))&&!memcmp(raw,f.rawC14,8));
    RT_CHECK(!memcmp(&b->runtime,&f.world.projectiles,sizeof(b->runtime)));
    RT_CHECK(!memcmp(&b->event,&f.world.timeline.events[expectedIndex],sizeof(b->event)));
    RT_CHECK(!memcmp(&b->master,&f.world.masterRng,sizeof(b->master)));
    RT_CHECK(f.world.gameTick==b->tick);return 1;
}
static int f0180_tie(void)
{
    C14Before before;struct TimelineEvent_Compat first;
    RT_CHECK(rt_init(&f,1)&&rt_launch(&f)&&rt_dispatch(&f,101,&result));
    RT_CHECK(rt_c49_index(&f)==0&&f.world.timeline.events[0].fireAtTick==104);
    /* Both C37@102 rows below come from the REAL newly reviewed F0180.
     * Their equal source type/priority/time retains insertion order. The
     * genuine later C49@104 must physically move from index1 to index2. */
    RT_CHECK(F0180_DM1_GROUP_StartWanderingOnLoadedChain_Compat(&f.world,THING_TYPE_GROUP<<10,0,1,1));
    RT_CHECK(f.world.timeline.count==2&&rt_c49_index(&f)==1);first=f.world.timeline.events[0];
    RT_CHECK(first.kind==TIMELINE_EVENT_CREATURE_REACTION&&first.fireAtTick==102&&first.aux2==37);
    RT_CHECK(c14_snapshot(&before));
    RT_CHECK(F0180_DM1_GROUP_StartWanderingOnLoadedChain_Compat(&f.world,THING_TYPE_GROUP<<10,0,1,1));
    RT_CHECK(f.world.timeline.count==3&&!memcmp(&first,&f.world.timeline.events[0],sizeof(first)));
    RT_CHECK(!memcmp(&first,&f.world.timeline.events[1],sizeof(first)));
    RT_CHECK(c14_preserved(&before,2));
    RT_CHECK(rt_group_owners(&f,0,1,1)==1&&rt_ai_owners(&f)==1);return 1;
}
static int occupied_c60_loaded_pending(void)
{
    C14Before before;DM1_F0267GroupPhysicalRequestPc34 move;int native=-1;
    RT_CHECK(rt_init(&f,1)&&rt_launch(&f)&&rt_dispatch(&f,101,&result));
    RT_CHECK(rt_c49_index(&f)==0&&f.world.timeline.events[0].fireAtTick==104);
    /* Explicit coherent imported pending-flight fixture, not elapsed time,
     * producer scheduling, oracle return injection or authentic save claim. */
    f.world.timeline.events[0].fireAtTick=120;
    f.world.projectiles.entries[0].scheduledAtTick=120;
    f.world.party.mapX=1;f.world.party.mapY=0;
    RT_CHECK(c14_snapshot(&before));memset(&move,0,sizeof(move));memset(&result,0,sizeof(result));
    move.groupThing=THING_TYPE_GROUP<<10;move.sourceMapX=move.sourceMapY=1;
    move.destinationMapX=1;move.destinationMapY=0;
    RT_CHECK(F0267_DM1_GROUP_MovePhysicalWithContext_Compat(&f.world,&move,&result,NULL,&native));
    RT_CHECK(native==1&&f.world.timeline.count==2);
    RT_CHECK(f.world.timeline.events[0].kind==TIMELINE_EVENT_MOVE_GROUP_SILENT&&f.world.timeline.events[0].fireAtTick==106);
    RT_CHECK(f.world.timeline.events[0].mapIndex==0&&f.world.timeline.events[0].mapX==1&&f.world.timeline.events[0].mapY==0);
    RT_CHECK(f.world.timeline.events[0].aux0==0&&f.world.timeline.events[0].aux2==60);
    RT_CHECK(rt_group_owners(&f,0,1,1)==0&&rt_group_owners(&f,0,1,0)==0&&rt_ai_owners(&f)==0);
    RT_CHECK(f.groups[0].next==THING_ENDOFLIST&&rt_read(f.rawGroups)==THING_ENDOFLIST);
    (void)F0732_COMBAT_RngRandom_Compat(&before.master,65536); /* F0266:273 */
    RT_CHECK(c14_preserved(&before,1));return 1;
}
static int sound_reject(void)
{
    int native=-1;unsigned short heads[8],columns[7];struct RngState_Compat rng;
    RT_CHECK(sensor_fixture());memcpy(heads,f.heads,sizeof(heads));memcpy(columns,f.columns,sizeof(columns));rng=f.world.masterRng;
    audio.request=NULL;
    RT_CHECK(!move_to(1,0,&native)&&native==-1);
    RT_CHECK(rt_group_owners(&f,0,1,1)==1&&rt_group_owners(&f,0,1,0)==0);
    RT_CHECK(!memcmp(heads,f.heads,sizeof(heads))&&!memcmp(columns,f.columns,sizeof(columns)));
    (void)F0732_COMBAT_RngRandom_Compat(&rng,65536); /* F0266:273 came first */
    RT_CHECK(!memcmp(&rng,&f.world.masterRng,sizeof(rng)));
    memset(&context,0,sizeof(context));return 1;
}
static int queue_full(void)
{
    int native=-1;struct TimelineQueue_Compat before;struct TimelineEvent_Compat event;
    struct RngState_Compat rng;
    RT_CHECK(sensor_fixture());memset(&event,0,sizeof(event));
    event.kind=TIMELINE_EVENT_SQUARE_STATE;event.aux0=DM1_EVENT_CORRIDOR;
    for(int i=0;i<TIMELINE_QUEUE_CAPACITY;i++){
        event.fireAtTick=1000u+(unsigned)i;RT_CHECK(F0721_TIMELINE_Schedule_Compat(&f.world.timeline,&event));
    }
    before=f.world.timeline;rng=f.world.masterRng;
    RT_CHECK(!move_to(1,0,&native)&&native==-1);
    (void)F0732_COMBAT_RngRandom_Compat(&rng,65536);
    RT_CHECK(rt_group_owners(&f,0,1,1)==1&&rt_group_owners(&f,0,1,0)==0);
    RT_CHECK(!memcmp(&before,&f.world.timeline,sizeof(before))&&!memcmp(&rng,&f.world.masterRng,sizeof(rng)));
    memset(&context,0,sizeof(context));return 1;
}
static int f0180_full(void)
{
    struct TimelineEvent_Compat event;struct TimelineQueue_Compat before;
    struct DungeonGroup_Compat group;struct CreatureAIState_Compat active;
    struct RngState_Compat rng;unsigned char raw[16];
    RT_CHECK(rt_init(&f,0));f.groups[0].behavior=DM1_BEHAVIOR_ATTACK;rt_group_raw(&f,0);
    memset(&event,0,sizeof(event));event.kind=TIMELINE_EVENT_SQUARE_STATE;event.aux0=DM1_EVENT_CORRIDOR;
    for(int i=0;i<TIMELINE_QUEUE_CAPACITY;i++){event.fireAtTick=1000u+(unsigned)i;RT_CHECK(F0721_TIMELINE_Schedule_Compat(&f.world.timeline,&event));}
    before=f.world.timeline;group=f.groups[0];active=f.world.creatureAI[0];rng=f.world.masterRng;memcpy(raw,f.rawGroups,16);
    RT_CHECK(!F0180_DM1_GROUP_StartWanderingOnLoadedChain_Compat(&f.world,THING_TYPE_GROUP<<10,0,1,1));
    RT_CHECK(!memcmp(&before,&f.world.timeline,sizeof(before))&&!memcmp(&group,f.groups,sizeof(group)));
    RT_CHECK(!memcmp(&active,f.world.creatureAI,sizeof(active))&&!memcmp(raw,f.rawGroups,16));
    RT_CHECK(!memcmp(&rng,&f.world.masterRng,sizeof(rng)));return 1;
}
static int malformed_c14(void)
{
    struct TimelineQueue_Compat before;struct DungeonGroup_Compat group;
    struct CreatureAIState_Compat active;struct RngState_Compat rng;unsigned char raw[16];
    RT_CHECK(rt_init(&f,0));RT_CHECK(pending_c14());
    f.groups[0].behavior=DM1_BEHAVIOR_ATTACK;rt_group_raw(&f,0);
    f.world.projectiles.entries[0].scheduledAtTick++;
    before=f.world.timeline;group=f.groups[0];active=f.world.creatureAI[0];rng=f.world.masterRng;memcpy(raw,f.rawGroups,16);
    RT_CHECK(!F0180_DM1_GROUP_StartWanderingOnLoadedChain_Compat(&f.world,THING_TYPE_GROUP<<10,0,1,1));
    RT_CHECK(!memcmp(&before,&f.world.timeline,sizeof(before))&&!memcmp(&group,f.groups,sizeof(group)));
    RT_CHECK(!memcmp(&active,f.world.creatureAI,sizeof(active))&&!memcmp(raw,f.rawGroups,16));
    RT_CHECK(!memcmp(&rng,&f.world.masterRng,sizeof(rng)));return 1;
}
/* Constructed public owner APIs, not M11 Chaos escape or media proof.
 * GROUP.C F0183:434-435 owns raw5=ACTIVE slot; typed formation stays255. */
static int admitted_native_owner(void)
{
    struct TickResult_Compat boot = {0};

    RT_CHECK(rt_init(&f, 0));
    /* Discard the fixture's manual ACTIVE state before genuine admission. */
    RT_CHECK(F0196_DM1_GROUP_InitializeActiveGroups_Compat(&f.world));
    RT_CHECK(F0730_TIMELINE_InitNativePC34_Compat(&f.world.timeline, 100, 8));
    f.world.party.mapX = 0;
    f.world.party.mapY = 0;
    RT_CHECK(F0195_DM1_GROUP_AddAllActiveGroupsWithResult_Compat(&f.world, &boot) == 1);
    RT_CHECK(F0729a_TIMELINE_ValidateNativePC34_Compat(&f.world.timeline));
    RT_CHECK(f.world.creatureAICount == 1 && f.world.pc34ActiveGroupSourceCount == 1);
    RT_CHECK(f.world.pc34ActiveGroupSourceSlotValid[0] == 1 &&
             f.world.pc34ActiveGroupSourceSlot[0] == 0 && f.rawGroups[5] == 0);
    RT_CHECK(f.groups[0].cells == 255 && f.world.creatureAI[0].groupCells == 255);
    RT_CHECK(rt_group_owners(&f, 0, 1, 1) == 1 && rt_ai_owners(&f) == 1);
    memset(&context, 0, sizeof(context));
    return 1;
}

static int native_loaded_union_owner(void)
{
    struct RngState_Compat rng;
    int sourceReturn = -1;
    int produced = 0;

    RT_CHECK(admitted_native_owner());
    rng = f.world.masterRng;
    RT_CHECK(F0180_DM1_GROUP_StartWanderingOnLoadedChain_Compat(
        &f.world, THING_TYPE_GROUP << 10, 0, 1, 1));
    RT_CHECK(move_to(1, 0, &sourceReturn) && sourceReturn == 0);
    RT_CHECK(rt_group_owners(&f, 0, 1, 1) == 0 && rt_group_owners(&f, 0, 1, 0) == 1);
    RT_CHECK(rt_ai_owners(&f) == 1 && f.world.creatureAI[0].groupMapX == 1 &&
             f.world.creatureAI[0].groupMapY == 0);
    RT_CHECK(f.rawGroups[5] == 0 && f.groups[0].cells == 255 &&
             f.world.creatureAI[0].groupCells == 255);
    RT_CHECK(F0180_DM1_GROUP_StartWanderingOnLoadedChain_Compat(
        &f.world, THING_TYPE_GROUP << 10, 0, 1, 0));
    for (int first = 0, slot = -1; first < 8; first = slot + 1) {
        struct DM1_Event_V1 source;
        struct TimelineEvent_Compat payload;
        if (!F0732_TIMELINE_NativeNextSlot_Compat(
                &f.world.timeline, first, &slot, &source, &payload)) break;
        produced += source.type == DM1_EVENT_UPDATE_BEHAVIOR_GROUP &&
                    source.map_time == DM1_MAP_TIME_MAKE(0, 101) &&
                    source.b_mapX == 1 && source.b_mapY == 0 &&
                    payload.kind == TIMELINE_EVENT_CREATURE_REACTION && payload.aux0 == 0;
    }
    RT_CHECK(produced == 1 && F0729a_TIMELINE_ValidateNativePC34_Compat(&f.world.timeline));
    (void)F0732_COMBAT_RngRandom_Compat(&rng, 65536); /* F0266:273 */
    RT_CHECK(!memcmp(&rng, &f.world.masterRng, sizeof(rng)));
    return 1;
}

static int native_loaded_bad_slot_rejected(void)
{
    static ResidentTpFixture before;
    int sourceReturn = -1;

    RT_CHECK(admitted_native_owner());
    /* Fault input only: keep actual floor, raw/typed group and health intact. */
    f.world.pc34ActiveGroupSourceSlot[0] = DM1_PC34_ACTIVE_GROUP_CAPACITY;
    memcpy(&before, &f, sizeof(before));
    RT_CHECK(!F0180_DM1_GROUP_StartWanderingOnLoadedChain_Compat(
        &f.world, THING_TYPE_GROUP << 10, 0, 1, 1));
    RT_CHECK(!memcmp(&before, &f, sizeof(f)));
    RT_CHECK(!move_to(1, 0, &sourceReturn) && sourceReturn == -1);
    RT_CHECK(!memcmp(&before, &f, sizeof(f)));
    return 1;
}

/* Native deferred ownership: all pose/raw/TP declarations below precede
 * F0195. After admission only real F0267, frame input and timeline pop act. */
static int deferred_buzzes, deferred_bad_sound;
static int deferred_sound(void *owner,struct GameWorld_Compat *world,
                          const DM1SourceSoundRequest_Compat *request)
{
    if(owner!=&f || world!=&f.world || request->gameTick!=world->gameTick) {
        deferred_bad_sound=1;return 0;
    }
    if(request->soundIndex==DM1_SND_BUZZ) {
        ++deferred_buzzes;
        /* F0252 buzz and F0267 TP buzz both precede physical insertion. */
        if(request->mode!=1 || request->sourceMapIndex!=0 ||
           request->sourceX!=1 || request->sourceY!=0 ||
           rt_group_owners(&f,0,1,0)!=0)deferred_bad_sound=1;
    }
    return 1;
}
static int deferred_setup(int audible)
{
    struct TickResult_Compat boot={0};
    RT_CHECK(rt_init(&f,0));
    f.world.party.mapX=1;f.world.party.mapY=0;f.world.party.direction=DIR_NORTH;
    f.world.party.champions[0].stamina.current=f.world.party.champions[0].stamina.maximum=400;
    f.world.party.champions[0].food=f.world.party.champions[0].water=1500;
    if(audible) {
        f.squares[0][4]|=8;f.tp.audible=1;
        rt_word(f.rawTp+2,1|(1<<10)|(3<<13)|(1<<15));
    }
    RT_CHECK(F0859_LIFECYCLE_Init_Compat(&f.world.lifecycle,&f.world.party));
    RT_CHECK(F0196_DM1_GROUP_InitializeActiveGroups_Compat(&f.world));
    RT_CHECK(F0730_TIMELINE_InitNativePC34_Compat(&f.world.timeline,100,8));
    RT_CHECK(F0195_DM1_GROUP_AddAllActiveGroupsWithResult_Compat(&f.world,&boot)==1);
    RT_CHECK(f.rawGroups[5]==0&&f.groups[0].cells==255&&rt_ai_owners(&f)==1);
    memset(&context,0,sizeof(context));context.leaderHandThing=THING_NONE;
    context.projectileSourceProfileBound=1;context.projectileSourceProfile=DM1_F0216_SOURCE_PC34;
    audio.user=&f;audio.request=deferred_sound;context.sourceSoundRuntime=&audio;
    deferred_buzzes=deferred_bad_sound=0;
    return 1;
}
/* Physical native slots are sparse after F0181; never use count as a slot bound. */
static int deferred_find(int type,struct DM1_Event_V1 *source,
                         struct TimelineEvent_Compat *payload,int *foundSlot)
{
    int physical=-1,found=0;
    struct DM1_Event_V1 candidate;
    struct TimelineEvent_Compat sidecar;
    for(int first=0;F0732_TIMELINE_NativeNextSlot_Compat(
            &f.world.timeline,first,&physical,&candidate,&sidecar);first=physical+1) {
        if(candidate.type==type) {
            ++found;*source=candidate;*payload=sidecar;*foundSlot=physical;
        }
    }
    return found;
}
static int deferred_owner_at(int type,unsigned due)
{
    struct DM1_Event_V1 source={0};struct TimelineEvent_Compat payload={0};int slot=-1;
    RT_CHECK(deferred_find(type,&source,&payload,&slot)==1&&slot>=0);
    RT_CHECK(source.map_time==DM1_MAP_TIME_MAKE(0,due)&&source.priority==0&&
        source.b_mapX==1&&source.b_mapY==0&&source.c_cell==0&&source.c_effect==0x10);
    RT_CHECK(payload.fireAtTick==due&&payload.mapIndex==0&&payload.mapX==1&&payload.mapY==0&&
        payload.aux0==0&&payload.aux1==(THING_TYPE_GROUP<<10)&&payload.aux2==type);
    RT_CHECK(f.groups[0].next==THING_ENDOFLIST&&rt_read(f.rawGroups)==THING_ENDOFLIST&&
        f.groups[0].health[0]==100&&rt_read(f.rawGroups+6)==100&&
        f.groups[0].slot==THING_ENDOFLIST&&rt_read(f.rawGroups+2)==THING_ENDOFLIST&&
        f.groups[0].cells==255&&f.rawGroups[5]==255&&rt_ai_owners(&f)==0);
    RT_CHECK(rt_group_owners(&f,0,1,1)==0&&rt_group_owners(&f,0,1,0)==0&&
        rt_reactions(&f,0,1,1)==0&&!f.world.pc34NativeTimelineFault);
    RT_CHECK(F0729a_TIMELINE_ValidateNativePC34_Compat(&f.world.timeline));
    return 1;
}
static int native_c60_birth_preserves_c14(void)
{
    struct DM1_Event_V1 source={0},afterSource={0};
    struct TimelineEvent_Compat payload={0},afterPayload={0};
    struct DungeonProjectile_Compat typed;struct ProjectileList_Compat runtime;
    unsigned char raw[8];int beforeSlot=-1,afterSlot=-1,sourceReturn=-1;
    RT_CHECK(deferred_setup(0)&&rt_launch(&f));
    RT_CHECK(deferred_find(DM1_EVENT_MOVE_PROJECTILE_IGNORE_IMPACTS,&source,&payload,&beforeSlot)==1);
    typed=f.c14;runtime=f.world.projectiles;memcpy(raw,f.rawC14,8);
    RT_CHECK(move_to(1,0,&sourceReturn)&&sourceReturn==1);
    RT_CHECK(deferred_owner_at(DM1_EVENT_MOVE_GROUP_SILENT,105));
    RT_CHECK(deferred_find(DM1_EVENT_MOVE_PROJECTILE_IGNORE_IMPACTS,&afterSource,&afterPayload,&afterSlot)==1);
    RT_CHECK(beforeSlot==afterSlot&&f.c14.eventIndex==beforeSlot&&
        !memcmp(&source,&afterSource,sizeof(source))&&!memcmp(&payload,&afterPayload,sizeof(payload))&&
        !memcmp(&typed,&f.c14,sizeof(typed))&&!memcmp(&runtime,&f.world.projectiles,sizeof(runtime))&&
        !memcmp(raw,f.rawC14,8));
    RT_CHECK(deferred_buzzes==0&&!deferred_bad_sound&&f.world.gameTick==100);
    return 1;
}
static int deferred_phase(int command)
{
    struct TickInput_Compat input={0};int rc;
    input.command=command;memset(&result,0,sizeof(result));result.preTick=f.world.gameTick;
    rc=F0884_ORCH_ApplySourceFrameCommand_Compat(&f.world,&input,&result);
    RT_CHECK(rc==ORCH_OK);
    RT_CHECK(F0884_ORCH_EndSourceInputPhaseWithContext_Compat(
        &f.world,&result,NULL,NULL,NULL,&context)==ORCH_OK);
    return 1;
}
static int native_deferred_retry_landing(int audible)
{
    int sourceReturn=-1,type=audible?DM1_EVENT_MOVE_GROUP_AUDIBLE:DM1_EVENT_MOVE_GROUP_SILENT;
    struct DM1_Event_V1 source={0};struct TimelineEvent_Compat payload={0};int slot=-1;
    RT_CHECK(deferred_setup(audible));
    RT_CHECK(move_to(1,audible?1:0,&sourceReturn)&&sourceReturn==1);
    RT_CHECK(deferred_owner_at(type,105));
    RT_CHECK(deferred_buzzes==audible&&!deferred_bad_sound);
    /* The actual event @105 is popped in the open phase105, then time106. */
    for(int step=0;step<6;step++)RT_CHECK(deferred_phase(CMD_NONE));
    RT_CHECK(f.world.gameTick==106&&deferred_owner_at(type,110));
    RT_CHECK(deferred_buzzes==audible&&!deferred_bad_sound);
    /* Real west input releases (1,0), without pose/timer/resource stores. */
    RT_CHECK(deferred_phase(CMD_MOVE_WEST));
    RT_CHECK(f.world.party.mapX==0&&f.world.party.mapY==0);
    for(int step=0;step<4;step++)RT_CHECK(deferred_phase(CMD_NONE));
    RT_CHECK(f.world.gameTick==111&&!f.world.pc34NativeTimelineFault);
    RT_CHECK(deferred_find(type,&source,&payload,&slot)==0&&
        rt_group_owners(&f,0,1,0)==1&&rt_group_owners(&f,0,1,1)==0&&rt_ai_owners(&f)==1);
    RT_CHECK(f.world.pc34ActiveGroupSourceSlotValid[0]&&
        f.rawGroups[5]==f.world.pc34ActiveGroupSourceSlot[0]&&
        f.groups[0].cells==255&&f.world.creatureAI[0].groupCells==255);
    RT_CHECK(deferred_find(DM1_EVENT_UPDATE_BEHAVIOR_GROUP,&source,&payload,&slot)==1&&
        source.map_time==DM1_MAP_TIME_MAKE(0,111)&&source.b_mapX==1&&source.b_mapY==0);
    RT_CHECK(deferred_buzzes==2*audible&&!deferred_bad_sound);
    return 1;
}

int main(void)
{
    if(!native_c60_birth_preserves_c14()||!native_deferred_retry_landing(0)||!native_deferred_retry_landing(1)||!native_loaded_union_owner()||!native_loaded_bad_slot_rejected()||!ordinary()||!occupied()||!attacking_tp()||!invalid_owner()||!sensors_and_sound()||!f0180_tie()||!occupied_c60_loaded_pending()||!sound_reject()||!queue_full()||!f0180_full()||!malformed_c14())return 1;
    puts("F0267 explicit group owner synthetic contracts PASS");return 0;
}
