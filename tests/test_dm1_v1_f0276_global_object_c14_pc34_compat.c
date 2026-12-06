/* Global F0276 object caller with a real C49 owner: no offparty stage.
 * Synthetic source-shaped fixture; no full-caller atomicity claim. */
#include "dm1_v1_resident_tp_fixture.h"
#include "dm1_v1_offparty_edition_policy.h"
static ResidentTpFixture f;
static int source_capacity_retired(void)
{
    const unsigned char zero[sizeof(f.world.pc34ActiveGroupHistory[0])] = {0};
    /* SourceCount is admitted storage capacity, not the live owner count.
     * F0184 retirement clears the departed row without shrinking capacity. */
    return f.world.pc34ActiveGroupSourceCount == 1 &&
        !f.world.pc34ActiveGroupSourceSlotValid[0] &&
        f.world.pc34ActiveGroupSourceSlot[0] == -1 &&
        !f.world.pc34ActiveGroupDirections[0] &&
        !f.world.pc34ActiveGroupHomeMapX[0] &&
        !f.world.pc34ActiveGroupHomeMapY[0] &&
        !memcmp(zero, &f.world.pc34ActiveGroupHistory[0], sizeof(zero));
}

static struct DungeonSensor_Compat sensors[3];
static unsigned char rawSensors[24],rawWeapon[4];
static struct DungeonWeapon_Compat weapon;
static void sensor_raw(int i)
{
    const struct DungeonSensor_Compat *s=sensors+i;unsigned char *r=rawSensors+8*i;
    rt_word(r,s->next);rt_word(r+2,s->sensorType|((unsigned)s->sensorData<<7));
    rt_word(r+4,(s->onceOnly<<2)|(s->effect<<3)|(s->revertEffect<<5)|(s->audible<<6)|(s->value<<7)|(s->localEffect<<11)|(s->ornamentOrdinal<<12));
    rt_word(r+6,(s->targetCell<<4)|(s->targetMapX<<6)|(s->targetMapY<<11));
}
static int remote_count(int tick,int map,int x,int y,int type)
{
    int n=0;for(int i=0;i<f.world.timeline.count;i++){
        const struct TimelineEvent_Compat *e=f.world.timeline.events+i;
        n+=e->kind==TIMELINE_EVENT_SQUARE_STATE&&e->fireAtTick==(unsigned)tick&&e->mapIndex==map&&e->mapX==x&&e->mapY==y&&e->aux0==type;
    }return n;
}
static int object_move(int sx,int sy,int dx,int dy)
{
    struct F0267ThingMoveRequestPc34Compat req;struct F0267ThingMoveResultPc34Compat out;
    memset(&req,0,sizeof(req));memset(&out,0,sizeof(out));req.thing=THING_TYPE_WEAPON<<10;
    req.sourceMapX=sx;req.sourceMapY=sy;req.destinationMapX=dx;req.destinationMapY=dy;
    RT_CHECK(F0267_MOVE_MoveThingOnLoadedChain_Compat(&f.world,&req,&out));
    RT_CHECK(out.moved&&out.sourceUnlinked&&out.destinationLinked&&!out.sensorDispatchOverflow&&out.sensorDispatches==1);
    /* The test caller consumes each preparation move's bounded receipt;
     * its authoritative F0268 queue event remains present. This prevents
     * receipt-capacity pressure from masquerading as queue capacity. */
    RT_CHECK(f.world.pendingSensorEffects.count==1);
    memset(&f.world.pendingSensorEffects,0,sizeof(f.world.pendingSensorEffects));
    return 1;
}
static int launch_away(void)
{
    struct ProjectileCreateInput_Compat in;int slot=-1;memset(&in,0,sizeof(in));
    csb_v1_projectile_speed_normalization_set(0);
    in.category=PROJECTILE_CATEGORY_MAGICAL;in.subtype=PROJECTILE_SUBTYPE_HARM_NON_MATERIAL;
    in.ownerKind=PROJECTILE_OWNER_CHAMPION;in.ownerIndex=0;in.mapIndex=1;in.mapY=2;in.direction=1;in.cell=1;
    in.kineticEnergy=80;in.attack=40;in.stepEnergy=10;in.firstMoveGraceFlag=1;in.currentTick=100;in.associatedThing=0xff83;
    return F0212_ORCH_CreateSourceProjectile_Compat(&f.world,&in,&slot)&&slot==0;
}
static int c14_owner(void)
{
    int n=0;const struct ProjectileInstance_Compat *live=f.world.projectiles.entries;
    for(int m=0;m<2;m++)for(int x=0;x<3;x++)for(int y=0;y<3;y++){
        unsigned short t=F0511_DUNGEON_GetSquareFirstThing_Compat(&f.dungeon,&f.things,m,x,y);int guard=0;
        while(t!=THING_NONE&&t!=THING_ENDOFLIST&&guard++<64){
            if(THING_GET_TYPE(t)==THING_TYPE_PROJECTILE&&THING_GET_INDEX(t)==0){
                RT_CHECK(m==live->mapIndex&&x==live->mapX&&y==live->mapY&&THING_GET_CELL(t)==live->cell);++n;
            }t=F0512_DUNGEON_GetThingNext_Compat(&f.things,t);
        }RT_CHECK(guard<64);
    }return n;
}
static int setup(int projectile)
{
    struct TickResult_Compat result;
    RT_CHECK(rt_init(&f,0));RT_CHECK(dm1_v1_offparty_policy_bind_admitted_graphics(1,"fa6b1aa29e191418713bf2cda93d962e",&f.dungeon.dm1OffPartyEditionPolicyBound,&f.dungeon.dm1OffPartyEditionPolicy));
    /* Authentic non-levitating native info: Trolin MOV13 -> slow delay26.
     * Creature type/AI mirror/allowlist/raw pool agree before transport. */
    f.groups[0].creatureType=CREATURE_TYPE_TROLIN;rt_group_raw(&f,0);
    f.world.creatureAI[0].creatureType=CREATURE_TYPE_TROLIN;
    for(int m=0;m<2;m++)f.maps[m].allowedCreatureTypes[0]=CREATURE_TYPE_TROLIN;
    f.tp.targetMapIndex=1;rt_word(f.rawTp+4,1<<8);
    f.squares[0][1]=f.squares[0][2]=DUNGEON_ELEMENT_CORRIDOR<<5;
    f.things.sensors=sensors;f.things.sensorCount=f.things.thingCounts[THING_TYPE_SENSOR]=f.dungeon.header.thingCounts[THING_TYPE_SENSOR]=3;
    f.things.rawThingData[THING_TYPE_SENSOR]=rawSensors;
    memset(sensors,0,sizeof(sensors));memset(rawSensors,0,sizeof(rawSensors));
    /* Initial C001 plate really creates C08T101 when the C05 object enters. */
    sensors[0].next=THING_ENDOFLIST;sensors[0].sensorType=DM1_SENSOR_FLOOR_THERON_PARTY_CREATURE_OBJECT;
    sensors[0].onceOnly=1;sensors[0].effect=DM1_EFFECT_SET;sensors[0].value=1;sensors[0].targetMapX=sensors[0].targetMapY=1;
    /* C001 HOLD object plate generates one real C05 at current time+1 per enter/
     * leave; it never creates fabricated future input. */
    sensors[1].next=THING_ENDOFLIST;sensors[1].sensorType=DM1_SENSOR_FLOOR_THERON_PARTY_CREATURE_OBJECT;
    sensors[1].effect=DM1_EFFECT_HOLD;sensors[1].value=1;sensors[1].targetMapY=2;
    /* C007 once-only destination plate: actual cold group addition ->C05T103. */
    sensors[2].next=THING_ENDOFLIST;sensors[2].sensorType=DM1_SENSOR_FLOOR_CREATURE;
    sensors[2].onceOnly=1;sensors[2].audible=1;sensors[2].effect=DM1_EFFECT_SET;sensors[2].value=1;sensors[2].targetMapX=2;sensors[2].targetMapY=1;
    for(int i=0;i<3;i++)sensor_raw(i);
    RT_CHECK(F0514_DUNGEON_LinkThingToList_Compat(&f.dungeon,&f.things,THING_TYPE_SENSOR<<10,THING_ENDOFLIST,0,0,0));
    RT_CHECK(F0514_DUNGEON_LinkThingToList_Compat(&f.dungeon,&f.things,(THING_TYPE_SENSOR<<10)|1,THING_ENDOFLIST,0,0,1));
    RT_CHECK(F0514_DUNGEON_LinkThingToList_Compat(&f.dungeon,&f.things,(THING_TYPE_SENSOR<<10)|2,THING_ENDOFLIST,1,0,0));
    memset(&weapon,0,sizeof(weapon));weapon.next=THING_ENDOFLIST;memset(rawWeapon,0,4);rt_word(rawWeapon,weapon.next);
    f.things.weapons=&weapon;f.things.weaponCount=f.things.thingCounts[THING_TYPE_WEAPON]=f.dungeon.header.thingCounts[THING_TYPE_WEAPON]=1;f.things.rawThingData[THING_TYPE_WEAPON]=rawWeapon;
    RT_CHECK(F0514_DUNGEON_LinkThingToList_Compat(&f.dungeon,&f.things,THING_TYPE_WEAPON<<10,THING_ENDOFLIST,0,1,0));
    if(projectile)RT_CHECK(launch_away());
    RT_CHECK(object_move(1,0,0,0));
    RT_CHECK(remote_count(101,0,1,1,DM1_EVENT_TELEPORTER)==1&&sensors[0].sensorType==DM1_SENSOR_DISABLED&&(rt_read(rawSensors+2)&127)==0);
    RT_CHECK(rt_dispatch(&f,101,&result)==(projectile?2:1));
    RT_CHECK(!rt_ai_owners(&f)&&source_capacity_retired()&&rt_group_owners(&f,1,1,0)==1);
    RT_CHECK(f.world.timeline.count==(projectile?2:1)&&f.world.timeline.events[0].aux2==37&&f.world.timeline.events[0].fireAtTick==102);
    if(projectile)RT_CHECK(rt_c49_index(&f)==1&&f.world.timeline.events[1].fireAtTick==104&&f.c14.eventIndex==1&&rt_read(f.rawC14+6)==1&&c14_owner()==1);
    RT_CHECK(sensors[2].sensorType==DM1_SENSOR_FLOOR_CREATURE);
    return 1;
}

static int run(void)
{
    struct TimelineEvent_Compat beforeMove;
    struct ProjectileInstance_Compat beforeRuntime;
    struct DungeonProjectile_Compat beforeC14;
    unsigned char beforeRaw[8];struct RngState_Compat rng;
    RT_CHECK(setup(1));RT_CHECK(rt_c49_index(&f)==1);
    beforeMove=f.world.timeline.events[1];beforeRuntime=f.world.projectiles.entries[0];beforeC14=f.c14;memcpy(beforeRaw,f.rawC14,8);rng=f.world.masterRng;
    /* Open input phase102 admits a real object move before its due drain.
     * Its existing C37T102 remains ahead of new C05T103 and C49T104. */
    f.world.gameTick=f.world.timeline.nowTick=102;
    RT_CHECK(object_move(0,0,0,1));
    RT_CHECK(remote_count(103,0,0,2,DM1_EVENT_CORRIDOR)==1&&f.world.timeline.count==3);
    RT_CHECK(f.world.timeline.events[0].kind==TIMELINE_EVENT_CREATURE_REACTION&&f.world.timeline.events[0].fireAtTick==102);
    int index=rt_c49_index(&f);
    fprintf(stderr,"observed globalObject actualIndex%d typed%u raw%u\n",index,f.c14.eventIndex,rt_read(f.rawC14+6));
    RT_CHECK(index==2&&f.c14.eventIndex==2&&rt_read(f.rawC14+6)==2&&c14_owner()==1);
    beforeC14.eventIndex=2;beforeRaw[6]=2;beforeRaw[7]=0;
    RT_CHECK(!memcmp(&beforeMove,f.world.timeline.events+2,sizeof(beforeMove))&&!memcmp(&beforeRuntime,f.world.projectiles.entries,sizeof(beforeRuntime)));
    RT_CHECK(!memcmp(&beforeC14,&f.c14,sizeof(f.c14))&&!memcmp(beforeRaw,f.rawC14,8)&&!memcmp(&rng,&f.world.masterRng,sizeof(rng)));
    RT_CHECK(!rt_ai_owners(&f)&&source_capacity_retired()&&rt_group_owners(&f,1,1,0)==1);
    return 1;
}
int main(void){return run()?0:1;}
