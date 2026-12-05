/* Native M10 F0261/F0248 C006 regression. ReDMCSB TIMELINE.C:1203-1212
 * increments SET up to511, decrements CLEAR/TOGGLE, then M041_SET_DATA
 * writes the original Type_Data word. Starting zero is a permanent latch.
 * This synthetic source-shaped fixture complements the actual PC34 Riddle
 * Room Mirror placement: two C006 owners on one wall must both stay raw/typed
 * congruent without changing Next, Remote or Target. */
#include "memory_tick_orchestrator_pc34_compat.h"
#include "dm1_v1_sensor_trigger_pc34_compat.h"
#include "dm1_v1_event_timer_pc34_compat.h"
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
int main(void)
{
    int a=ordinary_sequence();int b=saturated_set();
    return a&&b?0:1;
}
