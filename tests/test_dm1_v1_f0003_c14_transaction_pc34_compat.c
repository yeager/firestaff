/* Source-shaped F0003/F0194/F0195 transaction rollback, not media parity.
 * Pointed-to raw/typed C14 pools must remain staged with their event queue. */
#include "dm1_v1_resident_tp_fixture.h"
static ResidentTpFixture f;
static struct GameWorld_Compat beforeWorld;
static int run(int success)
{
    struct TickResult_Compat result;struct TimelineEvent_Compat ev;
    struct DungeonGroup_Compat beforeGroups[2];unsigned char beforeRawGroups[32],beforeRaw[8];
    struct DungeonProjectile_Compat beforeTyped;
    RT_CHECK(rt_init(&f,1));
    f.world.creatureAICount=f.world.pc34ActiveGroupSourceCount=0;
    memset(f.squares[0],DUNGEON_ELEMENT_CORRIDOR<<5,9);memset(f.columns,0,sizeof(f.columns));
    for(int i=0;i<8;i++)f.heads[i]=THING_NONE;
    f.things.groupCount=f.things.thingCounts[THING_TYPE_GROUP]=f.dungeon.header.thingCounts[THING_TYPE_GROUP]=success?1:2;
    for(int i=0;i<f.things.groupCount;i++){
        f.groups[i]=f.groups[0];f.groups[i].health[0]=200;rt_group_raw(&f,i);
        f.squares[1][2+i]|=DUNGEON_SQUARE_MASK_THING_LIST;f.heads[i]=(THING_TYPE_GROUP<<10)|i;
    }f.columns[6]=1;
    RT_CHECK(rt_launch(&f)&&rt_dispatch(&f,101,&result));
    RT_CHECK(f.world.timeline.count==1&&rt_c49_index(&f)==0&&f.world.timeline.events[0].fireAtTick==104&&f.c14.eventIndex==0&&rt_read(f.rawC14+6)==0);
    memset(&ev,0,sizeof(ev));ev.kind=TIMELINE_EVENT_CREATURE_REACTION;ev.fireAtTick=110;
    ev.mapIndex=1;ev.mapX=2;ev.aux0=0;ev.aux1=CREATURE_TYPE_WIZARD_EYE;ev.aux2=37;ev.aux4=0x100;
    RT_CHECK(F0721_TIMELINE_Schedule_Compat(&f.world.timeline,&ev));
    memset(&ev,0,sizeof(ev));ev.kind=TIMELINE_EVENT_SQUARE_STATE;ev.fireAtTick=1000;ev.aux0=DM1_EVENT_CORRIDOR;
    while(f.world.timeline.count<TIMELINE_QUEUE_CAPACITY){ev.aux3=f.world.timeline.count;RT_CHECK(F0721_TIMELINE_Schedule_Compat(&f.world.timeline,&ev));}
    f.world.gameTick=f.world.timeline.nowTick=102;beforeWorld=f.world;beforeTyped=f.c14;
    memcpy(beforeRaw,f.rawC14,8);memcpy(beforeGroups,f.groups,sizeof(beforeGroups));memcpy(beforeRawGroups,f.rawGroups,32);
    struct DungeonProjectile_Compat *typedPointer=f.things.projectiles;
    unsigned char *rawPointer=f.things.rawThingData[THING_TYPE_PROJECTILE];
    memset(&result,0,sizeof(result));int rc=F0003_WORLD_TransitionPartyMapWithResult_Compat(&f.world,1,&result);
    RT_CHECK(f.things.projectiles==typedPointer&&f.things.rawThingData[THING_TYPE_PROJECTILE]==rawPointer);
    if(success){
        RT_CHECK(rc&&f.world.partyMapIndex==1&&f.world.party.mapIndex==1&&f.world.creatureAICount==1);
        RT_CHECK(rt_c49_index(&f)==1&&f.c14.eventIndex==1&&rt_read(f.rawC14+6)==1);
        beforeTyped.eventIndex=1;beforeRaw[6]=1;
        RT_CHECK(!memcmp(&beforeTyped,&f.c14,sizeof(f.c14))&&!memcmp(beforeRaw,f.rawC14,8));
    }else{
        RT_CHECK(!rc&&!memcmp(&beforeWorld,&f.world,sizeof(f.world)));
        RT_CHECK(!memcmp(&beforeTyped,&f.c14,sizeof(f.c14))&&!memcmp(beforeRaw,f.rawC14,8));
        RT_CHECK(!memcmp(beforeGroups,f.groups,sizeof(beforeGroups))&&!memcmp(beforeRawGroups,f.rawGroups,32));
        RT_CHECK(result.emissionCount==0&&rt_c49_index(&f)==0);
    }return 1;
}
int main(int argc,char **argv){return run(argc>1&&!strcmp(argv[1],"success"))?0:1;}
