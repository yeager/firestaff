/* SOURCE-ONLY draft; genuine native producers, no execution claim.
 * Original PROJEXPL.C F0212/F0219 and TIMELINE.C F0234 MEDIA707.
 * No source EVENT-pool address is fabricated for equal type/priority ties. */
#include "dm1_v1_resident_tp_fixture.h"
#include "dm1_v1_f0267_group_physical_pc34_compat.h"
static ResidentTpFixture f;
static struct DungeonProjectile_Compat c14[2];
static unsigned char raw14[16];
static struct TickResult_Compat result;
static int setup(void)
{
    RT_CHECK(rt_init(&f,1));
    for(int i=0;i<2;i++){c14[i]=f.c14;memcpy(raw14+8*i,f.rawC14,8);}
    f.things.projectiles=c14;f.things.rawThingData[14]=raw14;
    f.things.projectileCount=f.things.thingCounts[14]=f.dungeon.header.thingCounts[14]=2;
    /* Valid visible source-shaped party-map geometry for the actual F0209
     * continuation case; preserve the real TP+group native chain at1,1. */
    for(int i=0;i<9;i++)if(i!=4)f.squares[0][i]=DUNGEON_ELEMENT_CORRIDOR<<5;
    return 1;
}
static int event_index(int slot)
{
    int found=-1;
    for(int i=0;i<f.world.timeline.count;i++)if(f.world.timeline.events[i].kind==TIMELINE_EVENT_PROJECTILE_MOVE&&f.world.timeline.events[i].aux0==slot){if(found>=0)return -2;found=i;}
    return found;
}
static int owners(int slot)
{
    int found=0;
    for(int m=0;m<f.dungeon.header.mapCount;m++)for(int x=0;x<f.maps[m].width;x++)for(int y=0;y<f.maps[m].height;y++){
        unsigned short t=F0511_DUNGEON_GetSquareFirstThing_Compat(&f.dungeon,&f.things,m,x,y);int steps=0;
        while(t!=THING_NONE&&t!=THING_ENDOFLIST&&steps++<64){if(THING_GET_TYPE(t)==14&&THING_GET_INDEX(t)==(unsigned)slot)++found;t=F0512_DUNGEON_GetThingNext_Compat(&f.things,t);}
        if(t!=THING_ENDOFLIST)return -1;
    }
    return found;
}
static int coherent(int slot,int type)
{
    int i=event_index(slot);RT_CHECK(i>=0&&owners(slot)==1);
    const struct TimelineEvent_Compat *e=f.world.timeline.events+i;
    const struct ProjectileInstance_Compat *live=f.world.projectiles.entries+slot;
    RT_CHECK(c14[slot].eventIndex==i&&rt_read(raw14+8*slot+6)==(unsigned)i);
    RT_CHECK(e->aux2==type&&e->aux4==0&&THING_GET_TYPE(e->aux1)==14&&THING_GET_INDEX(e->aux1)==(unsigned)slot);
    RT_CHECK((unsigned)e->cell==((unsigned)e->aux1>>14)&&e->mapIndex==live->mapIndex&&e->mapX==live->mapX&&e->mapY==live->mapY&&e->cell==live->cell);
    RT_CHECK(e->fireAtTick==(unsigned)live->scheduledAtTick&&live->reserved3&&live->slotIndex==slot);
    RT_CHECK(rt_read(raw14+8*slot)==c14[slot].next&&rt_read(raw14+8*slot+2)==c14[slot].slot);
    RT_CHECK(raw14[8*slot+4]==c14[slot].kineticEnergy&&raw14[8*slot+5]==c14[slot].attack);
    return 1;
}
static int launch(int grace,int expectedSlot)
{
    struct ProjectileCreateInput_Compat in;int slot=-1;memset(&in,0,sizeof(in));
    in.category=PROJECTILE_CATEGORY_MAGICAL;in.subtype=PROJECTILE_SUBTYPE_HARM_NON_MATERIAL;
    in.ownerKind=PROJECTILE_OWNER_CHAMPION;in.ownerIndex=0;
    in.mapIndex=1;in.mapX=expectedSlot?2:0;in.direction=1;in.cell=1;in.kineticEnergy=80;in.attack=40;in.stepEnergy=10;
    in.firstMoveGraceFlag=grace;in.currentTick=(int)f.world.gameTick;in.associatedThing=0xff83;
    RT_CHECK(F0212_ORCH_CreateSourceProjectile_Compat(&f.world,&in,&slot)&&slot==expectedSlot);
    RT_CHECK(coherent(slot,grace?48:49));return 1;
}
static int hnm(void)
{
    struct ExplosionCreateInput_Compat in;memset(&in,0,sizeof(in));
    in.explosionType=C003_EXPLOSION_HARM_NON_MATERIAL;in.attack=255;in.centered=1;in.cell=EXPLOSION_CELL_CENTERED;
    in.mapIndex=0;in.mapX=0;in.mapY=0;in.currentTick=(int)f.world.gameTick;
    in.ownerKind=PROJECTILE_OWNER_CHAMPION;in.creatorProjectileSlot=-1;
    RT_CHECK(F0887_ORCH_CreateSourceExplosion_Compat(&f.world,&in,0));return 1;
}
static int interposed(int firstGrace)
{
    struct RngState_Compat rng;
    struct DungeonProjectile_Compat first;
    struct ProjectileInstance_Compat live;
    struct TimelineEvent_Compat flight;
    unsigned char raw[8];
    RT_CHECK(setup());rng=f.world.masterRng;
    RT_CHECK(hnm()); /* C25 exists BEFORE the sensor-like native launch. */
    RT_CHECK(launch(firstGrace,0));
    RT_CHECK(event_index(0)==0&&f.world.timeline.events[1].kind==TIMELINE_EVENT_EXPLOSION_ADVANCE);
    RT_CHECK(F0180_DM1_GROUP_StartWanderingOnLoadedChain_Compat(&f.world,THING_TYPE_GROUP<<10,0,1,1));
    RT_CHECK(f.world.timeline.count==3&&event_index(0)==0);
    RT_CHECK(f.world.timeline.events[1].kind==TIMELINE_EVENT_CREATURE_REACTION&&f.world.timeline.events[1].aux2==37);
    RT_CHECK(f.world.timeline.events[2].kind==TIMELINE_EVENT_EXPLOSION_ADVANCE);
    first=c14[0];live=f.world.projectiles.entries[0];flight=f.world.timeline.events[0];memcpy(raw,raw14,8);
    RT_CHECK(launch(!firstGrace,1));
    int firstIndex=firstGrace?1:0,secondIndex=firstGrace?0:1;
    RT_CHECK(event_index(0)==firstIndex&&event_index(1)==secondIndex);
    RT_CHECK(f.world.timeline.events[0].aux2==49&&f.world.timeline.events[1].aux2==48);
    RT_CHECK(f.world.timeline.events[2].aux2==37&&f.world.timeline.events[3].kind==TIMELINE_EVENT_EXPLOSION_ADVANCE);
    first.eventIndex=(unsigned short)firstIndex;rt_word(raw+6,(unsigned)firstIndex);
    RT_CHECK(!memcmp(&first,c14,sizeof(first))&&!memcmp(raw,raw14,8));
    RT_CHECK(!memcmp(&live,f.world.projectiles.entries,sizeof(live))&&!memcmp(&flight,f.world.timeline.events+firstIndex,sizeof(flight)));
    RT_CHECK(!memcmp(&rng,&f.world.masterRng,sizeof(rng)));
    RT_CHECK(coherent(0,firstGrace?48:49)&&coherent(1,firstGrace?49:48));
    /* Genuine F0219 executes both first moves and publishes C49 T+3 on
     * the off-party map. All remaining group/C25 work is actual dispatch;
     * no expected RNG state or next event is installed. */
    RT_CHECK(rt_dispatch(&f,101,&result)>=1);
    RT_CHECK(coherent(0,49)&&coherent(1,49));
    RT_CHECK(f.world.timeline.events[event_index(0)].fireAtTick==104&&f.world.timeline.events[event_index(1)].fireAtTick==104);
    RT_CHECK(!f.world.projectiles.entries[0].firstMoveGraceFlag&&!f.world.projectiles.entries[1].firstMoveGraceFlag);
    return 1;
}
static int actual_group_continuation(void)
{
    RT_CHECK(setup()&&launch(1,0));
    /* Explicit coherent synthetic loaded pending-flight deadline, not a
     * producer's normal delay or an expected post-dispatch oracle value. */
    int i=event_index(0);f.world.timeline.events[i].fireAtTick=200;f.world.projectiles.entries[0].scheduledAtTick=200;
    struct DungeonProjectile_Compat before=c14[0];unsigned char raw[8];memcpy(raw,raw14,8);
    struct ProjectileInstance_Compat runtime=f.world.projectiles.entries[0];struct TimelineEvent_Compat event=f.world.timeline.events[i];
    RT_CHECK(F0180_DM1_GROUP_StartWanderingOnLoadedChain_Compat(&f.world,THING_TYPE_GROUP<<10,0,1,1));
    RT_CHECK(rt_dispatch(&f,101,&result)>=1);
    int beforeFlight=0;i=event_index(0);
    for(int j=0;j<i;j++)if(f.world.timeline.events[j].kind==TIMELINE_EVENT_CREATURE_REACTION&&f.world.timeline.events[j].aux0==0&&f.world.timeline.events[j].aux2>=32&&f.world.timeline.events[j].aux2<=41)++beforeFlight;
    RT_CHECK(beforeFlight>0&&i>0); /* actual F0209/F0208 published ahead */
    before.eventIndex=(unsigned short)i;rt_word(raw+6,(unsigned)i);
    RT_CHECK(coherent(0,48)&&!memcmp(&before,c14,sizeof(before))&&!memcmp(raw,raw14,8));
    RT_CHECK(!memcmp(&runtime,f.world.projectiles.entries,sizeof(runtime))&&!memcmp(&event,f.world.timeline.events+i,sizeof(event)));
    return 1;
}
static int generic_stays_unknown(void)
{
    struct ProjectileCreateInput_Compat in;struct ProjectileList_Compat list;struct TimelineEvent_Compat event;int slot=-1;
    memset(&in,0,sizeof(in));memset(&list,0,sizeof(list));in.category=PROJECTILE_CATEGORY_MAGICAL;in.subtype=PROJECTILE_SUBTYPE_HARM_NON_MATERIAL;
    in.ownerKind=PROJECTILE_OWNER_CHAMPION;in.direction=1;in.cell=1;in.kineticEnergy=80;in.attack=40;in.stepEnergy=10;in.firstMoveGraceFlag=1;in.currentTick=100;in.associatedThing=0xff83;
    RT_CHECK(F0810_PROJECTILE_Create_Compat(&in,&list,&slot,&event));
    RT_CHECK(event.aux1==PROJECTILE_OWNER_CHAMPION&&event.aux2==0&&event.aux4==0);return 1;
}
int main(void)
{
    if(!interposed(1)||!interposed(0)||!actual_group_continuation()||!generic_stays_unknown())return 1;
    puts("PASS R6 native C14 first/requeue/order/index/lifetime draft contracts; synthetic only");return 0;
}
