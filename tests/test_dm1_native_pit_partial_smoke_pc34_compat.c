/* Source-shaped native C09 -> F0249 -> actual resident F0267 fall.
 * All formation/health/type/seed declarations precede genuine F0195.
 * This targets compaction/publication, not full pit fear/smoke parity. */
#include "dm1_v1_resident_tp_fixture.h"
#include "dm1_pc34_door_square_native_timeline.h"
#include "dm1_v1_c15_layout_pc34_compat.h"
#include "dm1_v1_movement_edition_policy_pc34_compat.h"
static ResidentTpFixture f;
static struct DungeonExplosion_Compat smokePool[2];
static unsigned char rawSmoke[8];
static int actual_partial_fall(int explosionLevitationPolicy,int expectedSmokeMap)
{
    struct TickResult_Compat result;
    struct TimelineEvent_Compat event, payload;
    struct DM1_Event_V1 source;
    DM1RuntimeContext_Compat context;
    int physical=-1, wandering=0;
    RT_CHECK(rt_init(&f,0));
    /* Replace the cold C01->C04 source chain by the loaded C04 alone.
     * These are fixture declarations before F0196/F0195, not repairs. */
    f.things.teleporterCount=f.things.thingCounts[1]=f.dungeon.header.thingCounts[1]=0;
    f.heads[0]=THING_TYPE_GROUP<<10;
    f.squares[0][4]=(DUNGEON_ELEMENT_PIT<<5)|DUNGEON_SQUARE_MASK_THING_LIST;
    f.maps[0].level=0;f.maps[1].level=1;
    f.maps[0].allowedCreatureTypes[0]=f.maps[1].allowedCreatureTypes[0]=10;
    f.groups[0].creatureType=10;f.groups[0].count=3;
    f.groups[0].cells=0xe4;f.groups[0].direction=DIR_EAST;
    for(int i=0;i<4;i++)f.groups[0].health[i]=(unsigned short)(i==1?1:1000);
    rt_group_raw(&f,0);
    f.world.party.mapX=f.world.party.mapY=0;
    f.world.party.champions[0].cell=0;
    f.world.party.champions[0].stamina.current=f.world.party.champions[0].stamina.maximum=500;
    f.world.party.champions[0].food=f.world.party.champions[0].water=1500;
    f.world.masterRng.seed=2;
    /* Declared source-family policy before admission; this is a component
     * policy control, not an original-edition media/startup claim. */
    f.dungeon.dm1MoveExplosionLevitationPolicy=explosionLevitationPolicy;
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
    memset(&context,0,sizeof(context));context.leaderHandThing=THING_NONE;
    memset(&event,0,sizeof(event));event.kind=TIMELINE_EVENT_SQUARE_STATE;
    event.fireAtTick=100;event.mapX=event.mapY=1;
    event.aux0=DM1_EVENT_PIT;event.aux1=DM1_EFFECT_SET;event.aux4=1;
    RT_CHECK(F0890i_ORCH_ScheduleEventWithC14Rebase_Compat(&f.world,&event));
    memset(&result,0,sizeof(result));
    RT_CHECK(F0887_ORCH_DispatchTimelineEventsWithContext_Compat(&f.world,&result,&context)>=1);
    fprintf(stderr,"NATIVE_PIT_PARTIAL T%u fault%d count%d cells%02x raw5%02x HP%u/%u/%u/%u AIowners%d\n",
        f.world.gameTick,f.world.pc34NativeTimelineFault,f.groups[0].count,f.groups[0].cells,
        f.rawGroups[5],f.groups[0].health[0],f.groups[0].health[1],f.groups[0].health[2],f.groups[0].health[3],rt_ai_owners(&f));
    RT_CHECK(!f.world.pc34NativeTimelineFault&&f.groups[0].count==2&&f.groups[0].cells==0x38);
    RT_CHECK(rt_group_owners(&f,0,1,1)==0&&rt_group_owners(&f,1,1,1)==1&&rt_ai_owners(&f)==0);
    /* Each actual fall damage is17..22. Descending F0191 visits the old
     * fourth lane before removing lane1; F0190 leaves that unused word stale. */
    for(int i=0;i<3;i++)RT_CHECK(f.groups[0].health[i]>=978&&f.groups[0].health[i]<=983);
    RT_CHECK(f.groups[0].health[3]==f.groups[0].health[2]);
    for(int i=0;i<4;i++)RT_CHECK(rt_read(f.rawGroups+6+2*i)==f.groups[0].health[i]);
    RT_CHECK(f.rawGroups[5]==0x38&&f.groups[0].direction==DIR_EAST&&
        ((rt_read(f.rawGroups+14)>>8)&3)==DIR_EAST);
    for(int first=0;F0732_TIMELINE_NativeNextSlot_Compat(&f.world.timeline,first,&physical,&source,&payload);first=physical+1)
        if(source.type==37&&payload.aux0==0){RT_CHECK(payload.mapIndex==1&&payload.mapX==1&&payload.mapY==1);++wandering;}
    RT_CHECK(wandering==1&&F0729a_TIMELINE_ValidateNativePC34_Compat(&f.world.timeline));
    /* F0190 births smoke on the original source square. F0249 rereads
     * its floor cohort after GROUP. F0264 MEDIA593 (including I34E)
     * levitates C15: map0 remains correct. MEDIA014 omits C15 and the
     * same genuine C09 moves the C15/C25 onto lower map1. */
    {
        int smokeEvents=0;
        for(int first=0;F0732_TIMELINE_NativeNextSlot_Compat(&f.world.timeline,first,&physical,&source,&payload);first=physical+1) {
            if(source.type!=DM1_EVENT_EXPLOSION)continue;
            unsigned short thing=(unsigned short)(source.c_cell|((unsigned)source.c_effect<<8));
            int index=THING_GET_INDEX(thing),runtime=payload.aux0,owners=0;
            RT_CHECK(THING_GET_TYPE(thing)==THING_TYPE_EXPLOSION&&index<2&&THING_GET_CELL(thing)==1);
            RT_CHECK(!source.priority&&source.map_time==DM1_MAP_TIME_MAKE(expectedSmokeMap,101)&&source.b_mapX==1&&source.b_mapY==1);
            RT_CHECK(payload.kind==TIMELINE_EVENT_EXPLOSION_ADVANCE&&payload.mapIndex==expectedSmokeMap&&payload.mapX==1&&payload.mapY==1&&
                payload.fireAtTick==101&&payload.cell==1&&payload.aux1==C040_EXPLOSION_SMOKE&&payload.aux2==110);
            RT_CHECK(smokePool[index].next!=THING_NONE&&smokePool[index].type==C040_EXPLOSION_SMOKE&&
                smokePool[index].attack==110&&!smokePool[index].centered&&
                rt_read(rawSmoke+4*index)==smokePool[index].next&&rawSmoke[4*index+2]==C040_EXPLOSION_SMOKE&&rawSmoke[4*index+3]==110);
            RT_CHECK(runtime>=0&&runtime<EXPLOSION_LIST_CAPACITY);
            const struct ExplosionInstance_Compat* live=&f.world.explosions.entries[runtime];
            RT_CHECK(live->reserved0&&live->slotIndex==runtime&&live->explosionType==C040_EXPLOSION_SMOKE&&
                live->attack==110&&live->mapIndex==expectedSmokeMap&&live->mapX==1&&live->mapY==1&&
                live->cell==1&&!live->centered&&live->scheduledAtTick==101&&
                live->sourceC15Fingerprint==dm1_v1_c15_layout_fingerprint_pc34(rawSmoke+4*index,4u)&&
                (uint32_t)payload.aux3==live->sourceC15Fingerprint);
            for(int map=0;map<2;map++)for(int x=0;x<3;x++)for(int y=0;y<3;y++){
                unsigned short cursor=F0511_DUNGEON_GetSquareFirstThing_Compat(&f.dungeon,&f.things,map,x,y);
                int guard=0;
                while(cursor!=THING_ENDOFLIST&&cursor!=THING_NONE&&guard++<32){
                    if((cursor&0x3fffu)==(thing&0x3fffu)){RT_CHECK(map==expectedSmokeMap&&x==1&&y==1&&cursor==thing);++owners;}
                    cursor=F0512_DUNGEON_GetThingNext_Compat(&f.things,cursor);
                }
                RT_CHECK(cursor==THING_ENDOFLIST&&guard<32);
            }
            RT_CHECK(owners==1);++smokeEvents;
        }
        fprintf(stderr,"NATIVE_PIT_SMOKE policy%d expectedMap%d events%d T%u fault%d\n",explosionLevitationPolicy,expectedSmokeMap,smokeEvents,f.world.gameTick,f.world.pc34NativeTimelineFault);
        RT_CHECK(smokeEvents==1&&!f.world.pc34NativeTimelineFault);
    }
    return 1;
}
int main(void)
{
    if(!actual_partial_fall(DM1_MOVE_EXPLOSION_LATER_LEVITATES,0)||
       !actual_partial_fall(DM1_MOVE_EXPLOSION_EARLY_FALLS,1))return 1;
    puts("PASS native partial pit death smoke C15/C25 source-family levitation");return 0;
}
