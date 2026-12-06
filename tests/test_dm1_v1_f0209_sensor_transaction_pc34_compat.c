/* Real F0267/F0276/F0268 producers, no fabricated pressure timers.
 * Synthetic source-shaped fixture; no original-media parity claim.
 * GROUP.C F0209:1923-1943; MOVESENS.C F0276/F0272/F0268. */
#include "dm1_v1_resident_tp_fixture.h"
#include "dm1_v1_offparty_edition_policy.h"
#include "dm1_v1_creature_sound_pc34_compat.h"
#include "dm1_v1_sound_pc34_compat.h"
static ResidentTpFixture f;
static int source_sound_mode,source_invalid_owner;
static int sound_requests, sound_bad;
static DM1SourceSoundRequest_Compat sound_log[16];
static int source_request(void *user, struct GameWorld_Compat *world,
    const DM1SourceSoundRequest_Compat *request)
{
    ResidentTpFixture *owner = user;
    if (!owner || world != &owner->world || request->gameTick != world->gameTick ||
        request->partyMapIndex != world->partyMapIndex ||
        request->partyX != world->party.mapX || request->partyY != world->party.mapY ||
        sound_requests >= 16) { sound_bad = 1; return 0; }
    /* The off-party transaction must already have committed its destination. */
    if (world->gameTick == 102 &&
        F0511_DUNGEON_GetSquareFirstThing_Compat(world->dungeon, world->things, 1, 0, 0) !=
        (THING_TYPE_SENSOR << 10 | 2)) { sound_bad = 1; return 0; }
    sound_log[sound_requests++] = *request;
    return 1;
}
static int dispatch_with_source_sound(ResidentTpFixture *owner,int tick,struct TickResult_Compat *result)
{
    DM1RuntimeContext_Compat context;
    DM1SourceSoundRuntime_Compat audio={owner,source_invalid_owner?NULL:source_request,NULL};
    if (!source_sound_mode) return rt_dispatch(owner,tick,result);
    memset(&context,0,sizeof(context));
    context.projectileSourceProfileBound=1;context.projectileSourceProfile=DM1_F0216_SOURCE_PC34;
    context.sourceSoundRuntime=&audio;
    owner->world.gameTick=owner->world.timeline.nowTick=tick;
    memset(result,0,sizeof(*result));
    return F0887_ORCH_DispatchTimelineEventsWithContext_Compat(&owner->world,result,&context);
}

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

static struct GameWorld_Compat expectedWorld;
static struct DungeonThings_Compat beforeThings;
static struct DungeonDatState_Compat beforeDungeon;
static struct DungeonMapTiles_Compat beforeTiles[2];
static struct DungeonSensor_Compat sensors[3],beforeSensors[3];
static unsigned char rawSensors[24],beforeRawSensors[24],rawWeapon[4],beforeRawWeapon[4];
static struct DungeonWeapon_Compat weapon,beforeWeapon;
static struct DungeonGroup_Compat beforeGroup;
static unsigned char beforeRawGroup[16],beforeSquares[2][9];
static unsigned short beforeHeads[8],beforeColumns[7];
static struct TimelineQueue_Compat beforeQueue,expectedQueue;
static struct TimelineEvent_Compat beforeC49;
static struct ProjectileInstance_Compat beforeRuntime;
static struct DungeonProjectile_Compat beforeC14;
static unsigned char beforeRawC14[8];
static struct RngState_Compat beforeRng;
static struct SensorEffectList_Compat beforeEffects;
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
    RT_CHECK(rt_init(&f,0));
    RT_CHECK(dm1_v1_offparty_policy_bind_admitted_graphics(1,
        "fa6b1aa29e191418713bf2cda93d962e",
        &f.dungeon.dm1OffPartyEditionPolicyBound, &f.dungeon.dm1OffPartyEditionPolicy));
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
    /* C001 HOLD preparation plate generates one real C05T116 per enter/
     * leave at current world101; it never creates fabricated future input. */
    sensors[1].next=THING_ENDOFLIST;sensors[1].sensorType=DM1_SENSOR_FLOOR_THERON_PARTY_CREATURE_OBJECT;
    sensors[1].effect=DM1_EFFECT_HOLD;sensors[1].value=15;sensors[1].targetMapY=2;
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
    RT_CHECK(dispatch_with_source_sound(&f,101,&result)==(projectile?2:1));
    RT_CHECK(!rt_ai_owners(&f)&&source_capacity_retired()&&rt_group_owners(&f,1,1,0)==1);
    RT_CHECK(f.world.timeline.count==(projectile?2:1)&&f.world.timeline.events[0].aux2==37&&f.world.timeline.events[0].fireAtTick==102);
    if(projectile)RT_CHECK(rt_c49_index(&f)==1&&f.world.timeline.events[1].fireAtTick==104&&f.c14.eventIndex==1&&rt_read(f.rawC14+6)==1&&c14_owner()==1);
    RT_CHECK(sensors[2].sensorType==DM1_SENSOR_FLOOR_CREATURE);
    return 1;
}
static int run(const char *mode)
{
    int c14=!strcmp(mode,"c14-positive")||!strcmp(mode,"c14-bad-runtime");
    int fullPositive=!strcmp(mode,"full-positive"),fullReject=!strcmp(mode,"full-reject");
    int malformed=!strcmp(mode,"c14-bad-runtime"),invalidOwner=!strcmp(mode,"invalid-owner");
    int reject=fullReject||malformed||invalidOwner;
    int fill=fullPositive||fullReject,index=-1;
    struct TickResult_Compat result;struct TimelineEvent_Compat popped;
    struct DM1CreatureInfo_Compat info;
    RT_CHECK(setup(c14)); source_invalid_owner=invalidOwner; sound_requests=0;sound_bad=0;memset(sound_log,0,sizeof(sound_log));
    if(fill){
        int goal=fullReject?TIMELINE_QUEUE_CAPACITY:TIMELINE_QUEUE_CAPACITY-1;
        int y=0,produced=0;
        while(f.world.timeline.count<goal){
            int before=f.world.timeline.count;RT_CHECK(object_move(0,y,0,1-y));y=1-y;
            RT_CHECK(f.world.timeline.count==before+1);produced++;
        }
        RT_CHECK(remote_count(116,0,0,2,DM1_EVENT_CORRIDOR)==produced&&f.world.gameTick==101);
    }
    if(malformed)f.world.projectiles.entries[0].scheduledAtTick++;
    f.world.gameTick=f.world.timeline.nowTick=102;
    beforeQueue=expectedQueue=f.world.timeline;RT_CHECK(F0723_TIMELINE_Pop_Compat(&expectedQueue,&popped));
    RT_CHECK(popped.kind==TIMELINE_EVENT_CREATURE_REACTION&&popped.aux2==37&&popped.fireAtTick==102);
    expectedWorld=f.world;expectedWorld.timeline=expectedQueue;
    expectedWorld.pc34M10ProjectileDispatchMask=0;expectedWorld.pc34M10ProjectileDispatchTick=102;
    beforeThings=f.things;beforeDungeon=f.dungeon;memcpy(beforeTiles,f.tiles,sizeof(f.tiles));
    beforeGroup=f.groups[0];memcpy(beforeRawGroup,f.rawGroups,16);
    memcpy(beforeSensors,sensors,sizeof(sensors));memcpy(beforeRawSensors,rawSensors,sizeof(rawSensors));
    memcpy(beforeSquares,f.squares,sizeof(f.squares));memcpy(beforeHeads,f.heads,sizeof(f.heads));memcpy(beforeColumns,f.columns,sizeof(f.columns));
    beforeWeapon=weapon;memcpy(beforeRawWeapon,rawWeapon,4);beforeRng=f.world.masterRng;beforeEffects=f.world.pendingSensorEffects;
    if(c14){index=rt_c49_index(&f);beforeC49=f.world.timeline.events[index];beforeRuntime=f.world.projectiles.entries[0];beforeC14=f.c14;memcpy(beforeRawC14,f.rawC14,8);}
    struct DungeonGroup_Compat *groupPointer=f.things.groups;struct DungeonSensor_Compat *sensorPointer=f.things.sensors;
    unsigned char *rawPointer=f.things.rawThingData[THING_TYPE_SENSOR];struct DungeonProjectile_Compat *c14Pointer=f.things.projectiles;
    RT_CHECK(F0890d_ORCH_GetCreatureInfoForWorld_Compat(&f.world,CREATURE_TYPE_TROLIN,&info)&&!(info.attributes&DM1_ATTR_LEVITATION)&&info.movementTicks==13);
    RT_CHECK(dispatch_with_source_sound(&f,102,&result)==1);
    RT_CHECK(f.things.groups==groupPointer&&f.things.sensors==sensorPointer&&f.things.rawThingData[THING_TYPE_SENSOR]==rawPointer&&f.things.projectiles==c14Pointer);
    RT_CHECK(!rt_ai_owners(&f)&&f.world.creatureAICount==0&&source_capacity_retired());
    fprintf(stderr,"observed %s queue%d->%d rng%08x->%08x physicalOld%d/new%d sensorType%d C05T103:%d c49Index%d rawIndex%u\n",mode,beforeQueue.count,f.world.timeline.count,(unsigned)beforeRng.seed,(unsigned)f.world.masterRng.seed,rt_group_owners(&f,1,1,0),rt_group_owners(&f,1,0,0),sensors[2].sensorType,remote_count(103,1,2,1,DM1_EVENT_CORRIDOR),rt_c49_index(&f),rt_read(f.rawC14+6));
    RT_CHECK(!sound_bad);
    if(reject){
        RT_CHECK(sound_requests==0);
        /* Entry rollback excludes the already-consumed C37 and ordinary
         * pop-index rebasing. It includes every actual sensor/physical/RNG
         * effect of the cold branch. No WILL_FAIL expectations. */
        RT_CHECK(!memcmp(&expectedWorld,&f.world,sizeof(f.world)));
        RT_CHECK(!memcmp(&beforeThings,&f.things,sizeof(f.things))&&!memcmp(&beforeDungeon,&f.dungeon,sizeof(f.dungeon))&&!memcmp(beforeTiles,f.tiles,sizeof(f.tiles)));
        RT_CHECK(!memcmp(&beforeRng,&f.world.masterRng,sizeof(beforeRng)));
        RT_CHECK(!memcmp(&beforeGroup,f.groups,sizeof(beforeGroup))&&!memcmp(beforeRawGroup,f.rawGroups,16));
        RT_CHECK(!memcmp(beforeSensors,sensors,sizeof(sensors))&&!memcmp(beforeRawSensors,rawSensors,sizeof(rawSensors)));
        RT_CHECK(!memcmp(beforeSquares,f.squares,sizeof(f.squares))&&!memcmp(beforeHeads,f.heads,sizeof(f.heads))&&!memcmp(beforeColumns,f.columns,sizeof(f.columns)));
        RT_CHECK(!memcmp(&beforeEffects,&f.world.pendingSensorEffects,sizeof(beforeEffects))&&result.emissionCount==0);
        RT_CHECK(!memcmp(&expectedQueue,&f.world.timeline,sizeof(expectedQueue)));
        RT_CHECK(rt_group_owners(&f,1,1,0)==1&&!rt_group_owners(&f,1,0,0));
    }else{
        RT_CHECK(f.world.masterRng.seed==beforeRng.seed*UINT32_C(0xBB40E62D)+UINT32_C(11));
        RT_CHECK(rt_group_owners(&f,1,0,0)==1&&!rt_group_owners(&f,1,1,0));
        RT_CHECK(f.groups[0].direction==beforeGroup.direction&&f.groups[0].cells==beforeGroup.cells&&f.groups[0].slot==beforeGroup.slot&&f.groups[0].health[0]==100);
        RT_CHECK(f.groups[0].next==THING_ENDOFLIST&&rt_read(f.rawGroups)==THING_ENDOFLIST);
        RT_CHECK(sensors[2].sensorType==DM1_SENSOR_DISABLED&&(rt_read(rawSensors+18)&127)==0&&sensors[2].onceOnly==1);
        RT_CHECK(sensors[2].next==(THING_TYPE_GROUP<<10)&&rt_read(rawSensors+16)==(THING_TYPE_GROUP<<10));
        RT_CHECK(remote_count(103,1,2,1,DM1_EVENT_CORRIDOR)==1&&f.world.pendingSensorEffects.count==beforeEffects.count+1);
        if(source_sound_mode){
            RT_CHECK(sound_requests==2&&sound_log[0].soundIndex==DM1_CreatureSound_MovementIndexForOrdinal(info.attackSoundOrdinal)&&sound_log[1].soundIndex==DM1_SND_SWITCH);
            for(int i=0;i<2;i++)RT_CHECK(sound_log[i].mode==1&&sound_log[i].sourceMapIndex==1&&sound_log[i].sourceX==0&&sound_log[i].sourceY==0);
        }
        int slow=0,moved=0,sound=0;
        for(int i=0;i<f.world.timeline.count;i++){
            const struct TimelineEvent_Compat *e=f.world.timeline.events+i;
            if(e->kind==TIMELINE_EVENT_CREATURE_REACTION&&e->aux0==0){slow++;RT_CHECK(e->aux2==37&&e->fireAtTick==128&&e->mapIndex==1&&e->mapX==0&&e->mapY==0&&e->aux3==0&&e->aux4==(0x100|TIMELINE_AUX4_SOURCE_PRIORITY_VALID|242));}
        }
        for(int i=0;i<result.emissionCount;i++){
            const struct TickEmission_Compat *e=result.emissions+i;
            if(source_sound_mode&&e->kind==EMIT_CREATURE_MOVED)RT_CHECK(e->reserved&DM1_MOVE_EMISSION_SOUND_OWNED);
            moved+=e->kind==EMIT_CREATURE_MOVED&&e->payload[0]==0&&e->payload[1]==CREATURE_TYPE_TROLIN&&e->payload[2]==0&&e->payload[3]==0;
            sound+=e->kind==EMIT_SOUND_REQUEST&&e->payload[1]==0&&e->payload[2]==0&&e->payload[3]==1;
        }RT_CHECK(slow==1&&moved==1&&sound==(source_sound_mode?0:1));
        RT_CHECK(f.world.timeline.count==beforeQueue.count+1);
        if(fullPositive)RT_CHECK(f.world.timeline.count==TIMELINE_QUEUE_CAPACITY);
    }
    RT_CHECK(!memcmp(&beforeWeapon,&weapon,sizeof(weapon))&&!memcmp(beforeRawWeapon,rawWeapon,4));
    if(c14){
        index=rt_c49_index(&f);int expected=reject?0:1;
        RT_CHECK(index==expected&&f.c14.eventIndex==expected&&rt_read(f.rawC14+6)==(unsigned)expected&&c14_owner()==1);
        beforeC14.eventIndex=(unsigned short)expected;beforeRawC14[6]=(unsigned char)expected;beforeRawC14[7]=0;
        RT_CHECK(!memcmp(&beforeC14,&f.c14,sizeof(f.c14))&&!memcmp(beforeRawC14,f.rawC14,8));
        RT_CHECK(!memcmp(&beforeC49,f.world.timeline.events+index,sizeof(beforeC49))&&!memcmp(&beforeRuntime,f.world.projectiles.entries,sizeof(beforeRuntime)));
    }
    return 1;
}
int main(int argc,char **argv)
{
    const char* mode=argc>1?argv[1]:"sensor-positive";
    if(!strncmp(mode,"source-",7)){source_sound_mode=1;mode+=7;}
    return run(mode)?0:1;
}
