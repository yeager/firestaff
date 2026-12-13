/* Focused native C24/F0446 causal lifetime protocol, no media/ending claim.
 * Existing source-table fixture and public clock driver only. */
#define main retained_native_c24_component_main
#include "test_dm1_native_c24_fluxcage_pc34_compat.c"
#undef main
#include "dm1_v1_f0446_cage_cleanup_pc34_compat.h"
static int protocol_setup(int capacity,int pool){
 memset(&f,0,sizeof(f));CHECK(F0881_WORLD_InitDefault_Compat(&f.w,1));
 f.w.gameWon=1; /* Declared ending policy BEFORE native admission/producers. */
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
static int proof_count(int kind)
{
 int n=0;for(int i=0;i<EXPLOSION_LIST_CAPACITY;i++)n+=f.w.pc34ConsumedFluxcages[i].owner.active==kind;return n;
}
static int pending_reuse_move_pop(void)
{
 struct DM1_Event_V1 oldSource={0},newSource={0},actualSource={0};
 struct TimelineEvent_Compat oldEvent={0},newEvent={0},actualEvent={0};
 struct TickResult_Compat result={0};
 struct F0267ThingMoveRequestPc34Compat request={0};struct F0267ThingMoveResultPc34Compat moved;
 struct ExplosionInstance_Compat newLive;struct DM1MovedFluxcageTransportPc34_Compat newMoved;
 struct DungeonExplosion_Compat newTyped;unsigned char newRaw[4];struct RngState_Compat rng;
 int made=0,oldPhysical=-1,newPhysical=-1;unsigned short oldThing,newThing;
 CHECK(protocol_setup(128,3));
 CHECK(DM1_PC34_C24CreateFluxcage(&f.w,0,1,0,&made)&&made&&find(&f.w,24,0,&oldPhysical,&oldSource,&oldEvent));
 oldThing=(unsigned short)oldEvent.aux2;
 CHECK(DM1_PC34_C24RetireForF0446(&f.w,oldThing,0,1,0)&&proof_count(2)==1&&proof_count(1)==0);
 CHECK(f.c15[THING_GET_INDEX(oldThing)].next==THING_NONE&&!f.w.explosions.count&&
  F0731_TIMELINE_NativeSlotLookup_Compat(&f.w.timeline,oldPhysical,&actualSource,&actualEvent)&&
  !memcmp(&oldSource,&actualSource,sizeof(oldSource))&&!memcmp(&oldEvent,&actualEvent,sizeof(oldEvent)));
 /* The declared source clock driver uses F0724, just as ordinary End.
  * It never changes an EVENT or repairs a source owner. */
 CHECK(at(101)&&DM1_PC34_C24CreateFluxcage(&f.w,0,2,0,&made)&&made);
 for(int first=0,slot=-1;F0732_TIMELINE_NativeNextSlot_Compat(&f.w.timeline,first,&slot,&actualSource,&actualEvent);first=slot+1)
  if(actualSource.type==24&&actualEvent.fireAtTick==201&&actualEvent.mapX==2){newPhysical=slot;newSource=actualSource;newEvent=actualEvent;}
 CHECK(newPhysical>=0);newThing=(unsigned short)newEvent.aux2;
 CHECK(newThing==oldThing&&newEvent.aux0==oldEvent.aux0&&newPhysical!=oldPhysical);
 request.thing=newThing;request.sourceMapIndex=request.destinationMapIndex=0;
 request.sourceMapX=2;request.destinationMapX=1;
 CHECK(F0267_MOVE_MoveThingOnLoadedChain_Compat(&f.w,&request,&moved)&&moved.moved);
 CHECK(f.w.pc34MovedFluxcages[newEvent.aux0].active&&proof_count(2)==1&&
  F0884_ORCH_SourceInputBoundaryReady_Compat(&f.w));
 /* Capture the actual POST-move current-lifetime EVENT. Original BUG0_23
  * leaves C24 B.Location at2; the observed moved proof owns floorX1.
  * C25 retargets its EVENT, but this test intentionally uses a new C24. */
 CHECK(F0731_TIMELINE_NativeSlotLookup_Compat(&f.w.timeline,newPhysical,&newSource,&newEvent)&&
  newSource.type==DM1_EVENT_REMOVE_FLUXCAGE&&newEvent.mapIndex==0&&newEvent.mapX==2&&newEvent.mapY==0&&
  newEvent.fireAtTick==201&&newEvent.aux2==newThing&&
  newSource.b_mapX==2&&newSource.b_mapY==0&&
  f.w.pc34MovedFluxcages[newEvent.aux0].floorMapX==1);
 CHECK(F0731_TIMELINE_NativeSlotLookup_Compat(&f.w.timeline,oldPhysical,&actualSource,&actualEvent)&&
  !memcmp(&oldSource,&actualSource,sizeof(oldSource))&&!memcmp(&oldEvent,&actualEvent,sizeof(oldEvent)));
 /* Negative identity lives only in a World clone, never repairs gameplay. */
 {
  static struct GameWorld_Compat invalid;invalid=f.w;
  int record=-1;for(int i=0;i<EXPLOSION_LIST_CAPACITY;i++)if(invalid.pc34ConsumedFluxcages[i].owner.active==2)record=i;
  CHECK(record>=0);invalid.pc34ConsumedFluxcages[record].owner.physicalSlot=newPhysical;
  CHECK(!F0884_ORCH_SourceInputBoundaryReady_Compat(&invalid)&&F0884_ORCH_SourceInputBoundaryReady_Compat(&f.w));
 }
 newLive=f.w.explosions.entries[newEvent.aux0];newMoved=f.w.pc34MovedFluxcages[newEvent.aux0];
 newTyped=f.c15[THING_GET_INDEX(newThing)];memcpy(newRaw,f.raw15+4*THING_GET_INDEX(newThing),4);rng=f.w.masterRng;
 CHECK(at(200)&&F0887_ORCH_DispatchTimelineEvents_Compat(&f.w,&result)==1&&!f.w.pc34NativeTimelineFault);
 CHECK(proof_count(2)==0&&proof_count(1)==0&&f.w.timeline.count==1&&
  !memcmp(&newLive,&f.w.explosions.entries[newEvent.aux0],sizeof(newLive))&&
  !memcmp(&newMoved,&f.w.pc34MovedFluxcages[newEvent.aux0],sizeof(newMoved))&&
  !memcmp(&newTyped,&f.c15[THING_GET_INDEX(newThing)],sizeof(newTyped))&&
  !memcmp(newRaw,f.raw15+4*THING_GET_INDEX(newThing),4)&&!memcmp(&rng,&f.w.masterRng,sizeof(rng)));
 CHECK(F0731_TIMELINE_NativeSlotLookup_Compat(&f.w.timeline,newPhysical,&actualSource,&actualEvent)&&
  !memcmp(&newSource,&actualSource,sizeof(newSource))&&!memcmp(&newEvent,&actualEvent,sizeof(newEvent)));
 CHECK(at(201)&&F0887_ORCH_DispatchTimelineEvents_Compat(&f.w,&result)==1&&
  !f.w.pc34NativeTimelineFault&&proof_count(1)==1&&f.c15[THING_GET_INDEX(newThing)].next!=THING_NONE);
 CHECK(DM1_PC34_C24RetireForF0446(&f.w,newThing,0,1,0)&&
  !proof_count(1)&&!proof_count(2)&&!f.w.timeline.count&&!f.w.explosions.count&&
  f.c15[THING_GET_INDEX(newThing)].next==THING_NONE&&F0884_ORCH_SourceInputBoundaryReady_Compat(&f.w));
 puts("PASS pending free/reuse/move/old-pop and consumed-live free");return 1;
}
static int full_history(int keepEarlierLive)
{
 struct DM1_Event_V1 firstSource={0},source={0};struct TimelineEvent_Compat firstEvent={0},event={0};
 struct TickResult_Compat result={0};int made=0,firstPhysical=-1;
 static struct TimelineQueue_Compat beforeQueue;
 static struct DM1ConsumedFluxcageEventPc34_Compat beforeProofs[EXPLOSION_LIST_CAPACITY];
 unsigned char beforeRaw[sizeof(f.raw15)];struct RngState_Compat rng;
 CHECK(protocol_setup(128,3));
 if(keepEarlierLive){
  CHECK(DM1_PC34_C24CreateFluxcage(&f.w,0,2,0,&made)&&made&&find(&f.w,24,0,&firstPhysical,&firstSource,&firstEvent));
  CHECK(at(101));
 }
 /* Thirty-two actual births/retirements reuse one source/runtime slot on
  * the same tick. Payloads may be IDENTICAL; physical identity is essential. */
 for(int n=0;n<EXPLOSION_LIST_CAPACITY;n++) {
  int physical=-1;unsigned short thing=THING_NONE;
  CHECK(DM1_PC34_C24CreateFluxcage(&f.w,0,1,0,&made)&&made);
  for(int first=0,slot=-1;F0732_TIMELINE_NativeNextSlot_Compat(&f.w.timeline,first,&slot,&source,&event);first=slot+1)
   if(source.type==24&&event.mapX==1){physical=slot;thing=(unsigned short)event.aux2;}
  CHECK(physical>=0&&thing!=THING_NONE&&DM1_PC34_C24RetireForF0446(&f.w,thing,0,1,0)&&
   proof_count(2)==n+1&&!f.w.pc34NativeTimelineFault);
 }
 CHECK(proof_count(2)==32&&proof_count(1)==0);beforeQueue=f.w.timeline;
 memcpy(beforeProofs,f.w.pc34ConsumedFluxcages,sizeof(beforeProofs));memcpy(beforeRaw,f.raw15,sizeof(beforeRaw));rng=f.w.masterRng;
 CHECK(at(200));beforeQueue=f.w.timeline; /* Only canonical source clock differs. */
 int rc=F0887_ORCH_DispatchTimelineEvents_Compat(&f.w,&result);
 if(keepEarlierLive){
  CHECK(rc==-1&&f.w.pc34NativeTimelineFault&&
   !memcmp(&beforeQueue,&f.w.timeline,sizeof(beforeQueue))&&
   !memcmp(beforeProofs,f.w.pc34ConsumedFluxcages,sizeof(beforeProofs))&&
   !memcmp(beforeRaw,f.raw15,sizeof(beforeRaw))&&!memcmp(&rng,&f.w.masterRng,sizeof(rng))&&
   F0731_TIMELINE_NativeSlotLookup_Compat(&f.w.timeline,firstPhysical,&source,&event)&&
   !memcmp(&source,&firstSource,sizeof(source))&&!memcmp(&event,&firstEvent,sizeof(event)));
  puts("PASS full receipt pool rejects new live pop BEFORE event mutation");
 }else{
  CHECK(rc==32&&!f.w.pc34NativeTimelineFault&&!f.w.timeline.count&&!proof_count(2)&&!proof_count(1)&&
   !memcmp(beforeRaw,f.raw15,sizeof(beforeRaw))&&!memcmp(&rng,&f.w.masterRng,sizeof(rng)));
  puts("PASS full retired pool pops exact old events without new receipt allocation");
 }
 return 1;
}
static int wrong_retirement_owner(void)
{
 int made=0;struct TimelineQueue_Compat before;unsigned char rawBefore[sizeof(f.raw15)];
 CHECK(protocol_setup(16,3)&&DM1_PC34_C24CreateFluxcage(&f.w,0,1,0,&made)&&made);
 before=f.w.timeline;memcpy(rawBefore,f.raw15,sizeof(rawBefore));
 CHECK(!DM1_PC34_C24RetireForF0446(&f.w,(unsigned short)((THING_TYPE_EXPLOSION<<10)|1),0,1,0)&&
  f.w.pc34NativeTimelineFault&&!memcmp(&before,&f.w.timeline,sizeof(before))&&
  !memcmp(rawBefore,f.raw15,sizeof(rawBefore))&&!proof_count(1)&&!proof_count(2));
 puts("PASS wrong pre-free owner rejects without canonical mutation");return 1;
}
static int cleanup_preserves_moved_other_lifetime(void)
{
 struct DM1_Event_V1 oldSource={0},source={0};struct TimelineEvent_Compat oldEvent={0},event={0};
 struct F0267ThingMoveRequestPc34Compat request={0};struct F0267ThingMoveResultPc34Compat moved;
 struct ExplosionInstance_Compat liveBefore;struct DM1MovedFluxcageTransportPc34_Compat proofBefore;
 struct DungeonExplosion_Compat typedBefore;unsigned char rawBefore[4];
 int made=0,oldPhysical=-1,owners=0;unsigned short oldThing;
 CHECK(protocol_setup(64,3)&&DM1_PC34_C24CreateFluxcage(&f.w,0,1,0,&made)&&made&&
  find(&f.w,24,0,&oldPhysical,&oldSource,&oldEvent));
 oldThing=(unsigned short)oldEvent.aux2;
 request.thing=oldThing;request.sourceMapIndex=request.destinationMapIndex=0;
 request.sourceMapX=1;request.destinationMapX=2;
 CHECK(F0267_MOVE_MoveThingOnLoadedChain_Compat(&f.w,&request,&moved)&&moved.moved);
 CHECK(f.w.explosions.entries[oldEvent.aux0].mapX==1&&
  f.w.pc34MovedFluxcages[oldEvent.aux0].floorMapX==2);
 CHECK(DM1_PC34_C24CreateFluxcage(&f.w,0,1,0,&made)&&made);
 liveBefore=f.w.explosions.entries[oldEvent.aux0];proofBefore=f.w.pc34MovedFluxcages[oldEvent.aux0];
 typedBefore=f.c15[THING_GET_INDEX(oldThing)];memcpy(rawBefore,f.raw15+4*THING_GET_INDEX(oldThing),4);
 CHECK(dm1_v1_f0446_remove_cages_pc34(&f.w,0,1,0,0,0)&&!f.w.pc34NativeTimelineFault);
 CHECK(f.w.explosions.count==1&&proof_count(2)==1&&
  !memcmp(&liveBefore,&f.w.explosions.entries[oldEvent.aux0],sizeof(liveBefore))&&
  !memcmp(&proofBefore,&f.w.pc34MovedFluxcages[oldEvent.aux0],sizeof(proofBefore))&&
  !memcmp(&typedBefore,&f.c15[THING_GET_INDEX(oldThing)],sizeof(typedBefore))&&
  !memcmp(rawBefore,f.raw15+4*THING_GET_INDEX(oldThing),4)&&
  F0731_TIMELINE_NativeSlotLookup_Compat(&f.w.timeline,oldPhysical,&source,&event)&&
  !memcmp(&oldSource,&source,sizeof(source))&&!memcmp(&oldEvent,&event,sizeof(event)));
 unsigned short cursor=F0511_DUNGEON_GetSquareFirstThing_Compat(&f.d,&f.t,0,2,0);
 for(int steps=0;cursor!=THING_NONE&&cursor!=THING_ENDOFLIST&&steps<64;steps++){
  owners+=cursor==oldThing;cursor=F0512_DUNGEON_GetThingNext_Compat(&f.t,cursor);
 }
 CHECK(owners==1&&cursor==THING_ENDOFLIST&&F0884_ORCH_SourceInputBoundaryReady_Compat(&f.w));
 puts("PASS actual F0446 cleanup preserves other moved cage with stale runtime coordinates");return 1;
}
int main(void)
{
 return pending_reuse_move_pop()&&full_history(0)&&full_history(1)&&wrong_retirement_owner()&&
  cleanup_preserves_moved_other_lifetime()?0:1;
}
