/* Native C65 source integration. The included old suite remains a separately
 * registered compact control; reuse its declared fixture without running it
 * twice. TIMELINE.C F0245:974-998 / F0246:1008-1027. */
#define main retained_c65_compact_generator_main
#include "test_m10_c006_generator_reenable_dispatch_pc34_compat.c"
#undef main
#include "dm1_pc34_door_square_native_timeline.h"
#define N65_CHECK(c,m) do { if (!expect((c),(m))) { ok=0; goto done; } } while (0)

static unsigned n65_word(const unsigned char *p)
{
    return (unsigned)p[0] | ((unsigned)p[1]<<8);
}

static int n65_prepare_with_ticks(struct GameWorld_Compat *world,int capacity,int full,int ticks)
{
    struct TickResult_Compat boot={0};
    struct DungeonThings_Compat *things;
    if (!build_world(world)) return 0;
    things=world->things;
    /* Declared source fixture, before native admission: remove the compact
     * fixture's unused flagged SFT placeholder and synchronize capacities. */
    world->dungeon->tiles[0].squareData[7]&=(unsigned char)~DUNGEON_SQUARE_MASK_THING_LIST;
    world->dungeon->header.squareFirstThingCount=things->squareFirstThingCount=1;
    world->dungeon->header.thingCounts[THING_TYPE_GROUP]=things->groupCount;
    world->dungeon->header.thingCounts[THING_TYPE_SENSOR]=things->sensorCount;
    things->sensors[0].sensorType=RUNTIME_SENSOR_TYPE_DISABLED;
    things->sensors[0].sensorData=7;
    things->sensors[1].sensorType=RUNTIME_SENSOR_TYPE_FLOOR_GROUP_GENERATOR;
    things->sensors[1].sensorData=0; /* Original single Scorpion. */
    things->sensors[1].value=1;
    things->sensors[1].audible=1;
    things->sensors[1].localMultiple=1|(ticks<<4); /* Cold health1/ticks. */
    things->sensors[2].sensorType=full ? RUNTIME_SENSOR_TYPE_FLOOR_GROUP_GENERATOR : RUNTIME_SENSOR_TYPE_DISABLED;
    things->sensors[2].sensorData=23;
    things->sensors[2].value=1;
    things->sensors[2].onceOnly=full;
    for (int i=0;i<3;i++) test_sync_sensor_raw_record(things,i);
    world->gameTick=100;
    world->masterRng.seed=0x65u;
    if (!F0196_DM1_GROUP_InitializeActiveGroups_Compat(world) ||
        !F0730_TIMELINE_InitNativePC34_Compat(&world->timeline,100,capacity) ||
        F0195_DM1_GROUP_AddAllActiveGroupsWithResult_Compat(world,&boot)!=0 ||
        world->creatureAICount || world->timeline.count ||
        !F0729_TIMELINE_IsNativePC34_Compat(&world->timeline)) {
        F0883_WORLD_Free_Compat(world);
        return 0;
    }
    return 1;
}

static int n65_prepare(struct GameWorld_Compat *world,int capacity,int full)
{
    return n65_prepare_with_ticks(world,capacity,full,1);
}

static int n65_sender(struct GameWorld_Compat *world)
{
    struct TimelineEvent_Compat payload={0};
    struct DM1_Event_V1 source;
    int physical=-1;
    payload.kind=TIMELINE_EVENT_SQUARE_STATE;
    payload.fireAtTick=100;
    payload.mapIndex=0;
    payload.mapX=payload.mapY=1;
    payload.aux0=DM1_EVENT_CORRIDOR;
    payload.aux1=DM1_EFFECT_SET;
    return DM1_PC34_DoorSquare_PackNew(&payload,&source) &&
        F0733_TIMELINE_NativeSchedule_Compat(&world->timeline,&source,&payload,&physical);
}

static int n65_generated_owner(const struct GameWorld_Compat *world)
{
    const struct DungeonGroup_Compat *g=&world->things->groups[0];
    const unsigned char *raw=world->things->rawThingData[THING_TYPE_GROUP];
    unsigned short head=F0511_DUNGEON_GetSquareFirstThing_Compat(world->dungeon,world->things,0,1,1);
    return g->next!=THING_NONE && g->creatureType==0 && g->count==0 &&
        g->health[0]>0 && g->cells==255 && world->creatureAICount==1 &&
        world->pc34ActiveGroupSourceSlotValid[0] &&
        world->pc34ActiveGroupSourceSlot[0]>=0 &&
        world->pc34ActiveGroupSourceSlot[0]<DM1_PC34_ACTIVE_GROUP_CAPACITY &&
        raw[5]==world->pc34ActiveGroupSourceSlot[0] && raw[5]!=g->cells &&
        n65_word(raw)==g->next && n65_word(raw+6)==g->health[0] &&
        world->creatureAI[0].reserved0==0 && world->creatureAI[0].groupCells==255 &&
        test_count_chain_type(world->things,head,THING_TYPE_GROUP)==1;
}

struct N65SoundCapture { int count,invalid; };
static int n65_sound_request(void *user,struct GameWorld_Compat *world,
    const DM1SourceSoundRequest_Compat *request)
{
    struct N65SoundCapture *capture=user;
    if (capture->count<2 &&
        (!request || request->soundIndex!=DM1_SND_BUZZ || request->mode!=1 ||
         request->gameTick!=100 || request->sourceMapIndex!=0 ||
         request->sourceX!=1 || request->sourceY!=1 ||
         world->things->sensors[1].sensorType!=RUNTIME_SENSOR_TYPE_FLOOR_GROUP_GENERATOR ||
         !n65_generated_owner(world))) capture->invalid=1;
    capture->count++;
    return 1;
}
static int n65_phase(struct GameWorld_Compat *world,const struct TickInput_Compat *input,
    struct TickResult_Compat *result,const DM1RuntimeContext_Compat *context)
{
    int rc;
    memset(result,0,sizeof(*result));
    rc=F0884_ORCH_ApplySourceFrameCommand_Compat(world,input,result);
    if (rc!=ORCH_OK) return rc;
    return F0884_ORCH_EndSourceInputPhaseWithContext_Compat(world,result,NULL,NULL,NULL,context);
}

/* F0185 places no group on the party's map when 5 or fewer places are left:
 * 110 places on PC 3.4 and Amiga 3.6, 60 on Atari ST and Amiga 2.x (F0196). */
static int n65_limit_case(int edition,int groups,int placed)
{
    static struct GameWorld_Compat world;
    struct TickInput_Compat input={0};
    struct TickResult_Compat result;
    DM1RuntimeContext_Compat context={0};
    int ok=1;
    if (!n65_prepare(&world,16,0)) return 0;
    DM1_BindMeleeEdition_Compat(&world,edition);
    for (int i=0;i<groups;i++) {
        memset(&world.creatureAI[i],0,sizeof(world.creatureAI[i]));
        world.creatureAI[i].reserved0=100+i;
        world.pc34ActiveGroupSourceSlot[i]=(int16_t)i;
        world.pc34ActiveGroupSourceSlotValid[i]=1;
    }
    world.creatureAICount=groups;
    N65_CHECK(n65_sender(&world),"queued C05 sender on a crowded map");
    context.leaderHandThing=THING_NONE;
    (void)n65_phase(&world,&input,&result,&context);
    N65_CHECK((world.things->groups[0].next!=THING_NONE)==placed,
              "generator obeys the edition's number of active groups");
    N65_CHECK(world.creatureAICount==groups+placed,"active groups on the crowded map");
done:
    if (!ok) fprintf(stderr,"edition %d, %d groups: now %d\n",edition,groups,world.creatureAICount);
    F0883_WORLD_Free_Compat(&world);
    return ok;
}

static int n65_case(int full)
{
    static struct GameWorld_Compat world;
    struct TickInput_Compat input={0};
    struct TickResult_Compat result;
    struct N65SoundCapture capture={0};
    DM1SourceSoundRuntime_Compat sound={0};
    DM1RuntimeContext_Compat context={0}; /* Compile coherently with Context56. */
    struct DM1_Event_V1 source;
    struct TimelineEvent_Compat payload;
    unsigned char laterBefore[8],generatorBefore[8],firstBefore[8];
    int physical=-1,c65=0,c37=0,buzz=0,ok=1,rc;
    if (!n65_prepare(&world,full?1:8,full)) return 0;
    memcpy(laterBefore,world.things->rawThingData[THING_TYPE_SENSOR]+16,8);
    memcpy(generatorBefore,world.things->rawThingData[THING_TYPE_SENSOR]+8,8);
    memcpy(firstBefore,world.things->rawThingData[THING_TYPE_SENSOR],8);
    generatorBefore[2]&=0x80u; /* Expected M044 Type-only disable, local copy. */
    firstBefore[2]=(unsigned char)((firstBefore[2]&0x80u)|6u);
    N65_CHECK(n65_sender(&world),"actual native queued C05 sender");
    input.command=CMD_NONE;
    sound.user=&capture;
    sound.request=n65_sound_request;
    context.leaderHandThing=THING_NONE;
    context.sourceSoundRuntime=&sound;
    rc=n65_phase(&world,&input,&result,&context);
    N65_CHECK(full ? rc==ORCH_FAIL&&world.pc34NativeTimelineFault : rc==ORCH_OK&&!world.pc34NativeTimelineFault,
              "native producer succeeds or reaches genuine full-pool fatal cut");
    N65_CHECK(n65_generated_owner(&world),"actual F0185 raw C04/ACTIVE and unique physical group owner");
    for (int i=0;i<result.emissionCount;i++)
        buzz+=result.emissions[i].kind==EMIT_SOUND_REQUEST && result.emissions[i].payload[0]==DM1_SND_BUZZ;
    N65_CHECK(capture.count==2&&!capture.invalid&&buzz==0,
              "two real F0064 mode1 callbacks own placement/audible buzz before disable, without duplicate generic cues");
    N65_CHECK(world.things->sensors[1].sensorType==RUNTIME_SENSOR_TYPE_DISABLED &&
              !(n65_word(world.things->rawThingData[THING_TYPE_SENSOR]+10)&127),
              "generating sensor disabled in actual raw and typed state");
    N65_CHECK(!memcmp(generatorBefore,world.things->rawThingData[THING_TYPE_SENSOR]+8,8),
              "generator disables Type only, retaining Next/Data/Remote/Target");
    N65_CHECK(!memcmp(laterBefore+2,world.things->rawThingData[THING_TYPE_SENSOR]+18,6)&&
              n65_word(world.things->rawThingData[THING_TYPE_SENSOR]+16)==(THING_TYPE_GROUP<<10)&&
              world.things->sensors[2].next==(THING_TYPE_GROUP<<10),
              "later source payload is untouched; actual F0163 append owns its Next-to-group link");
    for (int first=0;F0732_TIMELINE_NativeNextSlot_Compat(&world.timeline,first,&physical,&source,&payload);first=physical+1) {
        if (source.type==DM1_EVENT_UPDATE_BEHAVIOR_GROUP) {
            N65_CHECK(source.map_time==101&&source.b_mapX==1&&source.b_mapY==1&&payload.aux0==0,
                      "F0185 produced genuine pending C37");
            c37++;
        } else if (source.type==DM1_EVENT_ENABLE_GROUP_GENERATOR) {
            N65_CHECK(source.map_time==101&&source.priority==0&&source.b_mapX==1&&source.b_mapY==1&&
                      payload.kind==TIMELINE_EVENT_GROUP_GENERATOR&&payload.aux0==GENERATOR_EVENT_AUX0_REENABLE&&payload.aux1==-1,
                      "canonical native C65 owns time/priority/location, not sensor index");
            c65++;
        } else N65_CHECK(0,"no invented event or restored source C05");
    }
    N65_CHECK(c37==1&&c65==!full&&world.timeline.count==(full?1:2),"exact native occupied C37/C65 census");
    if (full) {
        N65_CHECK(world.gameTick==100&&world.things->sensors[2].sensorType==RUNTIME_SENSOR_TYPE_FLOOR_GROUP_GENERATOR&&
                  world.things->sensors[2].onceOnly,"C65 full failure retains earlier group/buzz/disable and cuts later OnceOnly owner");
    } else {
        N65_CHECK(world.gameTick==101,"first real phase advances without retiming");
        N65_CHECK(n65_phase(&world,&input,&result,&context)==ORCH_OK&&world.gameTick==102&&!world.pc34NativeTimelineFault,
                  "actual due C65 pop and ordinary AI phase complete");
        N65_CHECK(world.things->sensors[0].sensorType==RUNTIME_SENSOR_TYPE_FLOOR_GROUP_GENERATOR&&
                  (n65_word(world.things->rawThingData[THING_TYPE_SENSOR]+2)&127)==6&&
                  world.things->sensors[1].sensorType==RUNTIME_SENSOR_TYPE_DISABLED&&
                  !(n65_word(world.things->rawThingData[THING_TYPE_SENSOR]+10)&127)&&
                  !memcmp(firstBefore,world.things->rawThingData[THING_TYPE_SENSOR],8)&&
                  world.things->sensors[0].sensorData==7&&
                  !memcmp(laterBefore+2,world.things->rawThingData[THING_TYPE_SENSOR]+18,6),
                  "F0246 enables FIRST disabled source sensor and preserves its Data/Remote/Target");
    }
    puts(full ? "PASS native C65 full-pool actual generated prefix and later-owner cut" :
                "PASS native C05/F0185/C37/C65 and first-disabled source-list enable");
done:
    F0883_WORLD_Free_Compat(&world);
    return ok;
}

static int n65_disabled_noop(void)
{
    static struct GameWorld_Compat world;
    struct TickResult_Compat result={0};
    struct N65SoundCapture capture={0};
    DM1SourceSoundRuntime_Compat sound={0};
    DM1RuntimeContext_Compat context={0};
    struct DungeonGroup_Compat groupBefore;
    struct DM1_Event_V1 source,c65Before={0},c37Before={0};
    struct TimelineEvent_Compat payload;
    unsigned char sensorBefore[24],rawGroupBefore[16];
    uint32_t rngBefore;
    int physical=-1,c65=0,c37=0,ok=1;
    if(!n65_prepare_with_ticks(&world,8,0,8))return 0;
    sound.user=&capture;sound.request=n65_sound_request;
    context.leaderHandThing=THING_NONE;context.sourceSoundRuntime=&sound;
    N65_CHECK(n65_sender(&world),"genuine first C05 at current source time");
    N65_CHECK(F0887_ORCH_DispatchTimelineEventsWithContext_Compat(&world,&result,&context)==1&&
        !world.pc34NativeTimelineFault&&n65_generated_owner(&world)&&capture.count==2&&!capture.invalid,
        "actual C05 creates group and disables generator before its future C65");
    N65_CHECK(world.gameTick==100&&world.things->sensors[1].sensorType==RUNTIME_SENSOR_TYPE_DISABLED,
        "direct source dispatcher does not advance source time");
    for(int first=0;F0732_TIMELINE_NativeNextSlot_Compat(&world.timeline,first,&physical,&source,&payload);first=physical+1) {
        if(source.type==DM1_EVENT_ENABLE_GROUP_GENERATOR){c65Before=source;++c65;}
        if(source.type==DM1_EVENT_UPDATE_BEHAVIOR_GROUP){c37Before=source;++c37;}
    }
    N65_CHECK(c65==1&&c37==1&&DM1_MAP_TIME_TIME(c65Before.map_time)==108&&
        DM1_MAP_TIME_TIME(c37Before.map_time)==101,"real C65 and C37 remain genuinely future");
    rngBefore=world.masterRng.seed;groupBefore=world.things->groups[0];
    memcpy(sensorBefore,world.things->rawThingData[THING_TYPE_SENSOR],24);
    memcpy(rawGroupBefore,world.things->rawThingData[THING_TYPE_GROUP],16);
    N65_CHECK(n65_sender(&world),"second canonical C05 while actual generator is disabled");
    memset(&result,0,sizeof(result));
    N65_CHECK(F0887_ORCH_DispatchTimelineEventsWithContext_Compat(&world,&result,&context)==1&&
        !world.pc34NativeTimelineFault,"disabled-only native corridor is a successful no-op");
    N65_CHECK(world.gameTick==100&&world.masterRng.seed==rngBefore&&capture.count==2&&
        !memcmp(&groupBefore,&world.things->groups[0],sizeof(groupBefore))&&
        !memcmp(sensorBefore,world.things->rawThingData[THING_TYPE_SENSOR],24)&&
        !memcmp(rawGroupBefore,world.things->rawThingData[THING_TYPE_GROUP],16)&&
        n65_generated_owner(&world),"no-op preserves group, source sensors, RNG and sounds");
    c65=c37=0;
    for(int first=0;F0732_TIMELINE_NativeNextSlot_Compat(&world.timeline,first,&physical,&source,&payload);first=physical+1) {
        if(source.type==DM1_EVENT_ENABLE_GROUP_GENERATOR){N65_CHECK(!memcmp(&source,&c65Before,sizeof(source)),"retained exact C65");++c65;}
        if(source.type==DM1_EVENT_UPDATE_BEHAVIOR_GROUP){N65_CHECK(!memcmp(&source,&c37Before,sizeof(source)),"retained exact C37");++c37;}
    }
    N65_CHECK(c65==1&&c37==1&&world.timeline.count==2&&F0729a_TIMELINE_ValidateNativePC34_Compat(&world.timeline),
        "no-op consumes only its C05 and retains exact occupied C37/C65 owners");
    puts("PASS native disabled-generator C05 successful no-op");
done:
    F0883_WORLD_Free_Compat(&world);return ok;
}

int main(void)
{
    return n65_case(0)&&n65_case(1)&&n65_disabled_noop()&&
        n65_limit_case(DM1_MELEE_EDITION_UNKNOWN,55,1)&&
        n65_limit_case(DM1_MELEE_EDITION_UNKNOWN,104,1)&&
        n65_limit_case(DM1_MELEE_EDITION_UNKNOWN,105,0)&&
        n65_limit_case(DM1_MELEE_EDITION_AMIGA36,104,1)&&
        n65_limit_case(DM1_MELEE_EDITION_ATARI_AMIGA2,54,1)&&
        n65_limit_case(DM1_MELEE_EDITION_ATARI_AMIGA2,55,0)?0:1;
}
