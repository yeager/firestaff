/* MOVESENS.C F0267:764-817: real native C08 transport must commit the
 * frontend-owned scent/last-move state before F0276 and the next C37.
 * Synthetic raw owners exercise the public M11 idle API, not a test hook.
 *
 * CHAMPION.C F0317:1501-1519 walks the trail forwards but writes the
 * strengths backwards, so the 24 for a new square lands at the mirrored
 * index and the new entry itself usually keeps strength 0. */
#include "m11_game_view.h"
#include "dm1_v1_sensor_trigger_pc34_compat.h"
#include "dm1_v1_dungeon_thing_data_pc34_compat.h"
#include "dm1_v1_sound_pc34_compat.h"
#include "dm1_v1_creature_ai_behavior_pc34_compat.h"
#include <stdio.h>
#include <string.h>

typedef struct {
    M11_GameViewState state;
    struct DungeonDatState_Compat dungeon;
    struct DungeonThings_Compat things;
    struct DungeonMapDesc_Compat map;
    struct DungeonMapTiles_Compat tiles;
    struct DungeonTeleporter_Compat teleporter[2];
    struct DungeonSensor_Compat sensor;
    struct DungeonJunk_Compat junk;
    struct DungeonGroup_Compat group;
    unsigned char squares[15], rawTeleporter[12], rawSensor[8], rawJunk[4], rawGroup[16];
    unsigned short heads[4], columns[5];
} Fixture;

static int expect(int condition, const char* message)
{
    if (!condition) fprintf(stderr, "FAIL: %s\n", message);
    return condition;
}
static void word(unsigned char* p, unsigned int v) { p[0]=(unsigned char)v; p[1]=(unsigned char)(v>>8); }

static int setup(Fixture* f, int held, int reference, int groupEvent)
{
    M11_GameViewState* s;
    struct TimelineEvent_Compat ev;
    memset(f, 0, sizeof(*f)); s=&f->state;
    M11_GameView_Init(s);
    s->active=1; s->sourceKind=M11_GAME_SOURCE_DIRECT_DUNGEON;
    strcpy(s->sourceId,"dm1");
    s->world.gameTick=s->world.timeline.nowTick=100;
    s->world.masterRng.seed=1;
    s->world.partyMapIndex=s->world.party.mapIndex=0;
    s->world.newPartyMapIndex=-1;
    s->world.party.mapX=reference?4:0; s->world.party.mapY=2;
    s->world.party.championCount=1;
    s->world.party.champions[0].present=1;
    s->world.party.champions[0].hp.current=s->world.party.champions[0].hp.maximum=100;
    s->world.party.champions[0].stamina.current=s->world.party.champions[0].stamina.maximum=100;
    for(int i=0;i<CHAMPION_SLOT_COUNT;++i) s->world.party.champions[0].inventory[i]=THING_NONE;
    s->lastPartyMovementTick=reference?100:90;
    f->dungeon.loaded=f->dungeon.tilesLoaded=1; f->dungeon.header.mapCount=1;
    f->dungeon.maps=&f->map; f->dungeon.tiles=&f->tiles;
    f->dungeon.dungeonColumnCount=5; f->dungeon.columnsCumulativeSquareFirstThingCount=f->columns;
    f->map.width=5; f->map.height=3;
    f->map.creatureTypeCount=1; f->map.allowedCreatureTypes[0]=0;
    f->tiles.squareData=f->squares; f->tiles.squareCount=15;
    /* The native WANDER group is sealed away from the party: F0200 fails,
     * so its authenticated own-square trail is the actual F0201 path. */
    f->squares[2]=0xb0; /* closed TP + real thing list */
    f->squares[4]=0x30; /* sealed group at1,1 */
    f->squares[14]=0x20; /* TP destination4,2 */
    f->squares[12]=0xc4; /* remote fakewall4,0 */
    f->columns[0]=0; f->columns[1]=1;
    f->columns[2]=f->columns[3]=f->columns[4]=2;
    f->heads[0]=THING_TYPE_TELEPORTER<<10; f->heads[1]=THING_TYPE_GROUP<<10;
    f->things.loaded=1; f->things.squareFirstThings=f->heads; f->things.squareFirstThingCount=2;
    f->things.teleporters=f->teleporter; f->things.teleporterCount=1;
    f->things.thingCounts[THING_TYPE_TELEPORTER]=1;
    f->teleporter[0].next=THING_TYPE_SENSOR<<10; f->teleporter[0].scope=3;
    f->teleporter[0].audible=1; f->teleporter[0].targetMapX=4; f->teleporter[0].targetMapY=2;
    word(f->rawTeleporter,f->teleporter[0].next); word(f->rawTeleporter+2,4|(2<<5)|(3<<13)|(1<<15));
    f->things.rawThingData[THING_TYPE_TELEPORTER]=f->rawTeleporter;
    f->things.sensors=&f->sensor; f->things.sensorCount=1; f->things.thingCounts[THING_TYPE_SENSOR]=1;
    f->sensor.next=THING_ENDOFLIST; f->sensor.sensorType=DM1_SENSOR_FLOOR_PARTY_POSSESSION;
    f->sensor.sensorData=127; f->sensor.effect=DM1_EFFECT_TOGGLE; f->sensor.value=3;
    f->sensor.targetMapX=4; f->sensor.targetMapY=0;
    word(f->rawSensor,THING_ENDOFLIST); word(f->rawSensor+2,(127<<7)|8);
    word(f->rawSensor+4,(3<<7)|(DM1_EFFECT_TOGGLE<<3)); word(f->rawSensor+6,4<<6);
    f->things.rawThingData[THING_TYPE_SENSOR]=f->rawSensor;
    f->things.junks=&f->junk; f->things.junkCount=1; f->things.thingCounts[THING_TYPE_JUNK]=1;
    f->junk.next=THING_ENDOFLIST; f->junk.type=8;
    word(f->rawJunk,THING_ENDOFLIST); word(f->rawJunk+2,8);
    f->things.rawThingData[THING_TYPE_JUNK]=f->rawJunk;
    s->leaderHandObjectPresent=held; s->leaderHandThing=held?(THING_TYPE_JUNK<<10):THING_NONE;
    f->things.groups=&f->group; f->things.groupCount=1; f->things.thingCounts[THING_TYPE_GROUP]=1;
    f->group.next=f->group.slot=THING_ENDOFLIST; f->group.cells=0xff; f->group.health[0]=100;
    f->group.behavior=DM1_BEHAVIOR_WANDER;
    word(f->rawGroup,THING_ENDOFLIST); word(f->rawGroup+2,THING_ENDOFLIST);
    f->rawGroup[5]=0xff; word(f->rawGroup+6,100);
    f->things.rawThingData[THING_TYPE_GROUP]=f->rawGroup;
    s->world.dungeon=&f->dungeon; s->world.things=&f->things; s->world.ownsDungeon=0;
    s->championScents.count=1;
    s->championScents.entries[0].mapX=s->championScents.entries[0].mapY=1;
    s->championScents.entries[0].strength=80;
    if(reference) {
        s->championScents.count=2; s->championScents.entries[1].mapX=4;
        s->championScents.entries[1].mapY=2; s->championScents.entries[1].strength=24;
    }
    if(!F0890d_ORCH_PublishCurrentPartyScents_Compat(&s->world,&s->championScents)) return 0;
    if(!reference) {
        /* TIMELINE.C F0234:145-150 orders C37 before C08 at equal native
         * deadlines. Use an already-due C08 at99 followed by C37 at100:
         * both expire in F0261(T100), with a genuine temporal predecessor.
         * Equal deadlines would test C37 BEFORE transport instead. */
        memset(&ev,0,sizeof(ev)); ev.kind=TIMELINE_EVENT_SQUARE_STATE;
        ev.fireAtTick=groupEvent?99:100;
        ev.mapY=2; ev.aux0=DM1_EVENT_TELEPORTER; ev.aux1=DM1_EFFECT_SET;
        if(!F0721_TIMELINE_Schedule_Compat(&s->world.timeline,&ev)) return 0;
    }
    if(groupEvent) {
        s->world.creatureAICount=1;
        s->world.creatureAI[0].reserved0=0; s->world.creatureAI[0].stateKind=AI_STATE_WANDER;
        s->world.creatureAI[0].groupMapX=s->world.creatureAI[0].groupMapY=1;
        s->world.creatureAI[0].groupCells=0xff;
        s->world.pc34ActiveGroupSourceCount=1;
        s->world.pc34ActiveGroupSourceSlotValid[0]=1; s->world.pc34ActiveGroupSourceSlot[0]=0;
        memset(&ev,0,sizeof(ev)); ev.kind=TIMELINE_EVENT_CREATURE_REACTION; ev.fireAtTick=100;
        ev.mapX=ev.mapY=1; ev.aux2=DM1_EVENT_UPDATE_BEHAVIOR_GROUP; ev.aux4=0x100;
        if(!F0721_TIMELINE_Schedule_Compat(&s->world.timeline,&ev)) return 0;
    }
    return 1;
}

static int transport(int held, int groupEvent)
{
    static Fixture actual, reference;
    int ok=1, remote=0, buzz=0;
    if(!setup(&actual,held,0,groupEvent) || !setup(&reference,held,1,groupEvent)) return 0;
    if(groupEvent)
        ok &= expect(actual.state.world.timeline.count==2 &&
                     actual.state.world.timeline.events[0].aux0==DM1_EVENT_TELEPORTER &&
                     actual.state.world.timeline.events[0].fireAtTick==99 &&
                     actual.state.world.timeline.events[1].aux2==DM1_EVENT_UPDATE_BEHAVIOR_GROUP &&
                     actual.state.world.timeline.events[1].fireAtTick==100,
                     "native deadline ordering really dispatches C08 before C37 in one F0261(T100)");
    (void)M11_GameView_AdvanceIdleTick(&actual.state);
    ok &= expect(actual.state.world.gameTick==101 && actual.state.world.party.mapX==4 &&
                 actual.state.world.party.mapY==2,"native C08 reaches its real final party destination");
    ok &= expect(actual.state.lastPartyMovementTick==100 && actual.state.championScents.count==2 &&
                 actual.state.championScents.entries[1].mapX==4 &&
                 actual.state.championScents.entries[1].mapY==2 &&
                 actual.state.championScents.entries[0].strength==80 &&
                 actual.state.championScents.entries[1].strength==0,
                 "F0267 commits frontend scent and last-move owners at input T");
    ok &= expect(actual.state.world.pc34PartyScentReceiptValid &&
                 actual.state.world.pc34PartyScentReceipt.count==2 &&
                 actual.state.world.pc34PartyScentReceipt.entries[1].mapX==4,
                 "new source scent fingerprint is materialized during dispatch");
    for(int i=0;i<actual.state.world.timeline.count;++i) {
        const struct TimelineEvent_Compat* e=&actual.state.world.timeline.events[i];
        if(e->kind==TIMELINE_EVENT_SQUARE_STATE && e->aux0==DM1_EVENT_FAKEWALL &&
           e->mapX==4 && e->mapY==0 && e->fireAtTick==103 && e->aux1==DM1_EFFECT_TOGGLE) ++remote;
    }
    ok &= expect(remote==(held?1:0),"C008 sees actual G4055 snapshot before F0276, with empty-hand control");
    for(int i=0;i<actual.state.lastTickResult.emissionCount;++i) {
        const struct TickEmission_Compat* e=&actual.state.lastTickResult.emissions[i];
        if(e->kind==EMIT_SOUND_REQUEST_IMMEDIATE && e->payload[0]==DM1_SND_BUZZ &&
           e->payload[1]==4 && e->payload[2]==2 && e->payload[3]==0) ++buzz;
    }
    ok &= expect(buzz==1,"C08 owns one C00 immediate BUZZ at its actual destination");
    if(groupEvent) {
        int next=0;
        (void)M11_GameView_AdvanceIdleTick(&reference.state);
        for(int i=0;i<reference.state.world.timeline.count;++i)
            if(reference.state.world.timeline.events[i].kind==TIMELINE_EVENT_CREATURE_REACTION &&
               reference.state.world.timeline.events[i].fireAtTick>100) ++next;
        ok &= expect(reference.state.world.masterRng.seed!=1 && next>0,
                     "control C37 genuinely consumes native behavior RNG and publishes its continuation");
        ok &= expect(actual.state.world.masterRng.seed==reference.state.world.masterRng.seed &&
                     actual.state.world.creatureAI[0].stateKind==reference.state.world.creatureAI[0].stateKind &&
                     actual.state.world.pc34ActiveGroupDirections[0]==reference.state.world.pc34ActiveGroupDirections[0] &&
                     memcmp(actual.rawGroup,reference.rawGroup,sizeof(actual.rawGroup))==0,
                     "same-T native C37 observes committed trail before returning to M11");
    }
    M11_Audio_Shutdown(&actual.state.audioState); M11_Audio_Shutdown(&reference.state.audioState);
    return ok;
}
static int full_ring_and_rotation(void)
{
    static Fixture full, rotation;
    DM1_V1_NeedsScentListPc34Compat before;
    int ok=1;
    if(!setup(&full,0,0,0) || !setup(&rotation,0,0,0)) return 0;
    full.state.championScents.count=24;
    full.state.championScents.firstScentIndex=2;
    full.state.championScents.lastScentIndex=24;
    full.state.world.lifecycle.status.footprintsCount=1;
    for(int i=0;i<24;++i) {
        full.state.championScents.entries[i].mapIndex=0;
        full.state.championScents.entries[i].mapX=0;
        full.state.championScents.entries[i].mapY=2;
        full.state.championScents.entries[i].strength=20;
    }
    (void)M11_GameView_AdvanceIdleTick(&full.state);
    ok &= expect(full.state.championScents.count==24 &&
                 full.state.championScents.firstScentIndex==1 &&
                 full.state.championScents.lastScentIndex==24 &&
                 full.state.championScents.entries[0].strength==30 &&
                 full.state.championScents.entries[23].mapX==4 &&
                 full.state.championScents.entries[23].mapY==2 &&
                 full.state.championScents.entries[23].strength==0,
                 "native full ring deletes oldest, adds elapsed source strength, appends and updates Footprints");
    rotation.teleporter[0].targetMapX=0; rotation.teleporter[0].rotation=1;
    word(rotation.rawTeleporter+2,(2<<5)|(1<<10)|(3<<13)|(1<<15));
    before=rotation.state.championScents;
    (void)M11_GameView_AdvanceIdleTick(&rotation.state);
    ok &= expect(rotation.state.world.party.mapX==0 && rotation.state.world.party.mapY==2 &&
                 rotation.state.world.party.direction==1 &&
                 rotation.state.lastPartyMovementTick==90 &&
                 memcmp(&before,&rotation.state.championScents,sizeof(before))==0,
                 "same-square actual teleporter rotation leaves scent and last-move owners unchanged");
    M11_Audio_Shutdown(&full.state.audioState); M11_Audio_Shutdown(&rotation.state.audioState);
    return ok;
}
static int normal_step_turn_and_decay(void)
{
    static Fixture step, turn, decay;
    DM1_V1_NeedsScentListPc34Compat before;
    uint32_t fingerprint;
    int ok=1;
    if(!setup(&step,0,0,0) || !setup(&turn,0,0,0) || !setup(&decay,0,1,0)) return 0;
    step.state.world.timeline.count=turn.state.world.timeline.count=0;
    step.state.world.party.direction=1;
    step.squares[5]=0x20; /* genuine eastward corridor destination1,2 */
    step.state.championScents.entries[0].mapX=0;
    step.state.championScents.entries[0].mapY=2;
    step.state.championScents.entries[0].strength=20;
    (void)M11_GameView_HandleInput(&step.state,M12_MENU_INPUT_UP);
    ok &= expect(step.state.world.gameTick==101 && step.state.world.party.mapX==1 &&
                 step.state.world.party.mapY==2 && step.state.lastPartyMovementTick==100 &&
                 step.state.championScents.count==2 &&
                 step.state.championScents.entries[0].strength==30 &&
                 step.state.championScents.entries[1].mapX==1 &&
                 step.state.championScents.entries[1].mapY==2 &&
                 step.state.championScents.entries[1].strength==0 &&
                 step.state.world.pc34PartyScentReceipt.count==2 &&
                 step.state.world.pc34PartyScentReceipt.entries[1].mapX==1,
                 "public normal F0366 step commits the same F0267 trail owner before End");
    before=turn.state.championScents;
    (void)M11_GameView_HandleInput(&turn.state,M12_MENU_INPUT_TURN_RIGHT);
    ok &= expect(turn.state.world.gameTick==101 && turn.state.world.party.direction==1 &&
                 turn.state.lastPartyMovementTick==90 &&
                 memcmp(&before,&turn.state.championScents,sizeof(before))==0,
                 "public turn ends input without adding a movement scent or changing G0362");
    decay.state.world.gameTick=decay.state.world.timeline.nowTick=63;
    fingerprint=decay.state.world.pc34PartyScentReceiptFingerprint;
    (void)M11_GameView_AdvanceIdleTick(&decay.state);
    ok &= expect(decay.state.world.gameTick==64 && decay.state.championScents.entries[0].strength==79 &&
                 decay.state.championScents.entries[1].strength==24 &&
                 decay.state.world.pc34PartyScentReceiptValid &&
                 decay.state.world.pc34PartyScentReceipt.entries[0].strength==79 &&
                 decay.state.world.pc34PartyScentReceiptFingerprint!=fingerprint,
                 "F0331 cadence decay immediately refreshes the authenticated M10 scent snapshot");
    M11_Audio_Shutdown(&step.state.audioState); M11_Audio_Shutdown(&turn.state.audioState);
    M11_Audio_Shutdown(&decay.state.audioState);
    return ok;
}
static int multilingual_scent_window(void)
{
    static Fixture f;
    int ok = 1;
    if (!setup(&f, 0, 0, 0)) return 0;
    /* I34M shares F0267/F0331/F0108 scent ownership with I34E. */
    strcpy(f.state.bootAssetMd5, "f934d97e43e1ba6e5159839acbcd0611");
    f.state.world.lifecycle.status.footprintsCount = 1;
    (void)M11_GameView_AdvanceIdleTick(&f.state);
    ok &= expect(f.state.world.party.mapX == 4 &&
                 f.state.championScents.count == 2 &&
                 f.state.championScents.lastScentIndex == 2 &&
                 f.state.world.magic.scentCount == 2 &&
                 f.state.world.magic.lastScentIndex == 2,
                 "I34M transport publishes the native footprint window");
    f.state.world.gameTick = f.state.world.timeline.nowTick = 63;
    (void)M11_GameView_AdvanceIdleTick(&f.state);
    ok &= expect(f.state.world.gameTick == 64 &&
                 f.state.championScents.entries[0].strength == 79 &&
                 f.state.world.magic.lastScentIndex == 2 &&
                 f.state.world.magic.scentCount == 2,
                 "I34M F0331 retains the published footprint window");
    M11_Audio_Shutdown(&f.state.audioState);
    return ok;
}

static int normal_teleporter_hops(int returnsToSource)
{
    static Fixture f;
    DM1_V1_NeedsScentListPc34Compat before;
    uint32_t audioBefore;
    int ok=1;
    if(!setup(&f,0,0,0)) return 0;
    f.state.world.timeline.count=0;
    f.state.world.party.direction=1;
    f.squares[2]=0x20;
    f.squares[5]=f.squares[11]=0xb8;
    f.columns[0]=0; f.columns[1]=0; f.columns[2]=2; f.columns[3]=2; f.columns[4]=3;
    f.heads[0]=THING_TYPE_GROUP<<10;
    f.heads[1]=THING_TYPE_TELEPORTER<<10;
    f.heads[2]=(THING_TYPE_TELEPORTER<<10)|1;
    f.things.squareFirstThingCount=3;
    f.things.teleporterCount=f.things.thingCounts[THING_TYPE_TELEPORTER]=2;
    f.teleporter[0].next=THING_ENDOFLIST; f.teleporter[0].targetMapX=3;
    f.teleporter[1]=f.teleporter[0]; f.teleporter[1].targetMapX=returnsToSource?0:4;
    word(f.rawTeleporter,THING_ENDOFLIST);
    word(f.rawTeleporter+2,3|(2<<5)|(3<<13)|(1<<15));
    word(f.rawTeleporter+6,THING_ENDOFLIST);
    word(f.rawTeleporter+8,(returnsToSource?0:4)|(2<<5)|(3<<13)|(1<<15));
    f.state.championScents.entries[0].mapX=0;
    f.state.championScents.entries[0].mapY=2;
    f.state.championScents.entries[0].strength=20;
    before=f.state.championScents; audioBefore=f.state.audioEventCount;
    (void)M11_GameView_HandleInput(&f.state,M12_MENU_INPUT_UP);
    ok &= expect(f.state.world.gameTick==101 && f.state.world.party.mapX==(returnsToSource?0:4) &&
                 f.state.world.party.mapY==2 &&
                 f.state.lastDm1V1MovementPipelineResult.postMove.teleporterAudibleCount==2 &&
                 f.state.lastDm1V1MovementPipelineResult.postMove.teleporterAudibleHops[0].mapX==3 &&
                 f.state.lastDm1V1MovementPipelineResult.postMove.teleporterAudibleHops[0].mapY==2 &&
                 f.state.lastDm1V1MovementPipelineResult.postMove.teleporterAudibleHops[1].mapX==(returnsToSource?0:4) &&
                 f.state.audioEventCount==audioBefore+2,
                 "public step consumes each actual native TP destination as one immediate local sound");
    if(returnsToSource)
        ok &= expect(f.state.lastPartyMovementTick==90 &&
                     memcmp(&before,&f.state.championScents,sizeof(before))==0,
                     "audible hop chain returning to original pose adds no movement scent");
    else
        ok &= expect(f.state.lastPartyMovementTick==100 && f.state.championScents.count==2 &&
                     f.state.championScents.entries[0].strength==30 &&
                     f.state.championScents.entries[1].mapX==4 &&
                     f.state.championScents.entries[1].strength==0,
                     "two-hop movement records one final spatial scent, not intermediate teleporter stops");
    M11_Audio_Shutdown(&f.state.audioState);
    return ok;
}
static int map_entry_scents(int stairs)
{
    static Fixture f;
    struct DungeonMapDesc_Compat maps[2];
    struct DungeonMapTiles_Compat tiles[2];
    unsigned char lower[15];
    unsigned short columns[10];
    int ok=1;
    if(!setup(&f,0,0,0)) return 0;
    f.state.world.timeline.count=0;
    maps[0]=f.map; maps[1]=f.map; maps[1].level=1;
    tiles[0]=f.tiles; tiles[1].squareData=lower; tiles[1].squareCount=15;
    memset(lower,0,sizeof(lower));
    for(int i=0;i<5;++i) { columns[i]=f.columns[i]; columns[5+i]=2; }
    f.dungeon.maps=maps; f.dungeon.tiles=tiles; f.dungeon.header.mapCount=2;
    f.dungeon.dungeonColumnCount=10; f.dungeon.columnsCumulativeSquareFirstThingCount=columns;
    f.state.championScents.entries[0].mapIndex=1;
    f.state.championScents.entries[0].strength=20;
    if(stairs==1) {
        /* F0364 removes from old map with destination -1; GAMELOOP61
         * alone appends the new-map entry from source(-1,0). An older
         * destination-map scent at the old XY must NOT gain ten cycles. */
        f.state.world.party.direction=1;
        f.squares[5]=lower[5]=0x60;
        f.state.championScents.entries[0].mapX=0;
        f.state.championScents.entries[0].mapY=2;
    } else {
        f.state.world.party.mapY=1; f.state.world.party.direction=2;
        f.squares[1]=0x20; f.squares[2]=0xb8; lower[14]=0x20;
        f.teleporter[0].targetMapIndex=1; word(f.rawTeleporter+4,1<<8);
        f.state.championScents.entries[0].mapX=0;
        f.state.championScents.entries[0].mapY=1;
        if(stairs==2) {
            /* GAMELOOP.C:60-61 re-enters full F0267 after F0003. The
             * arrival self-target TP runs once again: MOVESENS.C:488,
             * 492-518,535 puts sound/rotation BEFORE the self-target break.
             * This synthetic boundary case is not an original-route claim. */
            lower[14]=0xb8; lower[12]=0xc4;
            f.things.teleporterCount=f.things.thingCounts[THING_TYPE_TELEPORTER]=2;
            f.things.squareFirstThingCount=3;
            f.heads[2]=(THING_TYPE_TELEPORTER<<10)|1;
            f.teleporter[0].next=THING_ENDOFLIST;
            word(f.rawTeleporter,THING_ENDOFLIST);
            f.teleporter[1]=f.teleporter[0];
            f.teleporter[1].next=THING_TYPE_SENSOR<<10;
            f.teleporter[1].rotation=1;
            word(f.rawTeleporter+6,f.teleporter[1].next);
            word(f.rawTeleporter+8,4|(2<<5)|(1<<10)|(3<<13)|(1<<15));
            word(f.rawTeleporter+10,1<<8);
            f.sensor.sensorType=DM1_SENSOR_FLOOR_PARTY;
            f.sensor.sensorData=0; f.sensor.effect=DM1_EFFECT_SET;
            word(f.rawSensor+2,DM1_SENSOR_FLOOR_PARTY);
            word(f.rawSensor+4,3<<7);
        }
    }
    (void)M11_GameView_HandleInput(&f.state,M12_MENU_INPUT_UP);
    ok &= expect(f.state.world.gameTick==101 && f.state.world.party.mapIndex==1 &&
                 f.state.world.partyMapIndex==1 && f.state.lastPartyMovementTick==100,
                 "public cross-map command completes real F0003 and native entry at T");
    if(stairs==1)
        ok &= expect(f.state.lastDm1V1MovementPipelineResult.core.stairTransitionApplied &&
                     f.state.championScents.count==2 &&
                     f.state.championScents.entries[0].strength==24 &&
                     f.state.championScents.entries[1].mapIndex==1 &&
                     f.state.championScents.entries[1].mapX==1 &&
                     f.state.championScents.entries[1].mapY==2 &&
                     f.state.championScents.entries[1].strength==0,
                     "stairs have exactly one final-map entry scent and no fabricated old-XY strength update");
    else
        ok &= expect(f.state.championScents.count==3 &&
                     f.state.championScents.entries[0].strength==24 &&
                     f.state.championScents.entries[1].mapIndex==1 &&
                     f.state.championScents.entries[2].mapIndex==1 &&
                     f.state.championScents.entries[1].mapX==4 &&
                     f.state.championScents.entries[2].mapX==4 &&
                     f.state.championScents.entries[1].mapY==2 &&
                     f.state.championScents.entries[2].mapY==2 &&
                     f.state.championScents.entries[1].strength==24 &&
                     f.state.championScents.entries[2].strength==0,
                     "cross-map TP owns its spatial scent then a second F0003 entry scent");
    if(stairs==2) {
        int buzz=0, floor=0;
        const struct PostMoveResolution_Compat* initial=
            &f.state.lastDm1V1MovementPipelineResult.postMove;
        for(int i=0;i<f.state.lastTickResult.emissionCount;++i) {
            const struct TickEmission_Compat* e=&f.state.lastTickResult.emissions[i];
            if(e->kind==EMIT_SOUND_REQUEST_IMMEDIATE && e->payload[0]==DM1_SND_BUZZ &&
               e->payload[1]==4 && e->payload[2]==2 && e->payload[3]==1) ++buzz;
        }
        for(int i=0;i<f.state.world.timeline.count;++i) {
            const struct TimelineEvent_Compat* e=&f.state.world.timeline.events[i];
            if(e->kind==TIMELINE_EVENT_SQUARE_STATE && e->aux0==DM1_EVENT_FAKEWALL &&
               e->aux1==DM1_EFFECT_SET && e->mapIndex==1 && e->mapX==4 &&
               e->mapY==0 && e->cell==0 && e->fireAtTick==103) ++floor;
        }
        ok &= expect(initial->teleporterAudibleCount==2 && initial->finalDirection==3 &&
                     initial->teleporterAudibleHops[0].mapIndex==1 &&
                     initial->teleporterAudibleHops[0].mapX==4 &&
                     initial->teleporterAudibleHops[1].mapIndex==1 &&
                     initial->teleporterAudibleHops[1].mapX==4 &&
                     f.state.world.party.direction==0 && buzz==1 && f.state.audioEventCount==3,
                     "native F0003 entry repeats arrival self-TP: two initial C00 sounds plus one entry C00, two rotations");
        ok &= expect(floor==1 && f.state.lastDm1V1MovementPipelineResult.core.enterEffects.count==0 &&
                     f.sensor.sensorType==DM1_SENSOR_FLOOR_PARTY && lower[12]==0xc4,
                     "self-TP final floor SET is deferred through real F0003 and queued exactly once at T+3");
    }
    M11_Audio_Shutdown(&f.state.audioState);
    return ok;
}

static int step_off_stairs(void)
{
    static Fixture f;
    int ok;
    if(!setup(&f,0,0,0)) return 0;
    f.state.world.timeline.count=0;
    f.state.world.party.direction=1;
    f.squares[2]=0x60; f.squares[5]=0x20;
    f.columns[0]=f.columns[1]=0; f.columns[2]=f.columns[3]=f.columns[4]=1;
    f.heads[0]=THING_TYPE_GROUP<<10; f.things.squareFirstThingCount=1;
    f.state.championScents.entries[0].mapX=0;
    f.state.championScents.entries[0].mapY=2;
    f.state.championScents.entries[0].strength=20;
    (void)M11_GameView_HandleInput(&f.state,M12_MENU_INPUT_UP);
    ok=expect(f.state.lastDm1V1MovementPipelineResult.core.sourceStairsWalkOffSkipped &&
              f.state.championScents.count==2 &&
              f.state.championScents.entries[0].strength==24 &&
              f.state.championScents.entries[1].mapX==1 &&
              f.state.championScents.entries[1].mapY==2 &&
              f.state.championScents.entries[1].strength==0,
              "stepping off stairs uses source(-1,0), never boosts the old stairs XY scent");
    M11_Audio_Shutdown(&f.state.audioState);
    return ok;
}

static int delayed_corridor_and_wall_targets(void)
{
    static Fixture f;
    struct DungeonSensor_Compat floor[2];
    struct DungeonTextString_Compat text[3];
    unsigned char rawFloor[16], rawText[12];
    unsigned char selectedBefore[4], otherCellBefore[4];
    unsigned short heads[5], textData[3];
    int corridor=0, wall=0, clearPriority=0, setPriority=0, ok=1;
    if(!setup(&f,0,0,0)) return 0;
    memset(floor,0,sizeof(floor)); memset(text,0,sizeof(text));
    memset(rawFloor,0,sizeof(rawFloor)); memset(rawText,0,sizeof(rawText));
    /* Genuine compact ownership: TP/source-floor, group, corridor text,
     * wall texts, destination floor. No arrival C02 is involved here. */
    f.squares[9]=0x30; f.squares[12]=0x10; f.squares[14]=0x30;
    f.columns[0]=0; f.columns[1]=1; f.columns[2]=2; f.columns[3]=2; f.columns[4]=3;
    heads[0]=THING_TYPE_TELEPORTER<<10; heads[1]=THING_TYPE_GROUP<<10;
    heads[2]=THING_TYPE_TEXTSTRING<<10;
    heads[3]=(2<<14)|(THING_TYPE_TEXTSTRING<<10)|1;
    heads[4]=(THING_TYPE_SENSOR<<10)|1;
    f.things.squareFirstThings=heads; f.things.squareFirstThingCount=5;
    f.things.sensors=floor; f.things.sensorCount=f.things.thingCounts[THING_TYPE_SENSOR]=2;
    f.dungeon.header.thingCounts[THING_TYPE_SENSOR]=2;
    f.things.rawThingData[THING_TYPE_SENSOR]=rawFloor;
    for(int i=0;i<2;++i) {
        floor[i].next=THING_ENDOFLIST; floor[i].sensorType=DM1_SENSOR_FLOOR_PARTY;
        floor[i].effect=i?DM1_EFFECT_SET:DM1_EFFECT_HOLD;
        floor[i].value=i?3:2; floor[i].targetMapX=i?4:3;
        floor[i].targetCell=i?2:3;
        word(rawFloor+i*8,THING_ENDOFLIST); word(rawFloor+i*8+2,DM1_SENSOR_FLOOR_PARTY);
        word(rawFloor+i*8+4,(floor[i].value<<7)|(floor[i].effect<<3));
        word(rawFloor+i*8+6,(floor[i].targetMapX<<6)|(floor[i].targetCell<<4));
    }
    f.things.textStrings=text; f.things.textStringCount=f.things.thingCounts[THING_TYPE_TEXTSTRING]=3;
    f.dungeon.header.thingCounts[THING_TYPE_TEXTSTRING]=3;
    f.things.rawThingData[THING_TYPE_TEXTSTRING]=rawText;
    f.things.textData=textData; f.things.textDataWordCount=3;
    for(int i=0;i<3;++i) {
        text[i].next=THING_ENDOFLIST; text[i].visible=i==0;
        text[i].textDataWordOffset=(unsigned short)i; textData[i]=(31u<<5)|31u;
    }
    text[1].next=(1<<14)|(THING_TYPE_TEXTSTRING<<10)|2;
    for(int i=0;i<3;++i) {
        word(rawText+i*4,text[i].next);
        word(rawText+i*4+2,(i<<3)|text[i].visible);
    }
    memcpy(selectedBefore,rawText+4,sizeof(selectedBefore));
    memcpy(otherCellBefore,rawText+8,sizeof(otherCellBefore));
    (void)M11_GameView_AdvanceIdleTick(&f.state);
    (void)DM1_V1_F0268_EventPriority_Compat(DM1_EFFECT_CLEAR,
        f.dungeon.dm1SensorF0268PriorityByEffect,&clearPriority);
    (void)DM1_V1_F0268_EventPriority_Compat(DM1_EFFECT_SET,
        f.dungeon.dm1SensorF0268PriorityByEffect,&setPriority);
    for(int i=0;i<f.state.world.timeline.count;++i) {
        const struct TimelineEvent_Compat* e=&f.state.world.timeline.events[i];
        if(e->kind!=TIMELINE_EVENT_SQUARE_STATE || e->mapIndex!=0 || e->mapY!=0) continue;
        corridor += e->aux0==DM1_EVENT_CORRIDOR && e->aux1==DM1_EFFECT_CLEAR &&
                    e->fireAtTick==102 && e->mapX==3 && e->cell==0 && e->aux4==clearPriority;
        wall += e->aux0==DM1_EVENT_WALL && e->aux1==DM1_EFFECT_SET &&
                e->fireAtTick==103 && e->mapX==4 && e->cell==2 && e->aux4==setPriority;
    }
    /* F0272:1200-1210 canonically selects C05/cell0 versus C06/packed
     * wall cell. F0245:949-954 and F0248:1178-1191 own later visibility. */
    ok &= expect(f.state.world.gameTick==101 && f.state.world.party.mapX==4 &&
                 f.state.world.party.mapY==2 && corridor==1 && wall==1 &&
                 f.state.world.timeline.count==2 && text[0].visible &&
                 !text[1].visible && !text[2].visible,
                 "public timed party transport queues exact native departure C05 and arrival C06 deadlines/cells");
    (void)M11_GameView_AdvanceIdleTick(&f.state);
    ok &= expect(f.state.world.gameTick==102 && text[0].visible && !text[1].visible,
                 "future C05/C06 effects remain unapplied during End101");
    (void)M11_GameView_AdvanceIdleTick(&f.state);
    ok &= expect(f.state.world.gameTick==103 && !text[0].visible && !(rawText[2]&1) &&
                 !text[1].visible && !text[2].visible && f.state.world.timeline.count==1,
                 "native C05 CLEAR changes real corridor text only at End102, before the wall timer");
    (void)M11_GameView_AdvanceIdleTick(&f.state);
    ok &= expect(f.state.world.gameTick==104 && !text[0].visible &&
                 text[1].visible && !text[2].visible && f.state.world.timeline.count==0 &&
                 rawText[4]==selectedBefore[0] && rawText[5]==selectedBefore[1] &&
                 rawText[6]==(unsigned char)(selectedBefore[2]|1u) && rawText[7]==selectedBefore[3] &&
                 memcmp(rawText+8,otherCellBefore,sizeof(otherCellBefore))==0,
                 "native C06 SET reaches its matching wall cell at End103 and leaves other-cell text unchanged");
    M11_Audio_Shutdown(&f.state.audioState);
    return ok;
}

/* F0310: actual equipped C194 boots reduce movement delay by one.
 * The public movement route must resolve the native armour owner. */
static int speed_boots_step(void)
{
    static Fixture f;
    struct DungeonArmour_Compat armour;
    unsigned char raw[4];
    int ok;
    if (!setup(&f,0,0,0)) return 0;
    f.state.world.timeline.count=0;
    f.state.world.party.direction=1;
    f.squares[5]=0x20;
    memset(&armour,0,sizeof(armour));
    armour.next=THING_ENDOFLIST;
    /* ObjectInfo first armour is 69. Its subtype 56 maps to icon 194. */
    armour.type=56;
    word(raw,THING_ENDOFLIST); word(raw+2,56);
    f.things.armours=&armour; f.things.armourCount=1;
    f.things.thingCounts[THING_TYPE_ARMOUR]=1;
    f.things.rawThingData[THING_TYPE_ARMOUR]=raw;
    f.state.world.party.champions[0].inventory[CHAMPION_SLOT_FEET]=THING_TYPE_ARMOUR<<10;
    f.state.world.party.champions[0].load=0;
    f.state.world.party.champions[0].maxLoad=100;
    ok=expect(dm1_v1_dungeon_get_object_icon_index_pc34(&f.things,THING_TYPE_ARMOUR<<10,1)==194,
              "native equipped speed boots resolve to C194");
    (void)M11_GameView_HandleInput(&f.state,M12_MENU_INPUT_UP);
    ok &= expect(f.state.world.party.mapX==1 && f.state.world.party.mapY==2 &&
                 f.state.lastDm1V1MovementPipelineResult.core.timing.disabledMovementTicks==1,
                 "public F0310 step applies equipped speed boots");
    M11_Audio_Shutdown(&f.state.audioState);
    return ok;
}

/* F0309/F0310 derive capacity from live champion stats before each step.
 * Non-IIGS DM1 must also refresh after stamina or wound changes. */
static int current_load_capacity_step(void)
{
    static Fixture f;
    if (!setup(&f,0,0,0)) return 0;
    f.state.world.timeline.count=0;
    f.state.world.party.direction=1;
    f.squares[5]=0x20;
    struct ChampionState_Compat *champ=&f.state.world.party.champions[0];
    champ->attributes[CHAMPION_ATTR_STRENGTH]=30;
    champ->stamina.current=champ->stamina.maximum=100;
    champ->maxLoad=0; /* stale cache after a stat change */
    (void)M11_GameView_HandleInput(&f.state,M12_MENU_INPUT_UP);
    int ok=expect(f.state.world.party.mapX==1 && f.state.world.party.mapY==2 &&
                  champ->maxLoad==340 &&
                  f.state.lastDm1V1MovementPipelineResult.core.timing.disabledMovementTicks==2,
                  "public DM1 step refreshes source capacity before F0310");
    M11_Audio_Shutdown(&f.state.audioState);
    return ok;
}

int main(void)
{
    return current_load_capacity_step() && speed_boots_step() && transport(1,1) && transport(0,0) && full_ring_and_rotation() &&
           normal_step_turn_and_decay() && multilingual_scent_window() && normal_teleporter_hops(0) &&
           normal_teleporter_hops(1) && map_entry_scents(1) &&
           map_entry_scents(0) && map_entry_scents(2) && step_off_stairs() &&
           delayed_corridor_and_wall_targets() ? 0 : 1;
}
