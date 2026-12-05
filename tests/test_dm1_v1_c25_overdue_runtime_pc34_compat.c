/* Source-shaped native due-drain regression; NOT original-media evidence.
 * Actual F0887 births occur at T100. The later dispatch clock is a deliberate
 * test input, not a claim that the authentic campaign naturally skipped ticks.
 * PROJEXPL.C F0213:158-165; F0220:817-821,849-877; TIMELINE.C F0261:1846.
 * Independent RNG oracle: BASE.C F0027:1695 / F0028:1717 and DEFS.H M002/M005.
 */
#include "memory_tick_orchestrator_pc34_compat.h"
#include "dm1_v1_c25_owner_receipt_pc34_compat.h"
#include "dm1_v1_c15_layout_pc34_compat.h"
#include "dm1_v1_sound_pc34_compat.h"
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#define CHECK(x) do { if(!(x)) { fprintf(stderr,"FAIL %d: %s\n",__LINE__,#x);return 1; } } while(0)
static struct {
    struct GameWorld_Compat world;
    struct DungeonDatState_Compat dungeon;
    struct DungeonThings_Compat things;
    struct DungeonMapDesc_Compat maps[2];
    struct DungeonMapTiles_Compat tiles[2];
    struct DungeonWeapon_Compat rock;
    struct DungeonExplosion_Compat c15;
    struct DungeonGroup_Compat ghost;
    unsigned char square[2],rawRock[4],rawC15[4];
    unsigned char rawGhost[16];
    unsigned short sft[2],columns[2];
} f;
static void word(unsigned char* p,unsigned short v){p[0]=(unsigned char)v;p[1]=(unsigned char)(v>>8);}
static unsigned short rword(const unsigned char* p){return (unsigned short)(p[0]|((unsigned short)p[1]<<8));}
static int physical(unsigned short expected)
{
    int count=0;
    for(int m=0;m<2;++m) {
        unsigned short t=F0511_DUNGEON_GetSquareFirstThing_Compat(&f.dungeon,&f.things,m,0,0);
        int guard=0;
        if(t==THING_NONE)continue;
        while(t!=THING_NONE&&t!=THING_ENDOFLIST&&guard++<4) {
            count+=t==expected;t=F0512_DUNGEON_GetThingNext_Compat(&f.things,t);
        }
        if(t!=THING_ENDOFLIST)return -1;
    }
    return count;
}
static uint32_t source_random(uint32_t* seed,unsigned modulus)
{
    *seed=*seed*UINT32_C(0xbb40e62d)+UINT32_C(11);
    return ((uint32_t)(uint16_t)(*seed>>8))%modulus;
}
static void source_common(uint32_t* seed,int type,int attack)
{
    /* Only these mandatory common draws exist on the empty off-party square.
     * No production RNG, F0823/F0220 or damage-plan helper is used as oracle. */
    if(type==C007_EXPLOSION_POISON_CLOUD)(void)source_random(seed,2u);
    else (void)source_random(seed,(unsigned)((attack>>1)+1));
}
static int sound_count(const struct TickResult_Compat* result)
{
    int n=0;
    for(int i=0;i<result->emissionCount;++i) {
        const struct TickEmission_Compat* e=&result->emissions[i];
        if(e->kind!=EMIT_SOUND_REQUEST||e->payload[0]!=DM1_SND_STRONG_EXPLOSION||
            e->payload[1]!=0||e->payload[2]!=0||e->payload[3]!=0)return -1;
        ++n;
    }
    return n;
}
static int native_live(int host,unsigned short thing,int receipt,int type,int attack,
                       int centered,unsigned due,int frames,const struct TimelineEvent_Compat* foreign)
{
    const struct ExplosionInstance_Compat* live=&f.world.explosions.entries[host];
    const struct TimelineEvent_Compat* event=&f.world.timeline.events[0];
    unsigned short exact=THING_NONE;unsigned char priority=255;
    CHECK(f.world.timeline.count==2&&!memcmp(&f.world.timeline.events[1],foreign,sizeof(*foreign)));
    CHECK(event->kind==TIMELINE_EVENT_EXPLOSION_ADVANCE&&event->fireAtTick==due&&
        event->mapIndex==0&&event->mapX==0&&event->mapY==0&&event->aux0==host&&
        event->aux1==type&&event->aux2==attack&&event->aux4==receipt);
    CHECK(dm1_v1_c25_owner_receipt_unpack_pc34(event->aux4,&exact,&priority)&&exact==thing&&priority==0&&
        event->cell==(int)THING_GET_CELL(thing));
    CHECK(physical(thing)==1&&rword(f.rawC15)==THING_ENDOFLIST&&f.c15.next==THING_ENDOFLIST&&
        (f.rawC15[2]&127)==type&&f.c15.type==type&&f.rawC15[3]==attack&&f.c15.attack==attack&&
        (f.rawC15[2]>>7)==centered&&f.c15.centered==centered);
    CHECK(live->reserved0&&live->slotIndex==host&&live->explosionType==type&&live->attack==attack&&
        live->centered==centered&&live->cell==event->cell&&live->mapIndex==0&&live->mapX==0&&live->mapY==0&&
        live->scheduledAtTick==(int)due&&live->currentFrame==frames&&live->sourceC25Priority==receipt&&
        live->sourceC15Fingerprint==(uint32_t)event->aux3&&
        live->sourceC15Fingerprint==dm1_v1_c15_layout_fingerprint_pc34(f.rawC15,4));
    CHECK(f.rock.next==thing&&rword(f.rawRock)==thing&&rword(f.rawRock+2)==30&&
        physical(THING_TYPE_WEAPON<<10)==1&&f.columns[0]==0&&f.columns[1]==1&&
        f.square[0]==((DUNGEON_ELEMENT_CORRIDOR<<5)|DUNGEON_SQUARE_MASK_THING_LIST)&&
        f.square[1]==(DUNGEON_ELEMENT_CORRIDOR<<5));
    return 0;
}
static int native_retired(int host,unsigned short thing,int type,int attack,int centered,
                          const struct TimelineEvent_Compat* foreign)
{
    struct ExplosionInstance_Compat empty;
    memset(&empty,0,sizeof(empty));empty.slotIndex=-1;
    CHECK(f.world.timeline.count==1&&!memcmp(&f.world.timeline.events[0],foreign,sizeof(*foreign)));
    CHECK(!memcmp(&empty,&f.world.explosions.entries[host],sizeof(empty))&&f.world.explosions.count==0);
    CHECK(rword(f.rawC15)==THING_NONE&&f.c15.next==THING_NONE&&physical(thing)==0&&
        (f.rawC15[2]&127)==type&&f.c15.type==type&&f.rawC15[3]==attack&&f.c15.attack==attack&&
        (f.rawC15[2]>>7)==centered&&f.c15.centered==centered);
    CHECK(f.rock.next==THING_ENDOFLIST&&rword(f.rawRock)==THING_ENDOFLIST&&rword(f.rawRock+2)==30&&
        physical(THING_TYPE_WEAPON<<10)==1&&f.columns[0]==0&&f.columns[1]==1&&
        f.square[0]==((DUNGEON_ELEMENT_CORRIDOR<<5)|DUNGEON_SQUARE_MASK_THING_LIST)&&
        f.square[1]==(DUNGEON_ELEMENT_CORRIDOR<<5));
    return 0;
}
int main(int argc,char** argv)
{
    const char* mode=argc>1?argv[1]:"rebirth";
    int smoke=strstr(mode,"smoke")!=NULL,poison=strstr(mode,"poison")!=NULL;
    int ghost=strstr(mode,"ghost")!=NULL;
    int legacy=!strncmp(mode,"legacy-",7),full=strstr(mode,"full")!=NULL;
    int ontime=!strcmp(mode,"rebirth-ontime");
    int centered=smoke||poison||!strcmp(mode,"rebirth-centered");
    int type=ghost?C003_EXPLOSION_HARM_NON_MATERIAL:smoke?C040_EXPLOSION_SMOKE:poison?C007_EXPLOSION_POISON_CLOUD:C100_EXPLOSION_REBIRTH_STEP1;
    int attack=ghost?18:smoke?110:poison?12:0,cell=centered?0:2,host=-1,receipt=0;
    struct ExplosionCreateInput_Compat input;
    struct TimelineEvent_Compat birth,foreign;
    struct TickResult_Compat result;
    uint32_t oracle=1;
    unsigned short thing=THING_NONE;unsigned char priority=255;
    int dispatched,sounds=0;
    memset(&f,0,sizeof(f));memset(&input,0,sizeof(input));memset(&foreign,0,sizeof(foreign));
    CHECK(F0881_WORLD_InitDefault_Compat(&f.world,1));
    f.world.partyMapIndex=f.world.party.mapIndex=1;f.world.gameTick=100;
    f.world.dungeon=&f.dungeon;f.world.things=&f.things;
    for(int m=0;m<2;++m) {
        f.maps[m].width=f.maps[m].height=1;f.tiles[m].squareData=&f.square[m];f.tiles[m].squareCount=1;
        f.square[m]=DUNGEON_ELEMENT_CORRIDOR<<5;
    }
    f.square[0]|=DUNGEON_SQUARE_MASK_THING_LIST;
    f.dungeon.loaded=f.dungeon.tilesLoaded=1;f.dungeon.header.mapCount=2;
    f.dungeon.header.squareFirstThingCount=2;f.dungeon.maps=f.maps;f.dungeon.tiles=f.tiles;
    f.dungeon.dungeonColumnCount=2;f.dungeon.columnsCumulativeSquareFirstThingCount=f.columns;f.columns[1]=1;
    f.things.loaded=1;f.things.squareFirstThings=f.sft;f.things.squareFirstThingCount=2;
    f.sft[0]=THING_TYPE_WEAPON<<10;f.sft[1]=THING_NONE;
    f.rock.next=THING_ENDOFLIST;f.rock.type=30;word(f.rawRock,THING_ENDOFLIST);word(f.rawRock+2,30);
    f.things.weapons=&f.rock;f.things.weaponCount=f.things.thingCounts[THING_TYPE_WEAPON]=1;
    f.things.rawThingData[THING_TYPE_WEAPON]=f.rawRock;
    if(ghost) {
        unsigned short groupThing=(unsigned short)(THING_TYPE_GROUP<<10);
        f.ghost.next=THING_ENDOFLIST;f.ghost.creatureType=CREATURE_TYPE_GHOST;
        f.ghost.health[0]=1000;f.ghost.count=0;
        f.things.groups=&f.ghost;f.things.groupCount=1;
        f.things.thingCounts[THING_TYPE_GROUP]=1;
        f.things.rawThingData[THING_TYPE_GROUP]=f.rawGhost;
        f.dungeon.header.thingCounts[THING_TYPE_GROUP]=1;
        f.sft[0]=groupThing;
        word(f.rawGhost,THING_ENDOFLIST);word(f.rawGhost+2,THING_ENDOFLIST);
        f.rawGhost[4]=CREATURE_TYPE_GHOST;f.rawGhost[5]=0;
        f.rawGhost[6]=0xe8;f.rawGhost[7]=0x03;
        f.rawGhost[8]=f.rawGhost[9]=f.rawGhost[10]=f.rawGhost[11]=f.rawGhost[12]=f.rawGhost[13]=0;
        f.rawGhost[14]=f.rawGhost[15]=0;
        f.rock.next=THING_ENDOFLIST;word(f.rawRock,THING_ENDOFLIST);
    }
    memset(f.rawC15,0xff,sizeof(f.rawC15));f.c15.next=THING_NONE;f.c15.type=127;f.c15.centered=1;f.c15.attack=255;
    f.things.explosions=&f.c15;f.things.explosionCount=f.things.thingCounts[THING_TYPE_EXPLOSION]=1;
    f.things.rawThingData[THING_TYPE_EXPLOSION]=f.rawC15;
    f.dungeon.header.thingCounts[THING_TYPE_WEAPON]=f.dungeon.header.thingCounts[THING_TYPE_EXPLOSION]=1;
    foreign.kind=TIMELINE_EVENT_PLAY_SOUND;foreign.fireAtTick=900;foreign.aux0=DM1_SND_SWITCH;
    CHECK(F0721_TIMELINE_Schedule_Compat(&f.world.timeline,&foreign));
    input.explosionType=type;input.attack=attack;input.mapIndex=0;input.mapX=input.mapY=0;
    input.cell=cell;input.centered=centered;input.currentTick=100;input.ownerKind=input.ownerIndex=-1;input.creatorProjectileSlot=-1;
    if(legacy) {
        f.world.things=NULL; /* Isolated ownerless API, never beside admitted raw source tables. */
        CHECK(F0821_EXPLOSION_Create_Compat(&input,&f.world.explosions,&host,&birth));
        CHECK(F0721_TIMELINE_Schedule_Compat(&f.world.timeline,&birth));
    } else {
        CHECK(F0887_ORCH_CreateSourceExplosion_Compat(&f.world,&input,cell));
        birth=f.world.timeline.events[0];host=birth.aux0;receipt=birth.aux4;
        CHECK(dm1_v1_c25_owner_receipt_unpack_pc34(receipt,&thing,&priority)&&
            thing==(((unsigned)cell<<14)|(THING_TYPE_EXPLOSION<<10))&&priority==0);
        if(!ghost) CHECK(!native_live(host,thing,receipt,type,attack,centered,type==100?105:101,0,&foreign));
    }
    CHECK(birth.fireAtTick==(type==100?105u:101u)&&f.world.masterRng.seed==1);
    if(ghost) {
        f.world.gameTick=101;memset(&result,0,sizeof(result));
        dispatched=F0887_ORCH_DispatchTimelineEvents_Compat(&f.world,&result);
        fprintf(stderr,"off-party ghost C25 dispatched%d rawHP%u typedHP%u RNG%08x\n",
            dispatched,(unsigned)(f.rawGhost[6]|((unsigned)f.rawGhost[7]<<8)),
            f.ghost.health[0],f.world.masterRng.seed);
        CHECK(dispatched==1&&f.ghost.health[0]==984&&
            (unsigned)(f.rawGhost[6]|((unsigned)f.rawGhost[7]<<8))==984&&
            f.world.masterRng.seed==UINT32_C(0xaf3ec7e3));
        puts("PASS off-party Ghost receives native F0220 C25 damage from its C04 floor owner");
        return 0;
    }
    if(legacy) {
        source_common(&oracle,type,attack);
        f.world.gameTick=107;memset(&result,0,sizeof(result));
        dispatched=F0887_ORCH_DispatchTimelineEvents_Compat(&f.world,&result);
        fprintf(stderr,"legacy %s delayed toT107 dispatched%d next%u attack%d RNG%08x\n",mode,dispatched,
            f.world.timeline.events[0].fireAtTick,f.world.explosions.entries[host].attack,f.world.masterRng.seed);
        CHECK(dispatched==1&&f.world.masterRng.seed==oracle&&f.world.gameTick==107);
        CHECK(f.world.timeline.count==2&&f.world.timeline.events[0].fireAtTick==(type==100?112u:108u)&&
            !memcmp(&foreign,&f.world.timeline.events[1],sizeof(foreign)));
        CHECK(f.world.explosions.entries[host].reserved0&&f.world.explosions.entries[host].currentFrame==1&&
            f.world.explosions.entries[host].attack==(smoke?70:poison?9:0)&&
            f.world.explosions.entries[host].explosionType==(type==100?101:type)&&
            f.world.explosions.entries[host].sourceC15Fingerprint==0&&
            f.world.explosions.entries[host].sourceC25Priority==0);
        CHECK(f.c15.next==THING_NONE&&rword(f.rawC15)==THING_NONE&&physical(thing)==0);
        puts("PASS legacy ownerless caller-tick continuation remains unchanged");return 0;
    }
    if(!smoke&&!poison) {
        source_common(&oracle,100,0);
        if(!ontime)source_common(&oracle,101,0);
        f.world.gameTick=ontime?105:107;memset(&result,0,sizeof(result));
        dispatched=F0887_ORCH_DispatchTimelineEvents_Compat(&f.world,&result);sounds=sound_count(&result);
        fprintf(stderr,"native %s dispatchWorldT%u events%d expected%d rawType%u next%u rawNext%04x owners%d live%d sounds%d RNG%08x expected%08x\n",
            mode,f.world.gameTick,dispatched,ontime?1:2,f.c15.type,f.world.timeline.events[0].fireAtTick,
            rword(f.rawC15),physical(thing),f.world.explosions.entries[host].reserved0,sounds,f.world.masterRng.seed,oracle);
        CHECK(dispatched==(ontime?1:2)&&f.world.masterRng.seed==oracle&&sounds==1);
        if(ontime) {
            CHECK(!native_live(host,thing,receipt,101,0,centered,106,1,&foreign));
            source_common(&oracle,101,0);
            f.world.gameTick=106;memset(&result,0,sizeof(result));
            CHECK(F0887_ORCH_DispatchTimelineEvents_Compat(&f.world,&result)==1&&sound_count(&result)==0);
            CHECK(f.world.masterRng.seed==oracle);
        } else CHECK(f.world.gameTick==107);
        CHECK(oracle==UINT32_C(0xaf3ec7e3));
        CHECK(!native_retired(host,thing,101,0,centered,&foreign));
        puts("PASS native C100 due105 -> C101 due106 -> exact retirement with two source RNG draws");return 0;
    }
    {
        static const int smokeAttack[3]={110,70,30},poisonAttack[4]={12,9,6,3};
        int phases=smoke?3:4,partial=smoke?2:3,lastAttack=smoke?30:3;
        unsigned firstWorld=full?107u:smoke?102u:103u;
        for(int i=0;i<(full?phases:partial);++i)source_common(&oracle,type,smoke?smokeAttack[i]:poisonAttack[i]);
        f.world.gameTick=firstWorld;memset(&result,0,sizeof(result));
        dispatched=F0887_ORCH_DispatchTimelineEvents_Compat(&f.world,&result);
        fprintf(stderr,"native %s worldT%u events%d expected%d rawAttack%u next%u owners%d live%d RNG%08x expected%08x\n",
            mode,firstWorld,dispatched,full?phases:partial,f.c15.attack,f.world.timeline.events[0].fireAtTick,
            physical(thing),f.world.explosions.entries[host].reserved0,f.world.masterRng.seed,oracle);
        CHECK(dispatched==(full?phases:partial)&&f.world.masterRng.seed==oracle&&sound_count(&result)==0&&f.world.gameTick==firstWorld);
        if(!full) {
            CHECK(!native_live(host,thing,receipt,type,lastAttack,centered,smoke?103:104,partial,&foreign));
            source_common(&oracle,type,lastAttack);
            f.world.gameTick=smoke?104:106;memset(&result,0,sizeof(result));
            CHECK(F0887_ORCH_DispatchTimelineEvents_Compat(&f.world,&result)==1&&sound_count(&result)==0);
            CHECK(f.world.masterRng.seed==oracle);
        }
        CHECK(!native_retired(host,thing,type,lastAttack,centered,&foreign));
        puts("PASS native persistent source Attack/due/RNG catch-up and exact retirement");return 0;
    }
}
