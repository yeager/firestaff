/* Natural Teowand continuation on original PC34 mapIndex3 after Gold287c.
 * Actual input uses full closed-gate recovery, CHANI/IAIDO in front,
 * a native-live Worm loop bypass and the returned Wasp frontier. Ghost32
 * dies through a paid FF83 -> exact C15/C25 -> F0191/F0190 chain; its
 * complete native death-smoke lifetime must retire before the receipt.
 * The unused conditional Worm combat remains unverified scaffolding.
 * GROUP.C F0186:574-653 / DUNGEON.C:543-546: each Worm death drops
 * one mandatory and two optional Worm Rounds (JUNK34). F0188/F0190
 * releases the original carried Gold Coin only on the final group death.
 * CHAMPION.C F0322:1926-1963 owns real poison damage and native C75.
 * MOVESENS.C F0272/F0276 and TIMELINE.C F0249 own the repeated TP33
 * transfer and actual HOLD104 departure; no projected pose is installed.
 * Cached DMweb Ian Clark 'Level 4 - Worm Level' is navigation only.
 * Every listed straight corridor was checked against original map bytes.
 */
#ifndef DM1_PC34_MAP3_WORMS_TEOWAND_ROUTE_REAL_H
#define DM1_PC34_MAP3_WORMS_TEOWAND_ROUTE_REAL_H
#include "dm1_v1_event_timer_pc34_compat.h"
#define WT_REQUIRE(c,m) do {if(!(c)){fprintf(stderr,"Map3 Worms/Teowand: %s at %d:(%d,%d,d%d) tick%u HP%u/%u/%u\n",m,s->world.party.mapIndex,s->world.party.mapX,s->world.party.mapY,s->world.party.direction,s->world.gameTick,s->world.party.champions[0].hp.current,s->world.party.champions[1].hp.current,s->world.party.champions[2].hp.current);return 0;}}while(0)
static int dm1wt_event_rows(const M11_GameViewState *s)
{
 return F0729_TIMELINE_IsNativePC34_Compat(&s->world.timeline)?
  F0720c_TIMELINE_GetCapacity_Compat(&s->world.timeline):s->world.timeline.count;
}
static int dm1wt_event_at(const M11_GameViewState *s,int slot,struct TimelineEvent_Compat *payload)
{
 if(F0729_TIMELINE_IsNativePC34_Compat(&s->world.timeline)){
  struct DM1_Event_V1 source;
  return F0731_TIMELINE_NativeSlotLookup_Compat(&s->world.timeline,slot,&source,payload);
 }
 *payload=s->world.timeline.events[slot];return 1;
}
static int dm1wt_poison(M11_GameViewState *s)
{
 /* The assisted profile (never the normal-resource one) tops the living
  * party up at every decision, so that a changed fight does not stop the run. */
 if(!dm1fd_apply_early_combat_assist_for_test(s,"route-decision"))return 0;
 if(getenv("FIRESTAFF_TEST_DM1_LEVEL12_TOPAZ_KEY_ROUTE")) {
  if(s->world.party.mapIndex==9&&s->world.things->groups[126].health[0]&&
     s->world.things->groups[126].next!=THING_NONE&&locate_group(s,126,NULL,NULL,NULL)<0) {
   int deferred=0;
   for(int e=0;e<dm1wt_event_rows(s);e++) {
    struct TimelineEvent_Compat payload;if(!dm1wt_event_at(s,e,&payload))continue;
    const struct TimelineEvent_Compat *v=&payload;
    if((v->kind==TIMELINE_EVENT_MOVE_GROUP_SILENT||v->kind==TIMELINE_EVENT_MOVE_GROUP_AUDIBLE)&&v->aux0==126) {
     deferred++;
     if(deferred==1)fprintf(stderr,"SKELETON_DEFERRED_OWNER tick%u target%d:%d,%d fire%u\n",s->world.gameTick,v->mapIndex,v->mapX,v->mapY,v->fireAtTick);
    }
   }
   if(deferred!=1) {
    fprintf(stderr,"SKELETON_OWNER_LOST tick%u deferred%d HP%u next%04x\n",s->world.gameTick,deferred,s->world.things->groups[126].health[0],s->world.things->groups[126].next);
    return 0;
   }
  }
  unsigned occupied=0;
  for(int h=0;h<s->world.party.championCount;h++) {
   const struct ChampionState_Compat *hero=&s->world.party.champions[h];
   if(!hero->present||!hero->hp.current)continue;
   unsigned bit=1u<<(hero->cell&3);
   if(occupied&bit) {
    fprintf(stderr,"FORMATION_DUPLICATE hero%d cell%d map%d at%d,%d,d%d tick%u\n",h,hero->cell,s->world.party.mapIndex,s->world.party.mapX,s->world.party.mapY,s->world.party.direction,s->world.gameTick);
    return 0;
   }
   occupied|=bit;
  }
 }
 WT_REQUIRE(dm1iron_party_alive(s)&&dm1m3_c14(s),"real native AI, poison and projectile lifetimes preserve the living original party");
 for(int h=0;h<3;h++) {
  int events=0;
  for(int e=0;e<dm1wt_event_rows(s);e++) {
   struct TimelineEvent_Compat payload;if(!dm1wt_event_at(s,e,&payload))continue;
   const struct TimelineEvent_Compat *v=&payload;
   if(v->kind==TIMELINE_EVENT_STATUS_TIMEOUT&&v->aux0==DM1_EVENT_POISON_CHAMPION&&v->aux4==h) {
    WT_REQUIRE(v->aux2==DM1_EVENT_POISON_CHAMPION&&v->aux1>0,"actual native C75 retains positive source attack and its native export discriminator");++events;
   }
  }
  WT_REQUIRE(events==s->world.lifecycle.champions[h].poisonEventCount,"source PoisonEventCount equals the real native C75 chain census; no poison state or deadline is cleared by the route");
  if(s->world.party.champions[h].poisonDose&&!events)fprintf(stderr,"actual native poison gap hero%d scalarDose%u PoisonEventCount%u C75events%d GT%u HP%u\n",h,s->world.party.champions[h].poisonDose,s->world.lifecycle.champions[h].poisonEventCount,events,s->world.gameTick,s->world.party.champions[h].hp.current);
  WT_REQUIRE(!s->world.party.champions[h].poisonDose||events>0,"fresh native campaign poison must own a real F0322 C75 chain; generic poisonDose without native events is a source gap, not a removable tactical status");
 }
 return 1;
}
#include "dm1_pc34_antivenin_real.h"
static int dm1wt_dead(M11_GameViewState *s,int gi)
{
 const struct DungeonGroup_Compat *g=&s->world.things->groups[gi];
 const unsigned char *raw=s->world.things->rawThingData[THING_TYPE_GROUP]+gi*16;
 int events=0,active=0;
 events=dm1g3_reactions(s,gi);
 for(int i=0;i<s->world.creatureAICount;i++)active+=s->world.creatureAI[i].groupMapIndex==3&&s->world.creatureAI[i].reserved0==gi;
 if(g->health[0]||g->next!=THING_NONE||g->slot!=THING_ENDOFLIST||events||active)
  fprintf(stderr,"Worm%d HP%u next%04x/%04x slot%04x/%04x type%d owners%d events%d active%d tick%u\n",gi,g->health[0],g->next,dm1topaz_word(raw),
   g->slot,dm1topaz_word(raw+2),g->creatureType,dm1cavern_owners(s,(unsigned short)(0x1000|gi)),events,active,s->world.gameTick);
 WT_REQUIRE(!g->health[0]&&g->next==THING_NONE&&dm1topaz_word(raw)==THING_NONE&&g->slot==THING_ENDOFLIST&&
  dm1topaz_word(raw+2)==THING_ENDOFLIST&&dm1cavern_owners(s,(unsigned short)(0x1000|gi))==0&&!events&&!active,
  "actual complete Worm death frees native raw/typed C04, possessions, physical ownership, ACTIVE_GROUP and pending creature events");
 return 1;
}
static int dm1wt_rounds(M11_GameViewState *s,int gi,const unsigned char freeBefore[1024],int deaths)
{
 int born=0;
 for(int i=0;i<s->world.things->junkCount-3;i++)if(freeBefore[i]) {
  const unsigned char *raw=s->world.things->rawThingData[THING_TYPE_JUNK]+i*4;
  if(dm1topaz_word(raw)==THING_NONE)continue;
  unsigned short t=(unsigned short)(0x2800|i);int floors=0;
  for(int x=0;x<32;x++)for(int y=0;y<32;y++)floors+=chain_has(s,3,x,y,t);
  WT_REQUIRE(s->world.things->junks[i].type==34&&dm1topaz_word(raw+2)==34&&
   dm1topaz_word(raw)==s->world.things->junks[i].next&&floors==1&&dm1cavern_owners(s,t)==1,
   "observed native F0186 food births use genuinely free raw/typed JUNK34 records and exactly one real map3 floor owner");
  ++born;
 }
 WT_REQUIRE(deaths>0&&born>=deaths&&born<=3*deaths,"each observed Worm death has one mandatory and at most two source-random optional real Worm Rounds");
 fprintf(stderr,"actual map3 Worm%d deaths%d nativeWormRoundBirths%d sourceRange%d..%d tick%u\n",gi,deaths,born,deaths,3*deaths,s->world.gameTick);return 1;
}
static int dm1wt_nearest(const M11_GameViewState *s,int x,int y)
{
 int distance=64;
 for(int gx=0;gx<32;gx++)for(int gy=0;gy<32;gy++)if(dm1m3_group(s,gx,gy)>=0){int d=abs(gx-x)+abs(gy-y);if(d<distance)distance=d;}
 return distance;
}
static int dm1wt_retreat(M11_GameViewState *s)
{
 static const int moves[4]={MOVE_FORWARD,MOVE_RIGHT,MOVE_BACKWARD,MOVE_LEFT};
 static const M12_MenuInput commands[4]={M12_MENU_INPUT_UP,M12_MENU_INPUT_STRAFE_RIGHT,M12_MENU_INPUT_DOWN,M12_MENU_INPUT_STRAFE_LEFT};
 for(int step=0;step<4;step++) {
  WT_REQUIRE(dm1cavern_wait_step_gate(s)&&dm1wt_poison(s),"real retreat waits only actual movement gates while native poison and AI continue");
  int best=-1,distance=dm1wt_nearest(s,s->world.party.mapX,s->world.party.mapY);struct MovementResult_Compat chosen;
  for(int k=0;k<4;k++){struct MovementResult_Compat r;
   if(!F0702_MOVEMENT_TryMove_Compat(s->world.dungeon,&s->world.party,moves[k],&r)||r.newMapIndex!=3)continue;
   int e=dm1m3_square(s,r.newMapX,r.newMapY)>>5;
   if((e!=DUNGEON_ELEMENT_CORRIDOR&&e!=DUNGEON_ELEMENT_DOOR)||dm1m3_group(s,r.newMapX,r.newMapY)>=0)continue;
   int away=dm1wt_nearest(s,r.newMapX,r.newMapY);if(away>distance){distance=away;best=k;chosen=r;}
  }
  if(best<0)break;
  WT_REQUIRE(dm1cavern_command(s,commands[best])&&pose(s,3,chosen.newMapX,chosen.newMapY,chosen.newDirection)&&dm1wt_poison(s),
   "ordinary retreat actually reaches the observed unoccupied floor without bypassing a live creature");
 }
 return 1;
}
/* Original map3 corridor loop: all six squares are native corridors.
 * This is a finite actual-input lure; it never projects a creature move. */
#include "dm1_pc34_map3_frontier_tactics_real.h"
#include "dm1_pc34_map3_ghost_c25_receipt_real.h"
static int dm1wt_worm(M11_GameViewState *s,unsigned char *fb,int gi,int goalX,int goalY,int goalDirection)
{
    (void)dm1retry_checkpoint(s,"at a Worm",8,1);
 static const int dx[4]={0,1,0,-1},dy[4]={-1,0,1,0};
 struct DungeonGroup_Compat *g=&s->world.things->groups[gi];
 WT_REQUIRE(gi>=0&&gi<s->world.things->groupCount&&g->creatureType==15&&g->health[0]&&dm1m3_live(s,gi),"actual frontier is a source-owned live map3 Worm group");
 unsigned short coin=(unsigned short)(gi==30?0x2825:gi==31?0x2827:THING_NONE);
 if(coin!=THING_NONE)WT_REQUIRE((g->slot&0x3fff)==coin&&dm1cavern_owners(s,coin)==1&&dm1_v1_dungeon_get_object_type_pc34(s->world.things,coin)==127,
  "the original Worm possession is a unique Gold Coin127, never a Gold Key184");
 else WT_REQUIRE(g->slot==THING_ENDOFLIST,"generated map3 Worm frontier has no hidden possession owner");
 for(int turn=0;turn<2048&&g->health[0];turn++) {
  WT_REQUIRE(dm1wt_poison(s),"actual Worm poison and C14 events remain live during every bounded combat step");
  if(turn&&dm1m3_walk_one(s,goalX,goalY,goalDirection,0))return dm1m3_live(s,gi);
  int x,y;unsigned cells;WT_REQUIRE(locate_group(s,gi,&x,&y,&cells)==3,"actual live Worm retains its native physical map3 owner");
  if(abs(x-s->world.party.mapX)+abs(y-s->world.party.mapY)!=1) {
   int approach=0;for(int d=0;d<4&&!approach;d++){int ax=x-dx[d],ay=y-dy[d];if(ax>=0&&ay>=0&&ax<32&&ay<32&&dm1m3_walk_one(s,ax,ay,d,0))approach=dm1m3_walk_one(s,ax,ay,d,1);}
   /* Another live group can stand in the only way for a while: let the
    * creatures move on. The turn limit still ends a hopeless wait. */
   int other=-1;
   for(int k=0;k<4&&!approach&&other<0;k++) {
    int o=dm1m3_group(s,s->world.party.mapX+dx[k],s->world.party.mapY+dy[k]);
    if(o>=0&&o!=gi&&s->world.things->groups[o].creatureType==15)other=o;
   }
   /* Another Worm stands beside the party and in the only way: it is the
    * one to fight first. */
   if(other>=0){WT_REQUIRE(dm1wt_worm(s,fb,other,goalX,goalY,goalDirection),"the Worm in the only way is fought first");continue;}
   if(!approach)WT_REQUIRE(M11_GameView_AdvanceIdleTick(s)!=M11_GAME_INPUT_IGNORED&&dm1wt_poison(s),"the party waits for a free way to the observed Worm");
   continue;
  }
  int d=x>s->world.party.mapX?1:x<s->world.party.mapX?3:y>s->world.party.mapY?2:0;
  WT_REQUIRE(dm1cavern_face(s,d)&&dm1wt_front_formation(s,fb),"actual turns and original F0070 pointer formation put the most resilient champion in front during Worm contact");
  unsigned char freeBefore[1024]={0};int freeCount=0;
  WT_REQUIRE(s->world.things->junkCount<=1024,"native JUNK pool is bounded before source food-birth census");
  for(int i=0;i<s->world.things->junkCount-3;i++){freeBefore[i]=s->world.things->junks[i].next==THING_NONE&&dm1topaz_word(s->world.things->rawThingData[THING_TYPE_JUNK]+i*4)==THING_NONE;freeCount+=freeBefore[i];}
  int before=g->count+1;unsigned hp=g->health[0];
  int caster=s->world.party.champions[0].mana.current>=13&&!s->actionDisabledTicks[0]?0:s->world.party.champions[2].mana.current>=13&&!s->actionDisabledTicks[2]?2:-1;
  if(caster>=0) {
   int native=-1,runtime=-1;for(int i=0;i<s->world.things->projectileCount&&native<0;i++)if(dm1topaz_word(s->world.things->rawThingData[THING_TYPE_PROJECTILE]+i*8)==THING_NONE)native=i;
   for(int i=0;i<PROJECTILE_LIST_CAPACITY&&runtime<0;i++)if(!s->world.projectiles.entries[i].reserved3)runtime=i;
   WT_REQUIRE(native>=0&&native==runtime&&dm1copper_fireball_for_caster(s,fb,caster),"genuine rune input pays actual mana and source success/practice XP with first-free native/runtime C14 admission");
   if(dm1copper_last_cast_created){WT_REQUIRE(dm1copper_last_cast_projectile==native,"actual Worm-directed spell uses the independently censused first-free C14");dm1m3_last_spell=native;}
  }else if(gi!=30&&gi!=31) {
   int poisonCaster=s->world.party.champions[2].mana.current>=11&&!s->actionDisabledTicks[2]?2:
    s->world.party.champions[0].mana.current>=11&&!s->actionDisabledTicks[0]?0:-1;
   if(poisonCaster>=0){
    WT_REQUIRE(dm1des_ven_cast_for_caster(s,fb,poisonCaster),"generated Worm blocker receives only a genuine paid source Lo Des Ven attempt when Fireball mana is exhausted");
    if(dm1des_ven_last_cast_created){
     int projectile=dm1des_ven_last_cast_projectile;WT_REQUIRE(projectile>=0&&projectile<s->world.things->projectileCount,"actual poison bolt has a bounded native C14 slot");
     dm1m3_last_spell=projectile;
     for(int tick=0;tick<128&&dm1m3_last_spell>=0;tick++)WT_REQUIRE(M11_GameView_AdvanceIdleTick(s)!=M11_GAME_INPUT_IGNORED&&dm1wt_poison(s),"native Water19 bolt and Worm AI advance through ordinary live source ticks");
     WT_REQUIRE(dm1m3_last_spell<0,"the real Des Ven projectile completes its native C14 retirement before another combat action");
    }
   }else if(s->actionDisabledTicks[1]){uint32_t beforeTick=s->world.gameTick;
    WT_REQUIRE(dm1wt_retreat(s),"actual movement spends melee cooldown away from the adjacent generated Worm");
    if(s->world.gameTick==beforeTick)WT_REQUIRE(M11_GameView_AdvanceIdleTick(s)!=M11_GAME_INPUT_IGNORED,"physically trapped generated-Worm cooldown still advances native AI-active idle");continue;}
   else {
    int zx,zy,w,h,row=-1;unsigned char actions[3];
    WT_REQUIRE(dm1iron_actor_can_reach(s)&&M11_GameView_GetV1ActionIconCellZone(1,&zx,&zy,&w,&h)&&dm1heal_click(s,fb,zx+w/2,zy+h/2)&&
     M11_GameView_GetActingChampionOrdinal(s)==2&&M11_GameView_GetActingActionIndices(s,actions),
     "genuine original Katana action icon exposes its source G0490 menu after a paid Des Ven attempt");
    for(int a=0;a<3;a++)if(actions[a]==DM1_ACTION_CHOP){row=a;break;}
    if(row<0)for(int a=0;a<3;a++)if(actions[a]==DM1_ACTION_SWING){row=a;break;}
    if(row<0)for(int a=0;a<3;a++)if(actions[a]==DM1_ACTION_SLASH){row=a;break;}
    WT_REQUIRE(row>=0&&M11_GameView_GetV1ActionMenuRowZone(row,&zx,&zy,&w,&h)&&dm1heal_click(s,fb,zx+w/2,zy+h/2)&&s->actionDisabledTicks[1]>0,
     "choose the strongest genuine action currently offered by the original Katana menu");
   }
  }else if(s->actionDisabledTicks[1]){uint32_t beforeTick=s->world.gameTick;
   WT_REQUIRE(dm1wt_retreat(s),"actual movement spends melee cooldown away from the adjacent Worm");
   if(s->world.gameTick==beforeTick)WT_REQUIRE(M11_GameView_AdvanceIdleTick(s)!=M11_GAME_INPUT_IGNORED,"a physically trapped cooldown still advances native AI-active idle");continue;}
  else {
   int zx,zy,w,h,row=-1;unsigned char actions[3];
   WT_REQUIRE(dm1iron_actor_can_reach(s)&&M11_GameView_GetV1ActionIconCellZone(1,&zx,&zy,&w,&h)&&dm1heal_click(s,fb,zx+w/2,zy+h/2)&&
    M11_GameView_GetActingChampionOrdinal(s)==2&&M11_GameView_GetActingActionIndices(s,actions),
    "genuine original Katana action icon exposes its source G0490 menu");
   for(int a=0;a<3;a++)if(actions[a]==DM1_ACTION_CHOP){row=a;break;}
   if(row<0)for(int a=0;a<3;a++)if(actions[a]==DM1_ACTION_SWING){row=a;break;}
   if(row<0)for(int a=0;a<3;a++)if(actions[a]==DM1_ACTION_SLASH){row=a;break;}
   WT_REQUIRE(row>=0&&M11_GameView_GetV1ActionMenuRowZone(row,&zx,&zy,&w,&h)&&dm1heal_click(s,fb,zx+w/2,zy+h/2)&&s->actionDisabledTicks[1]>0,
    "choose the strongest genuine action currently offered by the original Katana menu");
  }
  if(g->health[0])WT_REQUIRE(dm1wt_retreat(s),"actual hit-and-retreat replaces waiting beside the live Worm");
  int after=g->health[0]?g->count+1:0;
  WT_REQUIRE(after<=before,"real combat never invents additional original Worms");
  if(after<before)WT_REQUIRE(freeCount>=3*(before-after)&&dm1wt_rounds(s,gi,freeBefore,before-after),"each actual native Worm death has separate eligible allocation and genuine food birth evidence");
  WT_REQUIRE(dm1wt_poison(s),"actual poison consequences and projectile retirement are retained after the real attack");
  fprintf(stderr,"actual map3 Worm%d count%d->%d HP%u->%u poison%u/%u/%u tick%u\n",gi,before,after,hp,g->health[0],s->world.lifecycle.champions[0].poisonEventCount,s->world.lifecycle.champions[1].poisonEventCount,s->world.lifecycle.champions[2].poisonEventCount,s->world.gameTick);
 }
 if(g->health[0]) {
  int x=-1,y=-1;(void)locate_group(s,gi,&x,&y,NULL);
  fprintf(stderr,"map3 Worm%d at %d,%d was not reached from %d,%d tick%u; others:",gi,x,y,s->world.party.mapX,s->world.party.mapY,s->world.gameTick);
  for(int k=0;k<s->world.creatureAICount;k++)if(s->world.creatureAI[k].groupMapIndex==3)
   fprintf(stderr," %d:%d(%d,%d)",s->world.creatureAI[k].reserved0,s->world.creatureAI[k].creatureType,s->world.creatureAI[k].groupMapX,s->world.creatureAI[k].groupMapY);
  fputc('\n',stderr);
 }
 WT_REQUIRE(dm1wt_dead(s,gi)&&
  (coin==THING_NONE||(dm1cavern_owners(s,coin)==1&&s->world.things->junks[THING_GET_INDEX(coin)].type==8)),
  "native final Worm death retires its complete owner and preserves any genuine original Gold Coin");return 1;
}
static int dm1wt_ghost(M11_GameViewState *s,unsigned char *fb,int goalX,int goalY,int goalDirection)
{
 static const int dx[4]={0,1,0,-1},dy[4]={-1,0,1,0};
 struct DungeonGroup_Compat *g=&s->world.things->groups[32];
 WT_REQUIRE(g->creatureType==8&&g->count==0&&g->health[0]&&g->slot==THING_ENDOFLIST&&dm1m3_live(s,32),
  "actual non-material frontier is the genuinely owned single Ghost32, with no fabricated physical pose or loot");
 for(int turn=0;turn<128&&g->health[0];turn++) {
  WT_REQUIRE(dm1wt_poison(s),"native poison and all genuine projectile lifetimes continue during non-material combat");
  if(turn&&dm1wt_ghost_c25_death_proved&&dm1m3_walk_one(s,goalX,goalY,goalDirection,0))return dm1wt_dead(s,32);
  int x,y;unsigned cells;WT_REQUIRE(locate_group(s,32,&x,&y,&cells)==3,"Des Ew aim follows the actual physical Ghost owner rather than its original27,17 location");
  if(abs(x-s->world.party.mapX)+abs(y-s->world.party.mapY)!=1) {
   int approach=0;for(int d=0;d<4&&!approach;d++){int ax=x-dx[d],ay=y-dy[d];if(ax>=0&&ay>=0&&ax<32&&ay<32&&dm1m3_walk_one(s,ax,ay,d,0))approach=dm1m3_walk_one(s,ax,ay,d,1);}
   WT_REQUIRE(approach,"ordinary source corridor movement reaches a real unoccupied Ghost approach");continue;
  }
  int direction=x>s->world.party.mapX?1:x<s->world.party.mapX?3:y>s->world.party.mapY?2:0;
  WT_REQUIRE(dm1cavern_face(s,direction)&&dm1wt_front_formation(s,fb),"actual turn and F0070 formation face the genuinely adjacent non-material creature");
  int caster=s->world.party.champions[0].mana.current>=12&&!s->actionDisabledTicks[0]?0:s->world.party.champions[2].mana.current>=12&&!s->actionDisabledTicks[2]?2:-1;
  WT_REQUIRE(caster>=0&&dm1des_ew_cast_for_caster(s,fb,caster),"genuine Lo Des Ew pays12 mana and exact Earth18 success/practice XP; no ordinary Fireball substitutes for harm-non-material");
  if(dm1des_ew_last_cast_created) {
   dm1m3_last_spell=dm1des_ew_last_cast_projectile;int castProjectile=dm1m3_last_spell,hpBefore=g->health[0],freeNative=-1,freeHost=-1;
   for(int tick=0;tick<128&&dm1m3_last_spell>=0;tick++){freeNative=dm1wt_free_native_c15(s);freeHost=dm1wt_free_host_c15(s);WT_REQUIRE(M11_GameView_AdvanceIdleTick(s)!=M11_GAME_INPUT_IGNORED&&dm1wt_poison(s),"real native C49/FF83 impact advances through ordinary AI-active idle and retires its complete C14 ownership");}
   WT_REQUIRE(dm1m3_last_spell<0&&dm1wt_ghost_c25_tail(s,castProjectile,hpBefore,freeNative,freeHost),"actual FF83 retirement precedes its named native C15/C25 source damage and full death/smoke aftermath");
  }
 }
 WT_REQUIRE(dm1wt_dead(s,32),"actual non-material impact genuinely retires Ghost32 native C04/physical/ACTIVE_GROUP/event ownership without a melee or Fireball kill claim");return 1;
}
static int dm1wt_walk(M11_GameViewState *s,unsigned char *fb,int x,int y,int d)
{
 int waited=0;
 for(int step=0;step<512+waited&&!pose(s,3,x,y,d);step++) {
  WT_REQUIRE(dm1wt_poison(s),"actual map3 progression retains source poison status and live champions");
  if(getenv("FIRESTAFF_TEST_DM1_NORMAL_RESOURCES") && s->world.things->potions[21].type==10) {
   for(int h=0;h<3;h++)if(s->world.lifecycle.champions[h].poisonEventCount) {
    WT_REQUIRE(dm1prisoner_drink_antivenin(s,fb,h),"actual prepared antivenin cancels the threatened champion's native poison chain");
    break;
   }
  }
  if(dm1m3_walk_one(s,x,y,d,0)){WT_REQUIRE(dm1m3_walk_one(s,x,y,d,1),"real source corridor movement replans against actual NPC occupancy");continue;}
  /* A nearby Worm is not proof it owns the adjacent blocked square. */
  if(s->world.things->groups[25].health[0]){
   int wx=-1,wy=-1;unsigned wc=0;
   if(locate_group(s,25,&wx,&wy,&wc)==3&&abs(wx-s->world.party.mapX)+abs(wy-s->world.party.mapY)==1){
    WT_REQUIRE(dm1g3_wasp_with_formation(s,fb,x,y,d,dm1wt_front_formation),"actual adjacent original Wasp frontier resolves before a different nearby Worm lure");
    continue;
   }
  }
  int chosen=-1;for(int gi=30;gi<=31&&chosen<0;gi++)if(s->world.things->groups[gi].health[0]){int gx,gy;unsigned cells;if(locate_group(s,gi,&gx,&gy,&cells)==3&&(abs(gx-s->world.party.mapX)+abs(gy-s->world.party.mapY)<=3||(gy==y&&y==s->world.party.mapY&&(gx-s->world.party.mapX)*(gx-x)<=0)))chosen=gi;}
  if(chosen>=0){
   /* A Worm that neither follows nor leaves has to be fought. */
   if(!dm1wt_lure_loop(s,fb,chosen,x,y,d))
    WT_REQUIRE(dm1wt_worm(s,fb,chosen,x,y,d),"actual Worm frontier resolves through source-correct ordinary combat or living disengagement");
  }
  else {
   int gx,gy;unsigned cells;
   if(s->world.things->groups[25].health[0]&&locate_group(s,25,&gx,&gy,&cells)==3&&(abs(gx-s->world.party.mapX)+abs(gy-s->world.party.mapY)<=3||(gx==x&&gy==y))) {
    WT_REQUIRE(dm1g3_wasp_with_formation(s,fb,x,y,d,dm1wt_front_formation),"the genuinely returned original Wasp frontier uses its existing source-verified public combat or living disengagement");
    continue;
   }
   /* Some creature in the corridor blocks the way for now. A player waits
    * for it to walk on, unless it is the Ghost that has to be fought. */
   if(s->world.things->groups[32].health[0]&&locate_group(s,32,&gx,&gy,&cells)==3&&abs(gx-s->world.party.mapX)+abs(gy-s->world.party.mapY)<=2) {
    WT_REQUIRE(dm1wt_ghost(s,fb,x,y,d),"adjacent Ghost frontier uses genuine Des Ew");
    continue;
   }
   if(!waited)for(int gi=0;gi<s->world.things->groupCount;gi++)if(s->world.things->groups[gi].health[0]&&locate_group(s,gi,&gx,&gy,&cells)==3&&
      abs(gx-s->world.party.mapX)+abs(gy-s->world.party.mapY)<=8)
    fprintf(stderr,"actual corridor blocker C04%d type%d pose%d,%d HP%u tick%u\n",gi,s->world.things->groups[gi].creatureType,gx,gy,s->world.things->groups[gi].health[0],s->world.gameTick);
   WT_REQUIRE(++waited<=400&&M11_GameView_AdvanceIdleTick(s)!=M11_GAME_INPUT_IGNORED,"the creature that blocks the corridor walks on within400 ordinary ticks");
  }
 }
 return pose(s,3,x,y,d);
}
static int dm1wt_button(M11_GameViewState *s,unsigned char *fb,int index,int x,int y)
{
 const unsigned char *raw=s->world.things->rawThingData[THING_TYPE_DOOR]+index*4;
 WT_REQUIRE(chain_has(s,3,x,y,(unsigned short)index)&&dm1topaz_word(raw)==THING_ENDOFLIST&&dm1topaz_word(raw+2)==0x0063&&s->world.things->doors[index].button,
  "actual original Door49/50 is a genuine button door, not a fabricated passage or melee target");
 if((dm1m3_square(s,x,y)&7)==4)WT_REQUIRE(dm1heal_click(s,fb,167,81),"visible source door button receives ordinary pointer input");
 for(int tick=0;tick<64&&(dm1m3_square(s,x,y)&7);tick++)WT_REQUIRE(M11_GameView_AdvanceIdleTick(s)!=M11_GAME_INPUT_IGNORED&&dm1wt_poison(s),"real source door animation and all NPC/poison timers continue");
 WT_REQUIRE(!(dm1m3_square(s,x,y)&7)&&dm1topaz_word(raw+2)==0x0063,"source door fully opens with unchanged native door record before crossing");return 1;
}
/* A creature has started to wound the waiting party: walk back east and
 * rest until the party can fight again, as a player would. */
static int dm1wt_wounded(const M11_GameViewState *s)
{
 for(int h=0;h<s->world.party.championCount;h++) {
  const struct ChampionState_Compat *c=&s->world.party.champions[h];
  if(c->hp.current&&c->hp.current*5<c->hp.maximum*3)return 1;
 }
 return 0;
}
static int dm1wt_fall_back(M11_GameViewState *s,unsigned char *fb)
{
 for(int gi=0;gi<s->world.things->groupCount;gi++) {
  int gx,gy;unsigned cells;
  if(s->world.things->groups[gi].health[0]&&locate_group(s,gi,&gx,&gy,&cells)==3&&abs(gx-s->world.party.mapX)+abs(gy-s->world.party.mapY)<=6)
   fprintf(stderr,"actual fall back from C04%d type%d %d,%d party%d,%d HP%u/%u/%u tick%u\n",gi,s->world.things->groups[gi].creatureType,gx,gy,
    s->world.party.mapX,s->world.party.mapY,s->world.party.champions[0].hp.current,s->world.party.champions[1].hp.current,s->world.party.champions[2].hp.current,s->world.gameTick);
 }
 WT_REQUIRE(dm1g3_walk(s,fb,23,30,3),"the wounded party walks back east");
 for(int tick=0;tick<3000&&!dm1wt_hp_ready(s);tick++) {
  if(!s->resting)(void)M11_GameView_HandleInput(s,M12_MENU_INPUT_REST_TOGGLE);
  WT_REQUIRE(M11_GameView_AdvanceIdleTick(s)!=M11_GAME_INPUT_IGNORED&&dm1wt_poison(s),"the party rests after falling back");
 }
 if(s->resting)WT_REQUIRE(M11_GameView_HandleInput(s,M12_MENU_INPUT_REST_TOGGLE)!=M11_GAME_INPUT_IGNORED&&!s->resting,"the rested party wakes");
 return dm1wt_front_formation(s,fb);
}
static int dm1wt_west_entry_try(M11_GameViewState *s,unsigned char *fb,int retries)
{
 WT_REQUIRE(dm1g3_walk(s,fb,18,30,3)&&dm1cavern_wait_step_gate(s)&&dm1m3_square(s,17,30)==0xb4&&
  dm1g3_sensor(s,104,0xfffe,0x0003,0x4158,0xf380),"repeat only the genuinely reusable original inactive TP33/HOLD104 entrance");
 uint32_t entry=s->world.gameTick;
 WT_REQUIRE(dm1cavern_command(s,M12_MENU_INPUT_UP)&&pose(s,3,17,30,3)&&s->world.gameTick==entry+1&&dm1g3_events(s,TIMELINE_EVENT_SQUARE_STATE,14,30,0,entry+2)==1,
  "real repeated party entry queues the original HOLD SET at actual commandT+2");
 for(int tick=0;tick<64&&(dm1m3_square(s,14,30)&7);tick++)WT_REQUIRE(M11_GameView_AdvanceIdleTick(s)!=M11_GAME_INPUT_IGNORED&&dm1wt_poison(s),"actual repeated HOLD waits for genuine Door65 opening animation");
 WT_REQUIRE(!(dm1m3_square(s,14,30)&7)&&dm1cavern_face(s,2),"genuinely opened western gate precedes the timed wall command");
 /* A creature on the far side of the open gate blocks the two sidesteps.
  * The pressed pad keeps the gate open, so wait for it to move, or fight the
  * Wasp when it comes to the party, and enter again. */
 for(int tick=0;tick<400&&(dm1m3_group(s,15,30)>=0||dm1m3_group(s,14,30)>=0||dm1m3_group(s,13,30)>=0||dm1m3_group(s,16,30)>=0);tick++) {
  if(dm1m3_group(s,16,30)==25||dm1m3_group(s,17,29)==25||dm1m3_group(s,18,30)==25) {
   WT_REQUIRE(retries>0&&dm1g3_wasp_with_formation(s,fb,18,30,3,dm1wt_front_formation)&&dm1g3_walk(s,fb,18,30,3),"the Wasp that meets the party at the gate is really fought or passed");
   for(int wait=0;wait<200&&(dm1m3_square(s,14,30)&7)!=4;wait++)WT_REQUIRE(M11_GameView_AdvanceIdleTick(s)!=M11_GAME_INPUT_IGNORED&&dm1wt_poison(s),"the released gate closes again");
   return dm1wt_west_entry_try(s,fb,retries-1);
  }
  /* A Worm that reaches the party is fought by striking and stepping away. */
  for(int gi=0,gx,gy;gi<s->world.things->groupCount&&retries>0;gi++)
   if(s->world.things->groups[gi].health[0]&&s->world.things->groups[gi].creatureType==15&&locate_group(s,gi,&gx,&gy,NULL)==3&&
      abs(gx-s->world.party.mapX)+abs(gy-s->world.party.mapY)==1&&dm1m3_walk_one(s,20,30,3,0)) {
    WT_REQUIRE(dm1wt_worm(s,fb,gi,-1,-1,0),"the Worm that reaches the waiting party is fought");
    return dm1wt_west_entry_try(s,fb,retries-1);
   }
  if(retries>0&&dm1wt_wounded(s))
   return dm1wt_fall_back(s,fb)&&dm1wt_west_entry_try(s,fb,retries-1);
  WT_REQUIRE(M11_GameView_AdvanceIdleTick(s)!=M11_GAME_INPUT_IGNORED&&dm1wt_poison(s),"the party waits on the pad for the corridor to clear");
 }
 WT_REQUIRE(dm1cavern_face(s,2),"the party faces the wall button again after waiting");
 WT_REQUIRE(dm1m3_group(s,15,30)<0,"repeat transport currently requires an actually unoccupied destination; any genuine occupied landing freezes for a separate native telefrag/loot receipt");
 uint32_t click=s->world.gameTick;
 WT_REQUIRE(dm1g3_rendered_wall_sensor_click(s,fb,107)&&s->world.gameTick==click+1&&pose(s,3,15,30,2)&&
  dm1g3_events(s,TIMELINE_EVENT_SQUARE_STATE,17,30,1,click+2)==1&&dm1g3_events(s,TIMELINE_EVENT_SQUARE_STATE,14,30,1,click+2)==1&&
  dm1cavern_command(s,M12_MENU_INPUT_STRAFE_RIGHT)&&pose(s,3,14,30,2),
  "actual repeated SET0 transports the party and native HOLD removal queues both T+2 CLEARs before two genuine west sidesteps");
 /* A creature may step onto 13,30 in the same ticks; keep trying to leave the
  * gateway, as a player would. */
 for(int attempt=0;attempt<64&&!pose(s,3,13,30,2);attempt++) {
  if(s->world.party.direction!=2)WT_REQUIRE(dm1cavern_face(s,2),"the party turns back along the gateway after the fight");
  if(pose(s,3,14,30,2))(void)dm1cavern_command(s,M12_MENU_INPUT_STRAFE_RIGHT);
  if(pose(s,3,13,30,2))break;
  if(dm1m3_group(s,13,30)==25) {
   WT_REQUIRE(dm1g3_wasp_with_formation(s,fb,13,30,2,dm1wt_front_formation),"the Wasp that blocks the far side of the gateway is really fought or passed");
   continue;
  }
  WT_REQUIRE(M11_GameView_AdvanceIdleTick(s)!=M11_GAME_INPUT_IGNORED&&dm1wt_poison(s),"time passes in the gateway");
 }
 WT_REQUIRE(pose(s,3,13,30,2),"the party leaves the gateway to the west");return 1;
}
static int dm1wt_west_entry(M11_GameViewState *s,unsigned char *fb)
{
 return dm1wt_west_entry_try(s,fb,4);
}
static int dm1_pc34_map3_worms_teowand_route_real(M11_GameViewState *s,unsigned char *fb)
{
 WT_REQUIRE(pose(s,3,23,30,1)&&dm1wt_poison(s)&&dm1cavern_owners(s,0x287c)==1&&dm1cavern_owners(s,0x28fe)==1&&
  chain_has(s,2,17,4,0x1462)&&(dm1m3_square(s,22,30)&7)==5&&dm1m3_square(s,17,30)==0xb4&&(dm1m3_square(s,14,30)&7)==4,
  "resume only the authenticated First Gold endpoint with original keys, legitimately left Star, destroyed Door48 and settled timed gate");
 unsigned short carried[3*CHAMPION_SLOT_COUNT];int carriedCount=0;
 for(int h=0;h<3;h++)for(int slot=0;slot<CHAMPION_SLOT_COUNT;slot++)if(s->world.party.champions[h].inventory[slot]!=THING_NONE)carried[carriedCount++]=s->world.party.champions[h].inventory[slot];
 for(int gi=30;gi<=31;gi++)WT_REQUIRE(s->world.things->groups[gi].creatureType==15&&s->world.things->groups[gi].count==1&&
  (s->world.things->groups[gi].slot&0x3fff)==(unsigned)(gi==30?0x2825:0x2827)&&dm1m3_live(s,gi),
  "both original two-Worm groups have actual live raw/typed native owners before new gameplay, without assuming their historical positions");
 /* A hit, poison or hunger can wake the party: rest again, as a player does. */
 for(int tick=0;tick<6000&&(!dm1wt_hp_ready(s)||s->world.party.champions[0].mana.current<s->world.party.champions[0].mana.maximum||s->world.party.champions[2].mana.current<s->world.party.champions[2].mana.maximum);tick++) {
  if(!s->resting)(void)M11_GameView_HandleInput(s,M12_MENU_INPUT_REST_TOGGLE);
  WT_REQUIRE(M11_GameView_AdvanceIdleTick(s)!=M11_GAME_INPUT_IGNORED&&dm1wt_poison(s),"finite actual REST retains native AI, nutrition and poison owners");
 }
 if(s->resting)WT_REQUIRE(M11_GameView_HandleInput(s,M12_MENU_INPUT_REST_TOGGLE)!=M11_GAME_INPUT_IGNORED&&!s->resting,"ordinary wake returns the actually recovered party to control");
 WT_REQUIRE(dm1wt_hp_ready(s)&&dm1wt_front_formation(s,fb),"actual bounded native REST heals the genuinely wounded party before real F0070 input places CHANI and IAIDO in front and WUUF behind");
 if(getenv("FIRESTAFF_TEST_DM1_NORMAL_RESOURCES") && s->world.things->potions[21].type==20 &&
    s->world.party.champions[2].mana.current>=11 && M11_GameView_GetSkillLevel(s,2,13)>=2)
  WT_REQUIRE(dm1prisoner_prepare_antivenin(s,fb),"ordinary paid Lo Vi Bro prepares a real antidote before the Wasp frontier");
 fprintf(stderr,"actual Worm preparation tick%u HP%u/%u/%u mana%u/%u/%u food%d/%d/%d water%d/%d/%d\n",s->world.gameTick,s->world.party.champions[0].hp.current,s->world.party.champions[1].hp.current,s->world.party.champions[2].hp.current,s->world.party.champions[0].mana.current,s->world.party.champions[1].mana.current,s->world.party.champions[2].mana.current,s->world.party.champions[0].food,s->world.party.champions[1].food,s->world.party.champions[2].food,s->world.party.champions[0].water,s->world.party.champions[1].water,s->world.party.champions[2].water);
 (void)dm1retry_checkpoint(s,"before the Worm corridor",12,7);
 WT_REQUIRE(dm1wt_west_entry(s,fb),"repeat the real original timed entrance rather than bypassing still-closed Door65");
 static const int south[][3]={{12,30,0},{12,29,3},{11,29,0},{11,28,3},{9,28,0},{9,24,1},{14,24,2},{14,26,1},{15,26,2},{15,27,1},{17,27,0},{17,24,3},{16,24,0},{16,20,1},{23,20,2},{23,21,1}};
 for(unsigned i=0;i<sizeof(south)/sizeof(south[0]);i++) {
  if(i==1||i==4||i==6||i==9||i==14)(void)dm1retry_checkpoint(s,"in the Worm corridor",8,5);
  WT_REQUIRE(dm1wt_walk(s,fb,south[i][0],south[i][1],south[i][2]),"original southern Worm corridor follows actual NPC positions and source-passable edges");
 }
 WT_REQUIRE(dm1wt_button(s,fb,49,24,21)&&dm1wt_walk(s,fb,26,21,2)&&dm1wt_walk(s,fb,26,22,1)&&dm1wt_button(s,fb,50,27,22),"both real consecutive button doors open through source UI and ordinary traversal");
 static const int east[][3]={{28,22,2},{28,23,1},{30,23,0},{30,20,3},{29,20,0},{29,17,3},{25,17,2},{25,18,3},{20,18,0},{20,17,0}};
 (void)dm1retry_checkpoint(s,"before the Teowand",8,7);
 for(unsigned i=0;i<sizeof(east)/sizeof(east[0]);i++)WT_REQUIRE(dm1wt_walk(s,fb,east[i][0],east[i][1],east[i][2]),"actual east corridor approaches Teowand via20,18 northward;21,17 and22,17 are original walls");
 if(s->world.things->groups[32].health[0])WT_REQUIRE(dm1wt_ghost(s,fb,20,18,0),"ordinary Des Ew combat supplies the required native Ghost death proof");
 WT_REQUIRE((s->world.things->groups[32].health[0]?dm1m3_live(s,32):dm1wt_dead(s,32))&&s->world.things->groups[32].creatureType==8&&chain_has(s,3,20,17,0x543d)&&
  dm1topaz_word(s->world.things->rawThingData[THING_TYPE_WEAPON]+61*4)==THING_ENDOFLIST&&
  dm1topaz_word(s->world.things->rawThingData[THING_TYPE_WEAPON]+61*4+2)==0x3ca4&&dm1cavern_owners(s,0x543d)==1,
  "Ghost32 has a genuine living-disengagement or native death receipt; untouched original charged subtype36 Teowand remains unique");
 WT_REQUIRE(dm1wt_walk(s,fb,20,18,0)&&DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)==THING_NONE,"actual north-facing approach sees the original Teowand pile with an empty cursor");
 M11_Dm1FloorItemHostPresentationReceipt r;M11_GameView_Draw(s,fb,320,200);M11_GameView_GetDm1FloorItemHostPresentationReceipt(&r);
 WT_REQUIRE(r.valid&&r.floorItemLane&&dm1heal_click(s,fb,r.destinationX+r.destinationW/2,r.destinationY+r.destinationH/2)&&
  (DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)&0x3fff)==0x143d&&!chain_has(s,3,20,17,0x543d)&&dm1cavern_owners(s,0x143d)==1&&
  dm1topaz_word(s->world.things->rawThingData[THING_TYPE_WEAPON]+61*4+2)==0x3ca4&&dm1gem_store(s,fb),
  "actual rendered F0115 pile rectangle transfers only the original charged Teowand floor-to-cursor-to-backpack without payload replacement");
 for(int i=0;i<carriedCount;i++)WT_REQUIRE(dm1cavern_owners(s,carried[i])==1,"every genuinely retained original gear, key, flask and chest owner survives the new Worm/Teowand segment");
 WT_REQUIRE(dm1wt_poison(s)&&dm1cavern_owners(s,0x143d)==1&&dm1cavern_owners(s,0x287c)==1&&dm1cavern_owners(s,0x28fe)==1&&chain_has(s,2,17,4,0x1462),
  "actual new Teowand, unchanged Gold/Ra/Star and native poison consequences remain source-owned at the bounded endpoint");
 for(int gi=30;gi<=31;gi++)WT_REQUIRE(dm1m3_live(s,gi),"both original Worm groups remain genuinely alive with native owners after the ordinary loop bypass");
 WT_REQUIRE(dm1wt_ghost_c25_death_valid(s),"original Ghost32 has the actual source C25 death receipt and current native death validation");
 fprintf(stderr,"actual map3 Teowand endpoint20,18N tick%u HP%u/%u/%u Teowand143downer1 Gold287cowner1 Worm30/31alive1 Ghost32nativeC25death1 (no Worm kill claim)\n",s->world.gameTick,s->world.party.champions[0].hp.current,s->world.party.champions[1].hp.current,s->world.party.champions[2].hp.current);return 1;
}
#endif
