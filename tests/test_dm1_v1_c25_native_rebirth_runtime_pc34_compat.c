/* Source-shaped native C25 lifecycle regression, not original-media proof.
 * PROJEXPL.C F0213:158-165 initial C100 delay5;
 * F0220:849-852 Type++ / strong explosion mode1;
 * F0220:869-877 continuation+1 and final exact C15 retirement. */
#include "memory_tick_orchestrator_pc34_compat.h"
#include "dm1_v1_c25_owner_receipt_pc34_compat.h"
#include "dm1_v1_c15_layout_pc34_compat.h"
#include "dm1_v1_sound_pc34_compat.h"
#include <stdio.h>
#include <string.h>
#define CHECK(x) do { if(!(x)) { fprintf(stderr,"FAIL %d: %s\n",__LINE__,#x);return 1; } } while(0)
static struct {
    struct GameWorld_Compat world;
    struct DungeonDatState_Compat dungeon;
    struct DungeonThings_Compat things;
    struct DungeonMapDesc_Compat map;
    struct DungeonMapTiles_Compat tile;
    struct DungeonWeapon_Compat rock;
    struct DungeonExplosion_Compat c15;
    unsigned char square,rawRock[4],rawC15[4];
    unsigned short sft[1],columns[1];
} f;
static void word(unsigned char* p,unsigned short v){p[0]=(unsigned char)v;p[1]=(unsigned char)(v>>8);}
static unsigned short rword(const unsigned char* p){return (unsigned short)(p[0]|((unsigned short)p[1]<<8));}
static int physical(unsigned short expected)
{
    int count=0,guard=0;
    unsigned short t=F0511_DUNGEON_GetSquareFirstThing_Compat(&f.dungeon,&f.things,0,0,0);
    while(t!=THING_NONE&&t!=THING_ENDOFLIST&&guard++<4) {
        count+=t==expected;t=F0512_DUNGEON_GetThingNext_Compat(&f.things,t);
    }
    return t==THING_ENDOFLIST?count:-1;
}
static int retired(unsigned short thing,int host)
{
    return rword(f.rawC15)==THING_NONE&&f.c15.next==THING_NONE&&
        physical(thing)==0&&!f.world.explosions.entries[host].reserved0&&
        f.world.timeline.count==0&&f.rock.next==THING_ENDOFLIST&&
        rword(f.rawRock)==THING_ENDOFLIST&&physical(THING_TYPE_WEAPON<<10)==1;
}
int main(int argc,char** argv)
{
    int step2=argc>1&&!strcmp(argv[1],"step2");
    int requireSound=argc>1&&!strcmp(argv[1],"sound");
    int centered=argc>1&&!strcmp(argv[1],"centered");
    int cell=centered?0:2;
    struct ExplosionCreateInput_Compat input;
    struct TickResult_Compat result;
    struct RngState_Compat oracle;
    struct TimelineEvent_Compat birth;
    unsigned short thing=THING_NONE;unsigned char priority=255;
    int host=-1,strongSound=0;
    memset(&f,0,sizeof(f));memset(&input,0,sizeof(input));
    f.square=(DUNGEON_ELEMENT_CORRIDOR<<5)|DUNGEON_SQUARE_MASK_THING_LIST;
    f.map.width=f.map.height=1;f.tile.squareData=&f.square;f.tile.squareCount=1;
    f.dungeon.loaded=f.dungeon.tilesLoaded=1;f.dungeon.header.mapCount=1;
    f.dungeon.header.squareFirstThingCount=1;f.dungeon.maps=&f.map;f.dungeon.tiles=&f.tile;
    f.dungeon.dungeonColumnCount=1;f.dungeon.columnsCumulativeSquareFirstThingCount=f.columns;
    f.things.loaded=1;f.things.squareFirstThings=f.sft;f.things.squareFirstThingCount=1;
    f.sft[0]=THING_TYPE_WEAPON<<10;
    f.rock.next=THING_ENDOFLIST;f.rock.type=30;word(f.rawRock,THING_ENDOFLIST);word(f.rawRock+2,30);
    f.things.weapons=&f.rock;f.things.weaponCount=f.things.thingCounts[THING_TYPE_WEAPON]=1;
    f.things.rawThingData[THING_TYPE_WEAPON]=f.rawRock;
    memset(f.rawC15,0xff,sizeof(f.rawC15));
    f.things.explosions=&f.c15;f.things.explosionCount=f.things.thingCounts[THING_TYPE_EXPLOSION]=1;
    f.things.rawThingData[THING_TYPE_EXPLOSION]=f.rawC15;
    f.dungeon.header.thingCounts[THING_TYPE_WEAPON]=1;f.dungeon.header.thingCounts[THING_TYPE_EXPLOSION]=1;
    f.world.dungeon=&f.dungeon;f.world.things=&f.things;
    f.world.partyMapIndex=f.world.party.mapIndex=1;f.world.gameTick=100;f.world.masterRng.seed=1;
    input.explosionType=step2?C101_EXPLOSION_REBIRTH_STEP2:C100_EXPLOSION_REBIRTH_STEP1;
    input.attack=0;input.mapIndex=0;input.mapX=input.mapY=0;input.cell=cell;input.centered=centered;input.currentTick=100;
    CHECK(F0887_ORCH_CreateSourceExplosion_Compat(&f.world,&input,cell));
    CHECK(f.world.timeline.count==1&&f.world.masterRng.seed==1);
    birth=f.world.timeline.events[0];host=birth.aux0;
    CHECK(birth.kind==TIMELINE_EVENT_EXPLOSION_ADVANCE&&birth.fireAtTick==(step2?101u:105u));
    CHECK(dm1_v1_c25_owner_receipt_unpack_pc34(birth.aux4,&thing,&priority)&&
        thing==(((unsigned)cell<<14)|(THING_TYPE_EXPLOSION<<10))&&priority==0&&physical(thing)==1);
    CHECK((f.rawC15[2]&127)==input.explosionType&&f.c15.type==input.explosionType&&
        f.c15.attack==0&&f.c15.centered==centered&&(f.rawC15[2]>>7)==centered&&rword(f.rawC15)==THING_ENDOFLIST&&
        birth.aux1==input.explosionType&&birth.aux2==0&&birth.aux3!=0&&
        f.world.explosions.entries[host].sourceC15Fingerprint==(unsigned)birth.aux3);
    if(!step2) {
        struct TimelineQueue_Compat beforeQueue=f.world.timeline;
        struct ExplosionInstance_Compat beforeRuntime=f.world.explosions.entries[host];
        struct DungeonExplosion_Compat beforeTyped=f.c15;
        struct DungeonWeapon_Compat beforeRock=f.rock;
        unsigned char beforeC15[4],beforeRawRock[4],beforeSquare=f.square;
        unsigned short beforeHead=f.sft[0],beforeColumn=f.columns[0];
        memcpy(beforeC15,f.rawC15,4);memcpy(beforeRawRock,f.rawRock,4);
        f.world.gameTick=104;memset(&result,0,sizeof(result));
        /* No due event is a valid zero return, not a rejected dispatch. */
        (void)F0887_ORCH_DispatchTimelineEvents_Compat(&f.world,&result);
        CHECK(f.world.timeline.count==beforeQueue.count&&f.world.timeline.nowTick==beforeQueue.nowTick&&
            !memcmp(f.world.timeline.events,beforeQueue.events,sizeof(beforeQueue.events))&&
            f.world.masterRng.seed==1&&result.emissionCount==0&&
            !memcmp(f.rawC15,beforeC15,4)&&!memcmp(&f.c15,&beforeTyped,sizeof(beforeTyped))&&
            !memcmp(&f.world.explosions.entries[host],&beforeRuntime,sizeof(beforeRuntime))&&
            !memcmp(f.rawRock,beforeRawRock,4)&&!memcmp(&f.rock,&beforeRock,sizeof(beforeRock))&&
            f.square==beforeSquare&&f.sft[0]==beforeHead&&f.columns[0]==beforeColumn&&physical(thing)==1);
    }
    oracle=f.world.masterRng;
    /* Common F0220 AoE draw still occurs even for attack0/non-damaging rebirth. */
    (void)F0732_COMBAT_RngRandom_Compat(&oracle,1);
    f.world.gameTick=birth.fireAtTick;memset(&result,0,sizeof(result));
    CHECK(F0887_ORCH_DispatchTimelineEvents_Compat(&f.world,&result));
    CHECK(f.world.masterRng.seed==oracle.seed);
    for(int i=0;i<result.emissionCount;++i) {
        const struct TickEmission_Compat* e=&result.emissions[i];
        strongSound+=e->kind==EMIT_SOUND_REQUEST&&e->payload[0]==DM1_SND_STRONG_EXPLOSION&&
            e->payload[1]==0&&e->payload[2]==0&&e->payload[3]==0;
    }
    fprintf(stderr,"native %s phase T%u rawType%d typedType%d runtimeType%d nextDue%u queue%d rawNext%04x owners%d runtimeAlive%d sound5requests%d RNG%08x\n",
        step2?"C101":"C100",f.world.gameTick,f.rawC15[2]&127,f.c15.type,
        f.world.explosions.entries[host].explosionType,
        f.world.timeline.count?f.world.timeline.events[0].fireAtTick:0,f.world.timeline.count,
        rword(f.rawC15),physical(thing),f.world.explosions.entries[host].reserved0,strongSound,f.world.masterRng.seed);
    if(step2){CHECK(retired(thing,host));puts("PASS native C101 source retirement");return 0;}
    if(requireSound)CHECK(strongSound==1); /* Isolate source F0064 before Type/deadline assertions. */
    CHECK((f.rawC15[2]&127)==101&&f.c15.type==101&&f.world.explosions.entries[host].explosionType==101);
    CHECK((f.rawC15[2]>>7)==centered&&f.c15.centered==centered&&f.world.explosions.entries[host].centered==centered);
    CHECK(f.world.timeline.count==1&&f.world.timeline.events[0].fireAtTick==106&&
        f.world.timeline.events[0].aux1==101&&f.world.timeline.events[0].aux2==0&&
        f.world.timeline.events[0].aux4==birth.aux4&&physical(thing)==1);
    CHECK((unsigned)f.world.timeline.events[0].aux3==dm1_v1_c15_layout_fingerprint_pc34(f.rawC15,4)&&
        f.world.explosions.entries[host].sourceC15Fingerprint==(unsigned)f.world.timeline.events[0].aux3);
    f.world.gameTick=106;memset(&result,0,sizeof(result));
    (void)F0732_COMBAT_RngRandom_Compat(&oracle,1);
    CHECK(F0887_ORCH_DispatchTimelineEvents_Compat(&f.world,&result));
    CHECK(f.world.masterRng.seed==oracle.seed&&retired(thing,host));
    puts("PASS native C100 to C101 +1 continuation and retirement");return 0;
}
