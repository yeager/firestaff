/* Observation-free public2445 regression. Constructed decoded inputs, not
 * original-media/native-boot proof. GROUP F0186/F0188 -> SOUND F0064 mode2.
 * No receipt injection, post-hit repair, renderer cache or PCM callback. */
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
static int thud_wall_heap;
static struct DungeonGroup_Compat thudGroup;
static unsigned char thudRawGroup[16];
static struct DungeonExplosion_Compat thudC15[4];
static unsigned char thudRaw15[16];
static struct DungeonJunk_Compat thudJunk[12];
static unsigned char thudRawJunk[48];
static struct DungeonWeapon_Compat thudWeapon;
static unsigned char thudRawWeapon[4];
static struct DungeonDoor_Compat thudDoor;
static unsigned char thudRawDoor[4];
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
 thudGroup.creatureType=15;thudGroup.count=(unsigned char)(partial?1:0);thudGroup.cells=(unsigned char)(partial?14:255);
 thudGroup.health[0]=(unsigned short)(thud_wall_heap?1:partial?1:64);
 if(thud_wall_heap)thudGroup.cells=0;
 thudGroup.health[1]=(unsigned short)(partial?500:0);
 tw(thudRawGroup,thudGroup.next);tw(thudRawGroup+2,thudGroup.slot);thudRawGroup[4]=15;thudRawGroup[5]=thudGroup.cells;
 for(int n=0;n<4;n++)tw(thudRawGroup+6+2*n,thudGroup.health[n]);
 tw(thudRawGroup+14,partial?32:0);
 f.things.groups=&thudGroup;f.things.groupCount=f.things.thingCounts[4]=f.dungeon.header.thingCounts[4]=1;f.things.rawThingData[4]=thudRawGroup;
 f.map.creatureTypeCount=1;f.map.allowedCreatureTypes[0]=15;f.map.difficulty=1;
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
 if(!F0881_WORLD_InitDefault_Compat(w,1))return 0;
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
static int sound_count(const struct GameWorld_Compat* w,int strict,int* metal,int* wood)
{
 int total=0;*metal=*wood=0;
 for(int n=0;n<(F0729_TIMELINE_IsNativePC34_Compat(&w->timeline)?w->timeline.capacity:w->timeline.count);n++) {
  struct DM1_Event_V1 s;struct TimelineEvent_Compat p;
  if(F0729_TIMELINE_IsNativePC34_Compat(&w->timeline)){if(!F0731_TIMELINE_NativeSlotLookup_Compat(&w->timeline,n,&s,&p))continue;}
  else p=w->timeline.events[n];
  if(p.kind!=TIMELINE_EVENT_PLAY_SOUND)continue;
  if(p.aux0!=0&&p.aux0!=4)continue;
  if(p.fireAtTick!=103||p.mapIndex!=0||p.mapX||p.mapY||p.cell)return -1;
  int priority=p.aux0==0?11:10;
  if(strict&&(p.aux1!=p.aux0||p.aux2!=20||p.aux3!=DM1_ATARI_C20_RECEIPT||p.aux4!=priority))return -1;
  if(F0729_TIMELINE_IsNativePC34_Compat(&w->timeline)&&(s.type!=20||s.priority!=priority||s.map_time!=DM1_MAP_TIME_MAKE(0,103)||s.c_cell!=p.aux0||s.c_effect))return -1;
  if(p.aux0==0)(*metal)++;else(*wood)++;
  total++;
 }
 return total;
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
static int thud_source_capture(const struct GameWorld_Compat* w,struct ThudSourceReplay* q)
{
 const struct DM1_EventQueue_V1* actual=&w->timeline.nativePool;
 if(actual->orderingPolicy!=DM1_EVENT_ORDER_PC34_MEDIA707||actual->maxEvents<1||actual->maxEvents>DM1_EVENT_MAX_COUNT||
  actual->eventCount<0||actual->eventCount>actual->maxEvents||!actual->pc34FreeListValid)return 0;
 memset(q,0,sizeof(*q));q->count=actual->eventCount;q->capacity=actual->maxEvents;q->first=actual->firstUnusedIndex;
 memcpy(q->heap,actual->timeline,sizeof(q->heap));memcpy(q->freeNext,actual->pc34FreeNext,sizeof(q->freeNext));
 memcpy(q->events,actual->events,sizeof(q->events));
 q->trackRng=1;q->rng=w->masterRng.seed;
 q->pairValid=w->pc34F0205LastHalfPairOwnerValid;q->pairSlot=w->pc34F0205LastHalfPairOwnerSlot;q->pairTick=w->pc34F0205LastHalfPairOwnerTick;
 for(int n=0;n<q->capacity;n++)if(q->events[n].type==30){
  struct DM1CreatureInfo_Compat info;int a=-1;
  if(w->creatureAICount<0||w->creatureAICount>GAMEWORLD_CREATURE_AI_CAPACITY)return 0;
  for(int j=0;j<w->creatureAICount;j++)if(w->creatureAI[j].reserved0==0){if(a>=0)return 0;a=j;}
  if(a<0||w->pc34ActiveGroupSourceCount<1||w->pc34ActiveGroupSourceCount>GAMEWORLD_CREATURE_AI_CAPACITY||
   a>=w->pc34ActiveGroupSourceCount||!F0890d_ORCH_GetCreatureInfoForWorld_Compat(w,15,&info)||info.graphicInfo!=0x523d||
   info.animationTicks!=0x253||info.attributes!=0x381||info.movementTicks!=18||info.attackTicks!=19||
   w->partyMapIndex!=0||w->party.mapIndex!=0||w->party.mapX||w->party.mapY!=1||
   w->freezeLifeTicks||w->gameWon||w->partyIsResting||w->lifecycle.rest.isResting||
   w->magic.event71CountInvisibility||thudGroup.creatureType!=15||thudGroup.slot!=THING_ENDOFLIST||
   !thudGroup.health[0]||thudGroup.next==THING_NONE||thudGroup.behavior||thudGroup.count||thudGroup.cells!=15||
   thudGroup.direction||thudRawGroup[5]!=0||w->pc34ActiveGroupSourceSlotValid[a]!=1||w->pc34ActiveGroupSourceSlot[a]!=0||
   w->pc34ActiveGroupDirections[a]||w->creatureAI[a].groupDirection||w->creatureAI[a].groupMapIndex||
   w->creatureAI[a].groupMapX||w->creatureAI[a].groupMapY||w->creatureAI[a].groupCells!=15||w->creatureAI[a].aspect[0]||
   w->creatureAI[a].stateKind!=AI_STATE_WANDER||!w->pc34ActiveGroupHistory[a].valid||
   w->pc34ActiveGroupHistory[a].groupThingIndex!=0||w->pc34ActiveGroupHistory[a].priorMapX||w->pc34ActiveGroupHistory[a].priorMapY||
   f.map.width!=2||f.map.height!=2||((f.squares[2]>>5)&7)!=DUNGEON_ELEMENT_WALL)return 0;
  for(int j=0;j<4;j++)if(read_u16(thudRawGroup+6+2*j)!=thudGroup.health[j])return 0;
  if(w->party.championCount<1||w->party.championCount>CHAMPION_MAX_PARTY)return 0;
  q->championCount=w->party.championCount;
  for(int j=0;j<q->championCount;j++){
   q->championHP[j]=w->party.champions[j].hp.current;q->championMana[j]=w->party.champions[j].mana.current;
   q->championStamina[j]=w->party.champions[j].stamina.current;
  }
  q->aiMap=w->creatureAI[a].groupMapIndex;q->aiX=w->creatureAI[a].groupMapX;
  q->aiY=w->creatureAI[a].groupMapY;q->aiCells=w->creatureAI[a].groupCells;
  q->historyValid=w->pc34ActiveGroupHistory[a].valid;q->historyGroup=w->pc34ActiveGroupHistory[a].groupThingIndex;
  q->historyX=w->pc34ActiveGroupHistory[a].priorMapX;q->historyY=w->pc34ActiveGroupHistory[a].priorMapY;
  q->historyLast=w->pc34ActiveGroupHistory[a].lastMoveTime;
  q->activeIndex=a;q->c30Allowed=1;memcpy(q->rawGroup,thudRawGroup,16);
  memcpy(q->health,thudGroup.health,sizeof(q->health));memcpy(q->aspects,w->creatureAI[a].aspect,4);
  q->rawGroup[14]=(unsigned char)((q->rawGroup[14]&0xf0u)|6u);
 }
 for(int n=0;n<4;n++){q->c15Type[n]=thudC15[n].type;q->c15Attack[n]=thudC15[n].attack;q->c15Live[n]=thudC15[n].next!=THING_NONE;}
 /* Fireball at a real door could publish C02. This fixture's impact floor
  * is corridor, so F0220's fireball branch has no heap successor/effect. */
 for(int n=0;n<q->capacity;n++)if(q->events[n].type==25){
  const struct DM1_Event_V1* e=&q->events[n];
  if(DM1_MAP_TIME_MAP(e->map_time)!=0||e->b_mapX||e->b_mapY||
   ((f.squares[0]&DUNGEON_SQUARE_MASK_TYPE)>>5)!=DUNGEON_ELEMENT_CORRIDOR)return 0;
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
static int thud_source_handtrace(void)
{
 struct ThudSourceReplay q;memset(&q,0,sizeof(q));q.capacity=8;q.count=6;q.first=6;
 {const unsigned short initial[6]={1,3,0,2,4,5};memcpy(q.heap,initial,sizeof(initial));}
 q.freeNext[6]=7;q.freeNext[7]=DM1_EVENT_FREE_SLOT_END;
 for(int n=0;n<6;n++)q.events[n].map_time=103;
 q.events[0].type=20;q.events[0].priority=80;q.events[0].c_cell=9;
 q.events[4].type=q.events[5].type=20;q.events[4].priority=10;q.events[4].c_cell=4;q.events[5].priority=11;
 q.events[2].type=11;q.events[2].map_time=142;
 q.events[1].type=q.events[3].type=25;q.events[1].c_cell=1;q.events[1].c_effect=q.events[3].c_effect=60;
 q.c15Live[0]=q.c15Live[1]=1;q.c15Type[1]=40;q.c15Attack[1]=110;
 CHECK(thud_source_run(&q,103));
 {const int removed[5]={1,3,0,4,5},sounds[3]={9,4,0};
  CHECK(q.removeCount==5&&!memcmp(q.removed,removed,sizeof(removed))&&q.soundCount==3&&!memcmp(q.sounds,sounds,sizeof(sounds)));
 }
 CHECK(q.count==2&&q.heap[0]==1&&q.heap[1]==2&&q.events[1].map_time==104&&q.c15Attack[1]==70);
 /* Independent partial handtrace includes F0181 hole0 deletion, C38
  * allocation, both C25 RNG draws, and copied smoke successor. */
 memset(&q,0,sizeof(q));q.capacity=8;q.count=7;q.first=7;
 {const unsigned short initial[7]={1,3,5,0,4,2,6};memcpy(q.heap,initial,sizeof(initial));}
 q.freeNext[7]=DM1_EVENT_FREE_SLOT_END;q.rng=UINT32_C(3256019472);q.trackRng=q.c30Allowed=1;
 for(int n=0;n<7;n++)q.events[n].map_time=103;
 q.events[0].type=37;q.events[0].priority=237;q.events[0].map_time=1000;
 q.events[1].type=30;q.events[1].priority=237;
 q.events[2].type=11;q.events[2].map_time=142;
 q.events[3].type=q.events[5].type=25;q.events[3].c_effect=q.events[5].c_effect=60;q.events[5].c_cell=1;
 q.events[4].type=q.events[6].type=20;q.events[4].priority=10;q.events[4].c_cell=4;q.events[6].priority=80;q.events[6].c_cell=9;
 q.c15Live[0]=q.c15Live[1]=1;q.c15Type[1]=40;q.c15Attack[0]=255;q.c15Attack[1]=190;
 CHECK(thud_source_run(&q,103));
 {const int removed[5]={1,3,5,4,6},sounds[2]={4,9};
  CHECK(q.removeCount==5&&!memcmp(q.removed,removed,sizeof(removed))&&q.soundCount==2&&!memcmp(q.sounds,sounds,sizeof(sounds)));
 }
 CHECK(q.rng==UINT32_C(3744179894)&&q.direction==1&&q.aspect==0&&q.behavior==6&&q.count==3&&
  q.heap[0]==5&&q.heap[1]==2&&q.heap[2]==0&&q.events[0].type==33&&q.events[0].map_time==109&&
  q.events[0].c_cell==7&&!q.events[0].c_effect&&q.c15Attack[1]==150);
 /* Independent reused-low-address counterexample: lower priority wins
  * sift-up through addressOR. No synthetic event enters a game World. */
 memset(&q,0,sizeof(q));q.capacity=2;q.count=1;q.first=0;q.freeNext[0]=DM1_EVENT_FREE_SLOT_END;q.heap[0]=1;
 q.events[1].type=20;q.events[1].priority=11;q.events[1].map_time=103;
 {struct DM1_Event_V1 low={0};low.type=20;low.priority=10;low.map_time=103;
  CHECK(thud_source_insert(&q,&low)&&q.heap[0]==0&&q.heap[1]==1);
 }
 return 0;
}
static int public_drop(int native,int partial,int weapon,int strict)
{
 static M11_GameViewState v;struct TickResult_Compat r;int ok=0,metal=0,wood=0,birthPhysical=-1;
 static struct ThudSourceReplay expected;
 CHECK(drop_fixture(&f.world,native,partial,weapon,32,0));adopt(&v);
#define DROP(c) do{if(!(c)){fprintf(stderr,"FAIL drop native%d partial%d weapon%d strict%d line%d T%u fault%d\n",native,partial,weapon,strict,__LINE__,v.world.gameTick,v.world.pc34NativeTimelineFault);goto done;}}while(0)
 DROP(M11_GameView_OpenSpellPanel(&v)&&M11_GameView_EnterRune(&v,5)&&M11_GameView_EnterRune(&v,3)&&M11_GameView_EnterRune(&v,3)&&v.world.party.champions[0].mana.current==153);
 DROP(M11_GameView_CastSpell(&v)&&v.world.gameTick==101&&!v.world.pc34NativeTimelineFault&&v.world.projectiles.count==1);
 birthPhysical=f.c14[0].eventIndex;
 DROP(phase(&v.world,101,&r)>=1&&!v.world.pc34NativeTimelineFault);
 DROP(phase(&v.world,102,&r)>=1&&!v.world.pc34NativeTimelineFault);
 DROP(partial?(thudGroup.next!=THING_NONE&&thudGroup.count==0&&thudGroup.health[0]>0):(thudGroup.next==THING_NONE&&!thudGroup.health[0]));
 DROP(!v.world.projectiles.count&&f.c14[0].next==THING_NONE&&read_u16(f.rawC14[0])==THING_NONE&&!v.world.projectiles.entries[0].reserved3);
 if(native){
  int clouds=0;
  DROP(f.c14[0].eventIndex==birthPhysical&&read_u16(f.rawC14[0]+6)==birthPhysical);
  for(int n=0;n<v.world.timeline.capacity;n++){
   struct DM1_Event_V1 cloud;struct TimelineEvent_Compat payload;unsigned short thing;unsigned char priority;
   if(!F0731_TIMELINE_NativeSlotLookup_Compat(&v.world.timeline,n,&cloud,&payload)||cloud.type!=25)continue;
   DROP(dm1_v1_c25_owner_receipt_unpack_pc34(payload.aux4,&thing,&priority)&&THING_GET_TYPE(thing)==15&&THING_GET_INDEX(thing)<4);
   if(thudC15[THING_GET_INDEX(thing)].type!=0)continue;
   DROP(payload.kind==TIMELINE_EVENT_EXPLOSION_ADVANCE&&cloud.map_time==DM1_MAP_TIME_MAKE(0,103)&&
    thudC15[THING_GET_INDEX(thing)].next!=THING_NONE&&payload.aux0>=0&&payload.aux0<EXPLOSION_LIST_CAPACITY&&
    v.world.explosions.entries[payload.aux0].creatorProjectileSlot==0&&
    v.world.explosions.entries[payload.aux0].sourceC15Fingerprint==(uint32_t)payload.aux3);
   clouds++;
  }
  DROP(clouds==1);
 }
 DROP(sound_count(&v.world,strict,&metal,&wood)>0&&wood>=1&&metal==(weapon?1:0));
 DROP(DM1_V1_F0230_ScheduleChampionHurtC20Pc34Compat(&v.world,0));
 if(native)DROP(thud_source_capture(&v.world,&expected)&&thud_source_run(&expected,103));
 {int dispatched=phase(&v.world,103,&r);
  if(native&&(dispatched<1||v.world.pc34NativeTimelineFault))thud_source_diagnostic(&v.world,&expected,dispatched);
  DROP(dispatched>=1&&!v.world.pc34NativeTimelineFault);
  if(native){int replayOk=dispatched==expected.removeCount&&thud_source_result(&v.world,&expected,&r);
   if(!replayOk)thud_source_diagnostic(&v.world,&expected,dispatched);
   DROP(replayOk);
  }
 }
 {int seen=0,last=1000,got9=0,got0=0,got4=0;
  for(int n=0;n<r.emissionCount;n++)if(r.emissions[n].kind==EMIT_SOUND_REQUEST){int x=r.emissions[n].payload[0];
   if(x==9||x==0||x==4){int pr=x==9?80:x==0?11:10;if(strict&&!native)DROP(pr<=last);last=pr;seen++;got9+=x==9;got0+=x==0;got4+=x==4;}}
  DROP(seen>=2&&got9==1&&got0==(weapon?1:0)&&got4>=1);
 }
 ok=1;
done:M11_GameView_Shutdown(&v);
#undef DROP
 CHECK(ok);printf("PASS paid drops %s partial%d weapon%d strict%d\n",native?"native":"compact",partial,weapon,strict);return 0;
}
static int component_offparty(void)
{
 struct ProjectileCreateInput_Compat in;struct TickResult_Compat r;int slot,physical;
 struct DM1_Event_V1 before,s;struct TimelineEvent_Compat beforePayload,payload;
 struct DungeonProjectile_Compat owner;struct ProjectileInstance_Compat live;unsigned char raw[8];
 CHECK(drop_fixture(&f.world,1,0,1,32,1));make_launch(&in,1,1);
 in.mapX=0;in.mapY=1;in.cell=0;in.direction=0;in.subtype=PROJECTILE_SUBTYPE_FIREBALL;in.associatedThing=0xff80;in.kineticEnergy=255;in.attack=90;in.stepEnergy=2;in.attackTypeCode=COMBAT_ATTACK_FIRE;
 CHECK(F0212_ORCH_CreateSourceProjectile_Compat(&f.world,&in,&slot));
 CHECK(phase(&f.world,101,&r)==1&&!f.world.pc34NativeTimelineFault);
 physical=f.c14[0].eventIndex;owner=f.c14[0];live=f.world.projectiles.entries[0];memcpy(raw,f.rawC14[0],8);
 CHECK(F0731_TIMELINE_NativeSlotLookup_Compat(&f.world.timeline,physical,&before,&beforePayload)&&before.type==49&&
  before.map_time==DM1_MAP_TIME_MAKE(1,104));
 for(unsigned tick=102;tick<=103;tick++){
  CHECK(phase(&f.world,tick,&r)==0&&!f.world.pc34NativeTimelineFault&&f.world.partyMapIndex==0);
  CHECK(!memcmp(&owner,&f.c14[0],sizeof(owner))&&!memcmp(&live,&f.world.projectiles.entries[0],sizeof(live))&&!memcmp(raw,f.rawC14[0],8));
  CHECK(F0731_TIMELINE_NativeSlotLookup_Compat(&f.world.timeline,physical,&s,&payload)&&thud_source_event_equal(&before,&s)&&!memcmp(&payload,&beforePayload,sizeof(payload)));
 }
 CHECK(phase(&f.world,104,&r)>=1&&!f.world.pc34NativeTimelineFault&&f.world.partyMapIndex==0);
 CHECK(thudGroup.next==THING_NONE&&!thudGroup.health[0]&&!f.world.projectiles.count&&f.c14[0].next==THING_NONE&&read_u16(f.rawC14[0])==THING_NONE);
 for(int n=0;n<f.world.timeline.capacity;n++)if(F0731_TIMELINE_NativeSlotLookup_Compat(&f.world.timeline,n,&s,&payload))CHECK(s.type!=20);
 return 0;
}
static int component_full_heap(void)
{
 struct ProjectileCreateInput_Compat in;struct TickResult_Compat r;int slot,physical,constructed;
 struct DM1_Event_V1 beforeEvent,s,c37Before;struct TimelineEvent_Compat beforePayload,p,c37Payload;
 struct DungeonProjectile_Compat beforeOwner;struct ProjectileInstance_Compat beforeLive;unsigned char beforeRaw[8];unsigned short beforeRawHP;
 thud_wall_heap=1;constructed=drop_fixture(&f.world,1,0,1,3,0);thud_wall_heap=0;CHECK(constructed);
 CHECK(thudGroup.health[0]==1&&thudGroup.cells==0&&thudRawGroup[5]==0);
 CHECK(F0731_TIMELINE_NativeSlotLookup_Compat(&f.world.timeline,0,&c37Before,&c37Payload)&&c37Before.type==37);
 /* Genuine offparty grace-flight makes unrelated row0 future104. */
 make_launch(&in,1,1);in.mapX=in.mapY=1;in.cell=0;in.direction=1;
 CHECK(F0212_ORCH_CreateSourceProjectile_Compat(&f.world,&in,&slot)&&slot==0);
 CHECK(phase(&f.world,101,&r)==1&&!f.world.pc34NativeTimelineFault);
 physical=f.c14[0].eventIndex;beforeOwner=f.c14[0];beforeLive=f.world.projectiles.entries[0];memcpy(beforeRaw,f.rawC14[0],8);
 CHECK(physical==1&&F0731_TIMELINE_NativeSlotLookup_Compat(&f.world.timeline,physical,&beforeEvent,&beforePayload)&&
  beforeEvent.type==49&&beforeEvent.map_time==DM1_MAP_TIME_MAKE(1,104));
 /* PRE-INPUT launcher-style component, not a sensor-caller claim. Cell1
  * misses the half-size creature atcell0; eastwall hits source square. */
 make_launch(&in,0,0);in.currentTick=101;in.mapX=in.mapY=0;in.cell=in.direction=1;
 in.ownerKind=PROJECTILE_OWNER_LAUNCHER;in.ownerIndex=-1;in.subtype=PROJECTILE_SUBTYPE_FIREBALL;
 in.associatedThing=0xff80;in.kineticEnergy=255;in.attack=90;in.stepEnergy=2;in.attackTypeCode=COMBAT_ATTACK_FIRE;
 CHECK(F0212_ORCH_CreateSourceProjectile_Compat(&f.world,&in,&slot)&&slot==1&&f.c14[1].eventIndex==2);
 CHECK(F0735_TIMELINE_NativePeek_Compat(&f.world.timeline,&slot,&s,&p)&&slot==2&&s.type==49&&s.map_time==102&&p.aux0==1);
 /* Original GROUP.C F0190:831–840 has not written Health=0 before
  * F0188 thud fatals; typed zero is the existing host outcome projection. */
 beforeRawHP=read_u16(thudRawGroup+6);
 CHECK(phase(&f.world,102,&r)<0&&f.world.pc34NativeTimelineFault);
 CHECK(!memcmp(&beforeOwner,&f.c14[0],sizeof(beforeOwner))&&!memcmp(&beforeLive,&f.world.projectiles.entries[0],sizeof(beforeLive))&&!memcmp(beforeRaw,f.rawC14[0],8));
 CHECK(F0731_TIMELINE_NativeSlotLookup_Compat(&f.world.timeline,physical,&s,&p)&&thud_source_event_equal(&s,&beforeEvent)&&!memcmp(&p,&beforePayload,sizeof(p)));
 CHECK(F0731_TIMELINE_NativeSlotLookup_Compat(&f.world.timeline,0,&s,&p)&&thud_source_event_equal(&s,&c37Before)&&!memcmp(&p,&c37Payload,sizeof(p)));
 CHECK(f.world.projectiles.entries[1].reserved3&&f.c14[1].next!=THING_NONE&&read_u16(f.rawC14[1])==f.c14[1].next&&
  f.c14[1].eventIndex==2&&read_u16(f.rawC14[1]+6)==2&&thudWeapon.next==THING_ENDOFLIST&&thudGroup.slot==(5<<10)&&
  read_u16(thudRawGroup+2)==(5<<10)&&f.world.creatureAICount==1);
 for(int n=0;n<f.world.timeline.capacity;n++)if(F0731_TIMELINE_NativeSlotLookup_Compat(&f.world.timeline,n,&s,&p))CHECK(s.type!=20);
 {int clouds=0,junk=0;
  for(int n=0;n<4;n++)if(thudC15[n].next!=THING_NONE){CHECK(thudC15[n].type!=40);clouds+=thudC15[n].type==0;}
  for(int n=0;n<12;n++)junk+=thudJunk[n].next!=THING_NONE&&thudJunk[n].type==34;
  CHECK(clouds==1&&junk>=1&&f.world.explosions.count==1&&thudGroup.health[0]==0&&read_u16(thudRawGroup+6)==beforeRawHP);
  CHECK(F0731_TIMELINE_NativeSlotLookup_Compat(&f.world.timeline,2,&s,&p)&&s.type==25&&s.map_time==103&&p.kind==TIMELINE_EVENT_EXPLOSION_ADVANCE);
  {unsigned short thing;unsigned char priority;
   CHECK(dm1_v1_c25_owner_receipt_unpack_pc34(p.aux4,&thing,&priority)&&THING_GET_TYPE(thing)==15&&THING_GET_INDEX(thing)<4&&
    s.priority==priority&&(s.c_cell|((unsigned)s.c_effect<<8))==thing&&p.aux0>=0&&p.aux0<EXPLOSION_LIST_CAPACITY&&
    f.world.explosions.entries[p.aux0].creatorProjectileSlot==1&&
    f.world.explosions.entries[p.aux0].sourceC15Fingerprint==(uint32_t)p.aux3&&
    thudC15[THING_GET_INDEX(thing)].next!=THING_NONE&&thudC15[THING_GET_INDEX(thing)].type==0);
  }
  {unsigned short thing=F0511_DUNGEON_GetSquareFirstThing_Compat(&f.dungeon,&f.things,0,0,0);int current=0,floorJunk=0,n;
   for(n=0;n<16384&&thing!=THING_ENDOFLIST;n++){
    CHECK(thing!=THING_NONE);current+=(thing&0x3fffu)==((14u<<10)|1u);
    if(THING_GET_TYPE(thing)==10){unsigned index=THING_GET_INDEX(thing);CHECK(index<12);floorJunk+=thudJunk[index].type==34;}
    thing=F0512_DUNGEON_GetThingNext_Compat(&f.things,thing);
   }
   CHECK(n<16384&&current==1&&floorJunk>=1);
  }
 }
 return 0;
}
static int door_fixture(int capacity,int weapon)
{
 CHECK(init_fixture(capacity,3));
 memset(&thudDoor,0,sizeof(thudDoor));memset(thudRawDoor,0,4);
 thudDoor.next=THING_ENDOFLIST;thudDoor.meleeDestructible=1;
 tw(thudRawDoor,THING_ENDOFLIST);thudRawDoor[3]=1;
 f.things.doors=&thudDoor;f.things.doorCount=f.things.thingCounts[0]=f.dungeon.header.thingCounts[0]=1;f.things.rawThingData[0]=thudRawDoor;
 f.map.doorSet0=1;f.squares[0]=(unsigned char)((DUNGEON_ELEMENT_DOOR<<5)|4);
 CHECK(F0514_DUNGEON_LinkThingToList_Compat(&f.dungeon,&f.things,0,THING_ENDOFLIST,0,0,0));
 memset(&thudWeapon,0,sizeof(thudWeapon));memset(thudRawWeapon,0,4);
 thudWeapon.next=THING_ENDOFLIST;thudWeapon.type=2;tw(thudRawWeapon,THING_ENDOFLIST);tw(thudRawWeapon+2,2);
 f.things.weapons=&thudWeapon;f.things.weaponCount=f.things.thingCounts[5]=f.dungeon.header.thingCounts[5]=1;f.things.rawThingData[5]=thudRawWeapon;
 hero_input(&f.world);if(weapon)f.world.party.champions[0].inventory[CHAMPION_SLOT_ACTION_HAND]=5<<10;
 return 0;
}
static int offered_door(int weapon,int full)
{
 static M11_GameViewState v;int ok=0,row=-1,combat=0,doorSlot=-1,soundSlot=-1;
 unsigned char actions[3];struct RngState_Compat oracle;int oldAudio;
 CHECK(!door_fixture(full?1:8,weapon));adopt(&v);
#define DOOR(c) do{if(!(c)){fprintf(stderr,"FAIL offereddoor weapon%d full%d line%d T%u fault%d\n",weapon,full,__LINE__,v.world.gameTick,v.world.pc34NativeTimelineFault);goto done;}}while(0)
 DOOR(M11_GameView_SetActingChampion(&v,0)&&M11_GameView_GetActingActionIndices(&v,actions));
 for(int n=0;n<3;n++)if(actions[n]==(weapon?DM1_ACTION_SWING:DM1_ACTION_KICK))row=n;
 DOOR(row>=0);oracle=v.world.masterRng;
 (void)F0732_COMBAT_RngRandom_Compat(&oracle,2);(void)F0732_COMBAT_RngRandom_Compat(&oracle,16);
 oldAudio=v.audioEventCount;
 {int accepted=M11_GameView_TriggerActionRow(&v,row);
  DOOR(full?(!accepted&&v.world.pc34NativeTimelineFault&&v.world.gameTick==100):(accepted&&!v.world.pc34NativeTimelineFault&&v.world.gameTick==101));}
 DOOR(v.world.masterRng.seed==oracle.seed);
 for(int n=0;n<v.lastTickResult.emissionCount;n++){
  const struct TickEmission_Compat* e=&v.lastTickResult.emissions[n];
  if(e->kind==EMIT_SOUND_REQUEST&&e->payload[0]==13){combat++;DOOR(e->payload[1]==0&&e->payload[2]==1&&e->payload[3]==0);}
 }
 /* The real bound F0064 mode1 call owns pending audio BEFORE strength.
  * There is no legacy13 emission to consume or duplicate. A late fatal C20
  * leaves this actual pending owner unflushed; no post-fault source call. */
 DOOR(combat==0&&v.dm1Pc34SourceSoundBound&&
  v.dm1Pc34SourceSoundRuntime.user==&v&&v.dm1Pc34SourceSoundRuntime.request&&
  v.audioEventCount==oldAudio+(full?0:1));
 {const DM1_SoundData* row13=DM1_Sound_GetDefaultSoundData(13);
  DOOR(row13&&row13->priority==40);
  if(full)DOOR(v.dm1Pc34PendingSound.pendingSoundIndex==13&&
   v.dm1Pc34PendingSound.pendingSoundVolume==3);
  else DOOR(v.dm1Pc34PendingSound.pendingSoundIndex==DM1_PENDING_NONE&&
   v.dm1Pc34PendingSound.pendingSoundVolume==0);
 }
 for(int n=0;n<v.world.timeline.capacity;n++){
  struct DM1_Event_V1 s;struct TimelineEvent_Compat p;
  if(!F0731_TIMELINE_NativeSlotLookup_Compat(&v.world.timeline,n,&s,&p))continue;
  if(s.type==2){DOOR(doorSlot<0&&s.map_time==DM1_MAP_TIME_MAKE(0,102)&&s.priority==0&&s.b_mapX==0&&s.b_mapY==0);doorSlot=n;}
  if(s.type==20){DOOR(soundSlot<0&&s.map_time==DM1_MAP_TIME_MAKE(0,101)&&s.priority==10&&s.b_mapX==0&&s.b_mapY==1&&s.c_cell==4&&!s.c_effect&&p.aux1==4&&p.aux2==20&&p.aux3==DM1_ATARI_C20_RECEIPT&&p.aux4==10);soundSlot=n;}
 }
 DOOR(doorSlot>=0&&(full?soundSlot<0:soundSlot>doorSlot));
 if(full)DOOR(v.world.party.champions[0].stamina.current==500);
 else DOOR(v.actionDisabledTicks[0]==5);
 ok=1;
done:M11_GameView_Shutdown(&v);
#undef DOOR
 CHECK(ok);printf("PASS offered door weapon%d full%d\n",weapon,full);return 0;
}
static int generic_attack_audio(void)
{
 static M11_GameViewState v;int ok=0,before;
 CHECK(drop_fixture(&f.world,1,1,0,32,0));adopt(&v);
 before=v.audioEventCount;
 if(M11_GameView_HandleInput(&v,M12_MENU_INPUT_ACTION)!=M11_GAME_INPUT_IGNORED&&
    !v.world.pc34NativeTimelineFault&&v.audioEventCount==before+1)ok=1;
 M11_GameView_Shutdown(&v);CHECK(ok);return 0;
}
int main(int argc,char** argv)
{
 const char* select=argc>1?argv[1]:"all";
 CHECK(!thud_source_handtrace());
 if(!strcmp(select,"compact-control"))return public_drop(0,0,1,0)||public_drop(0,1,0,0);
 if(!strcmp(select,"strict-compact"))return public_drop(0,0,1,1)||public_drop(0,1,0,1);
 if(!strcmp(select,"native"))return public_drop(1,0,1,1)||public_drop(1,1,0,1);
 if(!strcmp(select,"party-full"))return component_full_heap();
 if(!strcmp(select,"offparty"))return component_offparty();
 if(!strcmp(select,"door"))return offered_door(0,0)||offered_door(1,0)||offered_door(1,1)||generic_attack_audio();
 if(strcmp(select,"all")){fprintf(stderr,"Unknown case %s\n",select);return 2;}
 CHECK(!public_drop(0,0,1,0));CHECK(!public_drop(0,1,0,0));
 for(int native=0;native<2;native++){
  CHECK(!public_drop(native,0,1,1));CHECK(!public_drop(native,1,0,1));
 }
 CHECK(!component_offparty());CHECK(!component_full_heap());
 CHECK(!offered_door(0,0));CHECK(!offered_door(1,0));CHECK(!offered_door(1,1));CHECK(!generic_attack_audio());
 puts("PASS source delayed thud/drop/public door component suite");return 0;
}
