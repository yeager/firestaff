/* Genuine producer composition, synthetic native fixture, no media claim.
 * PROJEXPL.C F0213/F0212 -> GROUP.C F0180 -> TIMELINE.C F0234.
 * No event/schema/due-time or expected outcome is installed after birth. */
#include "dm1_v1_resident_tp_fixture.h"
#include "dm1_v1_f0213_fuse_hnm_pc34_compat.h"
#include "dm1_v1_f0267_group_physical_pc34_compat.h"
#include "dm1_v1_c25_owner_receipt_pc34_compat.h"
#include "dm1_v1_sound_pc34_compat.h"
static ResidentTpFixture f;
static struct DungeonExplosion_Compat c15[4];
static unsigned char rawC15[4*4];
static DM1RuntimeContext_Compat context;
static DM1SourceSoundRuntime_Compat audio;
static struct TickResult_Compat result;
static struct TimelineEvent_Compat unrelated;
static int requests;
static int source_sound(void *owner,struct GameWorld_Compat *world,const DM1SourceSoundRequest_Compat *request)
{
    RT_CHECK(owner==&f&&world==&f.world&&request&&request->gameTick==world->gameTick);
    RT_CHECK(request->sourceMapIndex>=0&&request->sourceMapIndex<2);
    RT_CHECK(request->sourceX>=0&&request->sourceY>=0&&request->sourceX<f.maps[request->sourceMapIndex].width&&request->sourceY<f.maps[request->sourceMapIndex].height);
    RT_CHECK(request->partyMapIndex==world->partyMapIndex&&request->partyX==world->party.mapX&&request->partyY==world->party.mapY);
    ++requests;return 1; /* A valid silent device owner; no fabricated emission. */
}
static int unrelated_preserved(void)
{
    int count=0;
    for(int i=0;i<f.world.timeline.count;i++)if(f.world.timeline.events[i].kind==TIMELINE_EVENT_MOVE_TIMER){
        RT_CHECK(!memcmp(&unrelated,&f.world.timeline.events[i],sizeof(unrelated)));++count;
    }
    RT_CHECK(count==1);return 1;
}
static int c14_index(void)
{
    int found=-1;
    for(int i=0;i<f.world.timeline.count;i++)if(f.world.timeline.events[i].kind==TIMELINE_EVENT_PROJECTILE_MOVE&&f.world.timeline.events[i].aux0==0){if(found!=-1)return -2;found=i;}
    return found;
}
static int c14_coherent(void)
{
    int index=c14_index(),owners=0;
    const struct ProjectileInstance_Compat *live=f.world.projectiles.entries;
    RT_CHECK(index>=0&&f.c14.eventIndex==index&&rt_read(f.rawC14+6)==(unsigned)index);
    RT_CHECK(f.c14.next==rt_read(f.rawC14)&&f.c14.slot==rt_read(f.rawC14+2)&&f.c14.kineticEnergy==f.rawC14[4]&&f.c14.attack==f.rawC14[5]);
    const struct TimelineEvent_Compat *event=f.world.timeline.events+index;
    RT_CHECK(live->reserved3&&live->slotIndex==0&&live->reserved1==f.c14.slot);
    RT_CHECK((unsigned)live->scheduledAtTick==event->fireAtTick&&live->mapIndex==event->mapIndex&&live->mapX==event->mapX&&live->mapY==event->mapY&&live->cell==event->cell);
    for(int m=0;m<2;m++)for(int x=0;x<f.maps[m].width;x++)for(int y=0;y<f.maps[m].height;y++){
        unsigned short t=F0511_DUNGEON_GetSquareFirstThing_Compat(&f.dungeon,&f.things,m,x,y);int steps=0;
        while(t!=THING_NONE&&t!=THING_ENDOFLIST&&steps++<(1<<14)){
            if(THING_GET_TYPE(t)==14&&THING_GET_INDEX(t)==0){RT_CHECK(m==live->mapIndex&&x==live->mapX&&y==live->mapY&&THING_GET_CELL(t)==(unsigned)live->cell);++owners;}
            t=F0512_DUNGEON_GetThingNext_Compat(&f.things,t);
        }
        RT_CHECK(t==THING_ENDOFLIST&&steps<(1<<14));
    }
    RT_CHECK(owners==1);return unrelated_preserved();
}
static int setup(void)
{
    RT_CHECK(rt_init(&f,1));
    /* Material Trolin exercises normal F0209 but cannot be damaged by HNM.
     * Both party and group stand on valid initial source tiles. */
    f.groups[0].creatureType=CREATURE_TYPE_TROLIN;rt_group_raw(&f,0);
    f.world.creatureAI[0].creatureType=CREATURE_TYPE_TROLIN;
    for(int m=0;m<2;m++)f.maps[m].allowedCreatureTypes[0]=CREATURE_TYPE_TROLIN;
    f.squares[0][8]=DUNGEON_ELEMENT_CORRIDOR<<5;
    f.world.party.champions[0].hp.current=f.world.party.champions[0].hp.maximum=999;
    memset(c15,0,sizeof(c15));memset(rawC15,255,sizeof(rawC15));
    for(int i=0;i<4;i++){c15[i].next=THING_NONE;c15[i].type=127;c15[i].centered=1;c15[i].attack=255;}
    f.things.explosions=c15;f.things.rawThingData[15]=rawC15;
    f.things.explosionCount=f.things.thingCounts[15]=f.dungeon.header.thingCounts[15]=4;
    memset(&context,0,sizeof(context));memset(&audio,0,sizeof(audio));memset(&result,0,sizeof(result));
    requests=0;audio.user=&f;audio.request=source_sound;context.sourceSoundRuntime=&audio;
    context.projectileSourceProfileBound=1;context.projectileSourceProfile=DM1_F0216_SOURCE_PC34;
    /* Preexisting opaque host timer is only an unrelated payload control,
     * not a native event/schema or expected post-composition outcome. */
    memset(&unrelated,0,sizeof(unrelated));unrelated.kind=TIMELINE_EVENT_MOVE_TIMER;unrelated.fireAtTick=1000;
    unrelated.mapIndex=0;unrelated.mapX=2;unrelated.mapY=2;unrelated.cell=3;
    unrelated.aux0=0x123456;unrelated.aux1=-71;unrelated.aux2=0x256;unrelated.aux3=37;unrelated.aux4=0x178;
    RT_CHECK(F0721_TIMELINE_Schedule_Compat(&f.world.timeline,&unrelated));return unrelated_preserved();
}
static int phase(void)
{
    unsigned tick=f.world.gameTick;memset(&result,0,sizeof(result));
    RT_CHECK(F0884_ORCH_EndSourceInputPhaseWithContext_Compat(&f.world,&result,NULL,NULL,NULL,&context)==ORCH_OK);
    RT_CHECK(f.world.gameTick==tick+1);return unrelated_preserved();
}
static int compose(int grace,int ownerKind)
{
    struct ProjectileCreateInput_Compat input;
    struct RngState_Compat rng;
    struct ProjectileInstance_Compat flightAfterLaunch;
    struct DungeonProjectile_Compat nativeAfterLaunch;
    struct TimelineEvent_Compat eventAfterLaunch;
    int created=-1,slot=-1;
    RT_CHECK(setup());rng=f.world.masterRng;
    RT_CHECK(F0213_ORCH_CreateFuseHnmWithContext_Compat(&f.world,0,1,1,&result,&context,&created)&&created==1);
    RT_CHECK(requests==1);
    memset(&input,0,sizeof(input));csb_v1_projectile_speed_normalization_set(0);
    input.category=PROJECTILE_CATEGORY_MAGICAL;input.subtype=PROJECTILE_SUBTYPE_HARM_NON_MATERIAL;
    input.ownerKind=ownerKind;input.ownerIndex=0;input.associatedThing=0xff83;
    input.kineticEnergy=80;input.attack=40;input.stepEnergy=10;
    input.firstMoveGraceFlag=grace;input.currentTick=(int)f.world.gameTick;input.cell=0;
    if(ownerKind==PROJECTILE_OWNER_CHAMPION){input.mapIndex=0;input.mapX=2;input.mapY=2;input.direction=1;}
    else if(ownerKind==PROJECTILE_OWNER_CREATURE){input.mapIndex=0;input.mapX=1;input.mapY=1;input.direction=0;}
    else{input.mapIndex=1;input.mapX=0;input.mapY=0;input.direction=1;}
    RT_CHECK(F0212_ORCH_CreateSourceProjectile_Compat(&f.world,&input,&slot)&&slot==0);
    int launchIndex=c14_index();RT_CHECK(launchIndex>=0);
    flightAfterLaunch=f.world.projectiles.entries[0];nativeAfterLaunch=f.c14;eventAfterLaunch=f.world.timeline.events[launchIndex];
    RT_CHECK(F0180_DM1_GROUP_StartWanderingOnLoadedChain_Compat(&f.world,THING_TYPE_GROUP<<10,0,1,1));
    int flight=-1,behavior=-1,explosion=-1,flightCount=0,behaviorCount=0,explosionCount=0;
    unsigned short hnmThing=THING_NONE;unsigned char priority=255;
    for(int i=0;i<f.world.timeline.count;i++){
        const struct TimelineEvent_Compat *event=f.world.timeline.events+i;
        if(event->fireAtTick!=101)continue;
        if(event->kind==TIMELINE_EVENT_PROJECTILE_MOVE&&event->aux0==0){flight=i;++flightCount;}
        if(event->kind==TIMELINE_EVENT_CREATURE_REACTION&&event->aux0==0&&event->aux2==37){behavior=i;++behaviorCount;}
        if(event->kind==TIMELINE_EVENT_EXPLOSION_ADVANCE&&event->aux1==3){RT_CHECK(dm1_v1_c25_owner_receipt_unpack_pc34(event->aux4,&hnmThing,&priority)&&priority==0);explosion=i;++explosionCount;}
    }
    RT_CHECK(flightCount==1&&behaviorCount==1&&explosionCount==1);
    /* FIRST target assertion: R4 [25,C14,37] and partial R5 [37,C14,25]
     * must both fail HERE, before checking new C14 schema/index details. */
    if(!(flight<behavior&&behavior<explosion)){
        fprintf(stderr,"FAIL native F0234 order C%d before C37 before C25: positions %d,%d,%d\n",grace?48:49,flight,behavior,explosion);return 0;
    }
    const struct TimelineEvent_Compat *event=f.world.timeline.events+flight;
    RT_CHECK(event->aux2==(grace?48:49)&&THING_GET_TYPE(event->aux1)==14&&THING_GET_INDEX(event->aux1)==0&&THING_GET_CELL(event->aux1)==(unsigned)input.cell&&event->aux4==0);
    RT_CHECK(c14_coherent());
    nativeAfterLaunch.eventIndex=f.c14.eventIndex;
    RT_CHECK(!memcmp(&nativeAfterLaunch,&f.c14,sizeof(f.c14))&&!memcmp(&flightAfterLaunch,f.world.projectiles.entries,sizeof(flightAfterLaunch)));
    RT_CHECK(!memcmp(&eventAfterLaunch,event,sizeof(*event))&&!memcmp(&rng,&f.world.masterRng,sizeof(rng)));
    RT_CHECK(phase());RT_CHECK(f.world.gameTick==101&&c14_coherent());
    RT_CHECK(phase());RT_CHECK(f.world.gameTick==102);
    int oldC25Index=THING_GET_INDEX(hnmThing),continuations=0;
    RT_CHECK(c15[oldC25Index].next==THING_NONE&&rt_read(rawC15+4*oldC25Index)==THING_NONE);
    for(int i=0;i<f.world.timeline.count;i++){
        const struct TimelineEvent_Compat *next=f.world.timeline.events+i;
        RT_CHECK(!(next->kind==TIMELINE_EVENT_EXPLOSION_ADVANCE&&next->fireAtTick==101));
        if(next->kind==TIMELINE_EVENT_CREATURE_REACTION&&next->aux0==0){RT_CHECK(next->fireAtTick>101);++continuations;}
    }
    /* PROJEXPL.C F0217:532-536 permits HNM direct impact on material
     * creatures too; only the later HNM explosion requires NON_MATERIAL.
     * A projectile launched on the group's square may hit during genuine
     * F0266 departure. Do not invent immunity or a particular damage draw.
     * This test checks ownership/queue composition, not damage parity. */
    RT_CHECK(continuations>0&&f.groups[0].health[0]>0&&f.groups[0].health[0]<=100&&
             rt_read(f.rawGroups+6)==f.groups[0].health[0]);
    if(f.world.projectiles.entries[0].reserved3)RT_CHECK(c14_coherent());
    int retired=0;
    /* PROJEXPL.C F0219:699-707 consumes StepEnergy per non-grace
     * event; :755-760 requeues off-party flights after three ticks. Include
     * the grace event and the input-phase increment after final dispatch. */
    const int maxPhases=3*(input.kineticEnergy/input.stepEnergy+1)+2;
    for(int steps=0;steps<maxPhases;steps++){
        const struct ProjectileInstance_Compat *live=f.world.projectiles.entries;
        if(!live->reserved3||live->launchedAtTick!=100){retired=1;break;}
        RT_CHECK(c14_coherent());RT_CHECK(phase());
    }
    const struct ProjectileInstance_Compat *live=f.world.projectiles.entries;
    if(!live->reserved3||live->launchedAtTick!=100)retired=1;
    RT_CHECK(retired);
    if(live->reserved3){RT_CHECK(live->launchedAtTick>100&&c14_coherent());}
    else{RT_CHECK(f.c14.next==THING_NONE&&rt_read(f.rawC14)==THING_NONE&&c14_index()==-1);}
    RT_CHECK(unrelated_preserved());
    printf("PASS genuine HNM -> C%d ownerKind%d -> C37 composition/drain/retirement T%u\n",grace?48:49,ownerKind,f.world.gameTick);return 1;
}
int main(int argc,char **argv)
{
    if(argc>1&&!strcmp(argv[1],"launcher"))return compose(0,PROJECTILE_OWNER_LAUNCHER)?0:1;
    if(argc>1&&!strcmp(argv[1],"champion"))return compose(1,PROJECTILE_OWNER_CHAMPION)?0:1;
    if(argc>1&&!strcmp(argv[1],"creature"))return compose(1,PROJECTILE_OWNER_CREATURE)?0:1;
    return compose(0,PROJECTILE_OWNER_LAUNCHER)&&compose(1,PROJECTILE_OWNER_CHAMPION)&&compose(1,PROJECTILE_OWNER_CREATURE)?0:1;
}
