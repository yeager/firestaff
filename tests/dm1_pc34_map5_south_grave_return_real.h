/* Actual return after the northern grave, not a stationary-creature
 * assumption. Source F0241/F0190 completed the earlier door interaction;
 * observe the current native free C04 before ordinary reverse-side button
 * use. No fixed drop or exact death-time claim is made. */
#ifndef DM1_PC34_MAP5_SOUTH_GRAVE_RETURN_REAL_H
#define DM1_PC34_MAP5_SOUTH_GRAVE_RETURN_REAL_H
static int dm1sg_return(M11_GameViewState *s,unsigned char *fb)
{
 const struct DungeonGroup_Compat *g=&s->world.things->groups[44];
 const unsigned char *raw=s->world.things->rawThingData[4]+44*16;int ai=0,events=0;
 for(int q=0;q<s->world.creatureAICount;q++)ai+=s->world.creatureAI[q].groupMapIndex==5&&s->world.creatureAI[q].reserved0==44;
 for(int q=0;q<s->world.timeline.count;q++)events+=s->world.timeline.events[q].kind==TIMELINE_EVENT_CREATURE_REACTION&&s->world.timeline.events[q].mapIndex==5&&s->world.timeline.events[q].aux0==44;
 SG_REQUIRE(!g->health[0]&&g->next==THING_NONE&&dm1topaz_word(raw)==THING_NONE&&g->slot==THING_ENDOFLIST&&dm1topaz_word(raw+2)==THING_ENDOFLIST&&dm1topaz_word(raw+6)==0&&dm1cavern_owners(s,0x102c)==0&&!ai&&!events,"fresh post-north source census proves current C04 retirement without assuming the last earlier HP sample remained alive; no drop claim");
 /* GROUP.C F0190:892-905 compacts active health but does not clear all
  * inactive slots. Observe current host retirement, not invented original
  * free-record zero bytes: only Count+1 live slots require zero; all four
  * raw/typed health values must nevertheless remain congruent. */
 int rawCount=(dm1topaz_word(raw+14)>>5)&3;
 SG_REQUIRE(g->count==rawCount,"retired native raw/typed Count remains congruent");
 for(int i=0;i<4;i++){
  SG_REQUIRE(g->health[i]==dm1topaz_word(raw+6+i*2),"all native health slots remain raw/typed congruent, including inactive stale values");
  if(i<=rawCount)SG_REQUIRE(g->health[i]==0,"the actual host-retired current Count+1 health slots are zero");
 }
 fprintf(stderr,"South actual retired44 Count%d rawTypedHealth%u/%u/%u/%u NextFFFF owner0 AI0 events0\n",rawCount,g->health[0],g->health[1],g->health[2],g->health[3]);
 unsigned char *door=&s->world.dungeon->tiles[5].squareData[16*s->world.dungeon->maps[5].height+17];
 SG_REQUIRE(dm1rr_walk(s,17,17,3),"ordinary free inside corridor reaches the real reverse-side Door73 button");
 if((*door&7)==4)SG_REQUIRE(dm1heal_click(s,fb,167,81),"the genuinely closed Door73 can be reopened only through its actual reverse-side button");
 for(int q=0;q<64&&(*door&7);q++)SG_REQUIRE(M11_GameView_AdvanceIdleTick(s)!=M11_GAME_INPUT_IGNORED&&dm1wt_poison(s),"native door phases really open the reverse-side barrier before passage");
 SG_REQUIRE((*door&7)==0&&dm1rr_walk(s,15,17,1),"real native open-door passage returns to the actual outside button");
 if((*door&7)==0)SG_REQUIRE(dm1heal_click(s,fb,167,81),"the actual north button closes the real barrier behind the returned party");
 for(int q=0;q<64&&(*door&7)!=4;q++)SG_REQUIRE(M11_GameView_AdvanceIdleTick(s)!=M11_GAME_INPUT_IGNORED&&dm1wt_poison(s),"only native phases complete the true shelter door");
 SG_REQUIRE((*door&7)==4,"actual north barrier is fully closed before any slow recovery UI");return 1;
}

#endif
