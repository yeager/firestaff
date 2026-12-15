/* Actual F0224/F0261 owners and M11 F0407, synthetic source records.
 * No ordinary native boot, original-game END or BUG0_23 parity claim. */
#include "memory_tick_orchestrator_pc34_compat.h"
#include "m11_game_view.h"
#include "dm1_v1_resident_tp_fixture.h"
#include "dm1_v1_c15_layout_pc34_compat.h"
#include "dm1_v1_action_xp_graphic560_pc34_compat.h"
#include "firestaff/dm1/v1/G0494_pc34_compat.h"
#include <stdio.h>
#include <string.h>
#define CHECK(x) do{if(!(x)){fprintf(stderr,"FAIL %d %s\n",__LINE__,#x);return 0;}}while(0)
static struct {
 struct GameWorld_Compat w;struct DungeonDatState_Compat d;struct DungeonThings_Compat t;
 struct DungeonMapDesc_Compat map;struct DungeonMapTiles_Compat tile;
 struct DungeonExplosion_Compat c15[33];struct DungeonWeapon_Compat rock[2];
 unsigned char raw15[132],rawRock[8],squares[3];unsigned short sft[4],columns[3];
} f;
static void word(unsigned char*p,unsigned v){p[0]=(unsigned char)v;p[1]=(unsigned char)(v>>8);}
static int setup(int capacity,int pool){
 memset(&f,0,sizeof(f));CHECK(F0881_WORLD_InitDefault_Compat(&f.w,1));
 f.w.dungeon=&f.d;f.w.things=&f.t;f.w.gameTick=100;memset(&f.w.party,0,sizeof(f.w.party));
 f.w.party.championCount=1;f.w.partyMapIndex=f.w.party.mapIndex=0;f.w.party.direction=1;
 struct ChampionState_Compat*h=&f.w.party.champions[0];h->present=1;h->hp.current=h->hp.maximum=100;
 h->stamina.current=h->stamina.maximum=100;h->mana.current=h->mana.maximum=50;
 h->direction=1;h->food=h->water=-1;h->actionIndex=255;strcpy((char*)h->name,"HALK");
 for(int i=0;i<CHAMPION_SLOT_COUNT;i++)h->inventory[i]=THING_NONE;
 for(int i=0;i<CHAMPION_ATTR_COUNT;i++)h->attributes[i]=50;
 f.d.loaded=f.d.tilesLoaded=1;f.d.header.mapCount=1;f.d.maps=&f.map;f.d.tiles=&f.tile;
 f.map.width=3;f.map.height=1;f.tile.squareData=f.squares;f.tile.squareCount=3;
 for(int i=0;i<3;i++)f.squares[i]=DUNGEON_ELEMENT_CORRIDOR<<5;
 f.squares[1]|=DUNGEON_SQUARE_MASK_THING_LIST;f.columns[2]=1;
 f.d.dungeonColumnCount=3;f.d.columnsCumulativeSquareFirstThingCount=f.columns;
 f.d.header.squareFirstThingCount=f.t.squareFirstThingCount=4;f.t.loaded=1;f.t.squareFirstThings=f.sft;
 f.sft[0]=THING_TYPE_WEAPON<<10;f.sft[1]=f.sft[2]=f.sft[3]=THING_NONE;
 for(int i=0;i<2;i++){f.rock[i].next=THING_ENDOFLIST;f.rock[i].type=30;word(f.rawRock+4*i,THING_ENDOFLIST);word(f.rawRock+4*i+2,30);}
 f.t.weapons=f.rock;f.t.weaponCount=f.t.thingCounts[5]=f.d.header.thingCounts[5]=2;f.t.rawThingData[5]=f.rawRock;
 memset(f.raw15,255,sizeof(f.raw15));
 for(int i=0;i<33;i++){f.c15[i].next=THING_NONE;f.c15[i].type=127;f.c15[i].attack=255;f.c15[i].centered=1;}
 f.t.explosions=f.c15;f.t.explosionCount=f.t.thingCounts[15]=f.d.header.thingCounts[15]=pool;f.t.rawThingData[15]=f.raw15;
 CHECK(F0730_TIMELINE_InitNativePC34_Compat(&f.w.timeline,100,capacity));return 1;
}
static int at(unsigned t){CHECK(t>=f.w.timeline.nowTick&&F0724_TIMELINE_Tick_Compat(&f.w.timeline,t-f.w.timeline.nowTick));f.w.gameTick=t;return 1;}
static int find(const struct GameWorld_Compat*w,int type,int start,int*p,struct DM1_Event_V1*s,struct TimelineEvent_Compat*e){
 while(F0732_TIMELINE_NativeNextSlot_Compat(&w->timeline,start,&start,s,e)){if(s->type==type){*p=start;return 1;}++start;}return 0;
}
static int sparse_same_cell_expiry(void){
 struct DM1_Event_V1 s;struct TimelineEvent_Compat e;struct TickResult_Compat r={0};struct RngState_Compat rng;
 int made,p;unsigned short first,second;CHECK(setup(16,3));
 for(int i=0;i<7;i++){CHECK(DM1_V1_F0230_ScheduleChampionHurtC20Pc34Compat(&f.w,0));}rng=f.w.masterRng;
 CHECK(DM1_PC34_C24CreateFluxcage(&f.w,0,1,0,&made)&&made&&find(&f.w,24,0,&p,&s,&e)&&p==7);first=(unsigned short)e.aux2;
 CHECK(s.map_time==DM1_MAP_TIME_MAKE(0,200)&&!s.priority&&s.b_mapX==1&&!s.b_mapY&&
 s.c_cell==(unsigned char)first&&s.c_effect==(unsigned char)(first>>8)&&THING_GET_CELL(first)==0);
 CHECK(e.aux1==50&&!e.cell&&!e.aux4&&first==(THING_TYPE_EXPLOSION<<10)&&f.raw15[2]==50&&!f.raw15[3]&&
 !f.c15[0].centered&&!f.c15[0].attack&&!f.w.explosions.entries[e.aux0].centered&&!f.w.explosions.entries[e.aux0].attack&&
 f.w.explosions.entries[e.aux0].scheduledAtTick==200);
 for(int i=0;i<7;i++){CHECK(F0734_TIMELINE_NativeRemove_Compat(&f.w.timeline,i,NULL,NULL));}CHECK(p>f.w.timeline.count);
 CHECK(DM1_PC34_C24CreateFluxcage(&f.w,0,1,0,&made)&&made&&find(&f.w,24,0,&p,&s,&e)&&p==6);second=(unsigned short)e.aux2;
 CHECK(second==((THING_TYPE_EXPLOSION<<10)|1)&&f.c15[0].next==second&&f.c15[1].next==THING_ENDOFLIST&&!memcmp(&rng,&f.w.masterRng,sizeof(rng)));
 struct ExplosionCreateInput_Compat in={0};in.explosionType=C040_EXPLOSION_SMOKE;in.attack=110;in.mapX=1;in.currentTick=100;
 in.ownerKind=in.ownerIndex=in.creatorProjectileSlot=-1;CHECK(F0887_ORCH_CreateSourceExplosion_Compat(&f.w,&in,0));
 CHECK(at(199)&&F0887_ORCH_DispatchTimelineEvents_Compat(&f.w,&r)>0&&!f.w.pc34NativeTimelineFault&&f.w.timeline.count==2&&f.c15[2].next==THING_NONE);
 rng=f.w.masterRng;memset(&r,0,sizeof(r));CHECK(at(200)&&F0887_ORCH_DispatchTimelineEvents_Compat(&f.w,&r)==2&&
 !r.emissionCount&&!f.w.timeline.count&&!f.w.pc34NativeTimelineFault&&!memcmp(&rng,&f.w.masterRng,sizeof(rng)));
 CHECK(f.c15[0].next==THING_NONE&&f.c15[1].next==THING_NONE&&f.rock[0].next==THING_ENDOFLIST&&
 !f.w.explosions.entries[0].reserved0&&!f.w.explosions.entries[1].reserved0);return 1;
}
static int returned_cage_expiry(void)
{
 struct DM1_Event_V1 source;
 struct TimelineEvent_Compat event;
 struct TickResult_Compat result={0};
 struct F0267ThingMoveRequestPc34Compat move={0};
 struct F0267ThingMoveResultPc34Compat receipt;
 struct RngState_Compat rng;
 int made,slot;
 CHECK(setup(8,3)&&DM1_PC34_C24CreateFluxcage(&f.w,0,1,0,&made)&&made&&
       find(&f.w,24,0,&slot,&source,&event));
 move.thing=(unsigned short)event.aux2;
 move.sourceMapIndex=move.destinationMapIndex=0;
 move.sourceMapX=1;move.destinationMapX=2;
 CHECK(F0267_MOVE_MoveThingOnLoadedChain_Compat(&f.w,&move,&receipt)&&receipt.moved);
 move.sourceMapX=2;move.destinationMapX=1;
 CHECK(F0267_MOVE_MoveThingOnLoadedChain_Compat(&f.w,&move,&receipt)&&receipt.moved);
 CHECK(f.w.pc34MovedFluxcages[event.aux0].transportCount==2&&
       f.w.pc34MovedFluxcages[event.aux0].floorMapX==1);
 rng=f.w.masterRng;
 CHECK(at(200)&&F0887_ORCH_DispatchTimelineEvents_Compat(&f.w,&result)==1&&
       !f.w.pc34NativeTimelineFault&&!f.w.timeline.count);
 CHECK(f.c15[0].next==THING_NONE&&f.raw15[0]==255&&f.raw15[1]==255&&
       !f.w.explosions.entries[event.aux0].reserved0&&
       !f.w.pc34MovedFluxcages[event.aux0].active&&
       !memcmp(&rng,&f.w.masterRng,sizeof(rng))&&
       F0884_ORCH_SourceInputBoundaryReady_Compat(&f.w));
 return 1;
}
static int displaced_cage_expiry(void)
{
 struct DM1_Event_V1 source;
 struct TimelineEvent_Compat event;
 struct TickResult_Compat result={0};
 struct F0267ThingMoveRequestPc34Compat move={0};
 struct F0267ThingMoveResultPc34Compat receipt;
 struct RngState_Compat rng;
 int made,slot;
 CHECK(setup(8,3)&&DM1_PC34_C24CreateFluxcage(&f.w,0,1,0,&made)&&made&&
       find(&f.w,24,0,&slot,&source,&event));
 move.thing=(unsigned short)event.aux2;
 move.sourceMapIndex=move.destinationMapIndex=0;
 move.sourceMapX=1;move.destinationMapX=2;
 CHECK(F0267_MOVE_MoveThingOnLoadedChain_Compat(&f.w,&move,&receipt)&&receipt.moved);
 /* A later append gives the moved cage a successor. Freeing C15 at expiry
  * severs access to that successor without freeing the successor itself. */
 unsigned short tail=(THING_TYPE_WEAPON<<10)|1;
 CHECK(F0514_DUNGEON_LinkThingToList_Compat(&f.d,&f.t,tail,THING_ENDOFLIST,0,2,0)&&
       f.c15[0].next==tail&&f.rock[1].next==THING_ENDOFLIST);
 /* The old square retains its rock, the new square retains the cage head.
  * F0164 cannot find the moved cage at the old location. */
 CHECK(F0511_DUNGEON_GetSquareFirstThing_Compat(&f.d,&f.t,0,2,0)==(unsigned short)event.aux2&&f.rock[0].next==THING_ENDOFLIST);
 rng=f.w.masterRng;
 CHECK(at(200)&&F0887_ORCH_DispatchTimelineEvents_Compat(&f.w,&result)==1&&
       !f.w.pc34NativeTimelineFault&&!f.w.timeline.count);
 CHECK(F0511_DUNGEON_GetSquareFirstThing_Compat(&f.d,&f.t,0,2,0)==(unsigned short)event.aux2&&f.rock[0].next==THING_ENDOFLIST&&
       f.c15[0].next==THING_NONE&&f.raw15[0]==255&&f.raw15[1]==255&&
       f.rock[1].next==THING_ENDOFLIST&&
       !f.w.explosions.entries[event.aux0].reserved0&&
       !f.w.pc34MovedFluxcages[event.aux0].active&&
       !memcmp(&rng,&f.w.masterRng,sizeof(rng))&&
       F0884_ORCH_SourceInputBoundaryReady_Compat(&f.w));
 /* F0166 can reuse the freed C15 even while the old destination still
  * points at it. This alias is the source BUG0_23 consequence. */
 CHECK(DM1_PC34_C24CreateFluxcage(&f.w,0,0,0,&made)&&made);
 CHECK(f.c15[0].next==THING_ENDOFLIST&&f.c15[0].type==50&&
       F0511_DUNGEON_GetSquareFirstThing_Compat(&f.d,&f.t,0,2,0)==
           (unsigned short)event.aux2&&
       F0511_DUNGEON_GetSquareFirstThing_Compat(&f.d,&f.t,0,0,0)==
           (unsigned short)event.aux2);
 /* The new C24 expires at its own location. The old alias remains a
  * reference to the now-free slot, as in the original dungeon graph. */
 CHECK(at(300)&&F0887_ORCH_DispatchTimelineEvents_Compat(&f.w,&result)==1&&
       !f.w.pc34NativeTimelineFault&&!f.w.timeline.count&&
       f.c15[0].next==THING_NONE&&
       F0511_DUNGEON_GetSquareFirstThing_Compat(&f.d,&f.t,0,2,0)==
           (unsigned short)event.aux2&&
       F0884_ORCH_SourceInputBoundaryReady_Compat(&f.w));
 return 1;
}
static int limits_invalid(void){
 struct RngState_Compat rng;static struct TimelineQueue_Compat q;unsigned char raw[sizeof(f.raw15)];int made;
 CHECK(setup(8,2));rng=f.w.masterRng;
 f.squares[1]=(DUNGEON_ELEMENT_WALL<<5)|DUNGEON_SQUARE_MASK_THING_LIST;
 CHECK(DM1_PC34_C24CreateFluxcage(&f.w,0,1,0,&made)&&!made&&!f.w.timeline.count);
 f.squares[1]=(DUNGEON_ELEMENT_STAIRS<<5)|DUNGEON_SQUARE_MASK_THING_LIST;
 CHECK(DM1_PC34_C24CreateFluxcage(&f.w,0,1,0,&made)&&!made&&!memcmp(&rng,&f.w.masterRng,sizeof(rng)));
 CHECK(setup(1,2)&&DM1_V1_F0230_ScheduleChampionHurtC20Pc34Compat(&f.w,0));q=f.w.timeline;memcpy(raw,f.raw15,sizeof(raw));rng=f.w.masterRng;
 CHECK(!DM1_PC34_C24CreateFluxcage(&f.w,0,1,0,&made)&&!made&&f.w.pc34NativeTimelineFault&&
 !memcmp(&q,&f.w.timeline,sizeof(q))&&!memcmp(raw,f.raw15,sizeof(raw))&&!memcmp(&rng,&f.w.masterRng,sizeof(rng))&&f.rock[0].next==THING_ENDOFLIST);
 CHECK(setup(2,2));for(int i=0;i<2;i++){CHECK(DM1_PC34_C24CreateFluxcage(&f.w,0,1,0,&made)&&made);}
 q=f.w.timeline;memcpy(raw,f.raw15,sizeof(raw));rng=f.w.masterRng;
 CHECK(DM1_PC34_C24CreateFluxcage(&f.w,0,1,0,&made)&&!made&&!f.w.pc34NativeTimelineFault&&
 !memcmp(&q,&f.w.timeline,sizeof(q))&&!memcmp(raw,f.raw15,sizeof(raw))&&!memcmp(&rng,&f.w.masterRng,sizeof(rng)));
 /* Source geometry no-op precedes a full EVENT queue as well. */
 f.squares[1]=(DUNGEON_ELEMENT_WALL<<5)|DUNGEON_SQUARE_MASK_THING_LIST;
 CHECK(DM1_PC34_C24CreateFluxcage(&f.w,0,1,0,&made)&&!made&&!f.w.pc34NativeTimelineFault);
 f.squares[1]=(DUNGEON_ELEMENT_STAIRS<<5)|DUNGEON_SQUARE_MASK_THING_LIST;
 CHECK(DM1_PC34_C24CreateFluxcage(&f.w,0,1,0,&made)&&!made&&!f.w.pc34NativeTimelineFault);
 CHECK(setup(8,2));f.c15[0].next=THING_ENDOFLIST;CHECK(!DM1_PC34_C24CreateFluxcage(&f.w,0,1,0,&made)&&f.w.pc34NativeTimelineFault);
 CHECK(setup(40,33));for(int i=0;i<32;i++){CHECK(DM1_PC34_C24CreateFluxcage(&f.w,0,1,0,&made)&&made);}
 CHECK(!DM1_PC34_C24CreateFluxcage(&f.w,0,1,0,&made)&&!made&&f.w.pc34NativeTimelineFault&&f.w.timeline.count==32&&f.c15[32].next==THING_NONE);return 1;
}
static int game_won_consumption(int moved){
 static struct GameWorld_Compat clone,empty;static unsigned char wire[262144];
 struct DM1_Event_V1 s;struct TimelineEvent_Compat e;struct TickResult_Compat r={0};struct RngState_Compat rng;
 struct F0267ThingMoveRequestPc34Compat req={0};struct F0267ThingMoveResultPc34Compat move;
 int made,p,written=0;uint32_t hash,hash2;
 CHECK(setup(8,3)&&DM1_PC34_C24CreateFluxcage(&f.w,0,1,0,&made)&&made&&find(&f.w,24,0,&p,&s,&e));int host=e.aux0;
 req.thing=(unsigned short)e.aux2;req.sourceMapIndex=req.destinationMapIndex=0;req.sourceMapX=1;req.destinationMapX=2;
 if(moved){CHECK(F0267_MOVE_MoveThingOnLoadedChain_Compat(&f.w,&req,&move)&&move.moved&&f.w.pc34MovedFluxcages[host].active);}
 unsigned short next=f.c15[0].next;struct ExplosionInstance_Compat live=f.w.explosions.entries[host];
 f.w.gameWon=1;rng=f.w.masterRng;
 CHECK(at(200)&&F0887_ORCH_DispatchTimelineEvents_Compat(&f.w,&r)==1&&!f.w.pc34NativeTimelineFault);
 CHECK(!f.w.timeline.count&&f.c15[0].next==next&&f.c15[0].type==50&&
 !memcmp(&live,&f.w.explosions.entries[host],sizeof(live))&&!memcmp(&rng,&f.w.masterRng,sizeof(rng))&&
 f.w.pc34ConsumedFluxcages[host].owner.active&&!f.w.pc34MovedFluxcages[host].active&&
 F0884_ORCH_SourceInputBoundaryReady_Compat(&f.w)&&F0891_ORCH_WorldHash_Compat(&f.w,&hash));
 struct DM1ConsumedFluxcageEventPc34_Compat proof=f.w.pc34ConsumedFluxcages[host];
 CHECK(DM1_V1_F0230_ScheduleChampionHurtC20Pc34Compat(&f.w,0));
 CHECK(F0731_TIMELINE_NativeSlotLookup_Compat(&f.w.timeline,p,&s,&e)&&s.type==20&&
 !memcmp(&proof,&f.w.pc34ConsumedFluxcages[host],sizeof(proof)));
 /* Actual unrelated floor append/unlink changes C15.Next, not the C24
  * generation fingerprint or its frozen live owner. */
 int floor=moved?2:1;unsigned short rock=(THING_TYPE_WEAPON<<10)|1;
 CHECK(F0514_DUNGEON_LinkThingToList_Compat(&f.d,&f.t,rock,THING_ENDOFLIST,0,floor,0));
 CHECK(f.c15[0].next==rock&&F0891_ORCH_WorldHash_Compat(&f.w,&hash));clone=f.w;
 CHECK(F0891_ORCH_WorldHash_Compat(&clone,&hash2)&&hash==hash2&&F0884_ORCH_SourceInputBoundaryReady_Compat(&clone));
 CHECK(F0515_DUNGEON_UnlinkThingFromList_Compat(&f.d,&f.t,rock,THING_ENDOFLIST,0,floor,0));
 CHECK(f.c15[0].next==next&&F0891_ORCH_WorldHash_Compat(&f.w,&hash)&&
 !memcmp(&proof,&f.w.pc34ConsumedFluxcages[host],sizeof(proof)));
 CHECK(!F0897_WORLD_Serialize_Compat(&f.w,wire,sizeof(wire),&written));
 clone=f.w;clone.pc34ConsumedFluxcages[host].owner.floorMapX=0;
 CHECK(!F0891_ORCH_WorldHash_Compat(&clone,&hash2)&&!F0884_ORCH_SourceInputBoundaryReady_Compat(&clone));
 clone=f.w;memset(&clone.pc34ConsumedFluxcages[host],0,sizeof(proof));
 CHECK(!F0891_ORCH_WorldHash_Compat(&clone,&hash2)&&!F0884_ORCH_SourceInputBoundaryReady_Compat(&clone));
 /* Actual later F0267 refreshes witnessed floor position only. */
 req.sourceMapX=moved?2:1;req.destinationMapX=moved?1:2;
 CHECK(F0267_MOVE_MoveThingOnLoadedChain_Compat(&f.w,&req,&move)&&move.moved&&
 f.w.pc34ConsumedFluxcages[host].owner.floorMapX==req.destinationMapX&&
 !memcmp(&live,&f.w.explosions.entries[host],sizeof(live))&&F0891_ORCH_WorldHash_Compat(&f.w,&hash));
 CHECK(F0881_WORLD_InitDefault_Compat(&empty,2)&&F0897_WORLD_Serialize_Compat(&empty,wire,sizeof(wire),&written));
 clone=f.w;clone.dungeon=NULL;clone.things=NULL;clone.ownsDungeon=0;
 CHECK(F0898_WORLD_Deserialize_Compat(&clone,wire,written,NULL));struct DM1ConsumedFluxcageEventPc34_Compat zero={0};
 for(int i=0;i<EXPLOSION_LIST_CAPACITY;i++){CHECK(!memcmp(&clone.pc34ConsumedFluxcages[i],&zero,sizeof(zero)));}return 1;
}
static int actual_m11_action(int bound,int rawFull){
 static M11_GameViewState view;struct RngState_Compat rng;static struct TimelineQueue_Compat q;static struct PartyState_Compat party;
 struct DM1_Event_V1 s;struct TimelineEvent_Compat e;int p,made,ok=0;
 if(!setup(8,2))return 0;
 if(rawFull)for(int i=0;i<2;i++)if(!DM1_PC34_C24CreateFluxcage(&f.w,0,1,0,&made)||!made)return 0;
 M11_GameView_Init(&view);view.active=1;view.world=f.w;view.world.ownsDungeon=0;
 view.sourceKind=M11_GAME_SOURCE_BUILTIN_CATALOG;strcpy(view.sourceId,"dm1");
 strcpy(view.bootAssetMd5,bound?"fa6b1aa29e191418713bf2cda93d962e":"unknown");
 rng=view.world.masterRng;q=view.world.timeline;party=view.world.party;
 int acted=M11_GameView_TriggerNonMeleeActionByIndex(&view,0,DM1_ACTION_FLUXCAGE);
 if(!bound){ok=!acted&&view.world.pc34NativeTimelineFault&&view.world.gameTick==100&&
 !memcmp(&rng,&view.world.masterRng,sizeof(rng))&&!memcmp(&q,&view.world.timeline,sizeof(q))&&
 !memcmp(&party,&view.world.party,sizeof(party))&&f.rock[0].next==THING_ENDOFLIST;}
 else{
 int base=dm1_v1_graphic560_action_stamina_get_pc34(DM1_ACTION_FLUXCAGE);
 int spent=party.champions[0].stamina.current-view.world.party.champions[0].stamina.current;
 ok=acted&&!view.world.pc34NativeTimelineFault&&view.world.gameTick==101&&
 view.world.party.champions[0].actionIndex==DM1_ACTION_FLUXCAGE&&spent>=base&&spent<=base+1&&
 view.actionDisabledTicks[0]>0&&view.audioEventCount==0;
 if(!rawFull)ok=ok&&find(&view.world,24,0,&p,&s,&e)&&e.fireAtTick==200&&e.mapX==1&&!e.mapY&&e.aux1==50&&f.c15[0].next!=THING_NONE;
 else ok=ok&&view.world.timeline.count==3; /* two C24 and source F0330 C11 */
 }
 M11_GameView_Shutdown(&view);CHECK(ok);return 1;
}
/* Human-input F0389/F0391/F0407 path: a genuine raw/typed complete
 * Firestaff owns the hand. The compiled PC G0489 builds the offered rows;
 * neither an offered-list cache nor graphics pixels are fabricated. */
static int actual_m11_pointer_firestaff(void)
{
 static M11_GameViewState view;
 struct DM1_Event_V1 source;struct TimelineEvent_Compat event;
 unsigned char actions[3]={255,255,255};
 unsigned short staff=(THING_TYPE_WEAPON<<10)|1;
 int x,y,w,h,row=-1,physical,ok=0;
 CHECK(setup(8,2));
 f.rock[1].type=45;word(f.rawRock+6,45);
 f.w.party.champions[0].inventory[CHAMPION_SLOT_ACTION_HAND]=staff;
 M11_GameView_Init(&view);view.active=1;view.world=f.w;view.world.ownsDungeon=0;
 view.sourceKind=M11_GAME_SOURCE_BUILTIN_CATALOG;strcpy(view.sourceId,"dm1");
 strcpy(view.bootAssetMd5,"fa6b1aa29e191418713bf2cda93d962e");
#define POINTER_REQUIRE(c) do{if(!(c)){fprintf(stderr,"C24 Firestaff pointer failure line%d T%u\n",__LINE__,view.world.gameTick);goto done;}}while(0)
 POINTER_REQUIRE(M11_GameView_GetObjectIconIndexForThing(&view,staff)==28&&
     F0884_ORCH_SourceInputBoundaryReady_Compat(&view.world));
 POINTER_REQUIRE(M11_GameView_GetV1ActionIconCellZone(0,&x,&y,&w,&h));
 POINTER_REQUIRE(M11_GameView_HandlePointerButton(&view,x+w/2,y+h/2,M11_DM1_MOUSE_MASK_LEFT)==M11_GAME_INPUT_REDRAW);
 (void)M11_GameView_HandlePointerButtonRelease(&view,x+w/2,y+h/2,M11_DM1_MOUSE_MASK_LEFT);
 POINTER_REQUIRE(M11_GameView_GetActingChampionOrdinal(&view)==1&&
     M11_GameView_GetActingActionIndices(&view,actions));
 for(int i=0;i<3;i++)if(actions[i]==DM1_ACTION_FLUXCAGE)row=i;
 POINTER_REQUIRE(row==2&&actions[0]==27&&actions[1]==43&&view.world.gameTick==100);
 int stamina=view.world.party.champions[0].stamina.current;
 POINTER_REQUIRE(M11_GameView_GetV1ActionMenuRowZone(row,&x,&y,&w,&h));
 POINTER_REQUIRE(M11_GameView_HandlePointerButton(&view,x+w/2,y+h/2,M11_DM1_MOUSE_MASK_LEFT)==M11_GAME_INPUT_REDRAW);
 (void)M11_GameView_HandlePointerButtonRelease(&view,x+w/2,y+h/2,M11_DM1_MOUSE_MASK_LEFT);
 int spent=stamina-view.world.party.champions[0].stamina.current;
 int base=dm1_v1_graphic560_action_stamina_get_pc34(DM1_ACTION_FLUXCAGE);
 POINTER_REQUIRE(!view.world.pc34NativeTimelineFault&&view.world.gameTick==101&&
     view.world.party.champions[0].inventory[CHAMPION_SLOT_ACTION_HAND]==staff&&
     f.rock[1].type==45&&f.rock[1].next==THING_ENDOFLIST&&
     view.world.party.champions[0].actionIndex==DM1_ACTION_FLUXCAGE&&
     view.actionDisabledTicks[0]>0&&spent>=base&&spent<=base+1&&
     find(&view.world,24,0,&physical,&source,&event)&&event.fireAtTick==200&&
     event.mapX==1&&!event.mapY&&event.aux2==(THING_TYPE_EXPLOSION<<10)&&
     source.type==24&&!source.priority&&source.c_cell==0&&source.c_effect==60&&
     f.rock[0].next==(unsigned short)event.aux2&&f.c15[0].next==THING_ENDOFLIST&&
     F0884_ORCH_SourceInputBoundaryReady_Compat(&view.world));
 ok=1;
done:
 M11_GameView_Shutdown(&view);
#undef POINTER_REQUIRE
 CHECK(ok);return 1;
}
/* Imported-layout fixture setup relocates an actual owner's host projection,
 * not its physical EVENT or source C15. The next allocation is genuine F0224. */
static int raw_identity_differs_from_host(void)
{
 struct DM1_Event_V1 source;struct TimelineEvent_Compat payload;
 int made,physical;uint32_t hash;
 CHECK(setup(8,3)&&DM1_PC34_C24CreateFluxcage(&f.w,0,1,0,&made)&&made&&
       find(&f.w,24,0,&physical,&source,&payload));
 f.w.explosions.entries[2]=f.w.explosions.entries[0];
 f.w.explosions.entries[2].slotIndex=2;
 memset(&f.w.explosions.entries[0],0,sizeof(f.w.explosions.entries[0]));
 payload.aux0=2;
 CHECK(F0737_TIMELINE_NativeUpdateSlot_Compat(&f.w.timeline,physical,&source,&payload,0)&&
       F0884_ORCH_SourceInputBoundaryReady_Compat(&f.w)&&F0891_ORCH_WorldHash_Compat(&f.w,&hash));
 CHECK(DM1_PC34_C24CreateFluxcage(&f.w,0,1,0,&made)&&made);
 CHECK(find(&f.w,24,physical+1,&physical,&source,&payload));
 CHECK(payload.aux0==0&&payload.aux2==((THING_TYPE_EXPLOSION<<10)|1)&&
       (source.c_cell|((unsigned)source.c_effect<<8))==(unsigned)payload.aux2&&
       f.c15[0].next==(unsigned)payload.aux2&&f.c15[1].type==50&&
       f.w.explosions.entries[0].slotIndex==0&&f.w.explosions.entries[2].reserved0&&
       F0884_ORCH_SourceInputBoundaryReady_Compat(&f.w));
 struct TickResult_Compat result={0};
 CHECK(at(200)&&F0887_ORCH_DispatchTimelineEvents_Compat(&f.w,&result)==2&&
       !f.w.pc34NativeTimelineFault&&!f.w.timeline.count&&
       f.c15[0].next==THING_NONE&&f.c15[1].next==THING_NONE&&
       !f.w.explosions.entries[0].reserved0&&!f.w.explosions.entries[2].reserved0);
 return 1;
}
static ResidentTpFixture chaos;
static struct DungeonExplosion_Compat chaosC15[4];
static unsigned char chaosRaw15[16];
static int reaction_count(const struct GameWorld_Compat *world)
{
 int total=0;
 for(int physical=0;physical<world->timeline.capacity;physical++)
  if(world->timeline.nativePool.events[physical].type==DM1_EVENT_REACTION_DANGER_ON_SQUARE)++total;
 return total;
}
/* Every cardinal target uses actual F0195 ACTIVE bootstrap and actual cages.
 * Two OTHER occupied cardinal squares, not two cages including the new one,
 * are the exact F0224 condition. */
static int chaos_cardinal_reaction(int side,int others)
{
 static const int dx[4]={0,-1,1,0},dy[4]={-1,0,0,1};
 struct TickResult_Compat result={0};struct RngState_Compat rng;
 struct DM1CreatureInfo_Compat info;int made,before;
 CHECK(rt_init(&chaos,0));
 CHECK(F0515_DUNGEON_UnlinkThingFromList_Compat(&chaos.dungeon,&chaos.things,
       THING_TYPE_TELEPORTER<<10,THING_ENDOFLIST,0,1,1));
 for(int square=0;square<9;square++)chaos.squares[0][square]=
       (DUNGEON_ELEMENT_CORRIDOR<<5)|(square==4?DUNGEON_SQUARE_MASK_THING_LIST:0);
 chaos.groups[0].creatureType=CREATURE_TYPE_LORD_CHAOS;rt_group_raw(&chaos,0);
 chaos.maps[0].allowedCreatureTypes[0]=CREATURE_TYPE_LORD_CHAOS;
 for(int i=0;i<4;i++){memset(&chaosC15[i],0,sizeof(chaosC15[i]));chaosC15[i].next=THING_NONE;}
 memset(chaosRaw15,0,sizeof(chaosRaw15));
 for(int i=0;i<4;i++)rt_word(chaosRaw15+4*i,THING_NONE);
 chaos.things.explosions=chaosC15;chaos.things.rawThingData[15]=chaosRaw15;
 chaos.things.explosionCount=chaos.things.thingCounts[15]=chaos.dungeon.header.thingCounts[15]=4;
 CHECK(F0196_DM1_GROUP_InitializeActiveGroups_Compat(&chaos.world)&&
       F0730_TIMELINE_InitNativePC34_Compat(&chaos.world.timeline,100,16)&&
       F0195_DM1_GROUP_AddAllActiveGroupsWithResult_Compat(&chaos.world,&result)==1&&
       F0890d_ORCH_GetCreatureInfoForWorld_Compat(&chaos.world,CREATURE_TYPE_LORD_CHAOS,&info));
 for(int offset=1;offset<=others;offset++){
  int other=(side+offset)%4;
  CHECK(DM1_PC34_C24CreateFluxcage(&chaos.world,0,1+dx[other],1+dy[other],&made)&&made);
 }
 before=reaction_count(&chaos.world);rng=chaos.world.masterRng;
 CHECK(DM1_PC34_C24CreateFluxcage(&chaos.world,0,1+dx[side],1+dy[side],&made)&&made&&
       !chaos.world.pc34NativeTimelineFault&&!memcmp(&rng,&chaos.world.masterRng,sizeof(rng))&&
       reaction_count(&chaos.world)==before+(others==2));
 if(others==2){
  int p;struct DM1_Event_V1 source;struct TimelineEvent_Compat payload;
  struct DM1ActiveGroup_Compat history={0};
  CHECK(F0209_DM1_GROUP_ReadHistory_Compat(&chaos.world,0,&history));
  int movement=info.movementTicks==255?100:info.movementTicks;
  int delay=((movement+2)>>2)-(int)(unsigned char)(100-(unsigned char)history.lastMoveTime);
  if(delay<1)delay=1;
  CHECK(find(&chaos.world,DM1_EVENT_REACTION_DANGER_ON_SQUARE,0,&p,&source,&payload)&&
        source.priority==255-info.movementTicks&&source.b_mapX==1&&source.b_mapY==1&&
        !source.c_cell&&!source.c_effect&&payload.aux0==0&&
        payload.aux1==CREATURE_TYPE_LORD_CHAOS&&payload.aux2==DM1_EVENT_REACTION_DANGER_ON_SQUARE&&
        !payload.aux3&&source.map_time==DM1_MAP_TIME_MAKE(0,100u+(unsigned)delay)&&
        payload.fireAtTick==100u+(unsigned)delay);
 }
 return 1;
}
int main(void){
 if(!raw_identity_differs_from_host())return 1;
 for(int side=0;side<4;side++)for(int others=0;others<=3;others++)
  if(!chaos_cardinal_reaction(side,others))return 1;
 if(!sparse_same_cell_expiry()||!returned_cage_expiry()||!displaced_cage_expiry()||!limits_invalid()||!game_won_consumption(0)||!game_won_consumption(1)||
 !actual_m11_pointer_firestaff()||!actual_m11_action(0,0)||!actual_m11_action(1,0)||!actual_m11_action(1,1))return 1;
 puts("PASS native fresh C24/source expiry/GameWon receipts/actual M11 F0407");return 0;
}
