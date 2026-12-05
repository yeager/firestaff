/* Source-shaped synthetic F0213/F0220 C15/C25 owner regression.
 * No original-media claim. PROJEXPL.C F0220:876-877 retires its exact C15.
 * Run separately with append / stagger; no seed searching or cached C25. */
#include "memory_tick_orchestrator_pc34_compat.h"
#include "dm1_v1_c25_owner_receipt_pc34_compat.h"
#include <stdio.h>
#include <string.h>
#define CHECK(x) do { if (!(x)) { fprintf(stderr,"FAIL %d: %s\n",__LINE__,#x); return 1; } } while(0)
static struct {
    struct GameWorld_Compat world;
    struct DungeonDatState_Compat dungeon;
    struct DungeonMapDesc_Compat map;
    struct DungeonMapTiles_Compat tile;
    struct DungeonThings_Compat things;
    struct DungeonExplosion_Compat c15[2];
    struct DungeonWeapon_Compat rocks[2];
    unsigned char rawC15[8], rawRock[8], square[1];
    unsigned short sft[1], columns[1];
} f;
static void word(unsigned char* p,unsigned short v) { p[0]=(unsigned char)v;p[1]=(unsigned char)(v>>8); }
static unsigned short next(unsigned short t) { return F0512_DUNGEON_GetThingNext_Compat(&f.things,t); }
static int owners(unsigned short expected) {
    unsigned short t=F0511_DUNGEON_GetSquareFirstThing_Compat(&f.dungeon,&f.things,0,0,0);
    int n=0,safety=0;
    while(t!=THING_NONE && t!=THING_ENDOFLIST && safety++<8) { if(t==expected) ++n;t=next(t); }
    return safety<8?n:-1;
}
static int centeredInput;
static int inputCell=2, persistentInput;
static int create(unsigned int tick) {
    struct ExplosionCreateInput_Compat in;
    memset(&in,0,sizeof(in));
    f.world.gameTick=tick;
    in.explosionType=persistentInput?C007_EXPLOSION_POISON_CLOUD:C003_EXPLOSION_HARM_NON_MATERIAL;in.attack=18;
    in.mapIndex=0;in.mapX=0;in.mapY=0;in.cell=centeredInput?0:inputCell;in.centered=centeredInput;in.currentTick=(int)tick;
    return F0887_ORCH_CreateSourceExplosion_Compat(&f.world,&in,centeredInput?0:inputCell);
}
int main(int argc,char** argv) {
    const char* mode=argc==2?argv[1]:"append";
    const int stagger=!strcmp(mode,"stagger");
    const int negative=!strncmp(mode,"bad-",4);
    const int roundtrip=!strcmp(mode,"roundtrip");
    const int centered=!strcmp(mode,"centered");
    const int cell=!strncmp(mode,"cell",4)?mode[4]-'0':centered?0:2;
    const int persistent=!strcmp(mode,"persistent");
    const int offset=!strcmp(mode,"offset");
    const int legacyClean=!strcmp(mode,"legacy-clean");
    const int legacyAppend=!strcmp(mode,"legacy-append");
    const unsigned short first=((unsigned)cell<<14)|(THING_TYPE_EXPLOSION<<10);
    const unsigned short second=first|1u;
    const unsigned short rock0=THING_TYPE_WEAPON<<10, rock1=rock0|1u;
    struct TickResult_Compat result;
    int slot0=-1,slot1=-1;
    memset(&f,0,sizeof(f));
    CHECK(F0881_WORLD_InitDefault_Compat(&f.world,1));
    f.world.party.mapIndex=-1; /* No party on this source-only fixture square. */
    f.map.width=f.map.height=1;
    f.square[0]=(DUNGEON_ELEMENT_CORRIDOR<<5)|DUNGEON_SQUARE_MASK_THING_LIST;
    f.tile.squareData=f.square;f.tile.squareCount=1;
    f.dungeon.loaded=f.dungeon.tilesLoaded=1;f.dungeon.header.mapCount=1;
    f.dungeon.header.squareFirstThingCount=1;f.dungeon.maps=&f.map;f.dungeon.tiles=&f.tile;
    f.dungeon.dungeonColumnCount=1;f.dungeon.columnsCumulativeSquareFirstThingCount=f.columns;
    f.things.loaded=1;f.things.squareFirstThings=f.sft;f.things.squareFirstThingCount=1;f.sft[0]=rock0;
    f.things.weapons=f.rocks;f.things.weaponCount=2;f.things.thingCounts[THING_TYPE_WEAPON]=2;
    f.things.rawThingData[THING_TYPE_WEAPON]=f.rawRock;
    for(int i=0;i<2;++i) { f.rocks[i].next=THING_ENDOFLIST;f.rocks[i].type=30;word(f.rawRock+4*i,THING_ENDOFLIST);word(f.rawRock+4*i+2,30); }
    f.things.explosions=f.c15;f.things.explosionCount=2;f.things.thingCounts[THING_TYPE_EXPLOSION]=2;
    f.things.rawThingData[THING_TYPE_EXPLOSION]=f.rawC15;
    memset(f.rawC15,0xff,sizeof(f.rawC15));
    f.world.dungeon=&f.dungeon;f.world.things=&f.things;
    centeredInput=centered;inputCell=cell;persistentInput=persistent;
    if(offset) {
        struct ExplosionCreateInput_Compat dummy;
        struct TimelineEvent_Compat ignored;
        int dummySlot=-1;
        memset(&dummy,0,sizeof(dummy));dummy.explosionType=C003_EXPLOSION_HARM_NON_MATERIAL;
        dummy.attack=3;dummy.mapIndex=9;dummy.cell=0;dummy.currentTick=100;
        CHECK(F0821_EXPLOSION_Create_Compat(&dummy,&f.world.explosions,&dummySlot,&ignored));
        CHECK(dummySlot==0);
    }
    CHECK(create(100));CHECK(owners(first)==1);CHECK(next(first)==THING_ENDOFLIST);
    for(int i=0;i<EXPLOSION_LIST_CAPACITY;++i) if(f.world.explosions.entries[i].reserved0) slot0=i;
    CHECK(slot0>=0);CHECK(f.world.timeline.count==1);
    if(offset) CHECK(slot0==1 && THING_GET_INDEX(first)==0);
    CHECK(f.world.timeline.events[0].fireAtTick==101);
    if (negative || roundtrip || centered) {
        struct ExplosionInstance_Compat restored;
        struct TimelineEvent_Compat requeued;
        unsigned char bytes[EXPLOSION_INSTANCE_SERIALIZED_SIZE];
        unsigned short unpacked;
        unsigned char priority;
        int receipt=f.world.explosions.entries[slot0].sourceC25Priority;
        CHECK(dm1_v1_c25_owner_receipt_unpack_pc34(receipt,&unpacked,&priority));
        CHECK(unpacked==first && priority==0);
        CHECK(f.world.explosions.entries[slot0].cell==(centered?0:2));
        CHECK(f.world.explosions.entries[slot0].centered==centered);
        CHECK(F0828_EXPLOSION_InstanceSerialize_Compat(&f.world.explosions.entries[slot0],bytes,sizeof(bytes))==sizeof(bytes));
        CHECK(F0828_EXPLOSION_InstanceDeserialize_Compat(&restored,bytes,sizeof(bytes))==sizeof(bytes));
        CHECK(restored.sourceC25Priority==receipt);
        CHECK(restored.sourceC15Fingerprint==f.world.explosions.entries[slot0].sourceC15Fingerprint);
        CHECK(F0826_EXPLOSION_ScheduleNextAdvance_Compat(&restored,100,1,&requeued));
        CHECK(requeued.aux4==receipt && requeued.aux3==f.world.timeline.events[0].aux3);
        if(negative) {
            struct TimelineEvent_Compat unrelated;
            struct ExplosionInstance_Compat before;
            unsigned char rawBefore[8];
            unsigned int rng=f.world.masterRng.seed;
            memset(&unrelated,0,sizeof(unrelated));
            unrelated.kind=TIMELINE_EVENT_PLAY_SOUND;unrelated.fireAtTick=900;unrelated.aux0=5;
            CHECK(F0721_TIMELINE_Schedule_Compat(&f.world.timeline,&unrelated));
            {
                struct ExplosionInstance_Compat malformed=restored;
                struct TimelineEvent_Compat untouched, output;
                memset(&untouched,0xa5,sizeof(untouched));output=untouched;
                malformed.sourceC25Priority|=0x02000000;
                CHECK(!F0826_EXPLOSION_ScheduleNextAdvance_Compat(&malformed,100,1,&output));
                CHECK(!memcmp(&output,&untouched,sizeof(output)));
            }
            if(!strcmp(mode,"bad-reserved")) {
                f.world.timeline.events[0].aux4|=0x02000000;
                f.world.explosions.entries[slot0].sourceC25Priority|=0x02000000;
            } else if(!strcmp(mode,"bad-thing")) {
                CHECK(dm1_v1_c25_owner_receipt_pack_pc34(second,0,&f.world.timeline.events[0].aux4));
                f.world.explosions.entries[slot0].sourceC25Priority=f.world.timeline.events[0].aux4;
            } else if(!strcmp(mode,"bad-cell")) f.world.timeline.events[0].cell=1;
            else if(!strcmp(mode,"bad-fingerprint")) f.world.timeline.events[0].aux3^=1;
            else if(!strcmp(mode,"bad-payload")) f.c15[0].attack^=1;
            else if(!strcmp(mode,"bad-freed")) {
                f.c15[0].next=THING_NONE;word(f.rawC15,THING_NONE);
            } else if(!strcmp(mode,"bad-tail")) {
                CHECK(F0514_DUNGEON_LinkThingToList_Compat(&f.dungeon,&f.things,rock1,0,0,0,0));
                f.rocks[1].next=THING_NONE;word(f.rawRock+4,THING_NONE);
            }
            else CHECK(0);
            before=f.world.explosions.entries[slot0];memcpy(rawBefore,f.rawC15,sizeof(rawBefore));
            memset(&result,0,sizeof(result));f.world.gameTick=101;
            CHECK(F0887_ORCH_DispatchTimelineEvents_Compat(&f.world,&result));
            CHECK(f.world.masterRng.seed==rng);
            CHECK(!memcmp(&before,&f.world.explosions.entries[slot0],sizeof(before)));
            CHECK(!memcmp(rawBefore,f.rawC15,sizeof(rawBefore)));
            CHECK(owners(first)==1 && owners(second)==0);
            CHECK(f.world.timeline.count==1);
            CHECK(!memcmp(&unrelated,&f.world.timeline.events[0],sizeof(unrelated)));
            puts("PASS malformed C25 consumes only its rejected timer");return 0;
        }
        f.world.explosions.entries[slot0]=restored;
        f.world.timeline.events[0]=requeued;
    }
    if(legacyClean || legacyAppend) {
        f.world.timeline.events[0].aux4=0;
        f.world.explosions.entries[slot0].sourceC25Priority=0;
    }
    if(stagger) {
        CHECK(create(101));CHECK(owners(second)==1);CHECK(next(first)==second);
        for(int i=0;i<EXPLOSION_LIST_CAPACITY;++i) if(i!=slot0 && f.world.explosions.entries[i].reserved0) slot1=i;
        CHECK(slot1>=0);CHECK(f.world.timeline.count==2);
    } else if(!legacyClean) {
        CHECK(F0514_DUNGEON_LinkThingToList_Compat(&f.dungeon,&f.things,rock1,0,0,0,0));
        CHECK(next(first)==rock1);CHECK(owners(rock1)==1);
    }
    unsigned int beforeDispatchRng=f.world.masterRng.seed;
    memset(&result,0,sizeof(result));f.world.gameTick=101;
    CHECK(F0887_ORCH_DispatchTimelineEvents_Compat(&f.world,&result));
    fprintf(stderr,"C25 %s T101 firstNext=%04x secondNext=%04x physical=%d/%d runtime=%d/%d\n",
        stagger?"stagger":"append",next(first),next(second),owners(first),owners(second),
        f.world.explosions.entries[slot0].reserved0,slot1>=0?f.world.explosions.entries[slot1].reserved0:-1);
    if(legacyAppend) {
        CHECK(owners(first)==1 && owners(rock1)==1);
        CHECK(f.world.explosions.entries[slot0].reserved0);
        CHECK(f.world.timeline.count==0);
        CHECK(f.world.masterRng.seed==beforeDispatchRng);
        puts("PASS legacy unflagged receipt retains strict full-layout rejection");return 0;
    }
    if(persistent) {
        int receipt=f.world.explosions.entries[slot0].sourceC25Priority;
        for(int tick=101;tick<=106;++tick) {
            if(tick>101) { memset(&result,0,sizeof(result));f.world.gameTick=(unsigned)tick;
                CHECK(F0887_ORCH_DispatchTimelineEvents_Compat(&f.world,&result)); }
            if(tick<106) {
                CHECK(owners(first)==1 && owners(rock1)==1);
                CHECK(f.c15[0].attack==18-3*(tick-100));
                CHECK(f.world.explosions.entries[slot0].attack==f.c15[0].attack);
                CHECK(f.world.timeline.count==1);
                CHECK(f.world.timeline.events[0].fireAtTick==(unsigned)(tick+1));
                CHECK(f.world.timeline.events[0].aux4==receipt);
                CHECK(f.world.timeline.events[0].aux2==f.c15[0].attack);
            }
        }
    }
    CHECK(next(first)==THING_NONE);CHECK(owners(first)==0);
    CHECK(!f.world.explosions.entries[slot0].reserved0);CHECK(owners(rock0)==1);
    if(stagger) {
        CHECK(next(second)==THING_ENDOFLIST);CHECK(owners(second)==1);
        CHECK(f.world.explosions.entries[slot1].reserved0);
        memset(&result,0,sizeof(result));f.world.gameTick=102;
        CHECK(F0887_ORCH_DispatchTimelineEvents_Compat(&f.world,&result));
        CHECK(next(second)==THING_NONE);CHECK(owners(second)==0);
        CHECK(!f.world.explosions.entries[slot1].reserved0);
    } else if(!legacyClean) CHECK(owners(rock1)==1);
    puts("PASS source-shaped C25 exact owner (synthetic)");return 0;
}
