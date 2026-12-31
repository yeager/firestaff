/* DM1 source C30 attack-entry tests using constructed decoded inputs and
 * real paid casts. No original-media, native-bootstrap or campaign claim. */
#define main delayed_thud_existing_birth_main
#include "test_dm1_native_projectile_birth_pc34_compat.c"
#undef main
#include "m11_game_view.h"
#include "dm1_v1_f0267_group_physical_pc34_compat.h"
#include "firestaff/dm1/v1/G0494_pc34_compat.h"
#include "dm1_v1_projectile_impact_attack_f0216_pc34_compat.h"
#include "dm1_v1_creature_ai_behavior_pc34_compat.h"
#include "dm1_v1_action_xp_graphic560_pc34_compat.h"
#include "dm1_v1_c25_owner_receipt_pc34_compat.h"
#include <stdlib.h>
static int pressureResidents;
static unsigned pressureSeed=1;
static int thud_wall_heap;
static struct DungeonGroup_Compat thudGroup;
static unsigned char thudRawGroup[16];
static struct DungeonExplosion_Compat thudC15[4];
static unsigned char thudRaw15[16];
static struct DungeonJunk_Compat thudJunk[12];
static unsigned char thudRawJunk[48];
static struct DungeonWeapon_Compat thudWeapon;
static unsigned char thudRawWeapon[4];
static struct DungeonMapDesc_Compat thudMaps[2];
static struct DungeonMapTiles_Compat thudTiles[2];
static unsigned char thudSecondSquares[4];
static unsigned short thudColumns[4],thudHeads[8];
static void tw(unsigned char* p,unsigned v){p[0]=(unsigned char)v;p[1]=(unsigned char)(v>>8);}
static DM1RuntimeContext_Compat thud_context(void)
{
 DM1RuntimeContext_Compat c;memset(&c,0,sizeof(c));
 c.projectileSourceProfileBound=1;c.projectileSourceProfile=DM1_F0216_SOURCE_PC34;return c;
}
static int phase(struct GameWorld_Compat* w,unsigned tick,struct TickResult_Compat* r)
{
 DM1RuntimeContext_Compat c=thud_context();
 if(tick<w->gameTick||!F0724_TIMELINE_Tick_Compat(&w->timeline,tick-w->timeline.nowTick))return -1;
 w->gameTick=tick;memset(r,0,sizeof(*r));
 return F0887_ORCH_DispatchTimelineEventsWithContext_Compat(w,r,&c);
}
static int postpone_c37(struct GameWorld_Compat* w,int native)
{
 int found=0;
 for(int n=0;n<(native?w->timeline.capacity:w->timeline.count);n++) {
  struct DM1_Event_V1 s;struct TimelineEvent_Compat p;
  if(native){if(!F0731_TIMELINE_NativeSlotLookup_Compat(&w->timeline,n,&s,&p))continue;}
  else p=w->timeline.events[n];
  if(p.kind==TIMELINE_EVENT_CREATURE_REACTION&&p.aux2==37) {
   p.fireAtTick=1000;
   if(native){s.map_time=DM1_MAP_TIME_MAKE(DM1_MAP_TIME_MAP(s.map_time),1000);
    if(!F0737_TIMELINE_NativeUpdateSlot_Compat(&w->timeline,n,&s,&p,1))return 0;}
   else w->timeline.events[n]=p;
   found++;
  }
 }
 return found==1;
}
static void hero_input(struct GameWorld_Compat* w)
{
 w->gameTick=100;w->partyMapIndex=w->party.mapIndex=0;
 w->party.mapX=0;w->party.mapY=1;w->party.direction=0;
 w->party.championCount=1;w->party.activeChampionIndex=0;
 struct ChampionState_Compat* h=&w->party.champions[0];h->present=1;
 h->hp.current=h->hp.maximum=999;h->mana.current=h->mana.maximum=200;
 h->stamina.current=h->stamina.maximum=500;h->food=h->water=-1;h->cell=h->direction=0;
 for(int n=0;n<CHAMPION_SLOT_COUNT;n++)h->inventory[n]=THING_NONE;
 for(int n=0;n<CHAMPION_ATTR_COUNT;n++)h->attributes[n]=100;
 for(int n=0;n<20;n++)w->lifecycle.champions[0].skills20[n].experience=10000000;
}
static int drop_fixture(struct GameWorld_Compat* w,int native,int partial,int weapon,int capacity,int offparty)
{
 struct TickResult_Compat boot={0};
 if(!init_fixture(capacity,3))return 0;
 memset(thudC15,0,sizeof(thudC15));memset(thudRaw15,255,sizeof(thudRaw15));
 for(int n=0;n<4;n++){thudC15[n].next=THING_NONE;thudC15[n].type=127;thudC15[n].centered=1;thudC15[n].attack=255;}
 f.things.explosions=thudC15;f.things.explosionCount=f.things.thingCounts[15]=f.dungeon.header.thingCounts[15]=4;
 f.things.rawThingData[15]=thudRaw15;
 memset(thudJunk,0,sizeof(thudJunk));memset(thudRawJunk,0,sizeof(thudRawJunk));
 for(int n=0;n<12;n++){thudJunk[n].next=THING_NONE;tw(thudRawJunk+4*n,THING_NONE);}
 f.things.junks=thudJunk;f.things.junkCount=f.things.thingCounts[10]=f.dungeon.header.thingCounts[10]=12;
 f.things.rawThingData[10]=thudRawJunk;
 memset(&thudWeapon,0,sizeof(thudWeapon));memset(thudRawWeapon,0,sizeof(thudRawWeapon));
 thudWeapon.next=THING_ENDOFLIST;thudWeapon.type=2;tw(thudRawWeapon,THING_ENDOFLIST);tw(thudRawWeapon+2,2);
 f.things.weapons=&thudWeapon;f.things.weaponCount=f.things.thingCounts[5]=f.dungeon.header.thingCounts[5]=1;f.things.rawThingData[5]=thudRawWeapon;
 memset(&thudGroup,0,sizeof(thudGroup));memset(thudRawGroup,0,sizeof(thudRawGroup));
 thudGroup.next=THING_ENDOFLIST;thudGroup.slot=weapon?(5<<10):THING_ENDOFLIST;
 thudGroup.creatureType=(unsigned char)(pressureResidents?12:15);thudGroup.count=(unsigned char)(partial?1:0);thudGroup.cells=(unsigned char)(partial?14:255);
 thudGroup.health[0]=(unsigned short)(thud_wall_heap?1:partial?1:64);
 if(thud_wall_heap)thudGroup.cells=0;
 thudGroup.health[1]=(unsigned short)(partial?500:0);
 if(pressureResidents){
  thudGroup.count=(unsigned char)(pressureResidents-1);thudGroup.cells=0;
  /* CHAMPION.C F0326:2065 launches cell0 north. PROJEXPL.C F0218:
   * 717-733 moves the grace phase into the north tile at cell3; F0217:
   * 522-524 must find a resident there at the next collision check.
   * Declare the final quarter-size resident on cell3 BEFORE any input,
   * including smaller groups, rather than inventing a T102 impact. */
  for(int n=0;n<4;n++){
   thudGroup.health[n]=(unsigned short)(n<pressureResidents?4096:0);
   if(n<pressureResidents){int cell=n==pressureResidents-1?3:n;
    thudGroup.cells|=(unsigned char)(cell<<(2*n));}
  }
 }
 tw(thudRawGroup,thudGroup.next);tw(thudRawGroup+2,thudGroup.slot);thudRawGroup[4]=thudGroup.creatureType;thudRawGroup[5]=thudGroup.cells;
 for(int n=0;n<4;n++)tw(thudRawGroup+6+2*n,thudGroup.health[n]);
 tw(thudRawGroup+14,(unsigned)thudGroup.count<<5);
 f.things.groups=&thudGroup;f.things.groupCount=f.things.thingCounts[4]=f.dungeon.header.thingCounts[4]=1;f.things.rawThingData[4]=thudRawGroup;
 f.map.creatureTypeCount=1;f.map.allowedCreatureTypes[0]=thudGroup.creatureType;f.map.difficulty=1;
 f.squares[2]=(unsigned char)(DUNGEON_ELEMENT_WALL<<5);
 if(offparty||thud_wall_heap){
  thudMaps[0]=thudMaps[1]=f.map;thudTiles[0]=thudTiles[1]=f.tiles;
  memcpy(thudSecondSquares,f.squares,4);thudTiles[1].squareData=thudSecondSquares;
  for(int n=0;n<8;n++)thudHeads[n]=THING_NONE;
  memset(thudColumns,0,sizeof(thudColumns));f.dungeon.maps=thudMaps;f.dungeon.tiles=thudTiles;
  f.dungeon.header.mapCount=2;f.dungeon.dungeonColumnCount=4;f.dungeon.columnsCumulativeSquareFirstThingCount=thudColumns;
  /* Canonical PRE-INPUT source SFT: existing heads only on the group
   * square and, for the full heap, the other projectile's separate tile. */
  f.things.squareFirstThings=thudHeads;
  if(thud_wall_heap){
   f.squares[0]|=0x10;thudSecondSquares[3]|=0x10;
   thudHeads[0]=thudHeads[1]=THING_ENDOFLIST;
   thudColumns[0]=0;thudColumns[1]=thudColumns[2]=thudColumns[3]=1;
   f.dungeon.header.squareFirstThingCount=f.things.squareFirstThingCount=2;
  }else{
   thudSecondSquares[0]|=0x10;thudSecondSquares[1]|=0x10;
   thudHeads[0]=thudHeads[1]=THING_ENDOFLIST;
   thudColumns[0]=thudColumns[1]=thudColumns[2]=0;thudColumns[3]=2;
   f.dungeon.header.squareFirstThingCount=f.things.squareFirstThingCount=2;
  }
 }
 if(!F0514_DUNGEON_LinkThingToList_Compat(&f.dungeon,&f.things,4<<10,THING_ENDOFLIST,offparty?1:0,0,0))return 0;
 memset(w,0,sizeof(*w));w->dungeon=&f.dungeon;w->things=&f.things;
 if(!F0881_WORLD_InitDefault_Compat(w,pressureResidents?pressureSeed:1))return 0;
 hero_input(w);
 if(!(native?F0730_TIMELINE_InitNativePC34_Compat(&w->timeline,100,capacity):F0720_TIMELINE_Init_Compat(&w->timeline,100)))return 0;
 if(!native&&!F0720b_TIMELINE_SetCapacity_Compat(&w->timeline,capacity))return 0;
 if(!F0196_DM1_GROUP_InitializeActiveGroups_Compat(w))return 0;
 if(!offparty){
  if(F0195_DM1_GROUP_AddAllActiveGroupsWithResult_Compat(w,&boot)!=1||!postpone_c37(w,native))return 0;
  if(native){
   /* PRE-INPUT constructor boundary for the separately open F0183 rawalias
    * projection gap; no claim that this test fixes native first boot. */
   int a=-1;for(int n=0;n<w->creatureAICount;n++)if(w->creatureAI[n].reserved0==0)a=n;
   if(a<0||!w->pc34ActiveGroupSourceSlotValid[a])return 0;
   if(thud_wall_heap){if(thudRawGroup[5]!=w->pc34ActiveGroupSourceSlot[a])return 0;}
   else thudRawGroup[5]=(unsigned char)w->pc34ActiveGroupSourceSlot[a];
  }
 }
 return 1;
}
static void adopt(M11_GameViewState* v)
{
 M11_GameView_Init(v);v->active=1;v->world=f.world;v->world.ownsDungeon=0;
 v->sourceKind=M11_GAME_SOURCE_BUILTIN_CATALOG;strcpy(v->sourceId,"dm1");strcpy(v->bootAssetMd5,"fa6b1aa29e191418713bf2cda93d962e");
}
/* Independent source replay: no production comparator, heap extractor,
 * scheduler or RNG is called. Physical source history is the starting input.
 * MEDIA707's address OR is deliberately NOT a strict priority comparator. */
struct ThudSourceReplay {
 int count,capacity,first;
 uint32_t rng;int trackRng,c30Allowed,c30Seen,activeIndex,direction,aspect,behavior;
 int pairValid,pairSlot;uint32_t pairTick;
 unsigned char rawGroup[16],aspects[4];unsigned short health[4];
 int aiMap,aiX,aiY,aiCells,historyValid,historyGroup,historyX,historyY,historyLast;
 int championCount,championHP[CHAMPION_MAX_PARTY],championMana[CHAMPION_MAX_PARTY],championStamina[CHAMPION_MAX_PARTY];
 unsigned short heap[DM1_EVENT_MAX_COUNT],freeNext[DM1_EVENT_MAX_COUNT];
 struct DM1_Event_V1 events[DM1_EVENT_MAX_COUNT];
 int c15Type[4],c15Attack[4],c15Live[4];
 int sounds[DM1_EVENT_MAX_COUNT],soundCount,removed[DM1_EVENT_MAX_COUNT],removeCount;
};
static int thud_source_before(const struct ThudSourceReplay* q,int a,int b)
{
 const struct DM1_Event_V1* x=&q->events[a];const struct DM1_Event_V1* y=&q->events[b];
 unsigned tx=x->map_time&0xffffffu,ty=y->map_time&0xffffffu;
 if(tx!=ty)return tx<ty;
 if(x->type!=y->type)return x->type>y->type;
 return x->priority>y->priority||a<=b;
}
static void thud_source_repair(struct ThudSourceReplay* q,int at)
{
 int saved=q->heap[at],up=0;
 if(q->count==1)return;
 while(at>0){int parent=(at-1)/2;
  if(!thud_source_before(q,saved,q->heap[parent]))break;
  q->heap[at]=q->heap[parent];at=parent;up=1;
 }
 if(!up)while(2*at+1<q->count){int child=2*at+1;
  if(child+1<q->count&&thud_source_before(q,q->heap[child+1],q->heap[child]))child++;
  if(!thud_source_before(q,q->heap[child],saved))break;
  q->heap[at]=q->heap[child];at=child;
 }
 q->heap[at]=(unsigned short)saved;
}
/* F0237/F0181: arbitrary physical hole, replace-last/repair, LIFO free. */
static int thud_source_delete(struct ThudSourceReplay* q,int slot)
{
 int at=-1;
 for(int n=0;n<q->count;n++)if(q->heap[n]==slot){if(at>=0)return 0;at=n;}
 if(at<0||!q->events[slot].type)return 0;
 q->events[slot].type=0;q->freeNext[slot]=(unsigned short)q->first;q->first=slot;
 if(--q->count>at){q->heap[at]=q->heap[q->count];thud_source_repair(q,at);}
 return 1;
}
static int thud_source_pop(struct ThudSourceReplay* q,struct DM1_Event_V1* event)
{
 int slot;if(q->count<1)return -1;slot=q->heap[0];*event=q->events[slot];
 return thud_source_delete(q,slot)?slot:-1;
}
static unsigned thud_source_random(struct ThudSourceReplay* q)
{
 q->rng=q->rng*UINT32_C(0xBB40E62D)+11u;return (q->rng>>8)&65535u;
}
static int thud_source_insert(struct ThudSourceReplay* q,const struct DM1_Event_V1* event)
{
 int slot=q->first;
 /* F0238 fresh C38 or copied C25: neither family merges in F0652. */
 if(q->count>=q->capacity||slot<0||slot>=q->capacity)return 0;
 q->first=q->freeNext[slot];q->events[slot]=*event;
 q->heap[q->count++]=(unsigned short)slot;thud_source_repair(q,q->count-1);return 1;
}
/* Finite original GROUP.C F0209:2000,2024,2154–2199,2108–2128;
 * F0205:1592–1621, F0179:187–311, F0208:1820–1834. Not a generic AI model. */
static int thud_source_c30(struct ThudSourceReplay* q,const struct DM1_Event_V1* old,unsigned tick)
{
 struct DM1_Event_V1 next=*old;unsigned raw,turn,action,aspectTime,h,v,aspect;
 if(!q->c30Allowed||q->c30Seen++||old->type!=30||old->map_time!=DM1_MAP_TIME_MAKE(0,tick)||
  old->b_mapX||old->b_mapY||old->priority!=237||old->c_cell||old->c_effect)return 0;
 raw=thud_source_random(q); /* F0228 equal-X secondary direction (raw&2)+1. */
 if(((raw&2u)+1u)!=1u)return 0;
 if((thud_source_random(q)&3u)!=0)return 0; /* reaction roll0: NO F0200 */
 if((thud_source_random(q)&3u)!=0)return 0; /* move start North */
 /* Bounded geometry was captured: N/W outside, E wall, S live party.
  * F0202 finds no move, party-block guard enters ATTACK. F0181 scans
  * physical indices ascending, including non-root holes. */
 for(int n=0;n<q->capacity;n++)if(q->events[n].type>=29&&q->events[n].type<=41&&
  DM1_MAP_TIME_MAP(q->events[n].map_time)==0&&!q->events[n].b_mapX&&!q->events[n].b_mapY)
  if(!thud_source_delete(q,n))return 0;
 q->behavior=6;
 turn=(thud_source_random(q)&2u)+2u; /* opposite N/S: NEXT((raw&2)+South) */
 q->direction=(int)((turn+1u)&3u);
 action=tick+(thud_source_random(q)&3u)+2u;
 /* GROUP.C F0209:1979 (BUG0_68) leaves C.Ticks of a reaction event unset;
  * PC 3.4 I34E held 24, 174 and 216 there under DOSBox, so the minimum at
  * 2124 never shortens the wait. */
 action+=(19u>>1)+(thud_source_random(q)&3u);
 /* Bound GraphicInfo523D: Hmax1,Vmax1, flipNonAttack; original aspect0. */
 h=thud_source_random(q)%1u;if(thud_source_random(q)&1u)h=(-h)&7u;
 v=thud_source_random(q)%1u;if(thud_source_random(q)&1u)v=(-v)&7u;
 aspect=(h&7u)|((v&7u)<<3);if(thud_source_random(q)&1u)aspect|=64u;
 q->aspect=(int)aspect;
 aspectTime=tick+((0x253u>>4)&15u)+(thud_source_random(q)&1u);
 next.type=38;
 if(aspectTime<action){next.type-=5;next.map_time=DM1_MAP_TIME_MAKE(0,aspectTime);raw=action-aspectTime;}
 else {next.map_time=DM1_MAP_TIME_MAKE(0,action);raw=aspectTime-action;}
 next.c_cell=(unsigned char)raw;next.c_effect=(unsigned char)(raw>>8);
 return thud_source_insert(q,&next);
}
static int thud_source_run(struct ThudSourceReplay* q,unsigned tick)
{
 int limit=0;
 while(q->count&&(q->events[q->heap[0]].map_time&0xffffffu)<=tick){
  struct DM1_Event_V1 ev;int slot=thud_source_pop(q,&ev);
  if(slot<0||++limit>DM1_EVENT_MAX_COUNT)return 0;
  q->removed[q->removeCount++]=slot;
  if(ev.type==20){
   int index=ev.c_cell|((unsigned)ev.c_effect<<8);
   if(index!=0&&index!=4&&index!=9)return 0;
   q->sounds[q->soundCount++]=index;
  }else if(ev.type==30){
   if(!thud_source_c30(q,&ev,tick))return 0;
  }else if(ev.type==25){
   unsigned thing=ev.c_cell|((unsigned)ev.c_effect<<8),index=thing&1023u;
   if(((thing>>10)&15u)!=15||index>=4||!q->c15Live[index])return 0;
   if(q->trackRng){unsigned modulus=(unsigned)(q->c15Attack[index]>>1)+1u;
    (void)(thud_source_random(q)%modulus); /* F0220:817–822, even smoke */
   }
   if(q->c15Type[index]==40&&q->c15Attack[index]>55){
    q->c15Attack[index]-=40;ev.map_time++;
    if(!thud_source_insert(q,&ev))return 0;
   }else if(q->c15Type[index]==40||q->c15Type[index]==0)q->c15Live[index]=0;
   else return 0;
  }else{
   fprintf(stderr,"Unsupported due source replay type%d physical%d tick%u; no oracle weakening\n",ev.type,slot,ev.map_time&0xffffffu);return 0;
  }
 }
 return 1;
}
static int thud_source_event_equal(const struct DM1_Event_V1* a,const struct DM1_Event_V1* b)
{
 /* Source EVENT owns ten bytes; C struct tail padding has no provenance. */
 return a->map_time==b->map_time&&a->type==b->type&&a->priority==b->priority&&
  a->b_mapX==b->b_mapX&&a->b_mapY==b->b_mapY&&a->c_cell==b->c_cell&&a->c_effect==b->c_effect;
}
static int thud_source_result(const struct GameWorld_Compat* w,const struct ThudSourceReplay* q,
 const struct TickResult_Compat* r)
{
 const struct DM1_EventQueue_V1* actual=&w->timeline.nativePool;int sound=0;
 if(q->trackRng&&w->masterRng.seed!=q->rng)return 0;
 if(q->c30Seen){int a=q->activeIndex;
  if(a<0||w->creatureAICount<1||w->creatureAICount>GAMEWORLD_CREATURE_AI_CAPACITY||a>=w->creatureAICount||
   w->party.championCount!=q->championCount)return 0;
  /* Original ATTACK entry schedules C38; it neither moves nor immediately
   * performs F0207. Real C20 hurt here is delayed sound only. */
  for(int j=0;j<q->championCount;j++)if(w->party.champions[j].hp.current!=q->championHP[j]||
   w->party.champions[j].mana.current!=q->championMana[j]||w->party.champions[j].stamina.current!=q->championStamina[j])return 0;
  if(w->creatureAI[a].groupMapIndex!=q->aiMap||w->creatureAI[a].groupMapX!=q->aiX||
   w->creatureAI[a].groupMapY!=q->aiY||w->creatureAI[a].groupCells!=q->aiCells||
   w->pc34ActiveGroupHistory[a].valid!=q->historyValid||w->pc34ActiveGroupHistory[a].groupThingIndex!=q->historyGroup||
   w->pc34ActiveGroupHistory[a].priorMapX!=q->historyX||w->pc34ActiveGroupHistory[a].priorMapY!=q->historyY||
   w->pc34ActiveGroupHistory[a].lastMoveTime!=q->historyLast)return 0;
  if(memcmp(q->rawGroup+2,thudRawGroup+2,14)||memcmp(q->health,thudGroup.health,sizeof(q->health))||
   memcmp(q->aspects+1,w->creatureAI[a].aspect+1,3)||thudGroup.count||thudGroup.cells!=15||
   thudGroup.behavior!=q->behavior||thudGroup.direction||thudRawGroup[5]!=0||thudRawGroup[15]||
   w->pc34ActiveGroupDirections[a]!=q->direction||w->creatureAI[a].groupDirection!=q->direction||
   w->creatureAI[a].aspect[0]!=q->aspect||w->creatureAI[a].stateKind!=AI_STATE_ATTACK||
   w->creatureAI[a].lastSeenPartyMapX||w->creatureAI[a].lastSeenPartyMapY!=1||
   w->pc34F0205LastHalfPairOwnerValid!=q->pairValid||w->pc34F0205LastHalfPairOwnerSlot!=q->pairSlot||
   w->pc34F0205LastHalfPairOwnerTick!=q->pairTick)return 0;
 }
 if(actual->eventCount!=q->count||actual->firstUnusedIndex!=q->first||w->timeline.count!=q->count||
  memcmp(actual->timeline,q->heap,(size_t)q->count*sizeof(q->heap[0])))return 0;
 for(int n=0;n<q->capacity;n++){
  if(actual->events[n].type!=q->events[n].type)return 0;
  if(q->events[n].type&&!thud_source_event_equal(&actual->events[n],&q->events[n]))return 0;
  if(!q->events[n].type&&actual->pc34FreeNext[n]!=q->freeNext[n])return 0;
 }
 for(int n=0;n<4;n++)if((thudC15[n].next!=THING_NONE)!=q->c15Live[n]||
  (q->c15Live[n]&&thudC15[n].attack!=q->c15Attack[n]))return 0;
 for(int n=0;n<r->emissionCount;n++)if(r->emissions[n].kind==EMIT_SOUND_REQUEST){
  int x=r->emissions[n].payload[0];if(x!=0&&x!=4&&x!=9)continue;
  if(sound>=q->soundCount||x!=q->sounds[sound++])return 0;
 }
 return sound==q->soundCount;
}
/* Failure-only readout. It never feeds expected state or calls source code. */
static void thud_source_diagnostic(const struct GameWorld_Compat* w,const struct ThudSourceReplay* q,int dispatched)
{
 const struct DM1_EventQueue_V1* actual=&w->timeline.nativePool;
 int count=actual->eventCount,capacity=actual->maxEvents;
 fprintf(stderr,"THUD_REPLAY dispatched expected%d actual%d RNG expected%u actual%u count expected%d actual%d freeHead expected%d actual%d\n",
  q->removeCount,dispatched,q->rng,w->masterRng.seed,q->count,count,q->first,actual->firstUnusedIndex);
 fprintf(stderr,"THUD_REPLAY C4 expected:");for(int n=0;n<q->count&&n<DM1_EVENT_MAX_COUNT;n++)fprintf(stderr," %u",q->heap[n]);
 fprintf(stderr," actual:");for(int n=0;n<count&&n<DM1_EVENT_MAX_COUNT;n++)fprintf(stderr," %u",actual->timeline[n]);fputc('\n',stderr);
 if(capacity<0)capacity=0;
 if(capacity>DM1_EVENT_MAX_COUNT)capacity=DM1_EVENT_MAX_COUNT;
 for(int n=0;n<q->capacity||n<capacity;n++){
  const struct DM1_Event_V1* expected=&q->events[n];const struct DM1_Event_V1* got=&actual->events[n];
  if(expected->type||got->type)fprintf(stderr,
   "THUD_REPLAY slot%d expected mt%u type%u prio%u B%u,%u C%u,%u actual mt%u type%u prio%u B%u,%u C%u,%u\n",
   n,expected->map_time,expected->type,expected->priority,expected->b_mapX,expected->b_mapY,expected->c_cell,expected->c_effect,
   got->map_time,got->type,got->priority,got->b_mapX,got->b_mapY,got->c_cell,got->c_effect);
  else fprintf(stderr,"THUD_REPLAY free%d expectedNext%u actualNext%u\n",n,q->freeNext[n],actual->pc34FreeNext[n]);
 }
 fprintf(stderr,"THUD_REPLAY rawC04[2..15] actual:");for(int n=2;n<16;n++)fprintf(stderr," %02x",thudRawGroup[n]);
 if(q->c30Allowed){fprintf(stderr," expected:");for(int n=2;n<16;n++)fprintf(stderr," %02x",q->rawGroup[n]);}fputc('\n',stderr);
 fprintf(stderr,"THUD_REPLAY GROUP slot%u behavior%u count%u cells%u HP%u,%u,%u,%u\n",
  thudGroup.slot,thudGroup.behavior,thudGroup.count,thudGroup.cells,
  thudGroup.health[0],thudGroup.health[1],thudGroup.health[2],thudGroup.health[3]);
 if(q->c30Allowed){int a=q->activeIndex;
  fprintf(stderr,"THUD_REPLAY ACTIVE expected index%d dir%d aspect%d target0,1 map%d/%d,%d cells%d\n",
   a,q->direction,q->aspect,q->aiMap,q->aiX,q->aiY,q->aiCells);
  if(a>=0&&a<GAMEWORLD_CREATURE_AI_CAPACITY&&a<w->creatureAICount)fprintf(stderr,
   "THUD_REPLAY ACTIVE actual sourceSlot%d valid%u packedDir%u aiDir%d aspects%u,%u,%u,%u target%d,%d map%d/%d,%d cells%d\n",
   w->pc34ActiveGroupSourceSlot[a],w->pc34ActiveGroupSourceSlotValid[a],w->pc34ActiveGroupDirections[a],
   w->creatureAI[a].groupDirection,w->creatureAI[a].aspect[0],w->creatureAI[a].aspect[1],w->creatureAI[a].aspect[2],w->creatureAI[a].aspect[3],
   w->creatureAI[a].lastSeenPartyMapX,w->creatureAI[a].lastSeenPartyMapY,
   w->creatureAI[a].groupMapIndex,w->creatureAI[a].groupMapX,w->creatureAI[a].groupMapY,w->creatureAI[a].groupCells);
 }
}
/* Independent quarter-size source model, not candidate post-state replay.
 * Common heap/LCG primitives above are literal TIMELINE/BASE source rules. */
struct PressureProof {
 struct ThudSourceReplay q;
 int residents,active,published,failedIndex,selected,directions;
 unsigned char aspect[4],rawGroup[16];unsigned short health[4];
 struct CreatureAIState_Compat aiBefore;
 struct DM1GroupMoveHistory_Compat history;
 int pairValid,pairSlot;uint32_t pairTick;
 struct PartyState_Compat party;
 struct DungeonProjectile_Compat c14[3];unsigned char raw14[3][8];
 struct ProjectileList_Compat live14;
 struct DungeonExplosion_Compat c15[4];unsigned char raw15[16];
 struct ExplosionList_Compat live15;
 DM1_PC34_C71VisibilityReceipt visibility;
 struct TimelineEvent_Compat retainedPayload[32];
 unsigned char retainedType[32];
};
static int pressure_capture(struct PressureProof* proof)
{
 struct GameWorld_Compat* w=&f.world;struct DM1CreatureInfo_Compat info;int a=-1;
 const struct DM1_EventQueue_V1* actual=&w->timeline.nativePool;
 memset(proof,0,sizeof(*proof));proof->failedIndex=-1;proof->residents=pressureResidents;
 if(pressureResidents<2||pressureResidents>4||w->creatureAICount!=1||w->pc34ActiveGroupSourceCount!=1||
  !F0890d_ORCH_GetCreatureInfoForWorld_Compat(w,12,&info)||info.attributes!=0x1280||info.graphicInfo!=0x6038||
  info.animationTicks!=0x132||info.movementTicks!=7||info.attackTicks!=7||info.defense!=22)return 0;
 a=0;
 if(w->pc34ActiveGroupSourceSlotValid[a]!=1||w->pc34ActiveGroupSourceSlot[a]!=0||thudRawGroup[5]!=0||
  thudGroup.creatureType!=12||thudGroup.count!=pressureResidents-1||thudGroup.behavior||thudGroup.direction||
  w->pc34ActiveGroupDirections[a]||w->creatureAI[a].groupDirection||w->creatureAI[a].reserved0||
  w->creatureAI[a].stateKind!=AI_STATE_WANDER||w->creatureAI[a].groupMapIndex||w->creatureAI[a].groupMapX||
  w->creatureAI[a].groupMapY||w->creatureAI[a].groupCells!=thudGroup.cells||
  !w->pc34ActiveGroupHistory[a].valid||w->pc34ActiveGroupHistory[a].groupThingIndex||
  w->pc34ActiveGroupHistory[a].priorMapX||w->pc34ActiveGroupHistory[a].priorMapY||
  w->partyMapIndex||w->party.mapIndex||w->party.mapX||w->party.mapY!=1||w->gameWon||w->freezeLifeTicks||
  w->partyIsResting||w->lifecycle.rest.isResting||w->magic.event71CountInvisibility||
  f.map.width!=2||f.map.height!=2||(f.squares[2]>>5)!=DUNGEON_ELEMENT_WALL)return 0;
 for(int n=0;n<pressureResidents;n++)if(!thudGroup.health[n]||read_u16(thudRawGroup+6+2*n)!=thudGroup.health[n]||
  ((thudGroup.cells>>(2*n))&3)!=(n==pressureResidents-1?3:n))return 0;
 /* Bind the actual retired projectile prefix, not merely a snapshot
  * which might accidentally preserve an already invalid owner. */
 if(w->projectiles.count!=0||f.things.projectileCount!=3||f.things.thingCounts[14]!=3)return 0;
 for(int n=0;n<3;n++)if(f.c14[n].next!=THING_NONE||read_u16(f.rawC14[n])!=THING_NONE)return 0;
 for(int n=0;n<PROJECTILE_LIST_CAPACITY;n++)if(w->projectiles.entries[n].reserved3)return 0;
 if(actual->orderingPolicy!=DM1_EVENT_ORDER_PC34_MEDIA707||actual->eventCount!=4||!actual->pc34FreeListValid||
  actual->maxEvents<4||actual->maxEvents>32)return 0;
 struct ThudSourceReplay* q=&proof->q;
 q->count=actual->eventCount;q->capacity=actual->maxEvents;q->first=actual->firstUnusedIndex;
 memcpy(q->heap,actual->timeline,sizeof(q->heap));memcpy(q->freeNext,actual->pc34FreeNext,sizeof(q->freeNext));
 memcpy(q->events,actual->events,sizeof(q->events));q->rng=w->masterRng.seed;q->trackRng=1;
 {int reaction=0,clock=0,cloud=0,group=0;
  for(int n=0;n<q->capacity;n++)if(q->events[n].type){const struct DM1_Event_V1* e=&q->events[n];
   if(e->type==30){reaction++;if(e->map_time!=103||e->priority!=248||e->b_mapX||e->b_mapY||e->c_cell||e->c_effect)return 0;}
   else if(e->type==37){group++;if(e->map_time!=1000||e->priority!=248)return 0;}
   else if(e->type==11)clock++;
   else if(e->type==25){unsigned thing=e->c_cell|((unsigned)e->c_effect<<8),index=thing&1023u;
    if(((thing>>10)&15u)!=15||index>=4||thudC15[index].type||thudC15[index].next==THING_NONE||e->map_time!=103||e->b_mapX||e->b_mapY)return 0;
    {struct DM1_Event_V1 observed;struct TimelineEvent_Compat payload;unsigned short owner,resolved;unsigned char priority;
     if(!F0731_TIMELINE_NativeSlotLookup_Compat(&w->timeline,n,&observed,&payload)||
      !thud_source_event_equal(e,&observed)||payload.kind!=TIMELINE_EVENT_EXPLOSION_ADVANCE||
      payload.fireAtTick!=103||payload.mapIndex||payload.mapX||payload.mapY||
      !dm1_v1_c25_owner_receipt_unpack_pc34(payload.aux4,&owner,&priority)||owner!=thing||priority!=e->priority||
      payload.aux0<0||payload.aux0>=EXPLOSION_LIST_CAPACITY)return 0;
     const struct ExplosionInstance_Compat* live=&w->explosions.entries[payload.aux0];
     if(w->explosions.count!=1||live->explosionType!=0||live->creatorProjectileSlot!=0||
      !live->sourceC15Fingerprint||live->sourceC15Fingerprint!=(uint32_t)payload.aux3||
      read_u16(thudRaw15+4*index)!=thudC15[index].next||
      (thudRaw15[4*index+2]&127u)!=thudC15[index].type||
      (thudRaw15[4*index+2]>>7)!=thudC15[index].centered||thudRaw15[4*index+3]!=thudC15[index].attack||
      !dm1_v1_c25_owner_resolve_pc34(&f.dungeon,&f.things,payload.aux4,0,0,0,
       THING_GET_CELL(owner),thudC15[index].type,thudC15[index].centered,thudC15[index].attack,&resolved)||resolved!=owner)return 0;
    }
    cloud++;
   }else return 0;
   if(e->type==11||e->type==25){struct DM1_Event_V1 observed;
    if(!F0731_TIMELINE_NativeSlotLookup_Compat(&w->timeline,n,&observed,&proof->retainedPayload[n])||
     !thud_source_event_equal(e,&observed))return 0;
    proof->retainedType[n]=e->type;
   }
  }
  if(reaction!=1||group!=1||clock!=1||cloud!=1||q->events[q->heap[0]].type!=30)return 0;
 }
 for(int n=0;n<4;n++){q->c15Type[n]=thudC15[n].type;q->c15Attack[n]=thudC15[n].attack;q->c15Live[n]=thudC15[n].next!=THING_NONE;}
 proof->visibility=w->pc34C71Visibility;
 proof->active=a;proof->aiBefore=w->creatureAI[a];proof->history=w->pc34ActiveGroupHistory[a];
 proof->directions=w->pc34ActiveGroupDirections[a];memcpy(proof->aspect,w->creatureAI[a].aspect,4);
 memcpy(proof->rawGroup,thudRawGroup,16);memcpy(proof->health,thudGroup.health,sizeof(proof->health));
 proof->pairValid=w->pc34F0205LastHalfPairOwnerValid;proof->pairSlot=w->pc34F0205LastHalfPairOwnerSlot;proof->pairTick=w->pc34F0205LastHalfPairOwnerTick;
 proof->party=w->party;memcpy(proof->c14,f.c14,sizeof(proof->c14));memcpy(proof->raw14,f.rawC14,sizeof(proof->raw14));
 proof->live14=w->projectiles;memcpy(proof->c15,thudC15,sizeof(proof->c15));memcpy(proof->raw15,thudRaw15,16);proof->live15=w->explosions;
 return 1;
}
static int pressure_model(struct PressureProof* proof,int selectAllTurns)
{
 struct ThudSourceReplay* q=&proof->q;struct DM1_Event_V1 original;int popped=thud_source_pop(q,&original);
 if(popped<0||original.type!=30)return 0;
 q->removed[q->removeCount++]=popped;
 if(((thud_source_random(q)&2u)+1u)!=1u||(thud_source_random(q)&3u)||(thud_source_random(q)&3u))return 0;
 proof->selected=1;
 for(int n=0;n<q->capacity;n++)if(q->events[n].type>=29&&q->events[n].type<=41&&
  DM1_MAP_TIME_MAP(q->events[n].map_time)==0&&!q->events[n].b_mapX&&!q->events[n].b_mapY)
  if(!thud_source_delete(q,n))return 0;
 proof->rawGroup[14]=(unsigned char)((proof->rawGroup[14]&0xf0u)|6u);
 for(int i=proof->residents-1;i>=0;i--){
  unsigned action=104,aspectTime,raw,h,v,aspect;struct DM1_Event_V1 next=original;
  int current=(proof->directions>>(2*i))&3,gate=i?(int)(thud_source_random(q)&1u):0;
  if(selectAllTurns&&i>=proof->residents-3&&gate)return 0;
  if(current!=2&&!gate){int direction=2;
   if(((current-direction)&3)==2)direction=(int)(((thud_source_random(q)&2u)+2u+1u)&3u);
   proof->directions=(proof->directions&~(3<<(2*i)))|(direction<<(2*i));
   action=103u+(thud_source_random(q)&3u)+2u;
  }
  action+=(7u>>1)+(thud_source_random(q)&3u); /* C.Ticks unset, see above */
  aspect=proof->aspect[i]&0xc0u;
  h=thud_source_random(q)%2u;if(thud_source_random(q)&1u)h=(-h)&7u;aspect|=h;
  v=thud_source_random(q)%1u;if(thud_source_random(q)&1u)v=(-v)&7u;aspect|=v<<3;
  aspect&=~0xc0u;proof->aspect[i]=(unsigned char)aspect; /* no nonattack flip flag */
  aspectTime=103u+((0x132u>>4)&15u)+(thud_source_random(q)&1u);
  next.type=(unsigned char)(38+i);
  if(aspectTime<action){next.type-=5;next.map_time=aspectTime;raw=action-aspectTime;}
  else{next.map_time=action;raw=aspectTime-action;}
  next.c_cell=(unsigned char)raw;next.c_effect=(unsigned char)(raw>>8);
  if(!thud_source_insert(q,&next)){proof->failedIndex=i;return 1;}
  proof->published++;
 }
 return thud_source_run(q,103);
}
static int pressure_prepare(unsigned seed,int residents,int capacity,struct PressureProof* proof)
{
 static M11_GameViewState view;struct TickResult_Compat result;int ok=0;
 pressureResidents=residents;pressureSeed=seed;
 if(!drop_fixture(&f.world,1,0,0,capacity,0))return 0;
 adopt(&view);
 if(M11_GameView_OpenSpellPanel(&view)&&M11_GameView_EnterRune(&view,5)&&M11_GameView_EnterRune(&view,3)&&
  M11_GameView_EnterRune(&view,3)&&view.world.party.champions[0].mana.current==153&&
  M11_GameView_CastSpell(&view)&&view.world.gameTick==101&&!view.world.pc34NativeTimelineFault&&
  phase(&view.world,101,&result)>=1&&phase(&view.world,102,&result)>=1&&!view.world.pc34NativeTimelineFault){
  f.world=view.world;ok=1;
 }
 M11_GameView_Shutdown(&view);
 return ok&&pressure_capture(proof);
}
static int pressure_result(const struct PressureProof* expected,int fatal,const struct TickResult_Compat* result)
{
 const struct GameWorld_Compat* w=&f.world;int a=expected->active;
 const struct DM1GroupMoveHistory_Compat* history=&w->pc34ActiveGroupHistory[a];
 /* GROUP.C F0209's reaction-roll-zero branch bypasses F0200 entirely. */
 CHECK(!memcmp(&expected->visibility,&w->pc34C71Visibility,sizeof(expected->visibility)));
 /* Source-owned C11 is untouched; fatal insertion also retains due C25. */
 for(int n=0;n<expected->q.capacity;n++)if(expected->retainedType[n]==11||
  (fatal&&expected->retainedType[n]==25)){
  struct DM1_Event_V1 observed;struct TimelineEvent_Compat payload;
  CHECK(F0731_TIMELINE_NativeSlotLookup_Compat(&w->timeline,n,&observed,&payload));
  CHECK(thud_source_event_equal(&expected->q.events[n],&observed)&&
   !memcmp(&expected->retainedPayload[n],&payload,sizeof(payload)));
 }
 CHECK(w->creatureAICount==1&&w->pc34ActiveGroupSourceCount==1&&w->pc34ActiveGroupSourceSlotValid[a]==1&&w->pc34ActiveGroupSourceSlot[a]==0);
 CHECK(!memcmp(expected->rawGroup+2,thudRawGroup+2,14)&&!memcmp(expected->health,thudGroup.health,sizeof(expected->health))&&
  thudGroup.count==expected->residents-1&&thudGroup.creatureType==12&&thudGroup.behavior==6&&!thudGroup.direction);
 CHECK(w->pc34ActiveGroupDirections[a]==expected->directions&&w->creatureAI[a].groupDirection==(expected->directions&3)&&
  !memcmp(w->creatureAI[a].aspect,expected->aspect,4)&&w->creatureAI[a].stateKind==AI_STATE_ATTACK&&
  w->creatureAI[a].groupMapIndex==expected->aiBefore.groupMapIndex&&w->creatureAI[a].groupMapX==expected->aiBefore.groupMapX&&
  w->creatureAI[a].groupMapY==expected->aiBefore.groupMapY&&w->creatureAI[a].groupCells==expected->aiBefore.groupCells&&
  !w->creatureAI[a].lastSeenPartyMapX&&w->creatureAI[a].lastSeenPartyMapY==1);
 CHECK(history->valid==expected->history.valid&&history->groupThingIndex==expected->history.groupThingIndex&&
  history->priorMapX==expected->history.priorMapX&&history->priorMapY==expected->history.priorMapY&&history->lastMoveTime==expected->history.lastMoveTime);
 CHECK(w->pc34F0205LastHalfPairOwnerValid==expected->pairValid&&w->pc34F0205LastHalfPairOwnerSlot==expected->pairSlot&&w->pc34F0205LastHalfPairOwnerTick==expected->pairTick);
 CHECK(w->party.championCount==expected->party.championCount);
 for(int n=0;n<w->party.championCount;n++)CHECK(w->party.champions[n].hp.current==expected->party.champions[n].hp.current&&
  w->party.champions[n].mana.current==expected->party.champions[n].mana.current&&w->party.champions[n].stamina.current==expected->party.champions[n].stamina.current);
 CHECK(!memcmp(expected->c14,f.c14,sizeof(expected->c14))&&!memcmp(expected->raw14,f.rawC14,sizeof(expected->raw14))&&
  !memcmp(&expected->live14,&w->projectiles,sizeof(expected->live14)));
 if(!thud_source_result(w,&expected->q,result)){thud_source_diagnostic(w,&expected->q,fatal?-1:expected->q.removeCount);CHECK(0);}
 if(fatal)CHECK(!memcmp(expected->c15,thudC15,sizeof(expected->c15))&&!memcmp(expected->raw15,thudRaw15,16)&&
  !memcmp(&expected->live15,&w->explosions,sizeof(expected->live15)));
 for(int n=0;n<result->emissionCount;n++)CHECK(result->emissions[n].kind!=EMIT_CHAMPION_DAMAGED&&result->emissions[n].kind!=EMIT_SOUND_REQUEST);
 return 0;
}
static int pressure_case(int residents,int capacity)
{
 static struct PressureProof input,expected;struct TickResult_Compat result;unsigned chosen=0;int dispatched;
 for(unsigned seed=1;seed<=4096;seed++){
  if(!pressure_prepare(seed,residents,capacity,&input)){
   fprintf(stderr,"PRESSURE real paid prefix failed seed%u residents%d cap%d T%u fault%d; no seed skipping/repair\n",seed,residents,capacity,f.world.gameTick,f.world.pc34NativeTimelineFault);return 1;
  }
  expected=input;
  if(pressure_model(&expected,1)){chosen=seed;break;}
 }
 CHECK(chosen);
 /* Fresh whole history, same INITIAL seed; no mutation at impact or103. */
 CHECK(pressure_prepare(chosen,residents,capacity,&input));expected=input;CHECK(pressure_model(&expected,0)&&expected.selected);
 int fatal=capacity==4;
 CHECK(fatal?(expected.failedIndex==1&&expected.published==2):(expected.failedIndex==-1&&expected.published==residents));
 dispatched=phase(&f.world,103,&result);
 if(fatal){CHECK(dispatched<0&&f.world.pc34NativeTimelineFault&&expected.q.removeCount==1);}
 else CHECK(dispatched==expected.q.removeCount&&!f.world.pc34NativeTimelineFault);
 CHECK(!pressure_result(&expected,fatal,&result));
 printf("PASS Skeleton source CM2 residents%d cap%d initialSeed%u published%d failedIndex%d\n",residents,capacity,chosen,expected.published,expected.failedIndex);
 return 0;
}
/* NOT_SELECTED here is an honest source-input classifier control, not a
 * claim about the still-approximate fallback's complete gameplay. A future
 * same-object pre/post-CM2 fallback comparison remains separate QA. */
static int pressure_not_selected_control(void)
{
 static struct PressureProof input,copy;int found=0;
 for(unsigned seed=1;seed<=4096;seed++){
  CHECK(pressure_prepare(seed,4,32,&input));copy=input;
  uint32_t before=f.world.masterRng.seed;unsigned reaction;
  (void)thud_source_random(&copy.q);reaction=thud_source_random(&copy.q)&3u;
  if(reaction){copy=input;CHECK(!pressure_model(&copy,0)&&!copy.selected&&f.world.masterRng.seed==before);found=1;break;}
 }
 CHECK(found);puts("PASS real paid C30 source NOT_SELECTED input predicate; fallback parity unclaimed");return 0;
}
int main(void)
{
 CHECK(!pressure_case(4,4));
 CHECK(!pressure_case(2,32));CHECK(!pressure_case(3,32));
 CHECK(!pressure_not_selected_control());
 return 0;
}
