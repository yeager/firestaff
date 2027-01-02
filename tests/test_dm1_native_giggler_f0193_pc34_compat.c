/* Genuine cold F0195/C37/C38; plain closed scrolls isolate the F0193
 * sequential slot-service contract. Real M11 equipment/UI is a separate TU. */
#include "dm1_v1_resident_tp_fixture.h"
#include "dm1_v1_giggler_inventory_runtime_pc34_compat.h"
#include "dm1_v1_inventory_slot_placement_pc34_compat.h"
#include "dm1_v1_skill_experience_pc34_compat.h"
#include "dm1_v1_sound_pc34_compat.h"
static ResidentTpFixture f;
static struct DungeonScroll_Compat scrolls[2];
static unsigned char rawScrolls[8];
struct Oracle { uint32_t seed; int slots[2],stolen,sequence[2],flee,delay,luck,luckMin,luckMax,removalLuck[2]; };
struct Service { struct Oracle expected; uint32_t beforeC38; int calls,removes,draws,bad,requiredThefts,initialLuck,initialMin,initialMax,rejectDraw; };
static struct Service service;
static unsigned literal_random(struct Oracle* o,unsigned n)
{
    o->seed=o->seed*UINT32_C(0xBB40E62D)+UINT32_C(11);
    return ((o->seed>>8)&65535u)%n;
}
static void literal_theft(struct Oracle* o)
{
    /* CHAMPION F0309: full stamina, STR30, no wounds/boots ->340.
     * F0311 load2, DEX30, resting1; unsignedWORD does not wrap here. */
    int dex=30+(int)literal_random(o,8),high,low;
    dex-=(dex>>1)*2/340;if(dex<2)dex=2;dex>>=1;
    high=100-(int)literal_random(o,8);low=1+(int)literal_random(o,8);
    dex>>=1;if(dex<low)dex=low;if(dex>high)dex=high;
    int percentage=100-dex,counter=(int)literal_random(o,8);
    o->slots[0]=o->slots[1]=1;
    while(percentage>0){
        /* F0308 MEDIA722 signed live bytes; BASE.C F0026 lower-first. */
        if(literal_random(o,2)&&literal_random(o,100)>(unsigned)percentage)break;
        int lucky=o->luck>0&&literal_random(o,((unsigned)o->luck&255u)<<1)>(unsigned)percentage;
        int value=o->luck+(lucky?-2:2);
        o->luck=value<o->luckMin?o->luckMin:value>o->luckMax?o->luckMax:value;
        if(lucky)break;
        int slot=counter==0?1:0;
        if(o->slots[slot]){o->slots[slot]=0;o->removalLuck[o->stolen]=o->luck;o->sequence[o->stolen++]=slot;}
        counter=(counter+1)&7;percentage-=20;
    }
    if(!literal_random(o,8)||(o->stolen&&literal_random(o,2))){
        o->flee=1;o->delay=(int)literal_random(o,64)+20;
    }
}
static int preflight(void* user,const struct GameWorld_Compat* world,int champion)
{
    struct Service* s=user;s->calls++;
    if(champion!=0||world!=&f.world||s->calls!=1){s->bad=1;return 0;}
    struct Oracle prefix={0};prefix.seed=s->beforeC38;
    /* Source F0228 direction, lone-creature cell word (GROUP.C:2360),
     * F0209 RANDOM16, centered F0207 target2.
     * Giggler ATTR4510 has ATTACK_ANY: target champion RANDOM4. */
    literal_random(&prefix,2);literal_random(&prefix,65536);literal_random(&prefix,16);literal_random(&prefix,2);literal_random(&prefix,4);
    if(prefix.seed!=world->masterRng.seed){s->bad=1;return 0;}
    s->expected.seed=world->masterRng.seed;
    s->expected.luck=s->initialLuck;s->expected.luckMin=s->initialMin;s->expected.luckMax=s->initialMax;
    if(world->lifecycle.champions[0].statistics[LIFECYCLE_STAT_LUCK][LIFECYCLE_STAT_CURRENT]!=(uint8_t)s->initialLuck||
       world->lifecycle.champions[0].statistics[LIFECYCLE_STAT_LUCK][LIFECYCLE_STAT_MINIMUM]!=(uint8_t)s->initialMin||
       world->lifecycle.champions[0].statistics[LIFECYCLE_STAT_LUCK][LIFECYCLE_STAT_MAXIMUM]!=(uint8_t)s->initialMax){s->bad=1;return 0;}
    literal_theft(&s->expected);
    if(s->expected.stolen!=s->requiredThefts){s->bad=1;return 0;} /* Declared literal cases, no search. */
    return 1;
}
static int remove_slot(void* user,struct GameWorld_Compat* world,int champion,int slot,
    unsigned short expected,unsigned short* removed)
{
    struct Service* s=user;int host=dm1_v1_inventory_champion_slot_for_source_slot_box_pc34(slot+8);
    if(world!=&f.world||champion!=0||!removed||host<0||s->removes>=s->expected.stolen||
       slot!=s->expected.sequence[s->removes]||expected!=(unsigned short)((7<<10)|slot)||
       world->party.champions[0].inventory[host]!=expected||!scrolls[slot].closed||
       rt_read(rawScrolls+4*slot)!=scrolls[slot].next||
       world->lifecycle.champions[0].statistics[LIFECYCLE_STAT_LUCK][LIFECYCLE_STAT_CURRENT]!=(uint8_t)s->expected.removalLuck[s->removes]){s->bad=1;return 0;}
    /* Actual F0300 effects for these source-predeclared ordinary closed
     * scrolls: no modifier/torch/chest effects, F0140 fixed scroll weight1. */
    world->party.champions[0].inventory[host]=THING_NONE;
    world->party.champions[0].load-=1;
    *removed=expected;++s->removes;return 1;
}
static int draw_state(void* user,struct GameWorld_Compat* world,int champion)
{
    struct Service* s=user;if(world!=&f.world||champion!=0||s->draws>=s->removes){s->bad=1;return 0;}
    ++s->draws;return !s->rejectDraw;
}
/* staleChest: both things come from a chest and still point at each other, as
 * CHEST.C F0333 leaves them. The theft has to end that list (BUG0_12). */
static int actual_c38_theft_from(int staleChest,uint32_t coldSeed,int requiredThefts,int initialLuck,int initialMin,int initialMax)
{
    struct TickInput_Compat input={0};struct TickResult_Compat result={0};
    DM1RuntimeContext_Compat context={0};
    DM1GigglerInventoryRuntimePc34_Compat inventory={&service,preflight,remove_slot,draw_state};
    struct DM1_Event_V1 source={0};struct TimelineEvent_Compat payload={0};int physical=-1,c38=0,c38Physical=-1;
    memset(&service,0,sizeof(service));service.requiredThefts=requiredThefts;
    service.initialLuck=initialLuck;service.initialMin=initialMin;service.initialMax=initialMax;
    RT_CHECK(rt_init(&f,0));
    f.things.teleporterCount=f.things.thingCounts[1]=f.dungeon.header.thingCounts[1]=0;
    f.heads[0]=4<<10;f.squares[0][4]=(DUNGEON_ELEMENT_CORRIDOR<<5)|DUNGEON_SQUARE_MASK_THING_LIST;
    f.groups[0].creatureType=2;f.groups[0].count=0;f.groups[0].cells=255;f.groups[0].direction=DIR_NORTH;
    f.groups[0].slot=THING_ENDOFLIST;f.maps[0].allowedCreatureTypes[0]=2;rt_group_raw(&f,0);
    f.world.party.mapX=1;f.world.party.mapY=0;f.world.party.championCount=1;
    struct ChampionState_Compat* hero=&f.world.party.champions[0];
    hero->present=1;hero->hp.current=hero->hp.maximum=200;hero->cell=0;
    hero->stamina.current=hero->stamina.maximum=400;hero->food=hero->water=1500;hero->load=2;
    for(int i=0;i<CHAMPION_ATTR_COUNT;++i)hero->attributes[i]=hero->attributeMaximums[i]=30;
    for(int i=0;i<2;++i){
        scrolls[i].next=THING_ENDOFLIST;scrolls[i].textStringThingIndex=0;scrolls[i].closed=1;
        rt_word(rawScrolls+4*i,THING_ENDOFLIST);rt_word(rawScrolls+4*i+2,1u<<10);
        hero->inventory[dm1_v1_inventory_champion_slot_for_source_slot_box_pc34(i+8)]=(unsigned short)((7<<10)|i);
    }
    for(int i=0;staleChest&&i<2;++i){
        scrolls[i].next=(unsigned short)((7<<10)|(1-i));rt_word(rawScrolls+4*i,scrolls[i].next);
    }
    f.things.scrolls=scrolls;f.things.rawThingData[7]=rawScrolls;
    f.things.scrollCount=f.things.thingCounts[7]=f.dungeon.header.thingCounts[7]=2;
    RT_CHECK(F0859_LIFECYCLE_Init_Compat(&f.world.lifecycle,&f.world.party));
    f.world.lifecycle.champions[0].statistics[LIFECYCLE_STAT_LUCK][LIFECYCLE_STAT_CURRENT]=(uint8_t)initialLuck;
    f.world.lifecycle.champions[0].statistics[LIFECYCLE_STAT_LUCK][LIFECYCLE_STAT_MINIMUM]=(uint8_t)initialMin;
    f.world.lifecycle.champions[0].statistics[LIFECYCLE_STAT_LUCK][LIFECYCLE_STAT_MAXIMUM]=(uint8_t)initialMax;
    f.world.partyIsResting=f.world.lifecycle.rest.isResting=1;f.world.masterRng.seed=coldSeed;
    context.leaderHandThing=THING_NONE;context.f0230I34EProgramAdmitted=1;context.gigglerInventoryRuntime=&inventory;
    RT_CHECK(F0196_DM1_GROUP_InitializeActiveGroups_Compat(&f.world));
    RT_CHECK(F0730_TIMELINE_InitNativePC34_Compat(&f.world.timeline,100,32));
    RT_CHECK(F0195_DM1_GROUP_AddAllActiveGroupsWithResult_Compat(&f.world,&result)==1);
    input.command=CMD_NONE;
    for(int tick=0;tick<2;++tick){
        RT_CHECK(F0884_ORCH_ApplySourceFrameCommand_Compat(&f.world,&input,&result)==ORCH_OK);
        RT_CHECK(F0884_ORCH_EndSourceInputPhaseWithContext_Compat(&f.world,&result,NULL,NULL,NULL,&context)==ORCH_OK);
    }
    RT_CHECK(f.world.gameTick==102&&f.groups[0].behavior==DM1_BEHAVIOR_ATTACK&&
        f.rawGroups[5]==0&&f.world.creatureAI[0].groupCells==255&&service.calls==0);
    for(int first=0;F0732_TIMELINE_NativeNextSlot_Compat(&f.world.timeline,first,&physical,&source,&payload);first=physical+1)
        if(source.type==38){RT_CHECK(DM1_MAP_TIME_TIME(source.map_time)==102&&payload.aux0==0);c38Physical=physical;++c38;}
    RT_CHECK(c38==1);service.beforeC38=f.world.masterRng.seed;
    struct Oracle coldPrefix={0};coldPrefix.seed=coldSeed;
    /* F0183/F0179=5, actual C37 direction=1, F0208/F0179=5. */
    for(int n=0;n<11;++n)literal_random(&coldPrefix,1);
    RT_CHECK(service.beforeC38==coldPrefix.seed);
    int32_t parryBefore=f.world.lifecycle.champions[0].skills20[DM1_SKILL_IDX_PARRY].experience;
    RT_CHECK(F0884_ORCH_ApplySourceFrameCommand_Compat(&f.world,&input,&result)==ORCH_OK);
    RT_CHECK(F0884_ORCH_EndSourceInputPhaseWithContext_Compat(&f.world,&result,NULL,NULL,NULL,&context)==ORCH_OK);
    RT_CHECK(!f.world.pc34NativeTimelineFault&&!service.bad&&service.calls==1&&
        service.removes==service.expected.stolen&&service.draws==service.removes);
    struct Oracle final=service.expected;
    /* Giggler GraphicInfo6198: H2/V1 -> two offset/sign pairs, then
     * F0179 attack-aspect final2; ONLY THEN continuation2 (GROUP2415ff). */
    literal_random(&final,2);literal_random(&final,2);literal_random(&final,1);literal_random(&final,2);
    unsigned aspectCoin=literal_random(&final,2);
    unsigned continuationCoin=literal_random(&final,2);
    /* Original G0243 Giggler AnimationTicks0222: attack aspect nibble2,
     * next behavior nibble2. F0208 stores the earliest and exact delta. */
    /* GROUP.C:2461 adds the popped C38's own Ticks to the aspect time. They
     * are C37's aspect deadline 101+2+coin less its C38 time 102. */
    uint32_t incomingTicks=1u+((coldPrefix.seed>>8)&1u);
    uint32_t aspectTime=102u+2u+aspectCoin+incomingTicks,behaviorTime=102u+2u+continuationCoin;
    int nextType=aspectTime<behaviorTime?33:38;
    uint32_t nextTime=aspectTime<behaviorTime?aspectTime:behaviorTime;
    unsigned nextTicks=aspectTime<behaviorTime?behaviorTime-aspectTime:aspectTime-behaviorTime;
    fprintf(stderr,"NATIVE_F0193 actual%08x expected%08x thefts%d flee%d delay%d\n",
        f.world.masterRng.seed,final.seed,service.removes,service.expected.flee,service.expected.delay);
    int sounds=0;
    for(int n=0;n<result.emissionCount;++n)
        if(result.emissions[n].kind==EMIT_SOUND_REQUEST&&
           result.emissions[n].payload[0]==DM1_SND_ATTACK_GIGGLER)++sounds;
    RT_CHECK(sounds==1&&hero->maximumDamageReceived==0&&hero->directionMaximumDamageReceived==0);
    RT_CHECK(f.world.lifecycle.champions[0].statistics[LIFECYCLE_STAT_LUCK][LIFECYCLE_STAT_CURRENT]==(uint8_t)service.expected.luck);
    if(initialLuck==-5){
        /* Literal source vector, declared before any engine execution:
         * exact negative bytes FD/FF at actual F0300 boundaries. */
        RT_CHECK(service.expected.removalLuck[0]==-3&&service.expected.removalLuck[1]==-1&&
            service.expected.luck==5&&service.expected.seed==UINT32_C(0xca8efafe));
    }
    RT_CHECK(f.world.masterRng.seed==final.seed&&hero->hp.current==200&&
        f.world.lifecycle.champions[0].skills20[DM1_SKILL_IDX_PARRY].experience==parryBefore&&
        f.world.partyIsResting&&f.world.lifecycle.rest.isResting&&hero->load==2-service.removes);
    RT_CHECK(f.groups[0].behavior==(service.expected.flee?DM1_BEHAVIOR_FLEE:DM1_BEHAVIOR_ATTACK)&&
        f.world.creatureAI[0].stateKind==(service.expected.flee?AI_STATE_FLEE:AI_STATE_ATTACK)&&
        f.world.creatureAI[0].fearCounter==service.expected.delay&&rt_group_owners(&f,0,1,1)==1&&rt_ai_owners(&f)==1);
    unsigned short cursor=f.groups[0].slot;int owners=0;
    for(int n=0;n<service.expected.stolen;++n){int slot=service.expected.sequence[n];
        RT_CHECK(cursor==(unsigned short)((7<<10)|slot));cursor=scrolls[slot].next;++owners;}
    RT_CHECK(cursor==THING_ENDOFLIST&&owners==service.removes&&rt_read(f.rawGroups+2)==f.groups[0].slot);
    for(int slot=0;slot<2;++slot){int host=dm1_v1_inventory_champion_slot_for_source_slot_box_pc34(slot+8);
        RT_CHECK(hero->inventory[host]==(service.expected.slots[slot]?(unsigned short)((7<<10)|slot):THING_NONE)&&
            rt_read(rawScrolls+4*slot)==scrolls[slot].next&&scrolls[slot].closed);}
    int continuations=0;
    for(int first=0;F0732_TIMELINE_NativeNextSlot_Compat(&f.world.timeline,first,&physical,&source,&payload);first=physical+1){
        /* Exactly the source F0208 continuation, NOT F0822's direct C37
         * at a flee-delay deadline. No source timer producer ran here. */
        RT_CHECK(physical==c38Physical&&source.type==nextType&&source.priority==252&&
            source.map_time==DM1_MAP_TIME_MAKE(0,nextTime)&&source.b_mapX==1&&source.b_mapY==1&&
            source.c_cell==(unsigned char)nextTicks&&source.c_effect==0);
        RT_CHECK(payload.kind==TIMELINE_EVENT_CREATURE_REACTION&&payload.fireAtTick==nextTime&&
            payload.mapIndex==0&&payload.mapX==1&&payload.mapY==1&&payload.cell==0&&
            payload.aux0==0&&payload.aux1==2&&payload.aux2==nextType&&payload.aux3==(int)nextTicks&&
            payload.aux4==(0x100|TIMELINE_AUX4_SOURCE_PRIORITY_VALID|252));
        ++continuations;
    }
    RT_CHECK(continuations==1&&f.world.timeline.count==1&&f.world.gameTick==103&&
        f.world.timeline.nowTick==103);
    RT_CHECK(f.rawGroups[5]==0&&f.groups[0].health[0]==100&&F0729a_TIMELINE_ValidateNativePC34_Compat(&f.world.timeline));
    return 1;
}
static int actual_c38_theft(uint32_t coldSeed,int requiredThefts,int initialLuck,int initialMin,int initialMax)
{
    return actual_c38_theft_from(0,coldSeed,requiredThefts,initialLuck,initialMin,initialMax);
}
static int literal_first_removal(struct Oracle* o)
{
    /* CHAMPION F0309: full stamina, STR30, no wounds/boots ->340.
     * F0311 load2, DEX30, resting1; unsignedWORD does not wrap here. */
    int dex=30+(int)literal_random(o,8),high,low;
    dex-=(dex>>1)*2/340;if(dex<2)dex=2;dex>>=1;
    high=100-(int)literal_random(o,8);low=1+(int)literal_random(o,8);
    dex>>=1;if(dex<low)dex=low;if(dex>high)dex=high;
    int percentage=100-dex,counter=(int)literal_random(o,8);
    o->slots[0]=o->slots[1]=1;
    while(percentage>0){
        /* F0308 MEDIA722 signed live bytes; BASE.C F0026 lower-first. */
        if(literal_random(o,2)&&literal_random(o,100)>(unsigned)percentage)break;
        int lucky=o->luck>0&&literal_random(o,((unsigned)o->luck&255u)<<1)>(unsigned)percentage;
        int value=o->luck+(lucky?-2:2);
        o->luck=value<o->luckMin?o->luckMin:value>o->luckMax?o->luckMax:value;
        if(lucky)break;
        int slot=counter==0?1:0;
        if(o->slots[slot]){o->slots[slot]=0;o->removalLuck[o->stolen]=o->luck;o->sequence[o->stolen++]=slot;return 1;}
        counter=(counter+1)&7;percentage-=20;
    }
    return 0;
}

/* Same declared cold seed0/setup as the positive theft case; only a required
 * service is deliberately unavailable/rejecting, fixed BEFORE admission. */
static int actual_c38_service_failure(int missing)
{
    const uint32_t coldSeed=0;const int requiredThefts=2,initialLuck=0,initialMin=0,initialMax=0;

    struct TickInput_Compat input={0};struct TickResult_Compat result={0};
    DM1RuntimeContext_Compat context={0};
    DM1GigglerInventoryRuntimePc34_Compat inventory={&service,preflight,remove_slot,draw_state};
    struct DM1_Event_V1 source={0};struct TimelineEvent_Compat payload={0};int physical=-1,c38=0,c38Physical=-1;
    memset(&service,0,sizeof(service));service.requiredThefts=requiredThefts;service.rejectDraw=!missing;
    service.initialLuck=initialLuck;service.initialMin=initialMin;service.initialMax=initialMax;
    RT_CHECK(rt_init(&f,0));
    f.things.teleporterCount=f.things.thingCounts[1]=f.dungeon.header.thingCounts[1]=0;
    f.heads[0]=4<<10;f.squares[0][4]=(DUNGEON_ELEMENT_CORRIDOR<<5)|DUNGEON_SQUARE_MASK_THING_LIST;
    f.groups[0].creatureType=2;f.groups[0].count=0;f.groups[0].cells=255;f.groups[0].direction=DIR_NORTH;
    f.groups[0].slot=THING_ENDOFLIST;f.maps[0].allowedCreatureTypes[0]=2;rt_group_raw(&f,0);
    f.world.party.mapX=1;f.world.party.mapY=0;f.world.party.championCount=1;
    struct ChampionState_Compat* hero=&f.world.party.champions[0];
    hero->present=1;hero->hp.current=hero->hp.maximum=200;hero->cell=0;
    hero->stamina.current=hero->stamina.maximum=400;hero->food=hero->water=1500;hero->load=2;
    for(int i=0;i<CHAMPION_ATTR_COUNT;++i)hero->attributes[i]=hero->attributeMaximums[i]=30;
    for(int i=0;i<2;++i){
        scrolls[i].next=THING_ENDOFLIST;scrolls[i].textStringThingIndex=0;scrolls[i].closed=1;
        rt_word(rawScrolls+4*i,THING_ENDOFLIST);rt_word(rawScrolls+4*i+2,1u<<10);
        hero->inventory[dm1_v1_inventory_champion_slot_for_source_slot_box_pc34(i+8)]=(unsigned short)((7<<10)|i);
    }
    f.things.scrolls=scrolls;f.things.rawThingData[7]=rawScrolls;
    f.things.scrollCount=f.things.thingCounts[7]=f.dungeon.header.thingCounts[7]=2;
    RT_CHECK(F0859_LIFECYCLE_Init_Compat(&f.world.lifecycle,&f.world.party));
    f.world.lifecycle.champions[0].statistics[LIFECYCLE_STAT_LUCK][LIFECYCLE_STAT_CURRENT]=(uint8_t)initialLuck;
    f.world.lifecycle.champions[0].statistics[LIFECYCLE_STAT_LUCK][LIFECYCLE_STAT_MINIMUM]=(uint8_t)initialMin;
    f.world.lifecycle.champions[0].statistics[LIFECYCLE_STAT_LUCK][LIFECYCLE_STAT_MAXIMUM]=(uint8_t)initialMax;
    f.world.partyIsResting=f.world.lifecycle.rest.isResting=1;f.world.masterRng.seed=coldSeed;
    context.leaderHandThing=THING_NONE;context.f0230I34EProgramAdmitted=1;context.gigglerInventoryRuntime=missing?NULL:&inventory;
    RT_CHECK(F0196_DM1_GROUP_InitializeActiveGroups_Compat(&f.world));
    RT_CHECK(F0730_TIMELINE_InitNativePC34_Compat(&f.world.timeline,100,32));
    RT_CHECK(F0195_DM1_GROUP_AddAllActiveGroupsWithResult_Compat(&f.world,&result)==1);
    input.command=CMD_NONE;
    for(int tick=0;tick<2;++tick){
        RT_CHECK(F0884_ORCH_ApplySourceFrameCommand_Compat(&f.world,&input,&result)==ORCH_OK);
        RT_CHECK(F0884_ORCH_EndSourceInputPhaseWithContext_Compat(&f.world,&result,NULL,NULL,NULL,&context)==ORCH_OK);
    }
    RT_CHECK(f.world.gameTick==102&&f.groups[0].behavior==DM1_BEHAVIOR_ATTACK&&
        f.rawGroups[5]==0&&f.world.creatureAI[0].groupCells==255&&service.calls==0);
    for(int first=0;F0732_TIMELINE_NativeNextSlot_Compat(&f.world.timeline,first,&physical,&source,&payload);first=physical+1)
        if(source.type==38){RT_CHECK(DM1_MAP_TIME_TIME(source.map_time)==102&&payload.aux0==0);c38Physical=physical;++c38;}
    RT_CHECK(c38==1&&c38Physical>=0&&c38Physical<f.world.timeline.capacity);service.beforeC38=f.world.masterRng.seed;
    struct Oracle coldPrefix={0};coldPrefix.seed=coldSeed;
    /* F0183/F0179=5, actual C37 direction=1, F0208/F0179=5. */
    for(int n=0;n<11;++n)literal_random(&coldPrefix,1);
    RT_CHECK(service.beforeC38==coldPrefix.seed);
    unsigned char beforeRaw[16];memcpy(beforeRaw,f.rawGroups,sizeof(beforeRaw));
    unsigned char beforeAspect=f.world.creatureAI[0].aspect[0];
    int32_t parryBefore=f.world.lifecycle.champions[0].skills20[DM1_SKILL_IDX_PARRY].experience;
    struct Oracle prefix={0};prefix.seed=service.beforeC38;
    literal_random(&prefix,2);literal_random(&prefix,65536);literal_random(&prefix,16);literal_random(&prefix,2);literal_random(&prefix,4);
    if(!missing){
        RT_CHECK(literal_first_removal(&prefix)&&prefix.stolen==1&&prefix.sequence[0]==0&&
            prefix.luck==0&&!prefix.flee&&prefix.delay==0);
    }
    RT_CHECK(F0884_ORCH_ApplySourceFrameCommand_Compat(&f.world,&input,&result)==ORCH_OK);
    int rc=F0884_ORCH_EndSourceInputPhaseWithContext_Compat(&f.world,&result,NULL,NULL,NULL,&context);
    fprintf(stderr,"NATIVE_F0193_SERVICE_FAILURE missing%d rc%d fault%d RNG%08x expected%08x removes%d draws%d queue%d\n",
        missing,rc,f.world.pc34NativeTimelineFault,f.world.masterRng.seed,prefix.seed,
        service.removes,service.draws,f.world.timeline.count);
    RT_CHECK(rc==ORCH_FAIL&&f.world.pc34NativeTimelineFault&&f.world.gameTick==102&&
        f.world.timeline.nowTick==102&&f.world.masterRng.seed==prefix.seed&&!service.bad);
    RT_CHECK(service.calls==(missing?0:1)&&service.removes==(missing?0:1)&&
        service.draws==(missing?0:1)&&f.world.timeline.count==0);
    physical=-1;
    RT_CHECK(!F0732_TIMELINE_NativeNextSlot_Compat(&f.world.timeline,0,&physical,&source,&payload));
    RT_CHECK(f.world.lifecycle.lastCreatureAttackTime==102&&hero->hp.current==200&&
        f.world.lifecycle.champions[0].skills20[DM1_SKILL_IDX_PARRY].experience==parryBefore&&f.world.partyIsResting&&
        f.world.lifecycle.rest.isResting&&hero->maximumDamageReceived==0&&hero->directionMaximumDamageReceived==0);
    RT_CHECK(f.groups[0].behavior==DM1_BEHAVIOR_ATTACK&&f.world.creatureAI[0].stateKind==AI_STATE_ATTACK&&
        f.world.creatureAI[0].fearCounter==0&&f.world.creatureAI[0].aspect[0]==beforeAspect&&
        f.groups[0].cells==255&&f.rawGroups[5]==0&&rt_group_owners(&f,0,1,1)==1&&rt_ai_owners(&f)==1);
    RT_CHECK(hero->load==(missing?2:1)&&
        hero->inventory[CHAMPION_SLOT_HAND_LEFT]==(missing?(unsigned short)(7<<10):THING_NONE)&&
        hero->inventory[CHAMPION_SLOT_HAND_RIGHT]==(unsigned short)((7<<10)|1)&&
        f.groups[0].slot==(missing?THING_ENDOFLIST:(unsigned short)(7<<10))&&
        rt_read(f.rawGroups+2)==f.groups[0].slot&&
        f.world.lifecycle.champions[0].statistics[LIFECYCLE_STAT_LUCK][LIFECYCLE_STAT_CURRENT]==0);
    for(int n=0;n<16;++n)if(n!=2&&n!=3)RT_CHECK(f.rawGroups[n]==beforeRaw[n]);
    for(int slot=0;slot<2;++slot)RT_CHECK(scrolls[slot].next==THING_ENDOFLIST&&
        rt_read(rawScrolls+4*slot)==THING_ENDOFLIST&&scrolls[slot].closed);
    for(int n=0;n<result.emissionCount;++n)
        RT_CHECK(result.emissions[n].kind!=EMIT_SOUND_REQUEST||result.emissions[n].payload[0]!=DM1_SND_ATTACK_GIGGLER);
    RT_CHECK(F0729a_TIMELINE_ValidateNativePC34_Compat(&f.world.timeline));
    return 1;
}

int main(void)
{
    /* Seeds come from the literal model above, not from engine results. */
    if(!actual_c38_theft(0,2,0,0,0)||!actual_c38_theft(22,0,0,0,0)||
       !actual_c38_theft(8,2,-5,-10,50)||
       !actual_c38_theft_from(1,0,2,0,0,0)||!actual_c38_theft_from(1,8,2,-5,-10,50))return 1;
    if(!actual_c38_service_failure(1)||!actual_c38_service_failure(0))return 1;
    puts("PASS genuine native C38 F0193 hand theft and Lucky no-theft");return 0;
}
