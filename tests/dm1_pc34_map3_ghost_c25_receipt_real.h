/* PROJEXPL F0217/F0220 and GROUP F0191/F0190: FF83 impact does
 * no direct HP damage; its named C15/C25 owns non-material damage.
 * Prove native Ghost death and the whole type40 smoke lifetime before
 * exposing the ephemeral receipt. Pools are censused, never assumed. */
#ifndef DM1_PC34_MAP3_GHOST_C25_RECEIPT_REAL_H
#define DM1_PC34_MAP3_GHOST_C25_RECEIPT_REAL_H
#include "dm1_v1_c25_owner_receipt_pc34_compat.h"
static int dm1wt_free_native_c15(const M11_GameViewState *s){for(int i=0;i<s->world.things->explosionCount;i++)if(dm1topaz_word(s->world.things->rawThingData[15]+i*4)==THING_NONE)return i;return -1;}
static int dm1wt_free_host_c15(const M11_GameViewState *s){for(int i=0;i<EXPLOSION_LIST_CAPACITY;i++)if(!s->world.explosions.entries[i].reserved0)return i;return -1;}
static int dm1wt_ghost_c25_death_proved;
static uint32_t dm1wt_ghost_c25_death_tick;
static int dm1wt_ghost_c25_tail(M11_GameViewState *s,int projectile,int hpBefore,int freeNative,int freeHost)
{
 struct TimelineEvent_Compat owned;int found=0;unsigned short thing=THING_NONE;unsigned char priority=0;
 for(int q=0;q<dm1wt_event_rows(s);q++){struct TimelineEvent_Compat e;if(!dm1wt_event_at(s,q,&e)||e.kind!=TIMELINE_EVENT_EXPLOSION_ADVANCE||e.aux1!=3||e.aux0<0||e.aux0>=EXPLOSION_LIST_CAPACITY)continue;const struct ExplosionInstance_Compat *v=&s->world.explosions.entries[e.aux0];if(!v->reserved0||v->creatorProjectileSlot!=projectile)continue;owned=e;++found;}
 WT_REQUIRE(found==1&&dm1_v1_c25_owner_receipt_unpack_pc34(owned.aux4,&thing,&priority),"one actual FF83 impact publishes exactly one native type3 C15/C25 exact-Thing receipt");
 const struct ExplosionInstance_Compat *v=&s->world.explosions.entries[owned.aux0];unsigned short resolved=THING_NONE;int ci=THING_GET_INDEX(thing);const unsigned char *raw=s->world.things->rawThingData[15]+ci*4;
 WT_REQUIRE(ci==freeNative&&owned.aux0==freeHost&&owned.fireAtTick==s->world.gameTick&&s->world.things->groups[32].health[0]==hpBefore&&dm1_v1_c25_owner_resolve_pc34(s->world.dungeon,s->world.things,owned.aux4,owned.mapIndex,owned.mapX,owned.mapY,owned.cell,3,v->centered,owned.aux2,&resolved)&&resolved==thing&&key_owner_count(s,thing)==1,
  "first-free native/runtime C15 publication and source +1 C25 deadline precede all harm-non-material HP damage; F0216 did not injure Ghost32");
 fprintf(stderr,"DEWC25 born GT%u exact%04x host%d nativeFree%d hostFree%d pose%d:%d,%d cell%d type%d rawType%d attack%d/raw%d/typed%d Next%04x/%04x priority%d due%u GhostHP%d\n",s->world.gameTick,thing,owned.aux0,freeNative,freeHost,owned.mapIndex,owned.mapX,owned.mapY,owned.cell,v->explosionType,raw[2]&127,owned.aux2,raw[3],s->world.things->explosions[ci].attack,dm1topaz_word(raw),s->world.things->explosions[ci].next,priority,owned.fireAtTick,hpBefore);
 int smokeNative=dm1wt_free_native_c15(s),smokeHost=dm1wt_free_host_c15(s);uint32_t due=owned.fireAtTick;
 int deathX=-1,deathY=-1;
 WT_REQUIRE(locate_group(s,32,&deathX,&deathY,NULL)==owned.mapIndex,
  "the living Ghost has a physical square before the quarter-square C25 splash");
 while(s->world.gameTick<=due)WT_REQUIRE(M11_GameView_AdvanceIdleTick(s)!=M11_GAME_INPUT_IGNORED&&dm1wt_poison(s),"ordinary source phases dispatch the actual named harm-non-material C25, without a new cast or synthetic damage");
 int stillQueued=0;for(int q=0;q<dm1wt_event_rows(s);q++){struct TimelineEvent_Compat e;if(dm1wt_event_at(s,q,&e))stillQueued+=e.kind==TIMELINE_EVENT_EXPLOSION_ADVANCE&&e.aux4==owned.aux4;}
 WT_REQUIRE(s->world.gameTick==due+1&&dm1topaz_word(raw)==THING_NONE&&s->world.things->explosions[ci].next==THING_NONE&&key_owner_count(s,thing)==0&&!s->world.explosions.entries[owned.aux0].reserved0&&!stillQueued,
  "the exact source type3 C15 retires raw/typed/physical/runtime/timeline ownership only when its real C25 dispatches");
 fprintf(stderr,"DEWC25 dispatched GT%u GhostHP%u rawNext%04x typedNext%04x owners%d harmC15%04x Next%04x\n",s->world.gameTick,s->world.things->groups[32].health[0],dm1topaz_word(s->world.things->rawThingData[4]+32*16),s->world.things->groups[32].next,key_owner_count(s,0x1020),thing,dm1topaz_word(raw));
 if(!s->world.things->groups[32].health[0]) {
  WT_REQUIRE(dm1wt_dead(s,32),"the real C25 F0191/F0190 death retires Ghost32 C04/raw/typed/physical/AI/events while its original END possession stays congruent");
  struct TimelineEvent_Compat smoke;int count=0;unsigned short smokeThing=THING_NONE;unsigned char smokePriority=0;
  fprintf(stderr,"DEWSMOKE census death%d,%d priorFree%d/%d physicalRows%d tick%u\n",deathX,deathY,smokeNative,smokeHost,dm1wt_event_rows(s),s->world.gameTick);
  for(int q=0;q<dm1wt_event_rows(s);q++){struct TimelineEvent_Compat e;if(!dm1wt_event_at(s,q,&e))continue;if(e.kind==TIMELINE_EVENT_EXPLOSION_ADVANCE){fprintf(stderr,"DEWSMOKE candidate kind%d type%d pose%d:%d,%d cell%d due%u exact%04x host%d attack%d\n",e.kind,e.aux1,e.mapIndex,e.mapX,e.mapY,e.cell,e.fireAtTick,(unsigned)e.aux4,e.aux0,e.aux2);if(e.aux1==40&&e.mapIndex==owned.mapIndex&&e.mapX==deathX&&e.mapY==deathY){smoke=e;++count;}}}
  WT_REQUIRE(count==1&&dm1_v1_c25_owner_receipt_unpack_pc34(smoke.aux4,&smokeThing,&smokePriority)&&THING_GET_INDEX(smokeThing)==smokeNative&&smoke.aux0==smokeHost&&smoke.aux2==110&&smoke.fireAtTick==s->world.gameTick,
   "quarter-square Ghost death creates source type40/Attack110 smoke through the genuinely first-free native/runtime C15 slots and real +1 C25");
  for(int phase=0;phase<8&&key_owner_count(s,smokeThing);phase++) {
   int match=0;for(int q=0;q<dm1wt_event_rows(s);q++){struct TimelineEvent_Compat e;unsigned short t;unsigned char p;if(dm1wt_event_at(s,q,&e)&&e.kind==TIMELINE_EVENT_EXPLOSION_ADVANCE&&dm1_v1_c25_owner_receipt_unpack_pc34(e.aux4,&t,&p)&&t==smokeThing){smoke=e;++match;}}
   int si=THING_GET_INDEX(smokeThing);const struct ExplosionInstance_Compat *a=&s->world.explosions.entries[smoke.aux0];const unsigned char *r=s->world.things->rawThingData[15]+si*4;unsigned short exact=THING_NONE;
   WT_REQUIRE(match==1&&smoke.aux1==40&&smoke.fireAtTick==s->world.gameTick&&dm1_v1_c25_owner_resolve_pc34(s->world.dungeon,s->world.things,smoke.aux4,smoke.mapIndex,smoke.mapX,smoke.mapY,smoke.cell,40,a->centered,smoke.aux2,&exact)&&exact==smokeThing,"every actual smoke phase preserves its exact mutable native C15/C25 owner and source deadline");
   int attack=smoke.aux2;fprintf(stderr,"DEWSMOKE type40 exact%04x host%d rawType%d attack%d/raw%d/typed%d GT%u due%u Next%04x/%04x owners%d\n",smokeThing,smoke.aux0,r[2]&127,attack,r[3],s->world.things->explosions[si].attack,s->world.gameTick,smoke.fireAtTick,dm1topaz_word(r),s->world.things->explosions[si].next,key_owner_count(s,smokeThing));
   WT_REQUIRE(M11_GameView_AdvanceIdleTick(s)!=M11_GAME_INPUT_IGNORED&&dm1wt_poison(s),"only actual native idle phases advance the named death smoke");
   if(attack>55)WT_REQUIRE(s->world.things->explosions[si].attack==attack-40&&r[3]==attack-40,"F0220 smoke source Attack decreases by exactly40 before requeue");
  }
  WT_REQUIRE(key_owner_count(s,smokeThing)==0&&dm1topaz_word(s->world.things->rawThingData[15]+THING_GET_INDEX(smokeThing)*4)==THING_NONE&&s->world.things->explosions[THING_GET_INDEX(smokeThing)].next==THING_NONE&&!s->world.explosions.entries[smoke.aux0].reserved0,"actual final smoke phase frees its raw/typed/physical/runtime C15 lifetime before any further route action");
  dm1wt_ghost_c25_death_proved=1;dm1wt_ghost_c25_death_tick=s->world.gameTick;
  fprintf(stderr,"DEW native Ghost32 death and type40 smoke retirement PASS GT%u C04NextFFFF owners0\n",s->world.gameTick);
 }
 return 1;
}
static int dm1wt_ghost_c25_death_valid(M11_GameViewState *s)
{
 const unsigned char *raw=s->world.things->rawThingData[THING_TYPE_GROUP]+32*16;
 WT_REQUIRE(dm1wt_ghost_c25_death_proved&&s->world.gameTick>=dm1wt_ghost_c25_death_tick&&s->world.things->groups[32].creatureType==8&&s->world.things->groups[32].count==0&&(dm1topaz_word(raw+4)&127)==8&&dm1topaz_word(raw+6)==0&&dm1wt_dead(s,32),"the observed FF83-to-native-C25 death and complete smoke-retirement receipt is required together with current raw/typed Ghost32 death and zero physical/AI/event owners");
 return 1;
}
#endif
