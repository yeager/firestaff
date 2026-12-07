/* Actual public F0407/FUSE path, synthetic compact native owners.
 * Baseline moves Chaos directly but does not publish source F0180/C37.
 * This is not original-media or full-ending parity evidence. */
#include "m11_game_view.h"
#include "dm1_v1_endgame_system_pc34_compat.h"
#include "dm1_v1_c15_layout_pc34_compat.h"
#include "dm1_v1_c25_owner_receipt_pc34_compat.h"
#include "dm1_v1_creature_ai_behavior_pc34_compat.h"
#include "csb_v1_projectile_speed_pc34_compat.h"
#include <stdio.h>
#include <string.h>
unsigned short G2157_;
unsigned char *G2159_puc_Bitmap_Source,*G2160_puc_Bitmap_Destination;
#define CHECK(c,m) do{if(!(c)){fprintf(stderr,"FAIL %s:%d %s\n",__FILE__,__LINE__,m);return 0;}}while(0)
static struct Fixture {
    M11_GameViewState view;
    struct DungeonDatState_Compat dungeon;
    struct DungeonThings_Compat things;
    struct DungeonMapDesc_Compat maps[2];
    struct DungeonMapTiles_Compat tiles[2];
    struct DungeonGroup_Compat group;
    struct DungeonExplosion_Compat c15[72];
    struct DungeonProjectile_Compat c14[4];
    unsigned char squares[2][25],rawGroup[16],rawC15[72*4],rawC14[4*8];
    unsigned short sft[20],columns[10];
} f;
static void word(unsigned char *p,unsigned v){p[0]=(unsigned char)v;p[1]=(unsigned char)(v>>8);}
static unsigned short thing(int type,int index){return (unsigned short)((type<<10)|index);}
static int cage(int index,int x,int y)
{
    f.c15[index].next=THING_ENDOFLIST;f.c15[index].type=50;f.c15[index].attack=17;f.c15[index].centered=1;
    word(f.rawC15+4*index,THING_ENDOFLIST);f.rawC15[4*index+2]=50|128;f.rawC15[4*index+3]=17;
    CHECK(F0514_DUNGEON_LinkThingToList_Compat(&f.dungeon,&f.things,thing(15,index),THING_ENDOFLIST,0,x,y),"native cage link");
    struct ExplosionInstance_Compat *live=f.view.world.explosions.entries+index;
    live->reserved0=1;live->slotIndex=index;live->explosionType=50;live->attack=17;live->centered=1;live->mapX=x;live->mapY=y;
    live->sourceC15Fingerprint=dm1_v1_c24_fluxcage_owner_fingerprint_pc34(f.rawC15+4*index,4);
    ++f.view.world.explosions.count;
    struct TimelineEvent_Compat ev;memset(&ev,0,sizeof(ev));
    ev.kind=TIMELINE_EVENT_REMOVE_FLUXCAGE;ev.fireAtTick=700u+(unsigned)index;
    ev.mapX=x;ev.mapY=y;ev.aux0=index;ev.aux1=50;ev.aux2=thing(15,index);ev.aux3=(int)live->sourceC15Fingerprint;
    CHECK(F0721_TIMELINE_Schedule_Compat(&f.view.world.timeline,&ev),"initial loaded C24 owner");return 1;
}
static int setup(const char* graphicsMd5)
{
    memset(&f,0,sizeof(f));M11_GameView_Init(&f.view);f.view.active=1;
    memcpy(f.view.bootAssetMd5,graphicsMd5,33);
    f.view.sourceKind=M11_GAME_SOURCE_DIRECT_DUNGEON;memcpy(f.view.sourceId,"dm1",4);
    f.view.vblankTiming.pc34PitInputWait=1;
    f.view.world.gameTick=f.view.world.timeline.nowTick=38;
    f.view.world.dungeon=&f.dungeon;f.view.world.things=&f.things;f.view.world.ownsDungeon=0;
    f.view.world.party.mapIndex=f.view.world.partyMapIndex=0;f.view.world.newPartyMapIndex=-1;
    f.view.world.party.mapX=f.view.world.party.mapY=2;f.view.world.party.direction=0;
    f.view.world.party.championCount=1;
    struct ChampionState_Compat *hero=f.view.world.party.champions;
    hero->present=1;hero->hp.current=hero->hp.maximum=999;hero->stamina.current=hero->stamina.maximum=100;
    hero->food=hero->water=-1;hero->actionIndex=255;hero->direction=0;memcpy(hero->name,"HALK",5);
    for(int i=0;i<CHAMPION_SLOT_COUNT;i++)hero->inventory[i]=THING_NONE;
    f.dungeon.loaded=f.dungeon.tilesLoaded=f.things.loaded=1;f.dungeon.header.mapCount=2;
    f.dungeon.maps=f.maps;f.dungeon.tiles=f.tiles;
    for(int m=0;m<2;m++){
        f.maps[m].width=f.maps[m].height=5;f.maps[m].creatureTypeCount=1;
        f.maps[m].allowedCreatureTypes[0]=DM1_CREATURE_LORD_CHAOS_ID;
        f.tiles[m].squareData=f.squares[m];f.tiles[m].squareCount=25;
        memset(f.squares[m],DUNGEON_ELEMENT_CORRIDOR<<5,25);
    }
    f.dungeon.columnsCumulativeSquareFirstThingCount=f.columns;f.dungeon.dungeonColumnCount=10;
    for(int i=0;i<20;i++)f.sft[i]=THING_NONE;
    f.things.squareFirstThings=f.sft;f.things.squareFirstThingCount=f.dungeon.header.squareFirstThingCount=20;
    f.things.groups=&f.group;f.things.groupCount=f.things.thingCounts[4]=f.dungeon.header.thingCounts[4]=1;f.things.rawThingData[4]=f.rawGroup;
    f.group.next=f.group.slot=THING_ENDOFLIST;f.group.creatureType=DM1_CREATURE_LORD_CHAOS_ID;f.group.health[0]=10000;f.group.cells=0xff;
    word(f.rawGroup,THING_ENDOFLIST);word(f.rawGroup+2,THING_ENDOFLIST);f.rawGroup[4]=DM1_CREATURE_LORD_CHAOS_ID;f.rawGroup[5]=0xff;word(f.rawGroup+6,10000);
    CHECK(F0514_DUNGEON_LinkThingToList_Compat(&f.dungeon,&f.things,thing(4,0),THING_ENDOFLIST,0,2,1),"real native Chaos chain");
    f.view.world.creatureAICount=f.view.world.pc34ActiveGroupSourceCount=1;
    struct CreatureAIState_Compat *ai=f.view.world.creatureAI;
    ai->reserved0=0;ai->creatureType=DM1_CREATURE_LORD_CHAOS_ID;ai->stateKind=AI_STATE_WANDER;
    ai->groupMapX=2;ai->groupMapY=1;ai->groupCells=0xff;
    f.view.world.pc34ActiveGroupSourceSlotValid[0]=1;f.view.world.pc34ActiveGroupSourceSlot[0]=3;
    f.things.explosions=f.c15;f.things.explosionCount=f.things.thingCounts[15]=f.dungeon.header.thingCounts[15]=72;f.things.rawThingData[15]=f.rawC15;
    for(int i=0;i<72;i++){f.c15[i].next=THING_NONE;word(f.rawC15+4*i,THING_NONE);}
    f.things.projectiles=f.c14;f.things.projectileCount=f.things.thingCounts[14]=f.dungeon.header.thingCounts[14]=4;
    f.things.rawThingData[14]=f.rawC14;memset(f.rawC14,255,sizeof(f.rawC14));
    for(int i=0;i<4;i++){f.c14[i].next=f.c14[i].slot=f.c14[i].eventIndex=THING_NONE;f.c14[i].kineticEnergy=f.c14[i].attack=255;}
    /* Both baseline's runtime view and candidate's native view see exactly
     * W,N,S closed by genuine C050; E is the sole uncaged gap. This removes
     * selector RNG/scan differences from the owner regression. */
    CHECK(cage(0,1,1)&&cage(1,2,0)&&cage(2,2,2),"three source-shaped cage owners");return 1;
}
static int reaction_count(void)
{
    int count=0;
    for(int i=0;i<f.view.world.timeline.count;i++){
        const struct TimelineEvent_Compat *e=f.view.world.timeline.events+i;
        if(e->kind==TIMELINE_EVENT_CREATURE_REACTION&&e->aux0==0&&e->aux1==DM1_CREATURE_LORD_CHAOS_ID&&e->aux2==37&&e->fireAtTick==42&&e->mapIndex==0&&e->mapX==3&&e->mapY==1&&e->aux3==0&&(e->aux4&0x100))++count;
    }
    return count;
}
static int physical_and_projection(void)
{
    int count=0,xOwner=-1,yOwner=-1;
    for(int x=0;x<5;x++)for(int y=0;y<5;y++){
        unsigned short cursor=F0511_DUNGEON_GetSquareFirstThing_Compat(&f.dungeon,&f.things,0,x,y);int steps=0;
        while(cursor!=THING_NONE&&cursor!=THING_ENDOFLIST&&steps++<(1<<14)){
            if(THING_GET_TYPE(cursor)==THING_TYPE_GROUP&&THING_GET_INDEX(cursor)==0){++count;xOwner=x;yOwner=y;}
            cursor=F0512_DUNGEON_GetThingNext_Compat(&f.things,cursor);
        }
        CHECK(cursor==THING_ENDOFLIST&&steps<(1<<14),"valid physical chain");
    }
    CHECK(count==1&&f.view.world.creatureAICount==1,"unique physical and ACTIVE owner");
    CHECK(f.view.world.creatureAI[0].groupMapX==xOwner&&f.view.world.creatureAI[0].groupMapY==yOwner,"actual ACTIVE pose equals physical owner");
    for(int c=0;c<4;c++)CHECK((f.rawGroup[6+2*c]|((unsigned)f.rawGroup[7+2*c]<<8))==f.group.health[c],"raw/typed actual HP agree");
    return 1;
}
static int native_hnm(void)
{
    int count=0;
    for(int i=0;i<f.view.world.timeline.count;i++){
        const struct TimelineEvent_Compat *e=f.view.world.timeline.events+i;
        if(e->kind!=TIMELINE_EVENT_EXPLOSION_ADVANCE||e->aux1!=3)continue;
        CHECK(e->fireAtTick==42&&e->mapIndex==0&&e->mapX==2&&e->mapY==1&&e->cell==0,"native HNM original C25 T+1/cell0");
        CHECK(e->aux0>=0&&e->aux0<EXPLOSION_LIST_CAPACITY,"runtime C25 index");
        const struct ExplosionInstance_Compat *live=f.view.world.explosions.entries+e->aux0;
        unsigned short nativeThing=THING_NONE;
        CHECK(live->reserved0&&live->explosionType==3&&live->centered==1&&live->attack==255&&live->sourceC15Fingerprint,"source-owned HNM runtime mirror");
        CHECK(dm1_v1_c25_owner_resolve_pc34(&f.dungeon,&f.things,e->aux4,0,2,1,0,3,1,255,&nativeThing),"actual packed C15 owner independent of runtime index");
        CHECK(live->sourceC15Fingerprint==(unsigned)e->aux3,"native C25 fingerprint");++count;
    }
    CHECK(count==1,"exactly one native F0213 HNM C15/C25 owner (baseline lacks it)");return 1;
}
static unsigned read_word(const unsigned char* p){return p[0]|((unsigned)p[1]<<8);}
static int c14_queue_index(void)
{
    int found=-1;
    for(int i=0;i<f.view.world.timeline.count;i++)if(f.view.world.timeline.events[i].kind==TIMELINE_EVENT_PROJECTILE_MOVE&&f.view.world.timeline.events[i].aux0==0){if(found!=-1)return -2;found=i;}
    return found;
}
static int c14_live_owner(void)
{
    int index=c14_queue_index(),owners=0;
    const struct ProjectileInstance_Compat *live=f.view.world.projectiles.entries;
    CHECK(index>=0&&f.c14[0].eventIndex==index&&read_word(f.rawC14+6)==(unsigned)index,"C14 raw/typed physical queue index");
    CHECK(f.c14[0].next==read_word(f.rawC14)&&f.c14[0].slot==read_word(f.rawC14+2)&&f.c14[0].kineticEnergy==f.rawC14[4]&&f.c14[0].attack==f.rawC14[5],"C14 complete raw/typed payload");
    const struct TimelineEvent_Compat *event=f.view.world.timeline.events+index;
    CHECK(live->reserved3&&live->slotIndex==0&&live->reserved1==f.c14[0].slot,"runtime owns exact native C14");
    CHECK((unsigned)live->scheduledAtTick==event->fireAtTick&&live->mapIndex==event->mapIndex&&live->mapX==event->mapX&&live->mapY==event->mapY&&live->cell==event->cell,"runtime/event pose and due time");
    for(int m=0;m<2;m++)for(int x=0;x<5;x++)for(int y=0;y<5;y++){
        unsigned short cursor=F0511_DUNGEON_GetSquareFirstThing_Compat(&f.dungeon,&f.things,m,x,y);int steps=0;
        while(cursor!=THING_NONE&&cursor!=THING_ENDOFLIST&&steps++<(1<<14)){
            if(THING_GET_TYPE(cursor)==14&&THING_GET_INDEX(cursor)==0){CHECK(m==live->mapIndex&&x==live->mapX&&y==live->mapY&&THING_GET_CELL(cursor)==live->cell,"physical C14 pose");++owners;}
            cursor=F0512_DUNGEON_GetThingNext_Compat(&f.things,cursor);
        }
        CHECK(cursor==THING_ENDOFLIST&&steps<(1<<14),"valid physical list");
    }
    CHECK(owners==1,"unique physical C14");return 1;
}
static int genuine_pending_c49(void)
{
    struct ProjectileCreateInput_Compat input;int slot=-1;
    memset(&input,0,sizeof(input));csb_v1_projectile_speed_normalization_set(0);
    input.category=PROJECTILE_CATEGORY_MAGICAL;input.subtype=PROJECTILE_SUBTYPE_HARM_NON_MATERIAL;
    input.ownerKind=PROJECTILE_OWNER_CHAMPION;input.ownerIndex=0;input.associatedThing=0xff83;
    input.mapIndex=1;input.mapX=0;input.mapY=4;input.direction=1;input.cell=1;
    input.kineticEnergy=80;input.attack=40;input.stepEnergy=10;input.firstMoveGraceFlag=1;input.currentTick=38;
    CHECK(F0212_ORCH_CreateSourceProjectile_Compat(&f.view.world,&input,&slot)&&slot==0,"real native F0212 launch");
    for(int phase=0;phase<3;phase++)CHECK(M11_GameView_AdvanceIdleTick(&f.view)!=M11_GAME_INPUT_IGNORED,"real warmup input phase");
    CHECK(f.view.world.gameTick==41&&c14_live_owner(),"genuine pending owner at FUSE entry");
    int index=c14_queue_index();const struct TimelineEvent_Compat *event=f.view.world.timeline.events+index;
    CHECK(event->fireAtTick==42&&event->aux2==49&&THING_GET_TYPE(event->aux1)==14&&THING_GET_INDEX(event->aux1)==0,"real F0219 C49 continuation T42");
    return 1;
}
static int pending_order(unsigned short *hnmThing)
{
    int c37=-1,c25=-1;
    for(int i=0;i<f.view.world.timeline.count;i++){
        const struct TimelineEvent_Compat *event=f.view.world.timeline.events+i;
        if(event->fireAtTick!=42)continue;
        if(event->kind==TIMELINE_EVENT_CREATURE_REACTION&&event->aux0==0&&event->aux2==37)c37=i;
        if(event->kind==TIMELINE_EVENT_EXPLOSION_ADVANCE&&event->aux1==3){unsigned char priority;CHECK(dm1_v1_c25_owner_receipt_unpack_pc34(event->aux4,hnmThing,&priority)&&priority==0,"explicit native C25 receipt");c25=i;}
    }
    CHECK(c37>=0&&c25>=0&&c37<c25,"F0234 native C37 must precede C25 at same T42");
    CHECK(c14_queue_index()>=0&&c14_queue_index()<c37,"genuine preexisting C49 remains first; native C49 type precedes C37");
    return 1;
}
static int dispatch_and_lifetime(unsigned short hnmThing)
{
    int oldX=f.view.world.projectiles.entries[0].mapX;
    CHECK(f.view.world.projectiles.entries[0].cell==0&&f.view.world.projectiles.entries[0].direction==1,"source half-step entry vector");
    unsigned seed=f.view.world.masterRng.seed;
    CHECK(M11_GameView_AdvanceIdleTick(&f.view)!=M11_GAME_INPUT_IGNORED,"actual T42 source input phase");
    CHECK(f.view.world.gameTick==43&&f.view.lastTickResult.preTick==42&&f.view.lastTickResult.postTick==43,"actual source T42 dispatch completed");
    CHECK(c14_live_owner(),"C14 coherent after mixed event drain");
    /* PROJEXPL.C F0219:716-732: direction E(1), cell0 stays on
     * the same square and advances to cell1; it crosses a square only on
     * the alternating half-step. Off-party source requeue is +3. */
    CHECK(f.view.world.projectiles.entries[0].mapX==oldX&&f.view.world.projectiles.entries[0].cell==1&&f.view.world.projectiles.entries[0].scheduledAtTick==45,"actual off-party C49 half-step and requeue");
    int nativeIndex=THING_GET_INDEX(hnmThing),continuations=0;
    CHECK(f.c15[nativeIndex].next==THING_NONE&&read_word(f.rawC15+4*nativeIndex)==THING_NONE,"actual HNM C25 retired native C15");
    for(int i=0;i<f.view.world.timeline.count;i++){
        const struct TimelineEvent_Compat *event=f.view.world.timeline.events+i;
        CHECK(!(event->kind==TIMELINE_EVENT_EXPLOSION_ADVANCE&&event->aux1==3&&event->mapIndex==0&&event->mapX==2&&event->mapY==1),"original source HNM event consumed");
        if(event->kind==TIMELINE_EVENT_CREATURE_REACTION&&event->aux0==0){CHECK(event->fireAtTick>42,"original C37 consumed, not stranded overdue");++continuations;}
    }
    CHECK(continuations>0&&physical_and_projection(),"actual F0209 continuation and physical owner");
    printf("T42 actual drain seed %08x -> %08x C14next %d\n",seed,f.view.world.masterRng.seed,f.view.world.projectiles.entries[0].scheduledAtTick);
    int retired=0;
    for(int phase=0;phase<3*(80/10+1)+2;phase++){
        const struct ProjectileInstance_Compat *live=f.view.world.projectiles.entries;
        if(!live->reserved3||live->launchedAtTick!=38){retired=1;break;}
        CHECK(c14_live_owner(),"original C14 remains coherent before lifetime phase");
        CHECK(M11_GameView_AdvanceIdleTick(&f.view)!=M11_GAME_INPUT_IGNORED,"bounded genuine lifetime input phase");
    }
    const struct ProjectileInstance_Compat *live=f.view.world.projectiles.entries;
    if(!live->reserved3||live->launchedAtTick!=38)retired=1;
    CHECK(retired,"original flight reaches genuine retirement within finite map traversal");
    if(live->reserved3){CHECK(live->launchedAtTick>38&&c14_live_owner(),"genuine later slot reuse has a coherent new owner");}
    else{CHECK(f.c14[0].next==THING_NONE&&read_word(f.rawC14)==THING_NONE&&c14_queue_index()==-1,"retired C14 raw/typed and event owner gone");}
    return 1;
}
static int actual_fuse(const char* mode,const char* graphicsMd5)
{
    CHECK(setup(graphicsMd5),"setup");CHECK(reaction_count()==0,"no fixture-installed C37");
    CHECK(genuine_pending_c49(),"actual native flight producer before FUSE");
    struct DungeonProjectile_Compat c14Before=f.c14[0];
    struct ProjectileInstance_Compat flightBefore=f.view.world.projectiles.entries[0];
    struct TimelineEvent_Compat eventBefore=f.view.world.timeline.events[c14_queue_index()];
    CHECK(M11_GameView_TriggerNonMeleeActionByIndex(&f.view,0,DM1_ACTION_FUSE),"actual public M11 F0407 FUSE");
    CHECK(!f.view.gameWon&&!f.view.world.gameWon,"incomplete cage must escape, not fuse");
    CHECK(f.group.health[0]>0&&f.group.count==0,"actual living Chaos");
    CHECK(physical_and_projection(),"source physical ownership");
    /* F0884 ends OPEN input T41 by dispatching due T41, then increments
     * to42. Both newly published T42 owners are still pending here. This
     * asserts that source boundary, not a promise about later AI movement. */
    CHECK(f.view.world.gameTick==42,"one real F0407 input phase");
    if(strcmp(mode,"continuation"))CHECK(native_hnm(),"actual native HNM before escape");
    if(strcmp(mode,"hnm"))CHECK(reaction_count()==1,"actual F0180 C37 T42/zeroTicks at escape destination (baseline lacks it)");
    CHECK(f.view.dm1Pc34SourceSoundBound==1&&f.view.dm1Pc34SourceSoundRuntime.user==&f.view&&
          f.view.dm1Pc34SourceSoundRuntime.request&&f.view.dm1Pc34SourceSoundRuntime.flushPending,
          "actual edition binds native PC34 source sound context");
    CHECK(f.view.dm1Pc34PendingSound.pendingSoundIndex==-1&&f.view.dm1Pc34PendingSound.pendingSoundVolume==0&&f.view.audioEventCount>0,
          "actual F0065 source pending sound flushed");
    CHECK(f.view.world.pc34ActiveGroupSourceSlotValid[0]&&f.view.world.pc34ActiveGroupSourceSlot[0]==3,"source-slot owner survives");
    CHECK(c14_live_owner(),"C14 owner after FUSE publications");
    CHECK(!memcmp(&c14Before,f.c14,sizeof(c14Before))&&!memcmp(&flightBefore,f.view.world.projectiles.entries,sizeof(flightBefore))&&
          !memcmp(&eventBefore,&f.view.world.timeline.events[c14_queue_index()],sizeof(eventBefore)),"existing C14 payload/runtime/event preserved through FUSE");
    unsigned short hnmThing=THING_NONE;CHECK(pending_order(&hnmThing),"actual pending source event order");
    CHECK(dispatch_and_lifetime(hnmThing),"actual mixed drain and C14 lifetime");
    return 1;
}
int main(int argc,char **argv)
{
    static const char* graphics[2]={"fa6b1aa29e191418713bf2cda93d962e","f934d97e43e1ba6e5159839acbcd0611"};
    const char* mode=argc>1?argv[1]:"both";
    int first=0,last=2,ok=1;
    if(argc>2&&!strcmp(argv[2],"i34e"))last=1;
    else if(argc>2&&!strcmp(argv[2],"i34m"))first=1;
    else if(argc>2&&strcmp(argv[2],"both")){fprintf(stderr,"unknown edition\n");return 2;}
    for(int edition=first;edition<last;edition++){
        ok=actual_fuse(mode,graphics[edition]);M11_Audio_Shutdown(&f.view.audioState);
        if(!ok)return 1;
        printf("PASS actual M11 F0225 C37-before-C25 and C14 lifetime synthetic %s %s\n",edition?"I34M":"I34E",mode);
    }
    return 0;
}
