/* Real source C15/C25 production after 70 real compact-list items.
 * Synthetic loaded state, not an original-media or whole-ending proof. */
#include "memory_tick_orchestrator_pc34_compat.h"
#include "dm1_v1_c15_layout_pc34_compat.h"
#include <stdio.h>
#include <string.h>
#define CHECK(x) do { if(!(x)) { fprintf(stderr,"FAIL line%d: %s\n",__LINE__,#x);return 1; } } while(0)
enum { ITEMS=70 };
static struct {
    struct GameWorld_Compat world;
    struct DungeonDatState_Compat dungeon;
    struct DungeonThings_Compat things;
    struct DungeonMapDesc_Compat map;
    struct DungeonMapTiles_Compat tile;
    struct DungeonJunk_Compat junk[ITEMS];
    struct DungeonExplosion_Compat c15[2];
    unsigned char squares[9],rawJunk[ITEMS*4],rawC15[8];
    unsigned short heads[9],columns[3];
} f;
static void word(unsigned char *p,unsigned n)
{ p[0]=(unsigned char)n;p[1]=(unsigned char)(n>>8); }
int main(void)
{
    struct ExplosionCreateInput_Compat input;
    DM1_C15C25PublicationReceiptPc34 receipt;
    struct TimelineQueue_Compat queue;
    struct RngState_Compat rng;
    CHECK(F0881_WORLD_InitDefault_Compat(&f.world,1));
    f.world.party.mapIndex=f.world.partyMapIndex=-1;f.world.gameTick=100;
    f.world.dungeon=&f.dungeon;f.world.things=&f.things;
    f.dungeon.loaded=f.dungeon.tilesLoaded=f.things.loaded=1;
    f.dungeon.header.mapCount=1;f.map.width=f.map.height=3;
    f.dungeon.maps=&f.map;f.dungeon.tiles=&f.tile;
    f.tile.squareData=f.squares;f.tile.squareCount=9;
    memset(f.squares,DUNGEON_ELEMENT_CORRIDOR<<5,sizeof(f.squares));
    f.dungeon.dungeonColumnCount=3;
    f.dungeon.columnsCumulativeSquareFirstThingCount=f.columns;
    f.dungeon.header.squareFirstThingCount=f.things.squareFirstThingCount=9;
    f.things.squareFirstThings=f.heads;
    for(int i=0;i<9;i++)f.heads[i]=THING_NONE;
    f.things.junks=f.junk;
    f.things.junkCount=f.things.thingCounts[THING_TYPE_JUNK]=ITEMS;
    f.dungeon.header.thingCounts[THING_TYPE_JUNK]=ITEMS;
    f.things.rawThingData[THING_TYPE_JUNK]=f.rawJunk;
    f.things.explosions=f.c15;
    f.things.explosionCount=f.things.thingCounts[THING_TYPE_EXPLOSION]=2;
    f.dungeon.header.thingCounts[THING_TYPE_EXPLOSION]=2;
    f.things.rawThingData[THING_TYPE_EXPLOSION]=f.rawC15;
    memset(f.rawC15,0xff,sizeof(f.rawC15));
    f.c15[0].next=f.c15[1].next=THING_NONE;
    for(int i=0;i<ITEMS;i++){
        f.junk[i].next=THING_ENDOFLIST;word(f.rawJunk+4*i,THING_ENDOFLIST);
        CHECK(F0514_DUNGEON_LinkThingToList_Compat(&f.dungeon,&f.things,
            (unsigned short)((THING_TYPE_JUNK<<10)|i),THING_ENDOFLIST,0,1,1));
    }
    memset(&input,0,sizeof(input));
    input.explosionType=C040_EXPLOSION_SMOKE;input.attack=40;
    input.mapIndex=0;input.mapX=input.mapY=1;
    input.centered=1;input.currentTick=100;
    rng=f.world.masterRng;
    /* The baseline fails here: receipt lookup stops before item70/C15. */
    CHECK(F0887_ORCH_CreateSourceExplosion_Compat(&f.world,&input,0));
    CHECK(f.world.timeline.count==1&&f.world.explosions.count==1);
    CHECK(f.world.timeline.events[0].kind==TIMELINE_EVENT_EXPLOSION_ADVANCE);
    CHECK(f.world.timeline.events[0].fireAtTick==101);
    CHECK(f.world.timeline.events[0].mapIndex==0&&f.world.timeline.events[0].mapX==1&&f.world.timeline.events[0].mapY==1);
    CHECK(f.c15[0].type==C040_EXPLOSION_SMOKE&&f.c15[0].centered==1&&f.c15[0].attack==40);
    CHECK(f.c15[0].next==THING_ENDOFLIST&&f.c15[1].next==THING_NONE);
    unsigned short cursor=F0511_DUNGEON_GetSquareFirstThing_Compat(&f.dungeon,&f.things,0,1,1);
    for(int i=0;i<ITEMS;i++){
        CHECK(cursor==(unsigned short)((THING_TYPE_JUNK<<10)|i));
        cursor=F0512_DUNGEON_GetThingNext_Compat(&f.things,cursor);
    }
    CHECK(cursor==(THING_TYPE_EXPLOSION<<10));
    CHECK(F0512_DUNGEON_GetThingNext_Compat(&f.things,cursor)==THING_ENDOFLIST);
    CHECK(f.world.explosions.entries[0].reserved0&&f.world.explosions.entries[0].explosionType==C040_EXPLOSION_SMOKE);
    CHECK(f.world.explosions.entries[0].sourceC15Fingerprint==dm1_v1_c15_layout_fingerprint_pc34(f.rawC15,4));
    memset(&receipt,0,sizeof(receipt));receipt.active=1;receipt.slot=cursor;
    receipt.mapTime=101;receipt.mapX=receipt.mapY=1;
    receipt.c15Fingerprint=f.world.explosions.entries[0].sourceC15Fingerprint;
    CHECK(dm1_v1_c15_c25_receipt_is_live_pc34(&receipt,&f.dungeon,&f.things));
    /* Malformed imported chain: even a matching receipt must not make a
     * cycle or a dangling NONE terminator a valid physical owner. */
    queue=f.world.timeline;
    word(f.rawC15,cursor);f.c15[0].next=cursor;
    receipt.c15Fingerprint=dm1_v1_c15_layout_fingerprint_pc34(f.rawC15,4);
    CHECK(!dm1_v1_c15_c25_receipt_is_live_pc34(&receipt,&f.dungeon,&f.things));
    word(f.rawC15,THING_NONE);f.c15[0].next=THING_NONE;
    receipt.c15Fingerprint=dm1_v1_c15_layout_fingerprint_pc34(f.rawC15,4);
    CHECK(!dm1_v1_c15_c25_receipt_is_live_pc34(&receipt,&f.dungeon,&f.things));
    CHECK(!memcmp(&queue,&f.world.timeline,sizeof(queue)));
    CHECK(!memcmp(&rng,&f.world.masterRng,sizeof(rng))&&f.world.gameTick==100);
    puts("PASS source C15 publication after 70 items and invalid-chain rejection");
    return 0;
}
