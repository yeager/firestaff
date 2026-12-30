/* Synthetic valid source-contract fixture, not authentic ending evidence.
 * The SAME actual public M11 FUSE case must distinguish baseline/candidate.
 * Direct owner case additionally isolates full timeline/C14 byte preservation. */
#include "dm1_v1_f0446_cage_cleanup_pc34_compat.h"
#include "dm1_v1_c15_layout_pc34_compat.h"
#include "dm1_v1_endgame_system_pc34_compat.h"
#include "m11_game_view.h"
#include <stdio.h>
#include <string.h>

unsigned short G2157_;
unsigned char *G2159_puc_Bitmap_Source,*G2160_puc_Bitmap_Destination;
#define CHECK(c,m) do{if(!(c)){fprintf(stderr,"FAIL %s line%d\n",m,__LINE__);return 0;}}while(0)
static struct Fixture {
    M11_GameViewState view;
    struct DungeonDatState_Compat dungeon;
    struct DungeonMapDesc_Compat maps[2];
    struct DungeonMapTiles_Compat tiles[2];
    struct DungeonThings_Compat things;
    unsigned char squares[2][25],rawC15[72*4],rawWeapons[8],rawGroup[16],rawC14[8];
    unsigned short sft[52],columns[10];
    struct DungeonExplosion_Compat c15[72];
    struct DungeonWeapon_Compat weapons[2];
    struct DungeonGroup_Compat group;
    struct DungeonProjectile_Compat c14;
} f;
static void word(unsigned char *p,unsigned v){p[0]=(unsigned char)v;p[1]=(unsigned char)(v>>8);}
static unsigned short thing(int type,int index){return (unsigned short)((type<<10)|index);}
static int append(int type,int index,int map,int x,int y)
{
    return F0514_DUNGEON_LinkThingToList_Compat(&f.dungeon,&f.things,thing(type,index),THING_ENDOFLIST,map,x,y);
}
static int cage(int index,int type,int attack,int centered,int map,int x,int y)
{
    f.c15[index].next=THING_ENDOFLIST;f.c15[index].type=(unsigned char)type;
    f.c15[index].attack=(unsigned char)attack;f.c15[index].centered=(unsigned char)centered;
    word(f.rawC15+4*index,THING_ENDOFLIST);f.rawC15[4*index+2]=(unsigned char)(type|(centered<<7));f.rawC15[4*index+3]=(unsigned char)attack;
    return append(15,index,map,x,y);
}
static int mirror(int native,int runtime,int map,int x,int y)
{
    struct ExplosionInstance_Compat *live=f.view.world.explosions.entries+runtime;
    memset(live,0,sizeof(*live));live->reserved0=1;live->slotIndex=runtime;
    live->explosionType=f.c15[native].type;live->attack=f.c15[native].attack;live->centered=f.c15[native].centered;
    live->mapIndex=map;live->mapX=x;live->mapY=y;
    live->sourceC15Fingerprint=dm1_v1_c24_fluxcage_owner_fingerprint_pc34(f.rawC15+native*4,4);
    ++f.view.world.explosions.count;
    struct TimelineEvent_Compat ev;memset(&ev,0,sizeof(ev));
    ev.kind=TIMELINE_EVENT_REMOVE_FLUXCAGE;ev.fireAtTick=700u+(unsigned)native;
    ev.mapIndex=map;ev.mapX=x;ev.mapY=y;ev.aux0=runtime;ev.aux1=50;
    ev.aux2=thing(15,native);ev.aux3=(int)live->sourceC15Fingerprint;
    return F0721_TIMELINE_Schedule_Compat(&f.view.world.timeline,&ev);
}
static int setup(int predecessor)
{
    memset(&f,0,sizeof(f));M11_GameView_Init(&f.view);
    f.view.active=1;f.view.world.gameTick=41;f.view.world.dungeon=&f.dungeon;f.view.world.things=&f.things;
    f.view.world.party.mapIndex=f.view.world.partyMapIndex=0;f.view.world.newPartyMapIndex=-1;
    f.view.world.party.mapX=f.view.world.party.mapY=2;f.view.world.party.direction=0;
    f.view.world.party.championCount=1;
    struct ChampionState_Compat *hero=f.view.world.party.champions;
    hero->present=1;hero->hp.current=hero->hp.maximum=100;hero->stamina.current=hero->stamina.maximum=100;
    hero->food=hero->water=-1;hero->actionIndex=255;hero->direction=0;
    memcpy(hero->name,"HALK",5);
    for(int i=0;i<CHAMPION_SLOT_COUNT;i++)hero->inventory[i]=THING_NONE;
    f.dungeon.loaded=f.dungeon.tilesLoaded=1;f.dungeon.header.mapCount=2;
    f.dungeon.maps=f.maps;f.dungeon.tiles=f.tiles;
    f.dungeon.columnsCumulativeSquareFirstThingCount=f.columns;f.dungeon.dungeonColumnCount=10;
    for(int m=0;m<2;m++){
        f.maps[m].width=f.maps[m].height=5;f.tiles[m].squareData=f.squares[m];f.tiles[m].squareCount=25;
        memset(f.squares[m],DUNGEON_ELEMENT_CORRIDOR<<5,25);
    }
    for(int n=0;n<52;n++)f.sft[n]=THING_NONE;
    f.things.loaded=1;f.things.squareFirstThings=f.sft;f.things.squareFirstThingCount=52;
    f.dungeon.header.squareFirstThingCount=52;
    f.things.explosions=f.c15;f.things.explosionCount=f.things.thingCounts[15]=72;f.things.rawThingData[15]=f.rawC15;f.dungeon.header.thingCounts[15]=72;
    f.things.weapons=f.weapons;f.things.weaponCount=f.things.thingCounts[5]=2;f.things.rawThingData[5]=f.rawWeapons;f.dungeon.header.thingCounts[5]=2;
    f.things.groups=&f.group;f.things.groupCount=f.things.thingCounts[4]=1;f.things.rawThingData[4]=f.rawGroup;f.dungeon.header.thingCounts[4]=1;
    f.things.projectiles=&f.c14;f.things.projectileCount=f.things.thingCounts[14]=1;f.things.rawThingData[14]=f.rawC14;f.dungeon.header.thingCounts[14]=1;
    for(int n=0;n<72;n++){word(f.rawC15+4*n,THING_NONE);f.c15[n].next=THING_NONE;}
    f.group.next=f.group.slot=THING_ENDOFLIST;f.group.creatureType=DM1_CREATURE_LORD_CHAOS_ID;f.group.health[0]=10000;f.group.cells=0xff;
    word(f.rawGroup,THING_ENDOFLIST);word(f.rawGroup+2,THING_ENDOFLIST);f.rawGroup[4]=DM1_CREATURE_LORD_CHAOS_ID;f.rawGroup[5]=0xff;word(f.rawGroup+6,10000);
    f.c14.next=THING_ENDOFLIST;f.c14.slot=0xff80;f.c14.kineticEnergy=40;f.c14.attack=12;
    word(f.rawC14,THING_ENDOFLIST);word(f.rawC14+2,0xff80);f.rawC14[4]=40;f.rawC14[5]=12;
    CHECK(append(4,0,0,2,1),"real compact Chaos owner");
    /* A group on the party's level is always active (F0145, F0147). */
    f.view.world.creatureAICount=1;f.view.world.creatureAI[0].reserved0=0;
    f.view.world.creatureAI[0].groupMapIndex=0;f.view.world.creatureAI[0].groupMapX=2;
    f.view.world.creatureAI[0].groupMapY=1;f.view.world.creatureAI[0].groupCells=0xff;
    if(predecessor)CHECK(append(14,0,0,2,1),"C14 source predecessor of later cages");
    for(int n=0;n<2;n++){f.weapons[n].next=THING_ENDOFLIST;f.weapons[n].type=30;word(f.rawWeapons+n*4,THING_ENDOFLIST);f.rawWeapons[n*4+2]=30;}
    CHECK(append(5,0,0,2,2),"ordinary predecessor");
    CHECK(cage(0,50,13,0,0,2,2),"party native cage");
    CHECK(append(5,1,0,2,2),"ordinary interleaved object");
    CHECK(cage(2,7,9,1,0,2,2),"nonC050 explosion on party square");
    CHECK(cage(1,50,29,1,0,2,1)&&cage(3,50,29,1,0,2,1),"two Chaos cages; one has no mirror");
    CHECK(cage(4,50,17,0,0,1,1)&&cage(5,50,18,0,0,3,1)&&cage(6,50,19,0,0,2,0),"three untouched surrounding cages close FUSE");
    CHECK(cage(7,50,20,0,1,2,2),"same coordinates othermap untouched");
    CHECK(mirror(0,5,0,2,2)&&mirror(1,9,0,2,1),"real C24 queue binds deliberately unequal native/runtime indices");
    CHECK(mirror(4,2,0,1,1)&&mirror(5,4,0,3,1)&&mirror(6,0,0,2,0)&&mirror(7,7,1,2,2),"unaffected C24 owners all published");
    /* A nonC050 runtime instance on a removed-cage square survives. */
    f.view.world.explosions.entries[11].reserved0=1;f.view.world.explosions.entries[11].slotIndex=11;
    f.view.world.explosions.entries[11].explosionType=7;f.view.world.explosions.entries[11].mapX=f.view.world.explosions.entries[11].mapY=2;
    ++f.view.world.explosions.count;
    if(!predecessor)CHECK(append(14,0,1,4,4),"unrelated physical C14");
    struct TimelineEvent_Compat flight;memset(&flight,0,sizeof(flight));flight.kind=TIMELINE_EVENT_PROJECTILE_MOVE;flight.fireAtTick=900;flight.mapIndex=predecessor?0:1;flight.mapX=predecessor?2:4;flight.mapY=predecessor?1:4;flight.aux0=0;
    CHECK(F0721_TIMELINE_Schedule_Compat(&f.view.world.timeline,&flight),"unrelated flight owner");
    for(int e=0;e<f.view.world.timeline.count;e++)if(f.view.world.timeline.events[e].kind==TIMELINE_EVENT_PROJECTILE_MOVE){f.c14.eventIndex=(unsigned short)e;word(f.rawC14+6,(unsigned)e);}
    struct ProjectileInstance_Compat *live=f.view.world.projectiles.entries;
    live->reserved3=1;live->slotIndex=0;live->reserved1=0xff80;
    live->projectileCategory=PROJECTILE_CATEGORY_MAGICAL;live->projectileSubtype=128;
    live->mapIndex=predecessor?0:1;live->mapX=predecessor?2:4;live->mapY=predecessor?1:4;live->kineticEnergy=40;live->attack=12;
    live->stepEnergy=1;live->scheduledAtTick=900;f.view.world.projectiles.count=1;
    return 1;
}
static int native_cages(int map,int x,int y)
{
    unsigned short t=F0511_DUNGEON_GetSquareFirstThing_Compat(&f.dungeon,&f.things,map,x,y);int count=0;
    for(int guard=0;t!=THING_ENDOFLIST&&t!=THING_NONE&&guard<32;guard++,t=F0512_DUNGEON_GetThingNext_Compat(&f.things,t))if(THING_GET_TYPE(t)==15&&f.c15[THING_GET_INDEX(t)].type==50)++count;
    return count;
}
static int owner_case(void)
{
    CHECK(setup(0),"setup");
    struct TimelineQueue_Compat timeline=f.view.world.timeline;
    struct ProjectileList_Compat liveProjectiles=f.view.world.projectiles;
    struct DungeonProjectile_Compat projectile=f.c14;unsigned char rawProjectile[8],payload[32],spare[64*4];
    struct ExplosionInstance_Compat outside=f.view.world.explosions.entries[7],noncage=f.view.world.explosions.entries[11];
    unsigned char untouched[16];memcpy(untouched,f.rawC15+16,16);memcpy(payload,f.rawC15,32);memcpy(rawProjectile,f.rawC14,8);memcpy(spare,f.rawC15+32,sizeof(spare));
    uint32_t tick=f.view.world.gameTick;struct RngState_Compat rng=f.view.world.masterRng;
    CHECK(dm1_v1_f0446_remove_cages_pc34(&f.view.world,0,2,2,2,1),"actual native cleanup owner");
    CHECK(!native_cages(0,2,2)&&!native_cages(0,2,1),"both exact squares no longer own C050");
    const int removed[3]={0,1,3};
    for(int k=0;k<3;k++){int i=removed[k];CHECK(f.c15[i].next==THING_NONE&&f.rawC15[4*i]==255&&f.rawC15[4*i+1]==255,"raw/typed freed Next");CHECK(!memcmp(f.rawC15+4*i+2,payload+4*i+2,2),"free preserves payload");}
    CHECK(!memcmp(untouched,f.rawC15+16,16)&&!memcmp(spare,f.rawC15+32,sizeof(spare)),"outside, othermap and unused source pool bytes preserved");
    CHECK(f.things.thingCounts[15]==72&&f.things.explosionCount==72&&f.dungeon.header.thingCounts[15]==72&&f.things.squareFirstThingCount==52&&f.dungeon.header.squareFirstThingCount==52,"source pool and spare SFT capacities unchanged");
    CHECK(f.c15[2].type==7&&f.c15[2].attack==9&&f.weapons[0].next==thing(5,1)&&f.weapons[1].next==thing(15,2),"interleaved noncages preserved and linked correctly");
    CHECK(!f.view.world.explosions.entries[5].reserved0&&!f.view.world.explosions.entries[9].reserved0,"unequal-index mirrors retired");
    CHECK(!memcmp(&outside,&f.view.world.explosions.entries[7],sizeof(outside))&&!memcmp(&noncage,&f.view.world.explosions.entries[11],sizeof(noncage)),"outside/nonC050 runtime entries unchanged");
    CHECK(!memcmp(&timeline,&f.view.world.timeline,sizeof(timeline)),"FULL timeline bytes including order/ties/C24 preserved");
    CHECK(!memcmp(&projectile,&f.c14,sizeof(projectile))&&!memcmp(rawProjectile,f.rawC14,8)&&!memcmp(&liveProjectiles,&f.view.world.projectiles,sizeof(liveProjectiles)),"unrelated complete raw/typed/runtime C14/EventIndex preserved");
    CHECK(tick==f.view.world.gameTick&&!memcmp(&rng,&f.view.world.masterRng,sizeof(rng))&&!f.view.world.gameWon,"time/RNG/GameWon unchanged");
    return 1;
}
static int empty_and_duplicate_case(void)
{
    CHECK(setup(0),"setup");unsigned short before[10];memcpy(before,f.columns,sizeof(before));
    struct TimelineQueue_Compat timeline=f.view.world.timeline;
    CHECK(dm1_v1_f0446_remove_cages_pc34(&f.view.world,0,1,1,2,0),"two cage-only square retirement");
    CHECK(!(f.squares[0][1*5+1]&DUNGEON_SQUARE_MASK_THING_LIST)&&!(f.squares[0][2*5]&DUNGEON_SQUARE_MASK_THING_LIST),"empty native square flags cleared");
    for(int col=0;col<10;col++)CHECK(f.columns[col]==before[col]-(col>1)-(col>2),"source cumulative columns and later-map base adjusted");
    CHECK(native_cages(1,2,2)==1&&!memcmp(&timeline,&f.view.world.timeline,sizeof(timeline)),"othermap owner and full timeline survive compact shifts");
    M11_Audio_Shutdown(&f.view.audioState);
    CHECK(setup(0),"setup repeated-square");timeline=f.view.world.timeline;
    CHECK(dm1_v1_f0446_remove_cages_pc34(&f.view.world,0,2,2,2,2),"same original coordinates deduplicated");
    CHECK(!native_cages(0,2,2)&&native_cages(0,2,1)==2&&!memcmp(&timeline,&f.view.world.timeline,sizeof(timeline)),"no double unlink or second-square deletion");
    M11_Audio_Shutdown(&f.view.audioState);
    CHECK(setup(1),"setup C14 predecessor");timeline=f.view.world.timeline;
    unsigned char projectilePayload[6];memcpy(projectilePayload,f.rawC14+2,6);
    unsigned short eventIndex=f.c14.eventIndex;
    CHECK(f.c14.next==thing(15,1),"C14 really precedes removed native cage");
    CHECK(dm1_v1_f0446_remove_cages_pc34(&f.view.world,0,2,2,2,1),"unlink behind source C14");
    CHECK(f.c14.next==THING_ENDOFLIST&&f.rawC14[0]==0xfe&&f.rawC14[1]==0xff,"source predecessor raw/decoded Next legitimately changes");
    CHECK(f.c14.eventIndex==eventIndex&&!memcmp(projectilePayload,f.rawC14+2,6)&&!memcmp(&timeline,&f.view.world.timeline,sizeof(timeline)),"C14 payload/EventIndex and whole timeline survive predecessor edit");
    return 1;
}
static int invalid_case(void)
{
    static struct Fixture before;
    CHECK(setup(0),"setup");f.rawC15[3*4+3]^=1; /* Second target disagrees, after first target is valid. */
    memcpy(&before,&f,sizeof(f));
    CHECK(!dm1_v1_f0446_remove_cages_pc34(&f.view.world,0,2,2,2,1),"reject inconsistent raw/decoded second target");
    CHECK(!memcmp(&before,&f,sizeof(f)),"both-square preflight leaves ALL state unchanged on rejection");
    return 1;
}
static int m11_case(void)
{
    CHECK(setup(0),"setup");
    /* Explicit source-policy input for a synthetic fixture, not media proof. */
    memcpy(f.view.bootAssetMd5,"fa6b1aa29e191418713bf2cda93d962e",33);
    f.view.sourceKind=M11_GAME_SOURCE_DIRECT_DUNGEON;memcpy(f.view.sourceId,"dm1",4);
    f.view.vblankTiming.pc34PitInputWait=1;
    CHECK(dm1_v1_f0446_source_program_admitted_pc34(f.view.bootAssetMd5)&&
          dm1_v1_f0446_source_program_admitted_pc34("f934d97e43e1ba6e5159839acbcd0611")&&
          !dm1_v1_f0446_source_program_admitted_pc34("unadmitted"),"explicit I34E/I34M admission only");
    CHECK(M11_GameView_TriggerNonMeleeActionByIndex(&f.view,0,DM1_ACTION_FUSE),"actual active M11 FUSE path");
    /* ENDGAME.C:819 draws one F0445 frame before :853 removes the cages.
     * F0445 needs a presented frame and its wait before the next step. */
    for(int frame=0;frame<40&&f.view.dm1Pc34F0446Step<1;frame++){
        static unsigned char screen[320*200];
        M11_GameView_Draw(&f.view,screen,320,200);
        (void)M11_GameView_AdvanceDm1Pc34EndgameClockMs(&f.view,60);
    }
    CHECK(f.view.dm1Pc34F0446Step==1&&f.view.dm1Pc34F0446Phase>0,"first F0445 frame ends and step 1 begins");
    /* Baseline runtime-only cleanup leaves these real native C050 owners.
     * Candidate F0446 may genuinely reuse freed C15 for its later bursts;
     * require no native C050, not impossible post-sequence Next=NONE. */
    CHECK(!native_cages(0,2,2)&&!native_cages(0,2,1),"actual FUSE frees native cages before source burst reuse");
    CHECK(native_cages(1,2,2)==1,"actual FUSE does not remove othermap cage");
    CHECK(f.view.gameWon&&f.view.world.gameWon,"actual FUSE owns GameWon before normal End");
    struct TimelineQueue_Compat afterFuse=f.view.world.timeline;
    struct DungeonProjectile_Compat afterProjectile=f.c14;unsigned char afterRaw[8];memcpy(afterRaw,f.rawC14,8);
    (void)M11_GameView_AdvanceIdleTick(&f.view);
    for(int frame=0;frame<5;frame++)(void)M11_GameView_AdvanceDm1Pc34EndgameClockMs(&f.view,17);
    CHECK(!memcmp(&afterFuse,&f.view.world.timeline,sizeof(afterFuse))&&
          !memcmp(&afterProjectile,&f.c14,sizeof(afterProjectile))&&!memcmp(afterRaw,f.rawC14,8),
          "actual after-GameWon M11 idle/VBlank path preserves pending queue and C14 indices");
    return 1;
}
int main(int argc,char **argv)
{
    int ok=argc==2&&!strcmp(argv[1],"m11")?m11_case():argc==2&&!strcmp(argv[1],"empty")?empty_and_duplicate_case():argc==2&&!strcmp(argv[1],"invalid")?invalid_case():owner_case();
    M11_Audio_Shutdown(&f.view.audioState);
    if(ok)puts("PASS F0446 native cage cleanup source-contract (synthetic only)");
    return ok?0:1;
}
