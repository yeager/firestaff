/* Native M10 F0261/F0248 C006 regression. ReDMCSB TIMELINE.C:1203-1212
 * increments SET up to511, decrements CLEAR/TOGGLE, then M041_SET_DATA
 * writes the original Type_Data word. Starting zero is a permanent latch.
 * This synthetic source-shaped fixture complements the actual PC34 Riddle
 * Room Mirror placement: two C006 owners on one wall must both stay raw/typed
 * congruent without changing Next, Remote or Target. */
#include "memory_tick_orchestrator_pc34_compat.h"
#include "dm1_v1_sensor_trigger_pc34_compat.h"
#include "dm1_v1_event_timer_pc34_compat.h"
#include "dm1_pc34_door_square_native_timeline.h"
#include "dm1_v1_dungeon_thing_data_pc34_compat.h"
#include <stdio.h>
#include <string.h>

#define CHECK(c,m) do { if(!(c)){fprintf(stderr,"FAIL C006 raw: %s\n",m);return 0;} } while(0)
struct Fixture {
    struct GameWorld_Compat world;
    struct DungeonDatState_Compat dungeon;
    struct DungeonMapDesc_Compat map;
    struct DungeonMapTiles_Compat tiles;
    struct DungeonThings_Compat things;
    struct DungeonSensor_Compat sensors[3];
    unsigned char squares[9],raw[24],before[24];
    unsigned short sft[1],columns[3];
};
static unsigned short word(const unsigned char *p)
{return (unsigned short)(p[0]|((unsigned short)p[1]<<8));}
static void put(unsigned char *p,unsigned short n)
{p[0]=(unsigned char)n;p[1]=(unsigned char)(n>>8);}
static void setup(struct Fixture *f,int a,int b)
{
    memset(f,0,sizeof(*f));
    f->world.dungeon=&f->dungeon;f->world.things=&f->things;
    f->world.gameTick=100;f->world.partyMapIndex=0;
    f->world.newPartyMapIndex=-1;f->world.party.mapIndex=0;
    f->world.party.mapX=2;f->world.party.mapY=2;
    f->map.width=3;f->map.height=3;
    f->dungeon.header.mapCount=1;f->dungeon.maps=&f->map;
    f->dungeon.tiles=&f->tiles;f->dungeon.tilesLoaded=1;
    f->dungeon.columnsCumulativeSquareFirstThingCount=f->columns;
    f->dungeon.dungeonColumnCount=3;
    f->columns[0]=0;f->columns[1]=1;f->columns[2]=1;
    memset(f->squares,DUNGEON_ELEMENT_CORRIDOR<<5,sizeof(f->squares));
    f->squares[0]=DUNGEON_SQUARE_MASK_THING_LIST;
    f->squares[3]=DUNGEON_ELEMENT_FAKEWALL<<5;
    f->squares[6]=DUNGEON_ELEMENT_FAKEWALL<<5;
    f->tiles.squareData=f->squares;
    f->sft[0]=(1u<<14)|(THING_TYPE_SENSOR<<10);
    f->things.loaded=1;f->things.squareFirstThings=f->sft;
    f->things.squareFirstThingCount=1;f->things.sensors=f->sensors;
    f->things.sensorCount=3;f->things.thingCounts[THING_TYPE_SENSOR]=3;
    f->dungeon.header.thingCounts[THING_TYPE_SENSOR]=3;
    f->things.rawThingData[THING_TYPE_SENSOR]=f->raw;
    for(int i=0;i<3;i++) {
        struct DungeonSensor_Compat *s=&f->sensors[i];
        /* Different Thing cells do not filter C006; event cell is3. */
        s->next=i==2?THING_ENDOFLIST:(unsigned short)(((i+2u)&3u)<<14|(THING_TYPE_SENSOR<<10)|(i+1));
        s->sensorType=i==2?DM1_SENSOR_DISABLED:DM1_SENSOR_WALL_COUNTDOWN;
        s->sensorData=(unsigned short)(i==0?a:i==1?b:9);
        s->effect=DM1_EFFECT_SET;s->value=3;s->ornamentOrdinal=5+i;
        s->targetMapX=(unsigned char)(i==0?1:2);s->targetMapY=0;s->targetCell=2;
        put(f->raw+i*8,s->next);
        put(f->raw+i*8+2,(unsigned short)((s->sensorData<<7)|s->sensorType));
        put(f->raw+i*8+4,(unsigned short)((s->ornamentOrdinal<<12)|(s->value<<7)));
        put(f->raw+i*8+6,(unsigned short)((s->targetMapX<<6)|(s->targetCell<<4)));
    }
    memcpy(f->before,f->raw,sizeof(f->raw));
}
static int dispatch(struct Fixture *f,int effect)
{
    struct TimelineEvent_Compat e;struct TickResult_Compat result;
    memset(&e,0,sizeof(e));memset(&result,0,sizeof(result));
    e.kind=TIMELINE_EVENT_SQUARE_STATE;e.fireAtTick=100;
    e.mapIndex=0;e.mapX=0;e.mapY=0;e.cell=3;
    e.aux0=DM1_EVENT_WALL;e.aux1=effect;
    CHECK(F0721_TIMELINE_Schedule_Compat(&f->world.timeline,&e),"real C06 is admitted to the native timeline");
    CHECK(F0887_ORCH_DispatchTimelineEvents_Compat(&f->world,&result)>=0,"public F0887 owns due C06 processing");
    return 1;
}
static int records(struct Fixture *f,int a,int b,const char *label)
{
    int expected[3]={a,b,9};
    for(int i=0;i<3;i++) {
        const struct DungeonSensor_Compat *s=&f->sensors[i];
        unsigned short type=i==2?DM1_SENSOR_DISABLED:DM1_SENSOR_WALL_COUNTDOWN;
        unsigned short data=(unsigned short)((expected[i]<<7)|type);
        if(s->sensorData!=expected[i]||word(f->raw+i*8+2)!=data){
            fprintf(stderr,"C006 %s owner%d typed%d raw%04x expected%d/%04x\n",label,i,s->sensorData,word(f->raw+i*8+2),expected[i],data);return 0;
        }
        CHECK(s->sensorType==type,"disabled record stays disabled and live counter retains C006");
        CHECK(s->next==word(f->before+i*8)&&word(f->raw+i*8)==s->next,"raw and typed Next retain the genuine original chain");
        CHECK(memcmp(f->raw+i*8+4,f->before+i*8+4,4)==0,"Remote/Target bytes remain exact");
        CHECK(s->effect==DM1_EFFECT_SET&&s->value==3&&s->ornamentOrdinal==5+i&&s->targetMapX==(i==0?1:2)&&s->targetMapY==0&&s->targetCell==2,"typed Remote/Target remain exact");
    }
    CHECK(F0511_DUNGEON_GetSquareFirstThing_Compat(&f->dungeon,&f->things,0,0,0)==f->sft[0],"compact structural wall head stays unchanged");
    return 1;
}
static int ordinary_sequence(void)
{
    static struct Fixture f;setup(&f,2,4);
    CHECK(records(&f,2,4,"initial"),"initial raw/typed C006 metadata are congruent");
    CHECK(dispatch(&f,DM1_EFFECT_SET)&&records(&f,3,5,"SET"),"SET increments both native owners");
    CHECK(dispatch(&f,DM1_EFFECT_CLEAR)&&records(&f,2,4,"CLEAR"),"CLEAR decrements both native owners");
    CHECK(dispatch(&f,DM1_EFFECT_TOGGLE)&&records(&f,1,3,"TOGGLE"),"TOGGLE follows the source non-SET decrement branch");
    CHECK(dispatch(&f,DM1_EFFECT_CLEAR)&&records(&f,0,2,"first zero"),"first owner reaches raw/typed zero");
    CHECK(dispatch(&f,DM1_EFFECT_CLEAR)&&records(&f,0,1,"latched zero"),"starting-zero owner is not decremented below zero");
    CHECK(dispatch(&f,DM1_EFFECT_TOGGLE)&&records(&f,0,0,"second zero"),"second owner reaches zero independently");
    CHECK(dispatch(&f,DM1_EFFECT_SET)&&records(&f,0,0,"zero SET"),"SET cannot resurrect a starting-zero counter");
    CHECK(f.world.timeline.count==2,"only the two genuine zero transitions schedule outgoing effects");
    int mask=0;for(int q=0;q<f.world.timeline.count;q++){
        const struct TimelineEvent_Compat *e=&f.world.timeline.events[q];
        CHECK(e->kind==TIMELINE_EVENT_SQUARE_STATE&&e->aux0==DM1_EVENT_FAKEWALL&&e->aux1==DM1_EFFECT_SET&&e->mapIndex==0&&e->mapY==0&&e->cell==0&&e->fireAtTick==103,"F0272 output uses actual sourceT+Value and canonical nonwall cell0");
        CHECK(e->mapX==1||e->mapX==2,"each output retains its actual configured target");mask|=1<<e->mapX;
    }
    CHECK(mask==6,"both independent native targets own one pending effect");
    puts("PASS native C006 SET/CLEAR/TOGGLE/raw links/zero latch/disabled owner");return 1;
}
static int saturated_set(void)
{
    static struct Fixture f;setup(&f,511,510);
    CHECK(dispatch(&f,DM1_EFFECT_SET)&&records(&f,511,511,"SET511"),"source upper bound511 never wraps native data bits");
    CHECK(f.world.timeline.count==0,"nonzero SET does not fabricate a counter-completion output");
    puts("PASS native C006 SET511 bound");return 1;
}
/* Native backend controls are distinct from the original compact controls.
 * TIMELINE.C F0248 writes C005/C006 Data before F0272; MOVESENS.C
 * F0272 disables OnceOnly before F0268/F0238's non-returning full-pool cut.
 * No projectile is constructed here, so no C14 runtime-stability claim. */
static int native_square_enqueue(struct Fixture *f,const struct TimelineEvent_Compat *payload)
{
    struct DM1_Event_V1 source;
    int physical=-1;
    return DM1_PC34_DoorSquare_PackNew(payload,&source) &&
        F0733_TIMELINE_NativeSchedule_Compat(&f->world.timeline,&source,payload,&physical);
}
static int native_sender(struct Fixture *f,int cell,int effect)
{
    struct TimelineEvent_Compat e={0};
    e.kind=TIMELINE_EVENT_SQUARE_STATE;e.fireAtTick=100;
    e.mapIndex=0;e.mapX=e.mapY=0;e.cell=cell;
    e.aux0=DM1_EVENT_WALL;e.aux1=effect;
    CHECK(native_square_enqueue(f,&e),"actual queued native C06 sender");
    CHECK(F0729a_TIMELINE_ValidateNativePC34_Compat(&f->world.timeline),"valid native sender ownership");
    return 1;
}
static int native_and_zero_delay(void)
{
    static struct Fixture f;
    static struct DungeonDoor_Compat door;
    static unsigned char rawDoor[4];
    static unsigned short doorHeads[2];
    unsigned char beforeDoor[4];
    struct TickResult_Compat r={0};
    unsigned char before[24];
    setup(&f,0x30,9);
    f.tiles.squareCount=9;
    f.sensors[0].sensorType=DM1_SENSOR_WALL_AND_OR_GATE;
    f.sensors[0].sensorData=0x30;f.sensors[0].effect=DM1_EFFECT_HOLD;
    f.sensors[0].value=0;
    f.sensors[1].sensorType=DM1_SENSOR_DISABLED;
    put(f.raw+2,(0x30<<7)|DM1_SENSOR_WALL_AND_OR_GATE);
    put(f.raw+4,(5<<12)|(DM1_EFFECT_HOLD<<3));
    put(f.raw+10,(9<<7)|DM1_SENSOR_DISABLED);
    /* The target owns a real C00 row and compact floor-list position;
     * F0244 authenticates it even for an already-closed CLEAR no-op. */
    memset(&door,0,sizeof(door));door.next=THING_ENDOFLIST;
    door.type=1;door.ornamentOrdinal=3;door.vertical=door.button=1;
    door.magicDestructible=door.meleeDestructible=1;
    put(rawDoor,THING_ENDOFLIST);put(rawDoor+2,1|(3<<1)|(1<<5)|(1<<6)|(1<<7)|(1<<8));
    f.things.doors=&door;f.things.doorCount=f.things.thingCounts[THING_TYPE_DOOR]=f.dungeon.header.thingCounts[THING_TYPE_DOOR]=1;
    f.things.rawThingData[THING_TYPE_DOOR]=rawDoor;
    doorHeads[0]=f.sft[0];doorHeads[1]=THING_TYPE_DOOR<<10;
    f.things.squareFirstThings=doorHeads;f.things.squareFirstThingCount=f.dungeon.header.squareFirstThingCount=2;
    f.columns[0]=0;f.columns[1]=1;f.columns[2]=2;
    f.squares[3]=(DUNGEON_ELEMENT_DOOR<<5)|4|DUNGEON_SQUARE_MASK_THING_LIST;
    CHECK(F0511_DUNGEON_GetSquareFirstThing_Compat(&f.dungeon,&f.things,0,1,0)==(THING_TYPE_DOOR<<10)&&
          F0512_DUNGEON_GetThingNext_Compat(&f.things,THING_TYPE_DOOR<<10)==THING_ENDOFLIST&&
          dm1_v1_dungeon_get_thing_data_pc34(&f.things,THING_TYPE_DOOR<<10)==rawDoor&&
          word(rawDoor)==door.next&&word(rawDoor+2)==487,
          "actual target C00 is a unique raw/typed physical floor owner before enqueue");
    memcpy(beforeDoor,rawDoor,4);
    memcpy(before,f.raw,24);
    CHECK(F0730_TIMELINE_InitNativePC34_Compat(&f.world.timeline,100,4),"actual native backend init");
    CHECK(native_sender(&f,0,DM1_EFFECT_SET),"incoming actual cell0 sets AND bit0");
    int rc=F0887_ORCH_DispatchTimelineEvents_Compat(&f.world,&r);
    fprintf(stderr,"NATIVE_AND rc%d fault%d data%02x queue%d door%d\n",rc,
        f.world.pc34NativeTimelineFault,f.sensors[0].sensorData,
        f.world.timeline.count,f.squares[3]&7);
    CHECK(rc==2&&!f.world.pc34NativeTimelineFault,"C06 and its zero-delay C10 dispatch in the same pass");
    put(before+2,(0x31<<7)|DM1_SENSOR_WALL_AND_OR_GATE);
    CHECK(f.sensors[0].sensorData==0x31&&!memcmp(before,f.raw,24),"AND55-like hex30 to31 preserves all other raw bytes");
    CHECK(f.world.timeline.count==0&&F0729a_TIMELINE_ValidateNativePC34_Compat(&f.world.timeline),"zero-delay output is consumed, not postponed");
    CHECK((f.squares[3]&7)==4&&!memcmp(beforeDoor,rawDoor,4)&&door.next==THING_ENDOFLIST&&door.type==1&&door.ornamentOrdinal==3&&door.vertical==1&&door.button==1&&door.magicDestructible==1&&door.meleeDestructible==1,"CLEAR on authenticated CLOSED4 is silent and preserves exact C00 metadata");
    for(int i=0;i<r.emissionCount;i++)CHECK(r.emissions[i].kind!=EMIT_DOOR_STATE,"closed CLEAR starts no animation");
    puts("PASS actual native C06 AND hex30->31 and zero-delay closed-door CLEAR");
    return 1;
}
static int native_countdown_full_prefix(void)
{
    static struct Fixture f;
    struct TimelineEvent_Compat pending={0},beforePayload={0},actualPayload;
    struct DM1_Event_V1 beforeSource={0},actualSource;
    struct TickResult_Compat r={0};
    unsigned char expected[24];
    int pendingSlot=-1,physical=-1,remote=0,occupied=0;
    setup(&f,1,1);f.tiles.squareCount=9;
    f.sensors[2].sensorType=DM1_SENSOR_WALL_COUNTDOWN;
    f.sensors[2].sensorData=1;
    for(int i=0;i<3;i++){
        f.sensors[i].onceOnly=1;
        put(f.raw+i*8+2,(1<<7)|DM1_SENSOR_WALL_COUNTDOWN);
        put(f.raw+i*8+4,(unsigned short)(word(f.raw+i*8+4)|4));
    }
    memcpy(expected,f.raw,24);
    CHECK(F0730_TIMELINE_InitNativePC34_Compat(&f.world.timeline,100,2),"bounded native two-slot heap");
    CHECK(native_sender(&f,3,DM1_EFFECT_CLEAR),"actual incoming CLEAR decrements C006");
    pending.kind=TIMELINE_EVENT_SQUARE_STATE;pending.fireAtTick=1000;
    pending.mapIndex=0;pending.mapX=pending.mapY=2;
    pending.aux0=DM1_EVENT_CORRIDOR;pending.aux1=DM1_EFFECT_SET;
    CHECK(native_square_enqueue(&f,&pending),"genuine independent future corridor event fills pool");
    for(int first=0;F0732_TIMELINE_NativeNextSlot_Compat(&f.world.timeline,first,&physical,&actualSource,&actualPayload);first=physical+1)
        if(actualSource.type==DM1_EVENT_CORRIDOR){pendingSlot=physical;beforeSource=actualSource;beforePayload=actualPayload;}
    CHECK(pendingSlot>=0&&f.world.timeline.count==2,"sender and genuine future event occupy both slots");
    int rc=F0887_ORCH_DispatchTimelineEvents_Compat(&f.world,&r);
    fprintf(stderr,"NATIVE_C006_PREFIX rc%d fault%d data%d/%d/%d queue%d\n",rc,
        f.world.pc34NativeTimelineFault,f.sensors[0].sensorData,
        f.sensors[1].sensorData,f.sensors[2].sensorData,f.world.timeline.count);
    CHECK(rc==-1&&f.world.pc34NativeTimelineFault,"second outgoing event reaches native F0238 fatal cut");
    for(int i=0;i<2;i++){
        put(expected+i*8+2,DM1_SENSOR_DISABLED);
        CHECK(f.sensors[i].sensorData==0&&f.sensors[i].sensorType==DM1_SENSOR_DISABLED&&f.sensors[i].onceOnly==1,"both visited counters and OnceOnly commit before the failed second AddEvent");
    }
    CHECK(f.sensors[2].sensorData==1&&f.sensors[2].sensorType==DM1_SENSOR_WALL_COUNTDOWN&&f.sensors[2].onceOnly==1&&!memcmp(expected,f.raw,24),"later sensor is untouched; Next Remote Target and all unrelated bytes preserved");
    CHECK(f.world.timeline.count==2&&F0731_TIMELINE_NativeSlotLookup_Compat(&f.world.timeline,pendingSlot,&actualSource,&actualPayload),"earlier independent event remains owned");
    CHECK(actualSource.map_time==beforeSource.map_time&&actualSource.type==beforeSource.type&&actualSource.priority==beforeSource.priority&&actualSource.b_mapX==beforeSource.b_mapX&&actualSource.b_mapY==beforeSource.b_mapY&&actualSource.c_cell==beforeSource.c_cell&&actualSource.c_effect==beforeSource.c_effect&&!memcmp(&beforePayload,&actualPayload,sizeof(actualPayload)),"future source EVENT fields and payload are unchanged");
    for(int first=0;F0732_TIMELINE_NativeNextSlot_Compat(&f.world.timeline,first,&physical,&actualSource,&actualPayload);first=physical+1){
        occupied++;
        if(physical==pendingSlot)continue;
        CHECK(actualSource.type==DM1_EVENT_FAKEWALL&&actualSource.map_time==103&&actualSource.b_mapX==1&&actualSource.b_mapY==0&&actualSource.c_cell==0&&actualSource.c_effect==DM1_EFFECT_SET&&actualPayload.kind==TIMELINE_EVENT_SQUARE_STATE&&actualPayload.mapX==1&&actualPayload.mapY==0,"only first successful remote effect remains; no failed second insertion");remote++;
    }
    CHECK(occupied==2&&remote==1,"exact physical-slot census after fatal prefix");
    puts("PASS native two-countdown full-pool committed prefix and later-sensor cut");
    return 1;
}

int main(void)
{
    if(!native_and_zero_delay()||!native_countdown_full_prefix())return 1;
    int a=ordinary_sequence();int b=saturated_set();
    return a&&b?0:1;
}
