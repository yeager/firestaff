/* Source-shaped synthetic C25 -> F0232(TRUE,0), not original media.
 * PROJEXPL.C F0220:824-831; F0232:1575-1592. */
#include "memory_tick_orchestrator_pc34_compat.h"
#include <stdio.h>
#include <string.h>
#define CHECK(x) do { if(!(x)) { fprintf(stderr,"FAIL %d: %s\n",__LINE__,#x);return 1; } } while(0)
static struct {
    struct GameWorld_Compat world;
    struct DungeonDatState_Compat dungeon;
    struct DungeonThings_Compat things;
    struct DungeonMapDesc_Compat maps[2];
    struct DungeonMapTiles_Compat tiles[2];
    struct DungeonDoor_Compat door;
    struct DungeonExplosion_Compat c15;
    unsigned char squares[2],rawDoor[4],rawC15[4];
    unsigned short sft[1],columns[2];
} f;
static void word(unsigned char* p,unsigned short v){p[0]=(unsigned char)v;p[1]=(unsigned char)(v>>8);}
static int aoe(struct RngState_Compat* rng,int attack,int lightning) {
    int a=(attack>>1)+1;a+=F0732_COMBAT_RngRandom_Compat(rng,a)+1;
    return lightning?a>>1:a;
}
int main(int argc,char** argv)
{
    const char* mode=argc>1?argv[1]:"nondestructible";
    int legacy=!strcmp(mode,"legacy"), lightning=!strncmp(mode,"lightning",9);
    int magic=strcmp(mode,"nondestructible")&&strcmp(mode,"melee-only")&& !legacy;
    int melee=!strcmp(mode,"melee-only");
    int state=!strcmp(mode,"open")?0:!strcmp(mode,"partial")?2:!strcmp(mode,"destroyed")?5:4;
    int doorSet=!strcmp(mode,"event-defense")?2:!strcmp(mode,"lightning")?0:1;
    int power=!strcmp(mode,"below")?1:!strcmp(mode,"boundary")?68:!strcmp(mode,"under-boundary")?44:!strcmp(mode,"lightning-wood")?120:255;
    struct ExplosionCreateInput_Compat input;
    struct TimelineEvent_Compat first;
    struct TickResult_Compat result;
    struct RngState_Compat oracle;
    int slot=-1,expectedState=state,c02=0,attack;
    memset(&f,0,sizeof(f));memset(&input,0,sizeof(input));
    f.maps[0].width=f.maps[0].height=f.maps[1].width=f.maps[1].height=1;
    f.maps[0].doorSet0=doorSet;f.maps[1].doorSet0=!strcmp(mode,"event-defense")?1:3;
    f.squares[0]=(DUNGEON_ELEMENT_DOOR<<5)|DUNGEON_SQUARE_MASK_THING_LIST|state;
    f.squares[1]=DUNGEON_ELEMENT_CORRIDOR<<5;
    for(int i=0;i<2;++i){f.tiles[i].squareData=&f.squares[i];f.tiles[i].squareCount=1;}
    f.columns[0]=0;f.columns[1]=1;f.sft[0]=0;
    f.dungeon.loaded=f.dungeon.tilesLoaded=1;f.dungeon.header.mapCount=2;
    f.dungeon.header.squareFirstThingCount=1;f.dungeon.header.thingCounts[THING_TYPE_DOOR]=1;
    f.dungeon.header.thingCounts[THING_TYPE_EXPLOSION]=1;
    f.dungeon.maps=f.maps;f.dungeon.tiles=f.tiles;
    f.dungeon.dungeonColumnCount=2;f.dungeon.columnsCumulativeSquareFirstThingCount=f.columns;
    f.things.loaded=1;f.things.squareFirstThings=f.sft;f.things.squareFirstThingCount=1;
    f.things.doors=&f.door;f.things.doorCount=f.things.thingCounts[THING_TYPE_DOOR]=1;
    f.things.rawThingData[THING_TYPE_DOOR]=f.rawDoor;
    f.door.next=THING_ENDOFLIST;f.door.vertical=f.door.button=1;
    f.door.magicDestructible=magic;f.door.meleeDestructible=melee;
    word(f.rawDoor,THING_ENDOFLIST);word(f.rawDoor+2,(unsigned short)(0x60|(magic<<7)|(melee<<8)));
    f.things.explosions=&f.c15;f.things.explosionCount=f.things.thingCounts[THING_TYPE_EXPLOSION]=1;
    memset(f.rawC15,0xff,sizeof(f.rawC15));
    if(!legacy)f.things.rawThingData[THING_TYPE_EXPLOSION]=f.rawC15;
    f.world.dungeon=&f.dungeon;f.world.things=&f.things;
    f.world.partyMapIndex=f.world.party.mapIndex=1;f.world.gameTick=100;f.world.masterRng.seed=1;
    oracle=f.world.masterRng;
    input.explosionType=lightning?C002_EXPLOSION_LIGHTNING_BOLT:C000_EXPLOSION_FIREBALL;
    input.attack=power;input.mapIndex=0;input.currentTick=100;input.cell=0;
    if(legacy) {
        CHECK(F0821_EXPLOSION_Create_Compat(&input,&f.world.explosions,&slot,&first));
        CHECK(F0721_TIMELINE_Schedule_Compat(&f.world.timeline,&first));
    } else {
        (void)aoe(&oracle,power,lightning); /* F0213 creation burst draw, no target. */
        CHECK(F0887_ORCH_CreateSourceExplosion_Compat(&f.world,&input,0));
        CHECK(f.world.masterRng.seed==oracle.seed);
        CHECK(f.sft[0]==0&&f.door.next==(THING_TYPE_EXPLOSION<<10));
    }
    CHECK((f.squares[0]&7)==state);
    if(!strcmp(mode,"bad-raw")) {
        struct TimelineEvent_Compat unrelated;
        struct ExplosionInstance_Compat before;
        unsigned char beforeC15[4],beforeDoor[4];
        memset(&unrelated,0,sizeof(unrelated));unrelated.kind=TIMELINE_EVENT_PLAY_SOUND;
        unrelated.fireAtTick=999;unrelated.aux0=12;
        CHECK(F0721_TIMELINE_Schedule_Compat(&f.world.timeline,&unrelated));
        f.rawDoor[2]^=0x80; /* Deliberate native raw/typed C00 mismatch. */
        memcpy(beforeC15,f.rawC15,4);memcpy(beforeDoor,f.rawDoor,4);
        before=f.world.explosions.entries[0];
        memset(&result,0,sizeof(result));f.world.gameTick=101;
        CHECK(F0887_ORCH_DispatchTimelineEvents_Compat(&f.world,&result));
        CHECK(f.world.masterRng.seed==oracle.seed);
        CHECK(!memcmp(beforeC15,f.rawC15,4)&&!memcmp(beforeDoor,f.rawDoor,4));
        CHECK(!memcmp(&before,&f.world.explosions.entries[0],sizeof(before)));
        CHECK(f.door.next==(THING_TYPE_EXPLOSION<<10)&&f.sft[0]==0&&(f.squares[0]&7)==4);
        CHECK(f.world.timeline.count==1&&!memcmp(&unrelated,&f.world.timeline.events[0],sizeof(unrelated)));
        puts("PASS malformed native C00 rejected before C25 AoE, preserving owner/RNG/unrelated timer");return 0;
    }
    attack=aoe(&oracle,power,lightning);
    if(!strcmp(mode,"boundary"))CHECK(attack==42);
    if(!strcmp(mode,"under-boundary"))CHECK(attack==41);
    if(state==4&&magic&&attack>=(int[]){110,42,230,255}[doorSet])expectedState=5;
    memset(&result,0,sizeof(result));f.world.gameTick=101;
    CHECK(F0887_ORCH_DispatchTimelineEvents_Compat(&f.world,&result));
    CHECK(f.world.masterRng.seed==oracle.seed);
    for(int i=0;i<f.world.timeline.count;++i)c02+=f.world.timeline.events[i].kind==TIMELINE_EVENT_DOOR_DESTRUCTION;
    fprintf(stderr,"C25 door %s rawProps%04x mapDoorSet%d partyDoorSet%d attack%d expectedT101state%d actual%d C02%d RNG%08x\n",
        mode,f.rawDoor[2]|(f.rawDoor[3]<<8),doorSet,f.maps[1].doorSet0,attack,expectedState,f.squares[0]&7,c02,f.world.masterRng.seed);
    CHECK((f.rawDoor[2]|(f.rawDoor[3]<<8))==(0x60|(magic<<7)|(melee<<8)));
    if(!legacy) {
        CHECK((f.rawC15[0]|(f.rawC15[1]<<8))==THING_NONE&&f.c15.next==THING_NONE);
        CHECK(f.world.explosions.entries[0].reserved0==0&&f.door.next==THING_ENDOFLIST);
    }
    if(legacy){CHECK((f.squares[0]&7)==4&&c02==1);}
    else if((f.squares[0]&7)!=expectedState||c02) {
        memset(&result,0,sizeof(result));f.world.gameTick=102;
        CHECK(F0887_ORCH_DispatchTimelineEvents_Compat(&f.world,&result));
        fprintf(stderr,"RED follow-up T102 state%d (source expected%d), native C25 must not queue C02\n",f.squares[0]&7,expectedState);
        return 1;
    }
    if(legacy){memset(&result,0,sizeof(result));f.world.gameTick=102;CHECK(F0887_ORCH_DispatchTimelineEvents_Compat(&f.world,&result));CHECK((f.squares[0]&7)==5);}
    puts("PASS source-shaped C25 door attack");return 0;
}
