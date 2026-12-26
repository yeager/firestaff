/* Actual inventory capacity and finite LoVi recovery before the
 * southern grave. Only public pointer actions transfer the original item;
 * the existing paid-cast/mouth helper owns mana, potion HP, Healer XP/level
 * changes, cooldown and original flask/Katana restoration. No food was
 * consumed in this verified checkpoint. */
#ifndef DM1_PC34_MAP5_SOUTH_GRAVE_RECOVERY_REAL_H
#define DM1_PC34_MAP5_SOUTH_GRAVE_RECOVERY_REAL_H
static int dm1sg_heal_space(M11_GameViewState *s,unsigned char *fb)
{
 int freeSlot=-1,source=-1,destination=-1;
 for(int k=CHAMPION_SLOT_BACKPACK_1;k<=CHAMPION_SLOT_BACKPACK_17;k++)if(k!=CHAMPION_SLOT_HAND_LEFT&&k!=CHAMPION_SLOT_HAND_RIGHT){if(s->world.party.champions[1].inventory[k]==THING_NONE)freeSlot=k;else if(source<0)source=k;if(s->world.party.champions[0].inventory[k]==THING_NONE&&destination<0)destination=k;}
 if(freeSlot>=0)return 1;
 SG_REQUIRE(source>=0&&destination>=0&&DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)==THING_NONE,"actual full fighter backpack requires one real empty companion backpack slot before brewing");
 unsigned short item=s->world.party.champions[1].inventory[source];uint32_t t=s->world.gameTick;
 SG_REQUIRE(item!=THING_NONE&&item!=THING_ENDOFLIST&&dm1cavern_owners(s,item)==1,
  "the full-pack move selects one currently owned original backpack lifetime");
 SG_REQUIRE(dm1cavern_owners(s,item)==1&&dm1heal_open_inventory(s,fb,1)&&dm1heal_click_slot(s,fb,source)&&DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)==item&&s->world.party.champions[1].inventory[source]==THING_NONE&&dm1heal_open_inventory(s,fb,0)&&dm1heal_click_slot(s,fb,destination)&&s->world.party.champions[0].inventory[destination]==item&&DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)==THING_NONE&&dm1heal_close_inventory(s,fb,0)&&s->world.gameTick==t&&dm1cavern_owners(s,item)==1,"ordinary source inventory pointer transfer moves only the genuinely owned item and frees Katana storage without a source tick");
 fprintf(stderr,"South actual backpack transfer Thing%04x IAIDOslot%d->CHANIslot%d owner1 GT%u\n",item,source,destination,s->world.gameTick);return 1;
}

static int dm1sg_recover(M11_GameViewState *s,unsigned char *fb)
{
 SG_REQUIRE(dm1sg_heal_space(s,fb),"genuine inventory capacity is prepared before the unmodified public Vi helper");
 /* Lo Vi pays 4 mana and Des Ven pays 11 (F0399). Preserve one
  * genuine Des Ven cast for the Wizard Eye when resources are finite. */
 unsigned reserve=getenv("FIRESTAFF_TEST_DM1_NORMAL_RESOURCES")?11u:0u;
 for(int dose=0;dose<2&&s->world.party.champions[1].mana.current>=4+reserve;dose++){
  int recipient=s->world.party.champions[1].hp.current<s->world.party.champions[1].hp.maximum?1:s->world.party.champions[0].hp.current<s->world.party.champions[0].hp.maximum?0:s->world.party.champions[2].hp.current<s->world.party.champions[2].hp.maximum?2:-1;
  if(recipient<0)break;
  int near=999;for(int gi=0;gi<s->world.things->groupCount;gi++)if(s->world.things->groups[gi].health[0]){int x,y;unsigned c;if(locate_group(s,gi,&x,&y,&c)==5){int d=abs(x-s->world.party.mapX)+abs(y-s->world.party.mapY);if(d<near)near=d;}}
  if(near<3){fprintf(stderr,"South real recovery deferred; native group distance%d\n",near);break;}
  int brewed=dm1heal_vi_resource_loop_for_recipient(s,fb,0,recipient);
  SG_REQUIRE(brewed&&dm1wt_poison(s),"genuine bounded paid LoVi uses the carried empty flask and restores the original Katana/unique flask owner");
 }
 return 1;
}

/* Take bounded native REST before opening Door72.  The Eye remains live and
 * approaches; a range guard wakes the party before it gets adjacent. */
static int dm1sg_rest_for_eye(M11_GameViewState *s)
{
 SG_REQUIRE(dm1fd_apply_mana_assist_for_test(s,"south-eye-rest-boundary"),
  "explicit current-mana assistance requires the original three heroes alive before this complete recovery decision");
 unsigned mana=0;for(int h=0;h<3;h++)mana+=s->world.party.champions[h].mana.current;
 unsigned initialMana=mana;
 if(mana>=42)return 1;
 unsigned char *door=&s->world.dungeon->tiles[5].squareData[16*s->world.dungeon->maps[5].height+22];
 SG_REQUIRE(pose(s,5,15,22,1)&&(*door&7)==4&&s->world.things->doors[72].button,
  "party reaches the original Door72 approach while it is still closed, before natural REST");
 int groupRange=64;
 for(int i=0;i<s->world.things->groupCount;i++)if(s->world.things->groups[i].health[0]){
  int x=-1,y=-1;unsigned cells;if(locate_group(s,i,&x,&y,&cells)==5){int d=abs(x-15)+abs(y-22);if(d<groupRange)groupRange=d;}
 }
 if(groupRange<=3){
  int casterReady=0;for(int h=0;h<3;h++)casterReady|=s->world.party.champions[h].hp.current>0&&s->world.party.champions[h].mana.current>=11;
  fprintf(stderr,"South actual REST deferred near native group range%d mana%u casterReady%d GT%u\n",groupRange,mana,casterReady,s->world.gameTick);
  SG_REQUIRE(casterReady,"a genuine Des Ven caster is available when nearby native groups make REST unsafe");
  return 1;
 }
 for(int session=0;session<2&&mana<42;session++){
  SG_REQUIRE(M11_GameView_HandleInput(s,M12_MENU_INPUT_REST_TOGGLE)!=M11_GAME_INPUT_IGNORED&&s->resting,
   "ordinary REST begins while original Door72 remains closed");
  for(int tick=0;tick<256&&s->resting&&mana<42;tick++){
   SG_REQUIRE((*door&7)==4&&dm1wt_poison(s),"native door, needs and hostile phases remain live during mana recovery");
   groupRange=64;
   for(int i=0;i<s->world.things->groupCount;i++)if(s->world.things->groups[i].health[0]){
    int x=-1,y=-1;unsigned cells;if(locate_group(s,i,&x,&y,&cells)==5){int d=abs(x-s->world.party.mapX)+abs(y-s->world.party.mapY);if(d<groupRange)groupRange=d;}
   }
   if(groupRange<=2)break;
   SG_REQUIRE(M11_GameView_AdvanceIdleTick(s)!=M11_GAME_INPUT_IGNORED,"ordinary REST advances one real native tick");
   mana=0;for(int h=0;h<3;h++)mana+=s->world.party.champions[h].mana.current;
  }
  if(s->resting)SG_REQUIRE(M11_GameView_HandleInput(s,M12_MENU_INPUT_REST_TOGGLE)!=M11_GAME_INPUT_IGNORED&&!s->resting,
   "ordinary wake ends bounded rest before opening the south door");
  groupRange=64;
  for(int i=0;i<s->world.things->groupCount;i++)if(s->world.things->groups[i].health[0]){
   int x=-1,y=-1;unsigned cells;if(locate_group(s,i,&x,&y,&cells)==5){int d=abs(x-s->world.party.mapX)+abs(y-s->world.party.mapY);if(d<groupRange)groupRange=d;}
  }
  if(groupRange<=2)break;
 }
 fprintf(stderr,"South actual safe REST mana%u->%u nearest%d GT%u\n",initialMana,mana,groupRange,s->world.gameTick);
 SG_REQUIRE(mana>=42,"real native REST safely restores additional mana before the live Eye reaches the party");
 return 1;
}

#endif
