/* Source-shaped off-party F0209/F0267 transaction:65 real audible hops must
 * not overflow a64-emission observation buffer or leak from a private World. */
#include "memory_tick_orchestrator_pc34_compat.h"
#include "dm1_v1_offparty_edition_policy.h"
#include "dm1_v1_creature_ai_behavior_pc34_compat.h"
#include "dm1_v1_sound_pc34_compat.h"
#include "dm1_g0380_bounded_reader.h"
#include <stdio.h>
#include <string.h>
#define CHECK(x) do { if(!(x)){fprintf(stderr,"FAIL %d %s\n",__LINE__,#x);return 1;} } while(0)
static struct GameWorld_Compat world;
static struct DungeonDatState_Compat dungeon;
static struct DungeonThings_Compat things;
static struct DungeonMapDesc_Compat maps[2];
static struct DungeonMapTiles_Compat tiles[2];
static struct DungeonGroup_Compat group;
static struct DungeonTeleporter_Compat teleporters[65];
static unsigned char squares0[9],squares1[128],rawGroup[16],rawTp[65*6];
static unsigned short heads[128],columns[35];
static int requests,bad;
static void word(unsigned char* p,unsigned v){p[0]=(unsigned char)v;p[1]=(unsigned char)(v>>8);}
static int request(void* user,struct GameWorld_Compat* actual,const DM1SourceSoundRequest_Compat* sound)
{
    if(user!=&world||actual!=&world||sound->gameTick!=100||sound->mode!=1||
       sound->sourceMapIndex!=1||sound->partyMapIndex!=0||sound->partyX!=2||sound->partyY!=2||
       F0511_DUNGEON_GetSquareFirstThing_Compat(&dungeon,&things,1,0,3)!=(THING_TYPE_GROUP<<10)) {
        bad=1;return 0;
    }
    if(requests<64) {
        if(sound->soundIndex!=DM1_SND_BUZZ||sound->sourceX!=requests%32||sound->sourceY!=1+requests/32)bad=1;
    } else if(requests==64) {
        if(sound->soundIndex!=DM1_SND_BUZZ||sound->sourceX!=0||sound->sourceY!=3)bad=1;
    } else if(requests==65) {
        if(sound->soundIndex!=DM1_SND_MOVE_MUMMY_TROLIN||sound->sourceX!=0||sound->sourceY!=3)bad=1;
    } else bad=1;
    requests++;return !bad;
}
int main(void)
{
    struct TimelineEvent_Compat event;
    struct TickResult_Compat result;
    DM1RuntimeContext_Compat context;
    DM1SourceSoundRuntime_Compat audio={&world,request,NULL};
    CHECK(F0881_WORLD_InitDefault_Compat(&world,0xF0206));
    dungeon.loaded=dungeon.tilesLoaded=things.loaded=1;
    dungeon.maps=maps;dungeon.tiles=tiles;dungeon.header.mapCount=2;
    dungeon.columnsCumulativeSquareFirstThingCount=columns;dungeon.dungeonColumnCount=35;
    dungeon.header.squareFirstThingCount=things.squareFirstThingCount=128;
    things.squareFirstThings=heads;
    for(int i=0;i<128;i++)heads[i]=THING_NONE;
    maps[0].width=maps[0].height=3;maps[1].width=32;maps[1].height=4;
    for(int m=0;m<2;m++){maps[m].creatureTypeCount=1;maps[m].allowedCreatureTypes[0]=DM1_CREATURE_TYPE_TROLIN;}
    tiles[0].squareData=squares0;tiles[0].squareCount=9;
    tiles[1].squareData=squares1;tiles[1].squareCount=128;
    memset(squares0,DUNGEON_ELEMENT_CORRIDOR<<5,sizeof(squares0));
    memset(squares1,DUNGEON_ELEMENT_CORRIDOR<<5,sizeof(squares1));
    things.groups=&group;things.groupCount=things.thingCounts[THING_TYPE_GROUP]=dungeon.header.thingCounts[THING_TYPE_GROUP]=1;
    things.rawThingData[THING_TYPE_GROUP]=rawGroup;
    group.next=group.slot=THING_ENDOFLIST;group.creatureType=DM1_CREATURE_TYPE_TROLIN;
    group.cells=0xff;group.health[0]=100;group.behavior=DM1_BEHAVIOR_WANDER;
    word(rawGroup,group.next);word(rawGroup+2,group.slot);rawGroup[4]=group.creatureType;rawGroup[5]=group.cells;word(rawGroup+6,100);word(rawGroup+14,group.behavior);
    things.teleporters=teleporters;things.teleporterCount=things.thingCounts[THING_TYPE_TELEPORTER]=dungeon.header.thingCounts[THING_TYPE_TELEPORTER]=65;
    things.rawThingData[THING_TYPE_TELEPORTER]=rawTp;
    CHECK(F0514_DUNGEON_LinkThingToList_Compat(&dungeon,&things,THING_TYPE_GROUP<<10,THING_ENDOFLIST,1,1,0));
    for(int i=0;i<65;i++){
        int x=i?(i-1)%32:0,y=i?1+(i-1)/32:0;
        struct DungeonTeleporter_Compat* tp=&teleporters[i];
        tp->next=THING_ENDOFLIST;tp->scope=3;tp->audible=1;
        tp->targetMapIndex=1;tp->targetMapX=i%32;tp->targetMapY=1+i/32;
        word(rawTp+6*i,tp->next);word(rawTp+6*i+2,tp->targetMapX|(tp->targetMapY<<5)|(3<<13)|(1<<15));word(rawTp+6*i+4,1<<8);
        squares1[x*4+y]=(DUNGEON_ELEMENT_TELEPORTER<<5)|8;
        CHECK(F0514_DUNGEON_LinkThingToList_Compat(&dungeon,&things,(THING_TYPE_TELEPORTER<<10)|i,THING_ENDOFLIST,1,x,y));
    }
    CHECK(F0511_DUNGEON_GetSquareFirstThing_Compat(&dungeon,&things,1,1,0)==(THING_TYPE_GROUP<<10));
    world.dungeon=&dungeon;world.things=&things;world.ownsDungeon=0;
    world.gameTick=world.timeline.nowTick=100;world.partyMapIndex=world.party.mapIndex=0;
    world.party.mapX=world.party.mapY=2;world.newPartyMapIndex=-1;
    /* The synthetic program session's stale G0380 deliberately names its
     * actual C04 owner, with the PC encoded-Thing/LE byte-address contract. */
    world.pc34F0209CurrentGroupThing=THING_TYPE_GROUP<<10;
    dungeon.dm1G0380AddressMode=DM1_G0380_ENCODED_TYPE_INDEX;
    dungeon.dm1G0380NativeEndian=DM1_G0380_NATIVE_LE;
    CHECK(dm1_v1_offparty_policy_bind_admitted_graphics(1,"fa6b1aa29e191418713bf2cda93d962e",&dungeon.dm1OffPartyEditionPolicyBound,&dungeon.dm1OffPartyEditionPolicy));
    memset(&event,0,sizeof(event));event.kind=TIMELINE_EVENT_CREATURE_REACTION;event.fireAtTick=100;
    event.mapIndex=1;event.mapX=1;event.aux0=0;event.aux1=group.creatureType;event.aux2=37;
    event.aux4=0x100|TIMELINE_AUX4_SOURCE_PRIORITY_VALID|242;
    CHECK(F0721_TIMELINE_Schedule_Compat(&world.timeline,&event));
    memset(&context,0,sizeof(context));context.sourceSoundRuntime=&audio;memset(&result,0,sizeof(result));
    CHECK(F0887_ORCH_DispatchTimelineEventsWithContext_Compat(&world,&result,&context)==1);
    fprintf(stderr,"observed long chain requests%d bad%d rng%08x destination%04x source%04x queue%d\n",requests,bad,(unsigned)world.masterRng.seed,F0511_DUNGEON_GetSquareFirstThing_Compat(&dungeon,&things,1,0,3),F0511_DUNGEON_GetSquareFirstThing_Compat(&dungeon,&things,1,1,0),world.timeline.count);
    CHECK(!bad&&requests==66);
    CHECK(F0511_DUNGEON_GetSquareFirstThing_Compat(&dungeon,&things,1,0,3)==(THING_TYPE_GROUP<<10));
    int moved=0;for(int i=0;i<result.emissionCount;i++)if(result.emissions[i].kind==EMIT_CREATURE_MOVED){moved++;CHECK(result.emissions[i].reserved&DM1_MOVE_EMISSION_SOUND_OWNED);}
    CHECK(moved==1&&world.timeline.count==1&&world.creatureAICount==0);
    puts("PASS65 audible off-party teleporters plus movement:66 ordered live-owner callbacks after commit");return 0;
}
