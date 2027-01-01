/* Native C08 -> F0250/F0249 -> F0267 party floor ownership.
 * MOVESENS.C:752-760 suppresses unchanged same-square moves;
 * :799-817 removes source party then adds destination party. */
#include "memory_tick_orchestrator_pc34_compat.h"
#include "dm1_v1_sensor_trigger_pc34_compat.h"
#include "dm1_v1_sound_pc34_compat.h"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <string.h>
#include <stdio.h>

static struct GameWorld_Compat world;
static struct DungeonDatState_Compat dungeon;
static struct DungeonThings_Compat things;
static struct DungeonMapDesc_Compat map;
static struct DungeonMapTiles_Compat tiles;
static struct DungeonTeleporter_Compat tp;
static struct DungeonSensor_Compat sensors[3];
static unsigned char squares[6], rawTp[6], rawSensors[24];
static unsigned short heads[4], columns[3];
static struct TickResult_Compat lastResult;

static void word(unsigned char* p, unsigned int v) { p[0]=v; p[1]=v>>8; }
static void setup(int scope, int sameSquare)
{
    memset(&world,0,sizeof(world)); memset(&dungeon,0,sizeof(dungeon));
    memset(&things,0,sizeof(things)); memset(&map,0,sizeof(map));
    memset(&tiles,0,sizeof(tiles)); memset(&tp,0,sizeof(tp));
    memset(sensors,0,sizeof(sensors)); memset(rawSensors,0,sizeof(rawSensors));
    memset(squares,0x20,sizeof(squares));
    squares[0]=0xb4; squares[2]=0x30; squares[3]=squares[5]=0xc4;
    heads[0]=THING_TYPE_TELEPORTER<<10; heads[1]=(THING_TYPE_SENSOR<<10)|1;
    heads[2]=heads[3]=THING_NONE; columns[0]=0; columns[1]=1; columns[2]=2;
    map.width=3; map.height=2; tiles.squareData=squares; tiles.squareCount=6;
    dungeon.maps=&map; dungeon.tiles=&tiles; dungeon.header.mapCount=1;
    dungeon.loaded=dungeon.tilesLoaded=1;
    dungeon.columnsCumulativeSquareFirstThingCount=columns; dungeon.dungeonColumnCount=3;
    dungeon.header.thingCounts[THING_TYPE_SENSOR]=2;
    dungeon.header.thingCounts[THING_TYPE_TELEPORTER]=1;
    things.loaded=1; things.squareFirstThings=heads; things.squareFirstThingCount=4;
    things.teleporters=&tp; things.teleporterCount=things.thingCounts[THING_TYPE_TELEPORTER]=1;
    things.sensors=sensors; things.sensorCount=things.thingCounts[THING_TYPE_SENSOR]=2;
    things.rawThingData[THING_TYPE_TELEPORTER]=rawTp;
    things.rawThingData[THING_TYPE_SENSOR]=rawSensors;
    tp.next=THING_TYPE_SENSOR<<10; tp.scope=scope;
    tp.targetMapX=sameSquare?0:1; tp.rotation=sameSquare?0:1;
    word(rawTp,tp.next); word(rawTp+2,tp.targetMapX|(tp.rotation<<10)|(scope<<13)); word(rawTp+4,0);
    for(int i=0;i<2;++i) {
        sensors[i].next=THING_ENDOFLIST; sensors[i].sensorType=DM1_SENSOR_FLOOR_PARTY;
        sensors[i].effect=i?DM1_EFFECT_SET:DM1_EFFECT_HOLD;
        sensors[i].value=i?3:2; sensors[i].targetMapX=i?2:1;
        sensors[i].targetMapY=1; sensors[i].targetCell=2;
        word(rawSensors+i*8,THING_ENDOFLIST); word(rawSensors+i*8+2,3);
        word(rawSensors+i*8+4,(sensors[i].effect<<3)|(sensors[i].value<<7));
        word(rawSensors+i*8+6,(2<<4)|(sensors[i].targetMapX<<6)|(1<<11));
    }
    world.dungeon=&dungeon; world.things=&things; world.gameTick=100;
    world.newPartyMapIndex=-1; world.party.championCount=1;
    world.party.champions[0].present=1;
    world.party.champions[0].hp.current=world.party.champions[0].hp.maximum=100;
    for(int i=0;i<CHAMPION_SLOT_COUNT;++i)world.party.champions[0].inventory[i]=THING_NONE;
}

static void queue_activation(void)
{
    struct TimelineEvent_Compat ev;
    memset(&ev,0,sizeof(ev));
    ev.kind=TIMELINE_EVENT_SQUARE_STATE; ev.fireAtTick=100;
    ev.aux0=DM1_EVENT_TELEPORTER; ev.aux1=DM1_EFFECT_SET;
    assert(F0721_TIMELINE_Schedule_Compat(&world.timeline,&ev));
}

static void activate(void)
{
    struct TickInput_Compat input;
    memset(&input,0,sizeof(input)); queue_activation();
    assert(F0884_ORCH_AdvanceOneTick_Compat(&world,&input,&lastResult)==ORCH_OK);
}

static void same_map_once_and_sound(void)
{
    int sourceSounds=0, destinationSounds=0;
    setup(2,0);
    sensors[0].onceOnly=1; sensors[0].audible=sensors[1].audible=1;
    rawSensors[4]|=0x44; rawSensors[12]|=0x40;
    activate();
    assert(sensors[0].sensorType==0 && (rawSensors[2]&0x7f)==0);
    assert(sensors[1].sensorType==3 && (rawSensors[10]&0x7f)==3);
    assert(rawSensors[4]==0x5c && rawSensors[5]==1);
    assert(world.timeline.count==2);
    for(int i=0;i<lastResult.emissionCount;++i) {
        const struct TickEmission_Compat* e=&lastResult.emissions[i];
        if(e->kind!=EMIT_SOUND_REQUEST || e->payload[0]!=1)continue;
        assert(e->payload[2]==0 && e->payload[3]==0);
        sourceSounds+=e->payload[1]==0;
        destinationSounds+=e->payload[1]==1;
    }
    assert(sourceSounds==1 && destinationSounds==1);
}

static void crossmap_deferred_entry(void)
{
    struct DungeonMapDesc_Compat maps[2];
    struct DungeonMapTiles_Compat mapTiles[2];
    unsigned char destination[6];
    unsigned short allColumns[6]={0,1,1,1,1,2};
    struct TickInput_Compat input; struct TickResult_Compat result;
    setup(2,0);
    maps[0]=maps[1]=map; mapTiles[0]=mapTiles[1]=tiles;
    memset(destination,0x20,sizeof(destination));
    destination[2]=0x30; destination[5]=0xc4; squares[2]=0x20;
    mapTiles[1].squareData=destination;
    dungeon.maps=maps; dungeon.tiles=mapTiles; dungeon.header.mapCount=2;
    dungeon.columnsCumulativeSquareFirstThingCount=allColumns;
    dungeon.dungeonColumnCount=6;
    tp.targetMapIndex=1; word(rawTp+4,1u<<8);
    queue_activation(); memset(&result,0,sizeof(result));
    assert(F0887_ORCH_DispatchTimelineEvents_Compat(&world,&result)==1);
    assert(world.party.mapIndex==1 && world.party.mapX==1 && world.party.mapY==0);
    assert(world.partyMapIndex==0 && world.newPartyMapIndex==1);
    assert(world.timeline.count==1 && world.timeline.events[0].mapIndex==0);
    assert(world.timeline.events[0].aux1==DM1_EFFECT_CLEAR &&
        world.timeline.events[0].fireAtTick==102);
    memset(&input,0,sizeof(input));
    assert(F0884_ORCH_AdvanceOneTick_Compat(&world,&input,&result)==ORCH_OK);
    assert(world.partyMapIndex==1 && world.newPartyMapIndex==-1 && world.gameTick==101);
    assert(world.timeline.count==2);
    assert(world.timeline.events[0].mapIndex==0 && world.timeline.events[0].fireAtTick==102);
    assert(world.timeline.events[1].mapIndex==1 && world.timeline.events[1].fireAtTick==103 &&
        world.timeline.events[1].aux1==DM1_EFFECT_SET && world.timeline.events[1].cell==0);
}

static void occupied_destination_group(void)
{
    struct DungeonGroup_Compat group;
    struct DungeonWeapon_Compat club;
    unsigned char rawGroup[16], rawClub[4];
    struct RngState_Compat expected;
    int cell, physical=0;
    unsigned short ref;
    setup(2,0);
    memset(&group,0,sizeof(group)); memset(&club,0,sizeof(club));
    memset(rawGroup,0,sizeof(rawGroup));
    group.next=THING_ENDOFLIST; group.slot=THING_TYPE_WEAPON<<10;
    group.creatureType=0; group.cells=0xff; group.health[0]=40;
    club.next=THING_ENDOFLIST; club.type=23;
    word(rawGroup,group.next); word(rawGroup+2,group.slot);
    rawGroup[5]=0xff; word(rawGroup+6,40);
    word(rawClub,club.next); word(rawClub+2,club.type);
    sensors[1].next=THING_TYPE_GROUP<<10;
    word(rawSensors+8,sensors[1].next);
    things.groups=&group; things.groupCount=things.thingCounts[THING_TYPE_GROUP]=1;
    things.weapons=&club; things.weaponCount=things.thingCounts[THING_TYPE_WEAPON]=1;
    things.rawThingData[THING_TYPE_GROUP]=rawGroup;
    things.rawThingData[THING_TYPE_WEAPON]=rawClub;
    dungeon.header.thingCounts[THING_TYPE_GROUP]=1;
    dungeon.header.thingCounts[THING_TYPE_WEAPON]=1;
    map.creatureTypeCount=1; map.allowedCreatureTypes[0]=0;
    /* Genuine F0195 owns the current-map ACTIVE_GROUP and pending C37;
     * the later F0189 must remove those actual owners, not a test stub. */
    assert(F0003_WORLD_TransitionPartyMap_Compat(&world,0));
    assert(world.creatureAICount==1);
    expected=world.masterRng;
    cell=F0732_COMBAT_RngRandom_Compat(&expected,4); /* F0188 Slot draw */
    activate();
    assert(world.party.mapX==1 && world.party.mapY==0 && world.gameTick==101);
    assert(world.masterRng.seed==expected.seed);
    assert(group.next==THING_NONE && rawGroup[0]==0xff && rawGroup[1]==0xff);
    assert(group.health[0]==0 && rawGroup[6]==0 && rawGroup[7]==0);
    assert(group.slot==(THING_TYPE_WEAPON<<10)); /* F0189 preserves Slot bytes */
    assert(world.creatureAICount==0);
    for(int i=0;i<world.timeline.count;++i)
        assert(world.timeline.events[i].kind!=TIMELINE_EVENT_CREATURE_REACTION);
    ref=heads[1];
    for(int guard=0;ref!=THING_NONE && ref!=THING_ENDOFLIST && guard<4;++guard) {
        int type=THING_GET_TYPE(ref);
        assert(type!=THING_TYPE_GROUP);
        if(type==THING_TYPE_SENSOR)ref=sensors[1].next;
        else {
            assert(type==THING_TYPE_WEAPON && THING_GET_INDEX(ref)==0);
            assert(THING_GET_CELL(ref)==(unsigned int)cell);
            ++physical;ref=club.next;
        }
    }
    assert(ref==THING_ENDOFLIST && physical==1 && club.next==THING_ENDOFLIST);
    assert((rawClub[0]|((unsigned int)rawClub[1]<<8))==club.next);
    assert(world.timeline.count==2 && world.timeline.events[1].fireAtTick==103);
}

static void full_presentation_ledger_keeps_resident_move(void)
{
    struct DungeonWeapon_Compat club;
    unsigned char rawClub[4];
    struct SensorEffectList_Compat before;
    unsigned short item=THING_TYPE_WEAPON<<10;
    setup(3,0); memset(&club,0,sizeof(club));
    club.next=THING_ENDOFLIST; club.type=23;
    word(rawClub,club.next); word(rawClub+2,club.type);
    things.weapons=&club; things.weaponCount=things.thingCounts[THING_TYPE_WEAPON]=1;
    things.rawThingData[THING_TYPE_WEAPON]=rawClub;
    dungeon.header.thingCounts[THING_TYPE_WEAPON]=1;
    sensors[0].next=item; word(rawSensors,item);
    world.pendingSensorEffects.count=SENSOR_EFFECT_LIST_MAX_COUNT;
    for(int i=0;i<SENSOR_EFFECT_LIST_MAX_COUNT;++i)
        world.pendingSensorEffects.effects[i].textIndex=1000+i;
    before=world.pendingSensorEffects;
    activate();
    assert(world.party.mapX==1 && world.timeline.count==2);
    assert(memcmp(&before,&world.pendingSensorEffects,sizeof(before))==0);
    assert(sensors[0].next==THING_ENDOFLIST);
    assert((sensors[1].next&0x3fffu)==item && club.next==THING_ENDOFLIST);
    assert((rawClub[0]|((unsigned int)rawClub[1]<<8))==club.next);
}

static void native_audible_hops(void)
{
    struct DungeonTeleporter_Compat pair[2];
    unsigned char rawPair[12];
    int sounds=0;
    setup(2,0);
    pair[0]=tp; pair[1]=tp;
    pair[0].audible=pair[1].audible=1;
    pair[1].next=(THING_TYPE_SENSOR<<10)|1;
    pair[1].targetMapX=2;
    for(int i=0;i<2;++i) {
        word(rawPair+i*6,pair[i].next);
        word(rawPair+i*6+2,pair[i].targetMapX|(1<<10)|(2<<13)|0x8000);
        word(rawPair+i*6+4,0);
    }
    things.teleporters=pair; things.teleporterCount=things.thingCounts[THING_TYPE_TELEPORTER]=2;
    things.rawThingData[THING_TYPE_TELEPORTER]=rawPair;
    dungeon.header.thingCounts[THING_TYPE_TELEPORTER]=2;
    squares[2]=0xbc; heads[1]=(THING_TYPE_TELEPORTER<<10)|1;
    activate();
    assert(world.party.mapX==2 && world.party.direction==2);
    for(int i=0;i<lastResult.emissionCount;++i) {
        const struct TickEmission_Compat* e=&lastResult.emissions[i];
        if(e->kind!=EMIT_SOUND_REQUEST_IMMEDIATE)continue;
        assert(e->payload[0]==DM1_SND_BUZZ && e->payload[1]==sounds+1 &&
            e->payload[2]==0 && e->payload[3]==0);
        ++sounds;
    }
    assert(sounds==2 && world.timeline.count==1); /* no intermediate pad */
    setup(2,1); tp.audible=1; word(rawTp+2,(2<<13)|0x8000);
    activate(); sounds=0;
    for(int i=0;i<lastResult.emissionCount;++i)
        sounds+=lastResult.emissions[i].kind==EMIT_SOUND_REQUEST_IMMEDIATE;
    assert(sounds==1 && world.party.mapX==0 && world.timeline.count==0);
}

static void source_local_rotation_after_remote(void)
{
    setup(2,0);
    sensors[2]=sensors[0];
    memcpy(rawSensors+16,rawSensors,8);
    things.sensorCount=things.thingCounts[THING_TYPE_SENSOR]=3;
    dungeon.header.thingCounts[THING_TYPE_SENSOR]=3;
    sensors[0].next=(THING_TYPE_SENSOR<<10)|2;
    sensors[0].localEffect=1; sensors[0].localMultiple=DM1_EFFECT_CLEAR;
    word(rawSensors,sensors[0].next);
    word(rawSensors+4,(DM1_EFFECT_HOLD<<3)|(2<<7)|(1<<11));
    word(rawSensors+6,DM1_EFFECT_CLEAR<<4);
    activate();
    assert(world.timeline.count==2 && world.timeline.events[0].fireAtTick==102);
    assert(tp.next==((THING_TYPE_SENSOR<<10)|2));
    assert(sensors[2].next==(THING_TYPE_SENSOR<<10) && sensors[0].next==THING_ENDOFLIST);
    assert((rawTp[0]|((unsigned int)rawTp[1]<<8))==tp.next);
    assert((rawSensors[16]|((unsigned int)rawSensors[17]<<8))==sensors[2].next);
    assert(rawSensors[0]==0xfe && rawSensors[1]==0xff);
}

static void native_pit_deferred_entry(int imaginary)
{
    struct DungeonMapDesc_Compat maps[2];
    struct DungeonMapTiles_Compat mapTiles[2];
    unsigned char destination[6];
    unsigned short allColumns[6]={0,1,1,1,2,2};
    struct TimelineEvent_Compat event;
    struct TickInput_Compat input;
    struct TickResult_Compat result;
    setup(2,0);
    maps[0]=maps[1]=map; maps[1].level=1;
    mapTiles[0]=mapTiles[1]=tiles;
    memset(destination,0x20,sizeof(destination));
    destination[0]=0x30; destination[5]=0xc4;
    squares[0]=0x50|(imaginary?1:0); squares[2]=0x20;
    heads[0]=THING_TYPE_SENSOR<<10;
    mapTiles[1].squareData=destination;
    dungeon.maps=maps; dungeon.tiles=mapTiles; dungeon.header.mapCount=2;
    dungeon.columnsCumulativeSquareFirstThingCount=allColumns;
    dungeon.dungeonColumnCount=6;
    memset(&event,0,sizeof(event)); event.kind=TIMELINE_EVENT_SQUARE_STATE;
    event.fireAtTick=100; event.aux0=DM1_EVENT_PIT; event.aux1=DM1_EFFECT_SET;
    assert(F0721_TIMELINE_Schedule_Compat(&world.timeline,&event));
    memset(&result,0,sizeof(result));
    assert(F0887_ORCH_DispatchTimelineEvents_Compat(&world,&result)==1);
    if(imaginary) {
        assert(world.party.mapIndex==0 && world.newPartyMapIndex==-1 && world.timeline.count==0);
        assert(world.party.champions[0].hp.current==100);
        return;
    }
    assert(world.party.mapIndex==1 && world.partyMapIndex==0 && world.newPartyMapIndex==1);
    assert(world.timeline.count==1 && world.timeline.events[0].fireAtTick==102);
    memset(&input,0,sizeof(input));
    assert(F0884_ORCH_AdvanceOneTick_Compat(&world,&input,&result)==ORCH_OK);
    assert(world.partyMapIndex==1 && world.newPartyMapIndex==-1 && world.gameTick==101);
    assert(world.timeline.count==2 && world.timeline.events[1].mapIndex==1 &&
        world.timeline.events[1].fireAtTick==103);
    /* This fixture proves the C09 transport/sensor tail, not a new exact
     * F0321 fall-damage model; the pre-existing F0704 damage is unchanged. */
}

/* GAMELOOP:60-62 executes F0267 again after F0003. The destination
 * self-target TP therefore rotates/sounds once in each native call. */
static void crossmap_entry_resolves_self_teleporter(void) {
 struct DungeonMapDesc_Compat maps[2]; struct DungeonMapTiles_Compat mts[2];
 struct DungeonTeleporter_Compat pair[2]; unsigned char raw[12], dest[6];
 unsigned short cols[6]={0,1,1,1,1,2};
 struct TickResult_Compat r; struct TickInput_Compat in; int buzz=0;
 setup(2,0); maps[0]=maps[1]=map; mts[0]=mts[1]=tiles;
 memset(dest,0x20,sizeof(dest)); dest[2]=0xb8; dest[5]=0xc4; squares[2]=0x20;
 mts[1].squareData=dest; dungeon.maps=maps; dungeon.tiles=mts;
 dungeon.header.mapCount=2; dungeon.columnsCumulativeSquareFirstThingCount=cols;
 dungeon.dungeonColumnCount=6;
 pair[0]=pair[1]=tp; pair[0].targetMapIndex=pair[1].targetMapIndex=1;
 pair[0].audible=pair[1].audible=1;
 pair[1].next=(THING_TYPE_SENSOR<<10)|1;
 heads[1]=(THING_TYPE_TELEPORTER<<10)|1;
 for(int i=0;i<2;++i) {word(raw+i*6,pair[i].next);word(raw+i*6+2,1|(1<<10)|(2<<13)|(1<<15));word(raw+i*6+4,1<<8);}
 things.teleporters=pair;things.teleporterCount=things.thingCounts[THING_TYPE_TELEPORTER]=2;
 dungeon.header.thingCounts[THING_TYPE_TELEPORTER]=2;things.rawThingData[THING_TYPE_TELEPORTER]=raw;
 queue_activation();memset(&r,0,sizeof(r));
 assert(F0887_ORCH_DispatchTimelineEvents_Compat(&world,&r)==1);
 assert(world.partyMapIndex==0 && world.newPartyMapIndex==1 && world.party.direction==2);
 memset(&r,0,sizeof(r));memset(&in,0,sizeof(in));
 assert(F0884_ORCH_AdvanceOneTick_Compat(&world,&in,&r)==ORCH_OK);
 for(int i=0;i<r.emissionCount;++i)if(r.emissions[i].kind==EMIT_SOUND_REQUEST_IMMEDIATE && r.emissions[i].payload[0]==DM1_SND_BUZZ) {
  assert(r.emissions[i].payload[1]==1 && r.emissions[i].payload[2]==0 && r.emissions[i].payload[3]==1);
  ++buzz;
 }
 assert(world.party.direction==3 && buzz==1);
 assert(world.party.champions[0].cell==3 && world.party.champions[0].hp.current==100);
 assert(world.partyMapIndex==1 && world.party.mapIndex==1 && world.newPartyMapIndex==-1 && world.gameTick==101);
 assert(world.timeline.count==2 && world.timeline.events[0].fireAtTick==102 &&
        world.timeline.events[0].mapIndex==0 && world.timeline.events[0].aux1==DM1_EFFECT_CLEAR);
 assert(world.timeline.events[1].fireAtTick==103 && world.timeline.events[1].mapIndex==1 &&
        world.timeline.events[1].aux1==DM1_EFFECT_SET && world.timeline.events[1].cell==0);
 assert(pair[1].next==((THING_TYPE_SENSOR<<10)|1) && (raw[6]|((unsigned int)raw[7]<<8))==pair[1].next);
}

/* F0272 maps every native target element to C05..C10; floor cell is
 * canonical zero, while a wall dispatch keeps its actual selected cell. */
static void party_remote_c05_c06(int wall, int fullLedger)
{
    struct DungeonTextString_Compat texts[2];
    unsigned char rawTexts[8];
    struct SensorEffectList_Compat ledger;
    struct TickResult_Compat r;
    int priority=-1, found=0;
    setup(2,0); memset(texts,0,sizeof(texts));
    squares[3]=(unsigned char)((wall?DUNGEON_ELEMENT_WALL:DUNGEON_ELEMENT_CORRIDOR)<<5)|0x10;
    columns[2]=3;
    heads[2]=(unsigned short)((2u<<14)|(THING_TYPE_TEXTSTRING<<10));
    texts[0].next=(unsigned short)((1u<<14)|(THING_TYPE_TEXTSTRING<<10)|1);
    texts[1].next=THING_ENDOFLIST;
    for(int i=0;i<2;++i) {
        texts[i].visible=1;
        word(rawTexts+4*i,texts[i].next);word(rawTexts+4*i+2,1);
    }
    things.textStrings=texts;things.textStringCount=things.thingCounts[THING_TYPE_TEXTSTRING]=2;
    things.rawThingData[THING_TYPE_TEXTSTRING]=rawTexts;
    dungeon.header.thingCounts[THING_TYPE_TEXTSTRING]=2;
    sensors[0].onceOnly=1;rawSensors[4]|=4;
    if(fullLedger) {
        world.pendingSensorEffects.count=SENSOR_EFFECT_LIST_MAX_COUNT;
        for(int i=0;i<SENSOR_EFFECT_LIST_MAX_COUNT;++i)
            world.pendingSensorEffects.effects[i].textIndex=700+i;
    }
    ledger=world.pendingSensorEffects;
    activate();
    assert(world.timeline.count==2);
    assert(DM1_V1_F0268_EventPriority_Compat(DM1_EFFECT_CLEAR,
        dungeon.dm1SensorF0268PriorityByEffect,&priority));
    for(int i=0;i<world.timeline.count;++i) {
        const struct TimelineEvent_Compat* e=&world.timeline.events[i];
        if(e->fireAtTick==102) {
            assert(e->kind==TIMELINE_EVENT_SQUARE_STATE && e->mapIndex==0 && e->mapX==1 && e->mapY==1);
            assert(e->aux0==(wall?DM1_EVENT_WALL:DM1_EVENT_CORRIDOR));
            assert(e->aux1==DM1_EFFECT_CLEAR && e->aux4==priority && e->cell==(wall?2:0));++found;
        }
    }
    assert(found==1 && world.timeline.events[1].fireAtTick==103);
    assert(sensors[0].sensorType==0 && (rawSensors[2]&127)==0 && (rawSensors[4]&4));
    if(fullLedger)assert(memcmp(&ledger,&world.pendingSensorEffects,sizeof(ledger))==0);
    assert(texts[0].visible && texts[1].visible);
    world.gameTick=world.timeline.nowTick=102;memset(&r,0,sizeof(r));
    assert(F0887_ORCH_DispatchTimelineEvents_Compat(&world,&r)==1);
    assert(!texts[0].visible && (rawTexts[2]&1)==0);
    assert(texts[1].visible==(wall?1:0) && (rawTexts[6]&1)==(wall?1:0));
    assert(texts[0].next==((1u<<14)|(THING_TYPE_TEXTSTRING<<10)|1));
    assert(world.timeline.count==1 && world.timeline.events[0].fireAtTick==103);
}

/* The pre-existing bounded-capacity policy must count C05/C06 exactly as
 * C07..C10. This does not claim rollback of pose/Once side effects. */
static void party_remote_native_capacity(int eventType, int twoSources)
{
    struct TimelineEvent_Compat filler;
    struct TickResult_Compat r;
    setup(2,0);
    squares[3]=(unsigned char)((eventType==DM1_EVENT_WALL?DUNGEON_ELEMENT_WALL:
        eventType==DM1_EVENT_CORRIDOR?DUNGEON_ELEMENT_CORRIDOR:DUNGEON_ELEMENT_FAKEWALL)<<5);
    squares[1]=0xc4; /* genuine, distinct target of the future C07 rows */
    if(twoSources) {
        /* Two distinct native HOLD owners require two source-pass slots.
         * Their targets differ, so no event-combination rule can merge them. */
        sensors[2]=sensors[0];sensors[2].targetMapX=2;
        memcpy(rawSensors+16,rawSensors,8);
        word(rawSensors+16,THING_ENDOFLIST);
        word(rawSensors+22,(2<<4)|(2<<6)|(1<<11));
        sensors[0].next=(THING_TYPE_SENSOR<<10)|2;
        word(rawSensors,sensors[0].next);
        things.sensorCount=things.thingCounts[THING_TYPE_SENSOR]=3;
        dungeon.header.thingCounts[THING_TYPE_SENSOR]=3;
        squares[5]=squares[3];
    }
    memset(&filler,0,sizeof(filler));
    filler.kind=TIMELINE_EVENT_SQUARE_STATE;filler.aux0=DM1_EVENT_FAKEWALL;
    filler.aux1=DM1_EFFECT_SET;filler.mapX=0;filler.mapY=1;
    for(int i=0;i<TIMELINE_QUEUE_CAPACITY-1;++i) {
        filler.fireAtTick=10000u+(unsigned)i;
        assert(F0721_TIMELINE_Schedule_Compat(&world.timeline,&filler));
    }
    queue_activation();memset(&r,0,sizeof(r));
    assert(F0887_ORCH_DispatchTimelineEvents_Compat(&world,&r)==1);
    if(twoSources) {
        assert(world.timeline.count==TIMELINE_QUEUE_CAPACITY-1);
        for(int i=0;i<world.timeline.count;++i) {
            const struct TimelineEvent_Compat* e=&world.timeline.events[i];
            assert(e->fireAtTick==10000u+(unsigned)i &&
                   e->kind==TIMELINE_EVENT_SQUARE_STATE && e->aux0==DM1_EVENT_FAKEWALL &&
                   e->aux1==DM1_EFFECT_SET && e->mapIndex==0 && e->mapX==0 && e->mapY==1);
        }
        assert(sensors[0].next==((THING_TYPE_SENSOR<<10)|2) && sensors[2].next==THING_ENDOFLIST);
        assert((rawSensors[0]|((unsigned int)rawSensors[1]<<8))==sensors[0].next &&
               (rawSensors[16]|((unsigned int)rawSensors[17]<<8))==sensors[2].next);
        printf("PASS C%02d two-source preflight: future=255, source CLEAR=0, arrival SET=0\n",eventType);
        return;
    }
    /* Capacity belongs to each F0276 pass, not an atomic whole move.
     * Departure owns the single freed slot; arrival cannot queue its SET. */
    assert(world.timeline.count==TIMELINE_QUEUE_CAPACITY);
    {
        int source=0, future=0;
        for(int i=0;i<world.timeline.count;++i) {
            const struct TimelineEvent_Compat* e=&world.timeline.events[i];
            if(e->fireAtTick>=10000) {
                assert(e->fireAtTick<10000u+TIMELINE_QUEUE_CAPACITY-1 &&
                       e->aux0==DM1_EVENT_FAKEWALL && e->aux1==DM1_EFFECT_SET &&
                       e->mapX==0 && e->mapY==1);
                ++future;
            } else {
                int priority=-1;
                assert(DM1_V1_F0268_EventPriority_Compat(DM1_EFFECT_CLEAR,
                    dungeon.dm1SensorF0268PriorityByEffect,&priority));
                assert(e->fireAtTick==102 && e->aux0==eventType &&
                       e->aux1==DM1_EFFECT_CLEAR && e->aux4==priority &&
                       e->mapIndex==0 && e->mapX==1 && e->mapY==1 &&
                       e->cell==(eventType==DM1_EVENT_WALL?2:0));
                ++source;
            }
        }
        assert(source==1 && future==TIMELINE_QUEUE_CAPACITY-1);
        printf("PASS per-pass C%02d capacity: source CLEAR@102=1, future=%d, arrival SET=0\n",
               eventType,future);
    }
}

/* Theron's Quest dungeon 5, level 3, square (4,10) holds ten plates.  Every
 * one of them fires (MOVESENS.C F0276 walks the whole list). */
static void many_plates_on_one_square(void)
{
    struct DungeonSensor_Compat plates[20];
    unsigned char rawPlates[20*8];
    struct SensorOnSquare_Compat found[SENSOR_ENUM_CAPACITY];
    struct SensorEffectList_Compat effects, loaded;
    unsigned char saved[SENSOR_EFFECT_LIST_SERIALIZED_SIZE];
    setup(2,0); memset(plates,0,sizeof(plates)); memset(rawPlates,0,sizeof(rawPlates));
    for(int i=0;i<20;++i) {
        plates[i]=sensors[1];
        plates[i].next=i==19?THING_ENDOFLIST:(unsigned short)((THING_TYPE_SENSOR<<10)|(i+1));
        plates[i].targetMapX=i;
        word(rawPlates+i*8,plates[i].next); word(rawPlates+i*8+2,3);
        word(rawPlates+i*8+4,(DM1_EFFECT_SET<<3)|(3<<7));
        word(rawPlates+i*8+6,(2<<4)|(i<<6)|(1<<11));
    }
    things.sensors=plates; things.sensorCount=things.thingCounts[THING_TYPE_SENSOR]=20;
    things.rawThingData[THING_TYPE_SENSOR]=rawPlates;
    dungeon.header.thingCounts[THING_TYPE_SENSOR]=20; heads[1]=THING_TYPE_SENSOR<<10;
    assert(F0717_SENSOR_EnumerateOnSquare_Compat(&dungeon,&things,0,1,0,found)==20);
    assert(F0719_SENSOR_ProcessPartyEnterLeaveWithParty_Compat(&dungeon,&things,0,1,0,
        SENSOR_EVENT_WALK_ON,0,&world.party,THING_NONE,&effects));
    assert(effects.count==20);
    for(int i=0;i<20;++i)assert(effects.effects[i].destMapX==i);
    /* A saved game has room for the first eight and still loads. */
    assert(F0713_SENSOR_ListSerialize_Compat(&effects,saved,sizeof(saved)));
    assert(F0714_SENSOR_ListDeserialize_Compat(&loaded,saved,sizeof(saved)));
    assert(loaded.count==SENSOR_EFFECT_LIST_SERIALIZED_COUNT && loaded.effects[7].destMapX==7);
}

int main(void)
{
    setup(2,0); activate();
    assert(world.gameTick==101 && world.party.mapX==1 && world.party.mapY==0);
    assert(world.party.direction==1 && world.party.champions[0].cell==1);
    assert(world.timeline.count==2);
    for(int i=0;i<2;++i) {
        const struct TimelineEvent_Compat* ev=&world.timeline.events[i]; int priority=-1;
        int effect=i?DM1_EFFECT_SET:DM1_EFFECT_CLEAR;
        assert(DM1_V1_F0268_EventPriority_Compat(effect,
            dungeon.dm1SensorF0268PriorityByEffect,&priority));
        assert(ev->kind==TIMELINE_EVENT_SQUARE_STATE && ev->aux0==DM1_EVENT_FAKEWALL);
        assert(ev->mapIndex==0 && ev->mapX==i+1 && ev->mapY==1 && ev->cell==0);
        assert(ev->aux1==effect && ev->aux4==priority && ev->fireAtTick==102u+(unsigned)i);
    }
    assert(sensors[0].sensorType==3 && sensors[1].sensorType==3);
    setup(2,1); activate();
    assert(world.party.mapX==0 && world.party.direction==0 && world.timeline.count==0);
    setup(1,0); activate();
    assert(world.party.mapX==0 && world.party.direction==0 && world.timeline.count==0);
    party_remote_c05_c06(0,0);
    party_remote_c05_c06(1,0);
    party_remote_c05_c06(0,1);
    party_remote_c05_c06(1,1);
    party_remote_native_capacity(DM1_EVENT_CORRIDOR,0);
    party_remote_native_capacity(DM1_EVENT_WALL,0);
    party_remote_native_capacity(DM1_EVENT_FAKEWALL,0);
    party_remote_native_capacity(DM1_EVENT_CORRIDOR,1);
    party_remote_native_capacity(DM1_EVENT_WALL,1);
    party_remote_native_capacity(DM1_EVENT_FAKEWALL,1);
    many_plates_on_one_square();
    same_map_once_and_sound();
    full_presentation_ledger_keeps_resident_move();
    native_audible_hops();
    source_local_rotation_after_remote();
    crossmap_deferred_entry();
    crossmap_entry_resolves_self_teleporter();
    occupied_destination_group();
    native_pit_deferred_entry(0);
    native_pit_deferred_entry(1);
    puts("PASS native F0249 party departure HOLD and destination floor events");
    return 0;
}
