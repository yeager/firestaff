/* Actual public FUSE, synthetic compact native owners: HNM/escape and
 * F0446 deletion of other native groups. Neither original-media nor
 * complete-ending parity is established by this fixture. */
#include "m11_game_view.h"
#include "dm1_v1_endgame_system_pc34_compat.h"
#include "dm1_v1_c15_layout_pc34_compat.h"
#include "dm1_v1_c25_owner_receipt_pc34_compat.h"
#include "dm1_v1_creature_ai_behavior_pc34_compat.h"
#include <stdio.h>
#include <string.h>
unsigned short G2157_;
unsigned char *G2159_puc_Bitmap_Source,*G2160_puc_Bitmap_Destination;
#define CHECK(c,m) do{if(!(c)){fprintf(stderr,"FAIL %s:%d %s\n",__FILE__,__LINE__,m);return 0;}}while(0)
static struct Fixture {
    M11_GameViewState view;
    struct DungeonDatState_Compat dungeon;
    struct DungeonThings_Compat things;
    struct DungeonMapDesc_Compat map;
    struct DungeonMapTiles_Compat tiles;
    struct DungeonGroup_Compat groups[2];
    struct DungeonTextString_Compat text;
    unsigned char rawText[4];
    unsigned short textData[2];
    struct DungeonWeapon_Compat heldWeapon;
    unsigned char rawWeapon[4];
    struct DungeonExplosion_Compat c15[72];
    unsigned char squares[25],rawGroup[32],rawC15[72*4];
    unsigned short sft[20],columns[5];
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
    DM1_V1_VBlankTiming_ConfigurePc34(&f.view.vblankTiming);
    f.view.world.gameTick=f.view.world.timeline.nowTick=41;
    f.view.world.dungeon=&f.dungeon;f.view.world.things=&f.things;f.view.world.ownsDungeon=0;
    f.view.world.party.mapIndex=f.view.world.partyMapIndex=0;f.view.world.newPartyMapIndex=-1;
    f.view.world.party.mapX=f.view.world.party.mapY=2;f.view.world.party.direction=0;
    f.view.world.party.championCount=1;
    struct ChampionState_Compat *hero=f.view.world.party.champions;
    hero->present=1;hero->hp.current=hero->hp.maximum=100;hero->stamina.current=hero->stamina.maximum=100;
    hero->food=hero->water=-1;hero->actionIndex=255;hero->direction=0;memcpy(hero->name,"HALK",5);
    for(int i=0;i<CHAMPION_SLOT_COUNT;i++)hero->inventory[i]=THING_NONE;
    f.dungeon.loaded=f.dungeon.tilesLoaded=f.things.loaded=1;f.dungeon.header.mapCount=1;
    f.dungeon.maps=&f.map;f.dungeon.tiles=&f.tiles;
    f.map.width=f.map.height=5;f.map.creatureTypeCount=1;f.map.allowedCreatureTypes[0]=DM1_CREATURE_LORD_CHAOS_ID;
    f.tiles.squareData=f.squares;f.tiles.squareCount=25;memset(f.squares,DUNGEON_ELEMENT_CORRIDOR<<5,25);
    f.dungeon.columnsCumulativeSquareFirstThingCount=f.columns;f.dungeon.dungeonColumnCount=5;
    for(int i=0;i<20;i++)f.sft[i]=THING_NONE;
    f.things.squareFirstThings=f.sft;f.things.squareFirstThingCount=f.dungeon.header.squareFirstThingCount=20;
    f.things.groups=&f.groups[0];f.things.groupCount=f.things.thingCounts[4]=f.dungeon.header.thingCounts[4]=1;f.things.rawThingData[4]=f.rawGroup;
    f.groups[0].next=f.groups[0].slot=THING_ENDOFLIST;f.groups[0].creatureType=DM1_CREATURE_LORD_CHAOS_ID;f.groups[0].health[0]=10000;f.groups[0].cells=0xff;
    word(f.rawGroup,THING_ENDOFLIST);word(f.rawGroup+2,THING_ENDOFLIST);f.rawGroup[4]=DM1_CREATURE_LORD_CHAOS_ID;f.rawGroup[5]=0xff;word(f.rawGroup+6,10000);
    CHECK(F0514_DUNGEON_LinkThingToList_Compat(&f.dungeon,&f.things,thing(4,0),THING_ENDOFLIST,0,2,1),"real native Chaos chain");
    f.view.world.creatureAICount=f.view.world.pc34ActiveGroupSourceCount=1;
    struct CreatureAIState_Compat *ai=f.view.world.creatureAI;
    ai->reserved0=0;ai->creatureType=DM1_CREATURE_LORD_CHAOS_ID;ai->stateKind=AI_STATE_WANDER;
    ai->groupMapX=2;ai->groupMapY=1;ai->groupCells=0xff;
    f.view.world.pc34ActiveGroupSourceSlotValid[0]=1;f.view.world.pc34ActiveGroupSourceSlot[0]=3;
    f.things.explosions=f.c15;f.things.explosionCount=f.things.thingCounts[15]=f.dungeon.header.thingCounts[15]=72;f.things.rawThingData[15]=f.rawC15;
    for(int i=0;i<72;i++){f.c15[i].next=THING_NONE;word(f.rawC15+4*i,THING_NONE);}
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
    for(int c=0;c<4;c++)CHECK((f.rawGroup[6+2*c]|((unsigned)f.rawGroup[7+2*c]<<8))==f.groups[0].health[c],"raw/typed actual HP agree");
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
static int native_f0446_burst_owner(int type,int attack)
{
    int count=0;
    for(int i=0;i<f.view.world.timeline.count;i++){
        const struct TimelineEvent_Compat *e=f.view.world.timeline.events+i;
        if(e->kind!=TIMELINE_EVENT_EXPLOSION_ADVANCE||e->aux1!=type||
           e->fireAtTick!=f.view.world.gameTick+1||e->aux0<0||e->aux0>=EXPLOSION_LIST_CAPACITY)continue;
        const struct ExplosionInstance_Compat *live=f.view.world.explosions.entries+e->aux0;
        if(live->attack!=attack)continue;
        unsigned short owner=THING_NONE;
        CHECK(e->mapX==2&&e->mapY==1&&e->cell==0&&live->reserved0&&
              live->centered&&live->sourceC15Fingerprint==(unsigned)e->aux3&&
              dm1_v1_c25_owner_resolve_pc34(&f.dungeon,&f.things,e->aux4,0,2,1,0,
                  type,1,attack,&owner),"F0446 burst has its exact raw C15/fingerprint/native C25 owner");
        count++;
    }
    CHECK(count==1,"one newly created source F0213 burst, not an unowned presentation effect");
    return 1;
}
/* Drive the real F0128 -> F0065 -> PIT -> GameTime boundary, never
 * acknowledge a draw through a test-only API or mutate simulation state. */
static int complete_native_f0445(void)
{
    static unsigned char pixels[320*200];
    CHECK(f.view.dm1Pc34F0446Phase==1&&f.view.dm1Pc34F0446Step==0&&
          f.view.world.gameTick==41&&f.view.endgameFuseSequenceFrameReplayRemainingTicks==43,
          "trapped FUSE begins only the first source F0445");
    CHECK(!f.view.endgameFinalDelayTicks&&!f.view.endgameCalledWithTrue&&
          !f.view.endgameTextMessageDelayTicks&&!f.view.endgameFinalHandoffReady,
          "I34 native continuation excludes legacy text780/final600/F0444");
    CHECK(!f.view.actionDisabledTicks[0]&&f.view.world.party.champions[0].stamina.current==100&&
          f.view.actingChampionOrdinal==1&&!f.view.inventoryPanelActive,
          "F0446 closes inventory and retains the actor without resuming F0391/F0407 C11/stamina tail");
    CHECK(f.groups[0].creatureType==23&&f.rawGroup[4]==23&&f.groups[0].health[0]==321&&
          f.groups[0].cells==3&&f.view.world.creatureAI[0].groupCells==5&&
          f.groups[1].next==THING_ENDOFLIST,
          "first F0445 precedes Chaos preparation, morphs and other-group deletion");
    /* A real due timeline event is consumed before the second draw. */
    struct TimelineEvent_Compat due;memset(&due,0,sizeof(due));
    due.kind=TIMELINE_EVENT_DOOR_ANIMATE;due.fireAtTick=42;due.mapX=4;due.mapY=4;
    CHECK(F0721_TIMELINE_Schedule_Compat(&f.view.world.timeline,&due),"independent source timer due on the second F0445");
    unsigned heldRng=f.view.world.masterRng.seed;
    int heldTimers=f.view.world.timeline.count;
    CHECK(!M11_GameView_TriggerNonMeleeActionByIndex(&f.view,0,DM1_ACTION_FUSE)&&
          !M11_GameView_TriggerActionRow(&f.view,0)&&
          f.view.world.masterRng.seed==heldRng&&f.view.world.timeline.count==heldTimers,
          "the native non-returning owner rejects new action dispatch without RNG or timer mutation");
    unsigned previousHealth=10000;
    for(int step=0;step<43;step++){
        CHECK(f.view.dm1Pc34F0446Phase==1&&f.view.dm1Pc34F0446Step==step&&
              f.view.world.gameTick==41u+(unsigned)step&&
              f.view.dm1Pc34F0445DrawCount==(unsigned)step&&
              f.view.dm1Pc34F0445SoundFlushCount==(unsigned)step,
              "each actual source mutation yields before its own draw and time increment");
        CHECK(M11_GameView_AdvanceIdleTick(&f.view)==M11_GAME_INPUT_IGNORED&&
              f.view.world.gameTick==41u+(unsigned)step,"ordinary game-loop tail cannot run during F0446");
        if(step==0){
            CHECK(M11_GameView_AdvanceDm1Pc34EndgameClockMs(&f.view,1000)==M11_GAME_INPUT_REDRAW&&
                  f.view.world.gameTick==41&&f.view.dm1Pc34F0446Step==0,
                  "elapsed catch-up cannot cross a missing source draw");
        }else{
            CHECK(f.groups[0].health[0]<=previousHealth&&f.groups[0].health[0]>0,
                  "later Type-only morphs do not restore burst damage");
            previousHealth=f.groups[0].health[0];
            CHECK(f.groups[0].creatureType==f.rawGroup[4]&&
                  f.groups[0].creatureType==f.view.world.creatureAI[0].creatureType,
                  "every source frame uses the same native raw/decoded/active Type");
        }
        if(step==1){
            int stillDue=0;
            for(int i=0;i<f.view.world.timeline.count;i++){
                const struct TimelineEvent_Compat *e=f.view.world.timeline.events+i;
                if(e->kind==TIMELINE_EVENT_DOOR_ANIMATE&&e->fireAtTick==42&&e->mapX==4&&e->mapY==4)stillDue++;
            }
            CHECK(!stillDue,"F0261 consumes due events before second F0128 draw");
        }
        if(step>=2&&step<=7)CHECK(native_f0446_burst_owner(0,55+(step-2)*40),"native Fireball barrage owner");
        if(step>=9&&step<=14)CHECK(native_f0446_burst_owner(3,55+(step-9)*40),"native HNM barrage owner");
        if(step==39)CHECK(native_f0446_burst_owner(0,255)&&native_f0446_burst_owner(3,255),"both native final bursts precede F0445");
        M11_GameView_Draw(&f.view,pixels,320,200);
        CHECK(f.view.dm1Pc34F0446Phase==2&&
              f.view.dm1Pc34F0445DrawCount==(unsigned)step+1&&
              f.view.dm1Pc34F0445SoundFlushCount==(unsigned)step+1&&
              f.view.world.gameTick==41u+(unsigned)step,
              "actual raster draw precedes one F0065 flush, with time unchanged");
        CHECK(f.view.dm1Pc34PendingSound.pendingSoundIndex==-1,
              "F0065 has consumed the pending native source sound");
        memset(pixels,0xa5,sizeof(pixels));
        M11_GameView_Draw(&f.view,pixels,320,200);
        CHECK(f.view.dm1Pc34F0445FrameValid&&
              !memcmp(pixels,f.view.dm1Pc34F0445Frame,sizeof(pixels))&&
              f.view.dm1Pc34F0445DrawCount==(unsigned)step+1&&
              f.view.dm1Pc34F0445SoundFlushCount==(unsigned)step+1,
              "repaints reuse the source raster without another F0128/F0065 acknowledgement");
        if(step){
            unsigned wait=220u-f.view.vblankTiming.pc34PitAccumulatorMs;
            CHECK(M11_GameView_AdvanceDm1Pc34EndgameClockMs(&f.view,wait-1)==M11_GAME_INPUT_IGNORED&&
                  f.view.world.gameTick==41u+(unsigned)step,"fourth source PIT callback is still pending");
            CHECK(M11_GameView_AdvanceDm1Pc34EndgameClockMs(&f.view,1)==M11_GAME_INPUT_REDRAW,
                  "fourth PIT callback completes this F0445 only");
        }else CHECK(M11_GameView_AdvanceDm1Pc34EndgameClockMs(&f.view,0)==M11_GAME_INPUT_REDRAW,
                  "already elapsed first PIT wait completes only after drawing and sound");
        CHECK(f.view.world.gameTick==42u+(unsigned)step,"each F0445 advances GameTime exactly once");
    }
    CHECK(f.view.dm1Pc34F0446Phase==3&&f.view.dm1Pc34F0446Step==43&&
          f.view.dm1Pc34F0445DrawCount==43&&f.view.dm1Pc34F0445SoundFlushCount==43&&
          f.view.endgameFuseSequenceTotalUpdateTicks==43&&
          f.view.endgameFuseSequenceFrameReplayRemainingTicks==0&&f.view.endgameFinalHandoffReady,
          "43 source updates reach the separate F0666/END continuation");
    CHECK(M11_GameView_AdvanceDm1Pc34EndgameClockMs(&f.view,1000)==M11_GAME_INPUT_IGNORED&&
          f.view.world.gameTick==84,"native handoff cannot fall into legacy replay or final600");
    return 1;
}
/* ENDGAME.C F0446 calls F0189 for other squares, without F0188 loot.
 * Include stale inactive health words and independent source-slot history:
 * unlinking only the map/AI row must fail these native lifetime checks. */
static int actual_native_cleanup(const char* graphicsMd5)
{
    CHECK(setup(graphicsMd5),"cleanup setup");
    /* Party-map raw Cells/direction are C04 storage, not ACTIVE_GROUP
     * overlay values. Deliberately keep them distinct before F0446 setup. */
    f.groups[0].cells=f.rawGroup[5]=3;
    f.groups[0].direction=1;f.groups[0].doNotDiscard=1;word(f.rawGroup+14,0x4d90);
    f.groups[0].health[0]=321;word(f.rawGroup+6,321);
    for(int h=1;h<4;h++){f.groups[0].health[h]=(unsigned short)(40+h);word(f.rawGroup+6+h*2,40+h);}
    f.view.world.creatureAI[0].groupCells=5;
    f.view.world.creatureAI[0].groupDirection=0xe4;
    f.view.inventoryPanelActive=1;f.view.dm1InventoryChampionOrdinal=1;
    struct DungeonGroup_Compat *victim=&f.groups[1];
    unsigned char *raw=f.rawGroup+16;
    f.things.groupCount=f.things.thingCounts[4]=f.dungeon.header.thingCounts[4]=2;
    victim->next=THING_ENDOFLIST;victim->slot=thing(5,0);
    f.heldWeapon.next=THING_ENDOFLIST;f.heldWeapon.type=1;
    word(f.rawWeapon,THING_ENDOFLIST);word(f.rawWeapon+2,1);
    f.things.weapons=&f.heldWeapon;
    f.things.weaponCount=f.things.thingCounts[5]=f.dungeon.header.thingCounts[5]=1;
    f.things.rawThingData[5]=f.rawWeapon;
    victim->creatureType=6;victim->cells=8;victim->count=1;
    victim->health[0]=30;victim->health[1]=40;victim->health[2]=90;victim->health[3]=91;
    word(raw,THING_ENDOFLIST);word(raw+2,thing(5,0));raw[4]=6;raw[5]=8;
    for(int i=0;i<4;i++)word(raw+6+i*2,victim->health[i]);
    word(raw+14,1u<<5);
    CHECK(F0514_DUNGEON_LinkThingToList_Compat(&f.dungeon,&f.things,thing(4,1),THING_ENDOFLIST,0,0,0),"second native C04 owner");
    f.view.world.creatureAICount=f.view.world.pc34ActiveGroupSourceCount=2;
    struct CreatureAIState_Compat *ai=&f.view.world.creatureAI[1];
    ai->reserved0=1;ai->creatureType=6;ai->groupCells=8;
    f.view.world.pc34ActiveGroupSourceSlotValid[1]=1;
    f.view.world.pc34ActiveGroupSourceSlot[1]=7;
    f.view.world.pc34ActiveGroupHistory[1].valid=1;
    f.view.world.pc34ActiveGroupHistory[1].groupThingIndex=1;
    struct TimelineEvent_Compat reaction;memset(&reaction,0,sizeof(reaction));
    reaction.kind=TIMELINE_EVENT_CREATURE_REACTION;reaction.fireAtTick=1000;
    reaction.aux0=1;reaction.aux1=6;reaction.aux2=37;reaction.aux4=0x100;
    CHECK(F0721_TIMELINE_Schedule_Compat(&f.view.world.timeline,&reaction),"native future C37 on deleted square");
    reaction.aux0=0;reaction.aux2=32;
    CHECK(F0721_TIMELINE_Schedule_Compat(&f.view.world.timeline,&reaction),"F0181 deletes by coordinate, not group id");
    struct TimelineEvent_Compat unrelated;memset(&unrelated,0,sizeof(unrelated));
    unrelated.kind=TIMELINE_EVENT_DOOR_ANIMATE;unrelated.fireAtTick=1000;
    CHECK(F0721_TIMELINE_Schedule_Compat(&f.view.world.timeline,&unrelated),"unrelated timer on the same square");
    struct TickResult_Compat rejected;memset(&rejected,0,sizeof(rejected));
    unsigned seed=f.view.world.masterRng.seed;int queued=f.view.world.timeline.count;
    raw[4]=7;
    CHECK(!F0189_ORCH_DeleteGroup_Compat(&f.view.world,0,0,0,&rejected),"reject mismatched raw/typed native type before mutation");
    CHECK(victim->health[0]==30&&victim->health[1]==40&&victim->next==THING_ENDOFLIST&&
          raw[4]==7&&f.view.world.masterRng.seed==seed&&f.view.world.timeline.count==queued&&
          F0511_DUNGEON_GetSquareFirstThing_Compat(&f.dungeon,&f.things,0,0,0)==thing(4,1),
          "invalid native deletion preserves its existing physical, health, RNG and timer state");
    raw[4]=6;
    CHECK(cage(3,3,1),"fourth native cage traps Chaos");
    CHECK(M11_GameView_TriggerNonMeleeActionByIndex(&f.view,0,DM1_ACTION_FUSE),"actual trapped public FUSE");
    CHECK(f.view.gameWon&&f.view.world.gameWon,"actual F0446 continuation admitted");
    CHECK(complete_native_f0445(),"actual ordered F0445 source updates reach cleanup");
    CHECK(f.groups[0].creatureType==DM1_CREATURE_GREY_LORD_ID&&
          f.rawGroup[4]==DM1_CREATURE_GREY_LORD_ID&&
          f.view.world.creatureAI[0].creatureType==DM1_CREATURE_GREY_LORD_ID,
          "F0446 Type writes reach the same raw C04, decoded and active group");
    CHECK(f.groups[0].health[0]>0&&f.groups[0].health[0]<=10000&&
          f.groups[0].health[0]==(unsigned)(f.rawGroup[6]|((unsigned)f.rawGroup[7]<<8)),
          "native burst damage preserves raw/decoded Health[0] after one preparation");
    for(int h=1;h<4;h++)CHECK(f.groups[0].health[h]==40+h&&
          f.rawGroup[6+h*2]==40+h&&f.rawGroup[7+h*2]==0,
          "Chaos preparation does not clear unrelated health words");
    CHECK(f.groups[0].cells==3&&f.rawGroup[5]==3&&f.groups[0].direction==1&&
          f.rawGroup[14]==0x90&&f.rawGroup[15]==0x4d&&
          f.view.world.creatureAI[0].groupCells==0xff&&
          f.view.world.creatureAI[0].groupDirection==2,
          "F0146/F0148 prepare only the current-map overlay and preserve C04 storage bits");
    CHECK(victim->next==THING_NONE&&raw[0]==0xff&&raw[1]==0xff,"F0189 frees both decoded/raw C04 Next, not just the map link");
    CHECK(victim->slot==thing(5,0)&&raw[2]==0&&raw[3]==0x14&&
          f.heldWeapon.next==THING_ENDOFLIST&&f.heldWeapon.type==1&&
          f.rawWeapon[0]==0xfe&&f.rawWeapon[1]==0xff&&f.rawWeapon[2]==1&&f.rawWeapon[3]==0,
          "F0189 preserves nonempty Slot and native weapon instead of applying F0188 loot behavior");
    for(int i=0;i<4;i++)CHECK(victim->health[i]==0&&raw[6+i*2]==0&&raw[7+i*2]==0,"F0189 clears all four native health words");
    CHECK(F0511_DUNGEON_GetSquareFirstThing_Compat(&f.dungeon,&f.things,0,0,0)==THING_ENDOFLIST,"physical C04 owner retired");
    CHECK(f.view.world.creatureAICount==1&&f.view.world.pc34ActiveGroupSourceCount==2&&
          f.view.world.creatureAI[0].reserved0==0&&f.view.world.pc34ActiveGroupSourceSlot[0]==3&&
          !f.view.world.pc34ActiveGroupSourceSlotValid[1]&&!f.view.world.pc34ActiveGroupHistory[1].valid,
          "retire only the other group source slot/history; retain source storage capacity and Grey Lord owner");
    int retained=0;
    for(int i=0;i<f.view.world.timeline.count;i++){
        const struct TimelineEvent_Compat *e=&f.view.world.timeline.events[i];
        CHECK(!(e->kind==TIMELINE_EVENT_CREATURE_REACTION&&e->mapIndex==0&&e->mapX==0&&e->mapY==0&&e->aux2>=29&&e->aux2<=41),"F0181 retires source-coordinate C29..41");
        if(e->kind==TIMELINE_EVENT_DOOR_ANIMATE&&e->fireAtTick==1000&&e->mapX==0&&e->mapY==0)retained++;
    }
    CHECK(retained==1,"unrelated native timer retained");
    struct TickResult_Compat noop;memset(&noop,0,sizeof(noop));
    unsigned tick=f.view.world.gameTick;seed=f.view.world.masterRng.seed;queued=f.view.world.timeline.count;
    CHECK(F0189_ORCH_DeleteGroup_Compat(&f.view.world,0,0,0,&noop),"source no-group deletion is a successful no-op");
    CHECK(!F0189_ORCH_DeleteGroup_Compat(&f.view.world,-1,0,0,&noop),"invalid map is failure");
    CHECK(f.view.world.gameTick==tick&&f.view.world.masterRng.seed==seed&&
          f.view.world.timeline.count==queued&&f.view.world.creatureAICount==1,"no-op/rejected calls preserve live clocks and owners");
    return 1;
}
static int actual_fuse(const char* mode,const char* graphicsMd5)
{
    if(!strcmp(mode,"cleanup"))return actual_native_cleanup(graphicsMd5);
    CHECK(setup(graphicsMd5),"setup");CHECK(reaction_count()==0,"no fixture-installed C37");
    if(!strcmp(mode,"ending_text")){
        /* An A-prefixed message at (0,0) would be printed by MEDIA130.
         * PC34 I34E/I34M instead use MEDIA707 and must not walk it. */
        f.text.next=THING_ENDOFLIST; f.text.textDataWordOffset=0;
        word(f.rawText,THING_ENDOFLIST);
        f.textData[0]=(unsigned short)((0<<10)|(5<<5)|8);
        f.textData[1]=(unsigned short)((31<<10)|(31<<5)|31);
        f.things.textStrings=&f.text; f.things.textStringCount=1;
        f.things.textData=f.textData; f.things.textDataWordCount=2;
        f.things.rawThingData[THING_TYPE_TEXTSTRING]=f.rawText;
        f.things.thingCounts[THING_TYPE_TEXTSTRING]=1;
        CHECK(F0514_DUNGEON_LinkThingToList_Compat(&f.dungeon,&f.things,
              thing(THING_TYPE_TEXTSTRING,0),THING_ENDOFLIST,0,0,0),"native text owner");
        CHECK(cage(3,3,1),"close sole escape");
        CHECK(M11_GameView_TriggerNonMeleeActionByIndex(&f.view,0,DM1_ACTION_FUSE),"trapped FUSE");
        CHECK(f.view.gameWon&&f.view.world.gameWon,"victory reached");
        CHECK(f.view.endgameTextMessageDelayTicks==0,"MEDIA707 skips MEDIA130 text wait");
        return 1;
    }
    CHECK(M11_GameView_TriggerNonMeleeActionByIndex(&f.view,0,DM1_ACTION_FUSE),"actual public M11 F0407 FUSE");
    CHECK(!f.view.gameWon&&!f.view.world.gameWon,"incomplete cage must escape, not fuse");
    CHECK(f.groups[0].health[0]>0&&f.groups[0].count==0,"actual living Chaos");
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
        if(!strcmp(mode,"cleanup"))
            printf("PASS actual M11 F0446 native C04/AI/C29..41 cleanup synthetic %s\n",edition?"I34M":"I34E");
        else
        printf("PASS actual M11 F0225 native HNM/continuation synthetic %s %s\n",edition?"I34M":"I34E",mode);
    }
    return 0;
}
