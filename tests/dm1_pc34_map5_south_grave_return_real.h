/* Actual return after the northern grave. Skeleton44 may still be alive when
 * the north route is complete, so preserve its current native C04 owner and
 * let ordinary C04-aware navigation route around it. */
#ifndef DM1_PC34_MAP5_SOUTH_GRAVE_RETURN_REAL_H
#define DM1_PC34_MAP5_SOUTH_GRAVE_RETURN_REAL_H
static int dm1sg_return(M11_GameViewState *s,unsigned char *fb)
{
 const struct DungeonGroup_Compat *g=&s->world.things->groups[44];
 const unsigned char *raw=s->world.things->rawThingData[4]+44*16;
 /* GROUP.C may leave stale values in inactive health slots. Preserve the
  * native count/health agreement and the genuine current owner either way. */
 int rawCount=(dm1topaz_word(raw+14)>>5)&3;
 SG_REQUIRE(g->count==rawCount,"retired native raw/typed Count remains congruent");
 for(int i=0;i<4;i++){
  SG_REQUIRE(g->health[i]==dm1topaz_word(raw+6+i*2),"all native health slots remain raw/typed congruent, including inactive stale values");
  if(i<=rawCount&&g->health[0])SG_REQUIRE(g->health[i]>0,"every active Skeleton44 member remains alive under the actual native group owner");
 }
 SG_REQUIRE(dm1cavern_owners(s,0x102c)==(g->health[0]?1:0),"the living Skeleton44, if any, remains one genuine current C04 owner");
 fprintf(stderr,"South actual Skeleton44 Count%d rawTypedHealth%u/%u/%u/%u owner%d\n",rawCount,g->health[0],g->health[1],g->health[2],g->health[3],dm1cavern_owners(s,0x102c));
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
