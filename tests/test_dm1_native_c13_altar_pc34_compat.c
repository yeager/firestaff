/* Controlled actual F0267 drop -> F0374 C13 -> F0261/F0255 -> F0283.
 * Source-shaped synthetic records, not original-media/campaign proof. */
#include "dm1_pc34_c13_native_pc34_compat.h"
#include "m11_game_view.h"
#include "dm1_v1_dungeon_thing_data_pc34_compat.h"
#include "dm1_v1_sound_pc34_compat.h"
#include "dm1_v1_resurrection_pc34_compat.h"
#include <stdio.h>
#include <string.h>
#include "fs_portable_compat.h"
#ifdef _WIN32
#include <process.h>
#define C13_TEST_PID _getpid
#else
#include <unistd.h>
#define C13_TEST_PID getpid
#endif
#define CHECK(x) do { if (!(x)) { fprintf(stderr,"FAIL %d: %s\n",__LINE__,#x); return 0; } } while (0)
static struct {
    struct GameWorld_Compat world;
    struct DungeonDatState_Compat dungeon;
    struct DungeonThings_Compat things;
    struct DungeonMapDesc_Compat map;
    struct DungeonMapTiles_Compat tile;
    struct DungeonWeapon_Compat rock;
    struct DungeonJunk_Compat bones;
    struct DungeonSensor_Compat altar;
    struct DungeonExplosion_Compat c15[33];
    unsigned char squares[2], rawRock[4], rawBones[4], rawC15[33*4], rawAltar[8];
    unsigned short sft[2], columns[2];
    DM1RuntimeContext_Compat context;
    DM1SourceSoundRuntime_Compat sound;
    int soundCount;
    DM1SourceSoundRequest_Compat sounds[8];
} f;
static void word(unsigned char* p,unsigned v){p[0]=(unsigned char)v;p[1]=(unsigned char)(v>>8);}
static int request(void* user,struct GameWorld_Compat* world,const DM1SourceSoundRequest_Compat* sound)
{
    (void)user;
    if(world!=&f.world||f.soundCount>=8)return 0;
    f.sounds[f.soundCount++]=*sound;
    return 1;
}
static int setup(int capacity)
{
    memset(&f,0,sizeof(f));
    CHECK(F0881_WORLD_InitDefault_Compat(&f.world,1));
    memset(&f.world.party,0,sizeof(f.world.party));
    f.world.dungeon=&f.dungeon;f.world.things=&f.things;
    f.world.gameTick=100;f.world.partyMapIndex=f.world.party.mapIndex=0;
    f.world.party.direction=1;f.world.party.championCount=2;
    f.world.dm1RebirthBonesPolicy=DM1_REBIRTH_BONES_RECLAIM;
    f.world.party.champions[0].present=f.world.party.champions[1].present=1;
    f.world.party.champions[0].hp.current=50;f.world.party.champions[0].cell=2;
    f.world.party.champions[1].hp.maximum=100;f.world.party.champions[1].cell=2;
    f.world.party.champions[1].load=99;f.world.party.champions[1].wounds=3;
    f.world.party.champions[1].mana.current=7;f.world.party.champions[1].stamina.current=123;
    for(int i=0;i<CHAMPION_SLOT_COUNT;i++)f.world.party.champions[1].inventory[i]=0x1234;
    f.dungeon.loaded=f.dungeon.tilesLoaded=1;f.dungeon.header.mapCount=1;
    f.dungeon.maps=&f.map;f.dungeon.tiles=&f.tile;
    f.map.width=2;f.map.height=1;f.tile.squareData=f.squares;f.tile.squareCount=2;
    f.squares[0]=DUNGEON_ELEMENT_CORRIDOR<<5;
    f.squares[1]=(DUNGEON_ELEMENT_WALL<<5)|DUNGEON_SQUARE_MASK_THING_LIST;
    f.dungeon.dungeonColumnCount=2;f.dungeon.columnsCumulativeSquareFirstThingCount=f.columns;
    f.dungeon.header.squareFirstThingCount=f.things.squareFirstThingCount=2;
    f.things.loaded=1;f.things.squareFirstThings=f.sft;
    f.sft[0]=THING_TYPE_WEAPON<<10;f.sft[1]=THING_NONE;
    f.rock.next=THING_ENDOFLIST;f.rock.type=30;word(f.rawRock,THING_ENDOFLIST);word(f.rawRock+2,30);
    f.things.weapons=&f.rock;f.things.weaponCount=f.things.thingCounts[5]=1;f.things.rawThingData[5]=f.rawRock;
    f.bones.next=THING_ENDOFLIST;f.bones.type=DM1_JUNK_TYPE_BONES;
    f.bones.doNotDiscard=1;f.bones.chargeCount=1;
    word(f.rawBones,THING_ENDOFLIST);word(f.rawBones+2,DM1_JUNK_TYPE_BONES|0x80|0x4000);
    f.things.junks=&f.bones;f.things.junkCount=f.things.thingCounts[10]=1;f.things.rawThingData[10]=f.rawBones;
    memset(f.rawC15,0xff,sizeof(f.rawC15));
    for(int i=0;i<33;i++)f.c15[i].next=THING_NONE;
    f.things.explosions=f.c15;f.things.explosionCount=f.things.thingCounts[15]=2;f.things.rawThingData[15]=f.rawC15;
    for(int i=0;i<16;i++)f.dungeon.header.thingCounts[i]=f.things.thingCounts[i];
    CHECK(F0730_TIMELINE_InitNativePC34_Compat(&f.world.timeline,100,capacity));
    f.sound.request=request;f.context.sourceSoundRuntime=&f.sound;f.context.DM1_PC34_C13ProfileBound=1;
    return 1;
}
static int drop(void)
{
    struct F0267ThingMoveRequestPc34Compat request={0};
    struct F0267ThingMoveResultPc34Compat result={0};
    request.thing=(unsigned short)((3u<<14)|(THING_TYPE_JUNK<<10));
    request.sourceMapIndex=0;request.sourceMapX=-1;
    request.destinationMapIndex=0;request.destinationMapX=1;request.destinationMapY=0;
    CHECK(F0267_MOVE_DropDetachedSlotThingOnLoadedChain_Compat(&f.world,&request,&result));
    CHECK(result.moved&&result.destinationLinked&&result.finalThing==request.thing);
    return DM1_PC34_C13ScheduleAfterBonesDrop(&f.world,request.thing,0,1,0,3);
}
static int tick(unsigned time,struct TickResult_Compat* result)
{
    CHECK(time >= f.world.timeline.nowTick);
    CHECK(F0724_TIMELINE_Tick_Compat(&f.world.timeline,time-f.world.timeline.nowTick));
    f.world.gameTick=time;
    memset(result,0,sizeof(*result));
    return F0887_ORCH_DispatchTimelineEventsWithContext_Compat(&f.world,result,&f.context);
}
static int find(int type,int* physical,struct DM1_Event_V1* source,struct TimelineEvent_Compat* event)
{
    int next=0;
    while(F0732_TIMELINE_NativeNextSlot_Compat(&f.world.timeline,next,&next,source,event)){
        if(source->type==type){*physical=next;return 1;}++next;
    }
    return 0;
}
static int lifecycle(int overdue,int missing)
{
    struct TickResult_Compat result;
    struct DM1_Event_V1 source;struct TimelineEvent_Compat event;
    int physical,initial;
    CHECK(setup(8));CHECK(drop());
    CHECK(find(13,&initial,&source,&event));
    CHECK(source.map_time==DM1_MAP_TIME_MAKE(0,101)&&source.priority==1&&
        source.b_mapX==1&&!source.b_mapY&&source.c_cell==3&&source.c_effect==2);
    CHECK(tick(overdue?104:101,&result)==1);
    CHECK(!f.world.pc34NativeTimelineFault&&f.soundCount==1&&
        f.sounds[0].soundIndex==DM1_SND_SPELL&&f.sounds[0].mode==1&&
        f.sounds[0].sourceX==1&&f.sounds[0].sourceY==0);
    CHECK(find(13,&physical,&source,&event)&&event.fireAtTick==106&&source.c_effect==1);
    CHECK(physical!=initial); /* C25 genuinely reused the popped slot. */
    CHECK(find(25,&physical,&source,&event)&&event.fireAtTick==(overdue?109u:106u)&&
        event.aux1==C100_EXPLOSION_REBIRTH_STEP1&&f.c15[0].type==100);
    if(missing){
        unsigned short bones=(unsigned short)((3u<<14)|(THING_TYPE_JUNK<<10));
        CHECK(F0515_DUNGEON_UnlinkThingFromList_Compat(&f.dungeon,&f.things,bones,0,0,1,0));
    }
    if (!overdue) {
        CHECK(F0735_TIMELINE_NativePeek_Compat(&f.world.timeline,&physical,&source,&event));
        CHECK(source.type==25&&event.fireAtTick==106); /* real heap type order */
    }
    CHECK(tick(106,&result)>0);
    if (!overdue) {
        int strong=0;
        for(int i=0;i<result.emissionCount;i++)
            strong+=result.emissions[i].kind==EMIT_SOUND_REQUEST&&
                result.emissions[i].payload[0]==DM1_SND_STRONG_EXPLOSION;
        CHECK(strong==1&&f.c15[0].type==101);
    }
    if(missing){CHECK(!find(13,&physical,&source,&event));CHECK(!f.world.party.champions[1].hp.current);return 1;}
    CHECK(f.bones.next==THING_NONE&&f.rawBones[0]==255&&f.rawBones[1]==255);
    CHECK(find(13,&physical,&source,&event)&&event.fireAtTick==107&&source.c_effect==0);
    CHECK(tick(107,&result)>0);
    CHECK(f.world.party.champions[1].hp.maximum==98&&f.world.party.champions[1].hp.current==49&&
        f.world.party.champions[1].cell==0&&f.world.party.champions[1].direction==1&&
        f.world.party.champions[1].load==0&&f.world.party.champions[1].wounds==3&&
        f.world.party.champions[1].mana.current==7&&f.world.party.champions[1].stamina.current==123);
    for(int i=0;i<CHAMPION_SLOT_COUNT;i++)CHECK(f.world.party.champions[1].inventory[i]==THING_NONE);
    int redraw=0;for(int i=0;i<result.emissionCount;i++)redraw+=result.emissions[i].kind==EMIT_DM1_PC34_C13_REVIVED&&result.emissions[i].payload[0]==1;
    CHECK(redraw==1&&!f.world.pc34NativeTimelineFault);
    if(!overdue)CHECK(!f.world.timeline.count&&f.c15[0].next==THING_NONE&&
        f.world.timeline.nativePool.firstUnusedIndex==1);
    if (!overdue) {
        /* Consume the real F0283 redraw emission through production M11. */
        static M11_GameViewState view;
        memset(&view,0,sizeof(view));view.active=1;view.world=f.world;
        strcpy(view.sourceId,"dm1");view.championDeathHandledMask=2;
        view.championDamageTimer[1]=7;view.championDamageAmount[1]=9;
        view.lastTickResult=result;
        M11_GameView_ProcessTickEmissions(&view);
        CHECK(!(view.championDeathHandledMask&2)&&!view.championDamageTimer[1]&&
            !view.championDamageAmount[1]&&view.world.party.champions[1].hp.current==49);
    }
    return 1;
}
static int wrong_bones(int wrongCell,int beforeStep2)
{
    struct TickResult_Compat result;
    struct DM1_Event_V1 source;struct TimelineEvent_Compat event;int physical;
    unsigned short bones=(unsigned short)((3u<<14)|(THING_TYPE_JUNK<<10));
    CHECK(setup(8));CHECK(drop());
    if (!beforeStep2) CHECK(tick(101,&result)==1);
    CHECK(F0515_DUNGEON_UnlinkThingFromList_Compat(&f.dungeon,&f.things,bones,0,0,1,0));
    if(wrongCell){
        bones=(unsigned short)((2u<<14)|(THING_TYPE_JUNK<<10));
        CHECK(F0514_DUNGEON_LinkThingToList_Compat(&f.dungeon,&f.things,bones,0,0,1,0));
    } else if(!beforeStep2) {
        /* Controlled wrong-owner fixture: exact raw/typed charge agrees,
         * but belongs to champion0 rather than the queued priority1. */
        f.bones.chargeCount=0;word(f.rawBones+2,DM1_JUNK_TYPE_BONES|0x80);
        CHECK(F0514_DUNGEON_LinkThingToList_Compat(&f.dungeon,&f.things,bones,0,0,1,0));
    }
    if(beforeStep2){
        CHECK(tick(101,&result)==1&&f.soundCount==1);
        CHECK(find(25,&physical,&source,&event));
    }
    CHECK(tick(106,&result)>0&&!f.world.pc34NativeTimelineFault);
    CHECK(!find(13,&physical,&source,&event)&&!f.world.party.champions[1].hp.current);
    return 1;
}
static int raw_pool_full(void)
{
    struct ExplosionCreateInput_Compat input={0};
    struct TickResult_Compat result;
    struct DM1_Event_V1 source;struct TimelineEvent_Compat event;int physical;
    CHECK(setup(8));
    input.explosionType=C100_EXPLOSION_REBIRTH_STEP1;input.mapIndex=0;
    input.mapX=1;input.cell=0;input.currentTick=100;
    input.ownerKind=input.ownerIndex=input.creatorProjectileSlot=-1;
    CHECK(F0887_ORCH_CreateSourceExplosion_Compat(&f.world,&input,0));
    input.cell=1;CHECK(F0887_ORCH_CreateSourceExplosion_Compat(&f.world,&input,1));
    CHECK(f.c15[0].next!=THING_NONE&&f.c15[1].next!=THING_NONE);
    CHECK(drop());CHECK(tick(101,&result)==1&&!f.world.pc34NativeTimelineFault);
    CHECK(f.soundCount==0&&f.world.timeline.count==3);
    CHECK(find(13,&physical,&source,&event)&&event.fireAtTick==106&&source.c_effect==1);
    return 1;
}
static int sparse_physical_owner(void)
{
    struct TickResult_Compat result;
    struct DM1_Event_V1 source;struct TimelineEvent_Compat event;
    struct RngState_Compat rng;
    int physical;
    CHECK(setup(16));
    for(int i=0;i<7;i++)CHECK(DM1_V1_F0230_ScheduleChampionHurtC20Pc34Compat(&f.world,0));
    CHECK(drop());CHECK(find(13,&physical,&source,&event)&&physical==7);
    for(int i=0;i<7;i++)CHECK(F0734_TIMELINE_NativeRemove_Compat(&f.world.timeline,i,NULL,NULL));
    CHECK(f.world.timeline.count==1&&physical>f.world.timeline.count&&DM1_PC34_C13Census(&f.world));
    rng=f.world.masterRng;
    CHECK(tick(101,&result)==1&&!f.world.pc34NativeTimelineFault&&
        !memcmp(&rng,&f.world.masterRng,sizeof(rng)));
    CHECK(find(25,&physical,&source,&event)&&physical==7&&event.fireAtTick==106);
    CHECK(find(13,&physical,&source,&event)&&physical==6&&event.fireAtTick==106&&source.c_effect==1);
    return 1;
}
static int step0_output_admission(int nullResult)
{
    struct TickResult_Compat result;
    static struct TimelineQueue_Compat queue;
    static struct PartyState_Compat party;
    static struct ExplosionList_Compat live;
    struct RngState_Compat rng;
    unsigned char rawC15[sizeof(f.rawC15)],rawBones[4],rawRock[4];
    unsigned short sft[2];
    struct DM1_Event_V1 source;struct TimelineEvent_Compat event;int physical;
    CHECK(setup(8));CHECK(drop());
    CHECK(tick(104,&result)==1); /* cloud due109, C13 original-time106 */
    CHECK(tick(106,&result)==1);
    CHECK(F0724_TIMELINE_Tick_Compat(&f.world.timeline,1));f.world.gameTick=107;
    CHECK(F0735_TIMELINE_NativePeek_Compat(&f.world.timeline,&physical,&source,&event)&&
        source.type==13&&source.c_effect==0);
    queue=f.world.timeline;party=f.world.party;live=f.world.explosions;rng=f.world.masterRng;
    memcpy(rawC15,f.rawC15,sizeof(rawC15));memcpy(rawBones,f.rawBones,4);memcpy(rawRock,f.rawRock,4);
    memcpy(sft,f.sft,sizeof(sft));
    memset(&result,0,sizeof(result));result.emissionCount=TICK_EMISSION_CAPACITY;
    CHECK(F0887_ORCH_DispatchTimelineEventsWithContext_Compat(&f.world,
        nullResult?NULL:&result,&f.context)==-1&&f.world.pc34NativeTimelineFault);
    CHECK(!memcmp(&queue,&f.world.timeline,sizeof(queue))&&!memcmp(&party,&f.world.party,sizeof(party))&&
        !memcmp(&live,&f.world.explosions,sizeof(live))&&!memcmp(&rng,&f.world.masterRng,sizeof(rng))&&
        !memcmp(rawC15,f.rawC15,sizeof(rawC15))&&!memcmp(rawBones,f.rawBones,4)&&
        !memcmp(rawRock,f.rawRock,4)&&!memcmp(sft,f.sft,sizeof(sft)));
    CHECK(F0731_TIMELINE_NativeSlotLookup_Compat(&f.world.timeline,physical,&source,&event)&&source.c_effect==0);
    return 1;
}
static int runtime_full_raw_free(void)
{
    struct ExplosionCreateInput_Compat input={0};
    struct TickResult_Compat result;
    static struct DM1_Event_V1 sources[32];
    static struct TimelineEvent_Compat payloads[32];
    struct DM1_Event_V1 source;struct TimelineEvent_Compat event;
    struct RngState_Compat rng;
    int physical,active=0;
    CHECK(setup(40));
    f.things.explosionCount=f.things.thingCounts[15]=f.dungeon.header.thingCounts[15]=33;
    input.explosionType=C100_EXPLOSION_REBIRTH_STEP1;input.mapIndex=0;input.mapX=1;
    input.currentTick=100;input.ownerKind=input.ownerIndex=input.creatorProjectileSlot=-1;
    for(int i=0;i<32;i++){
        input.cell=i&3;
        CHECK(F0887_ORCH_CreateSourceExplosion_Compat(&f.world,&input,input.cell));
        CHECK(F0731_TIMELINE_NativeSlotLookup_Compat(&f.world.timeline,i,sources+i,payloads+i));
    }
    CHECK(f.c15[32].next==THING_NONE&&f.rawC15[128]==255&&f.rawC15[129]==255);
    CHECK(drop());rng=f.world.masterRng;
    CHECK(tick(101,&result)==-1&&f.world.pc34NativeTimelineFault);
    CHECK(f.world.timeline.count==32&&!find(13,&physical,&source,&event)&&
        !memcmp(&rng,&f.world.masterRng,sizeof(rng)));
    for(int i=0;i<32;i++){
        CHECK(F0731_TIMELINE_NativeSlotLookup_Compat(&f.world.timeline,i,&source,&event)&&
            !memcmp(sources+i,&source,sizeof(source))&&!memcmp(payloads+i,&event,sizeof(event)));
        active+=f.world.explosions.entries[i].reserved0!=0;
    }
    CHECK(active==32&&f.c15[32].next==THING_NONE&&f.rawC15[128]==255&&f.rawC15[129]==255&&
        !f.world.party.champions[1].hp.current&&f.bones.next!=THING_NONE);
    return 1;
}
static int capacity_failure(void)
{
    struct TickResult_Compat result;struct DM1_Event_V1 source;struct TimelineEvent_Compat event;int physical;
    CHECK(setup(1));CHECK(drop());
    CHECK(tick(101,&result)==-1&&f.world.pc34NativeTimelineFault);
    CHECK(find(25,&physical,&source,&event)&&f.world.timeline.count==1&&f.soundCount==1);
    CHECK(f.bones.next!=THING_NONE&&!f.world.party.champions[1].hp.current);
    CHECK(tick(106,&result)==-1&&f.world.timeline.count==1);
    CHECK(setup(1));
    source=(struct DM1_Event_V1){0};event=(struct TimelineEvent_Compat){0};
    source.type=20;source.map_time=DM1_MAP_TIME_MAKE(0,200);
    event.kind=TIMELINE_EVENT_PLAY_SOUND;event.fireAtTick=200;
    CHECK(F0733_TIMELINE_NativeSchedule_Compat(&f.world.timeline,&source,&event,&physical));
    CHECK(!drop()&&f.world.pc34NativeTimelineFault&&f.rock.next!=THING_ENDOFLIST);
    return 1;
}
static int unbound(void)
{
    struct TickResult_Compat result;struct TimelineQueue_Compat before;
    CHECK(setup(8));CHECK(drop());before=f.world.timeline;
    f.context.DM1_PC34_C13ProfileBound=0;
    CHECK(tick(101,&result)==-1&&f.world.pc34NativeTimelineFault);
    before.nowTick=101;before.nativePool.gameTick=101;
    CHECK(!memcmp(&before,&f.world.timeline,sizeof(before))&&f.soundCount==0);
    return 1;
}
static int pointer_view_find(const M11_GameViewState* view,int type,
    struct DM1_Event_V1* source,struct TimelineEvent_Compat* event)
{
    int physical=0;
    while(F0732_TIMELINE_NativeNextSlot_Compat(&view->world.timeline,physical,&physical,source,event)) {
        if(source->type==type)return 1;
        ++physical;
    }
    return 0;
}
#define C13_PTR_CHECK(x) do { if(!(x)){ \
    fprintf(stderr,"FAIL %d: %s\n",__LINE__,#x);goto c13_pointer_cleanup; \
} } while(0)
static int actual_m11_pointer_altar(int bound)
{
    static M11_GameViewState view;
    static struct TimelineQueue_Compat beforeQueue;
    static struct PartyState_Compat beforeParty;
    struct RngState_Compat beforeRng;
    unsigned char beforeBones[4],beforeRock[4],beforeAltar[8],beforeC15[sizeof(f.rawC15)],beforeSquares[2];
    unsigned short beforeSft[2],beforeColumns[2];
    unsigned short bones=(unsigned short)(THING_TYPE_JUNK<<10);
    struct DM1_Event_V1 source;struct TimelineEvent_Compat event;
    char path[160]={0};FILE* file=NULL;
    int success=0,viewInitialized=0,fileCreated=0;
    /* Four bytes of our own source map/material, not original media and
     * not seeded renderer caches. F0173 reads global altar ornament2 from
     * the metadata span after two squares at rawMapDataFileOffset1. */
    const unsigned char metadata[4]={0,0x20,0x10,2};
    C13_PTR_CHECK(setup(8));
    f.altar.next=THING_TYPE_WEAPON<<10;f.altar.ornamentOrdinal=1;
    word(f.rawAltar,f.altar.next);word(f.rawAltar+4,1u<<12);
    f.things.sensors=&f.altar;f.things.sensorCount=f.things.thingCounts[3]=f.dungeon.header.thingCounts[3]=1;
    f.things.rawThingData[3]=f.rawAltar;
    f.sft[0]=(unsigned short)((3u<<14)|(THING_TYPE_SENSOR<<10));
    f.map.wallOrnamentCount=1;f.dungeon.rawMapDataFileOffset=1;f.dungeon.fileSize=4;
    f.dungeon.rawMapData=(unsigned char *)metadata+1;f.dungeon.rawMapDataByteCount=3;
    for(int hero=0;hero<2;hero++){
        for(int slot=0;slot<CHAMPION_SLOT_COUNT;slot++)f.world.party.champions[hero].inventory[slot]=THING_NONE;
        f.world.party.champions[hero].stamina.maximum=200;
        f.world.party.champions[hero].mana.maximum=20;
    }
    f.world.party.champions[0].hp.maximum=50;
    f.world.party.champions[0].stamina.current=200;
    f.world.party.champions[1].load=0;
    C13_PTR_CHECK(FSP_CreateDirectory(".codex-scratch"));
    C13_PTR_CHECK(snprintf(path,sizeof(path),".codex-scratch/c13-pointer-%ld-%d.dgn",(long)C13_TEST_PID(),bound)>0);
    file=fopen(path,"wb");C13_PTR_CHECK(file);fileCreated=1;
    C13_PTR_CHECK(fwrite(metadata,1,sizeof(metadata),file)==sizeof(metadata));
    { int closed=fclose(file);file=NULL;C13_PTR_CHECK(closed==0); }
    M11_GameView_Init(&view);viewInitialized=1;
    view.active=1;view.world=f.world;view.world.ownsDungeon=0;
    view.sourceKind=M11_GAME_SOURCE_BUILTIN_CATALOG;strcpy(view.sourceId,"dm1");
    view.presentationMode=M12_PRESENTATION_V1_ORIGINAL;
    strcpy(view.bootAssetMd5,bound?"fa6b1aa29e191418713bf2cda93d962e":"unknown");
    strcpy(view.dungeonPath,path);view.championDeathHandledMask=2;
    C13_PTR_CHECK(DM1_V1_M11Runtime_SetLeaderHandObjectPc34Compat(&view,bones));
    C13_PTR_CHECK(view.leaderHandIconIndex==147);
    beforeQueue=view.world.timeline;beforeParty=view.world.party;beforeRng=view.world.masterRng;
    memcpy(beforeBones,f.rawBones,4);memcpy(beforeRock,f.rawRock,4);memcpy(beforeAltar,f.rawAltar,8);
    memcpy(beforeC15,f.rawC15,sizeof(beforeC15));memcpy(beforeSquares,f.squares,2);
    memcpy(beforeSft,f.sft,sizeof(beforeSft));memcpy(beforeColumns,f.columns,sizeof(beforeColumns));
    /* Real COMMAND G0448 C080 -> F0377 ornament box -> F0374. No direct
     * scheduling adapter, fake pointer callback, or renderer receipt. */
    M11_GameInputResult click=M11_GameView_HandlePointer(&view,112,82,1);
    C13_PTR_CHECK(view.ornamentCacheSourceValid[0]&&view.wallOrnamentIndices[0][0]==2);
    if(!bound){
        C13_PTR_CHECK(click==M11_GAME_INPUT_IGNORED&&view.world.pc34NativeTimelineFault&&
            view.world.gameTick==100&&DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(&view)==bones);
        C13_PTR_CHECK(!memcmp(&beforeQueue,&view.world.timeline,sizeof(beforeQueue))&&
            !memcmp(&beforeParty,&view.world.party,sizeof(beforeParty))&&
            !memcmp(&beforeRng,&view.world.masterRng,sizeof(beforeRng))&&
            !memcmp(beforeBones,f.rawBones,4)&&!memcmp(beforeRock,f.rawRock,4)&&
            !memcmp(beforeAltar,f.rawAltar,8)&&!memcmp(beforeC15,f.rawC15,sizeof(beforeC15))&&
            !memcmp(beforeSquares,f.squares,2)&&!memcmp(beforeSft,f.sft,sizeof(beforeSft))&&
            !memcmp(beforeColumns,f.columns,sizeof(beforeColumns)));
        success=1;goto c13_pointer_cleanup;
    }
    C13_PTR_CHECK(click==M11_GAME_INPUT_REDRAW&&!view.world.pc34NativeTimelineFault&&
        view.world.gameTick==101&&DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(&view)==THING_NONE);
    C13_PTR_CHECK(pointer_view_find(&view,13,&source,&event)&&source.c_effect==2&&
        source.map_time==DM1_MAP_TIME_MAKE(0,101)&&source.priority==1&&
        source.b_mapX==1&&!source.b_mapY&&source.c_cell==3);
    C13_PTR_CHECK(M11_GameView_AdvanceIdleTick(&view)==M11_GAME_INPUT_REDRAW&&!view.world.pc34NativeTimelineFault);
    C13_PTR_CHECK(pointer_view_find(&view,13,&source,&event)&&source.c_effect==1&&event.fireAtTick==106);
    C13_PTR_CHECK(pointer_view_find(&view,25,&source,&event)&&event.aux1==100&&event.fireAtTick==106&&
        f.c15[0].type==100&&view.dm1Pc34SourceSoundBound);
    for(int i=0;i<16&&!view.world.party.champions[1].hp.current;i++) {
        C13_PTR_CHECK(M11_GameView_AdvanceIdleTick(&view)==M11_GAME_INPUT_REDRAW&&!view.world.pc34NativeTimelineFault);
    }
    C13_PTR_CHECK(view.world.party.champions[1].hp.maximum==98&&view.world.party.champions[1].hp.current==49&&
        view.world.party.champions[1].cell==0&&view.world.party.champions[1].direction==1&&
        !view.world.party.champions[1].load&&!(view.championDeathHandledMask&2)&&
        !view.championDamageTimer[1]&&!view.championDamageAmount[1]);
    C13_PTR_CHECK(!pointer_view_find(&view,13,&source,&event)&&f.bones.next==THING_NONE);
    for(int slot=0;slot<CHAMPION_SLOT_COUNT;slot++)C13_PTR_CHECK(view.world.party.champions[1].inventory[slot]==THING_NONE);
    success=1;
c13_pointer_cleanup:
    if(file)fclose(file);
    /* Both frontend lifetimes own real M11 audio resources. Their World
     * borrows f's static Dungeon/Things (ownsDungeon=0), so production
     * shutdown releases frontend resources without freeing those arrays. */
    if(viewInitialized)M11_GameView_Shutdown(&view);
    if(fileCreated&&remove(path)!=0){
        fprintf(stderr,"FAIL removing synthetic C13 pointer map: %s\n",path);
        success=0;
    }
    return success;
}
#undef C13_PTR_CHECK

int main(void)
{
    if(!DM1_PC34_C13ProfileFromGraphicsMd5("fa6b1aa29e191418713bf2cda93d962e") ||
       DM1_PC34_C13ProfileFromGraphicsMd5("7f9458e4a3972d06e649a6fa85a7f34b") ||
       DM1_PC34_C13ProfileFromGraphicsMd5("unknown"))return 1;
    if(!lifecycle(0,0)||!lifecycle(1,0)||!lifecycle(0,1)||!wrong_bones(1,0)||!wrong_bones(0,0)||
       !wrong_bones(0,1)||!raw_pool_full()||!sparse_physical_owner()||
       !step0_output_admission(0)||!step0_output_admission(1)||!runtime_full_raw_free()||
       !capacity_failure()||!unbound()||!actual_m11_pointer_altar(0)||!actual_m11_pointer_altar(1))return 1;
    puts("PASS native C13 actual bones drop/source C15-C25/copied EVENT/rebirth/fault boundaries");return 0;
}
