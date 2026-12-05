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
 SG_REQUIRE((item&0x3fff)==0x183e&&THING_GET_TYPE(item)==THING_TYPE_ARMOUR,"the actual full-pack move selects the observed original Armour62 lifetime");
 unsigned char payload[2];memcpy(payload,s->world.things->rawThingData[THING_TYPE_ARMOUR]+62*4+2,2);
 SG_REQUIRE(dm1cavern_owners(s,item)==1&&dm1heal_open_inventory(s,fb,1)&&dm1heal_click_slot(s,fb,source)&&DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)==item&&s->world.party.champions[1].inventory[source]==THING_NONE&&dm1heal_open_inventory(s,fb,0)&&dm1heal_click_slot(s,fb,destination)&&s->world.party.champions[0].inventory[destination]==item&&DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)==THING_NONE&&dm1heal_close_inventory(s,fb,0)&&s->world.gameTick==t&&dm1cavern_owners(s,item)==1,"ordinary source inventory pointer transfer moves only the genuinely owned item and frees Katana storage without a source tick");
 SG_REQUIRE(memcmp(payload,s->world.things->rawThingData[THING_TYPE_ARMOUR]+62*4+2,2)==0,"ordinary backpack transfer preserves the exact original native armour payload");
 fprintf(stderr,"South actual backpack transfer Thing%04x IAIDOslot%d->CHANIslot%d owner1 GT%u\n",item,source,destination,s->world.gameTick);return 1;
}

static int dm1sg_recover(M11_GameViewState *s,unsigned char *fb)
{
 SG_REQUIRE(dm1sg_heal_space(s,fb),"genuine inventory capacity is prepared before the unmodified public Vi helper");
 for(int dose=0;dose<2&&s->world.party.champions[1].mana.current>=4;dose++){
  int recipient=s->world.party.champions[2].hp.current<s->world.party.champions[2].hp.maximum?2:s->world.party.champions[1].hp.current<s->world.party.champions[1].hp.maximum?1:-1;
  if(recipient<0)break;
  int near=999;for(int gi=0;gi<s->world.things->groupCount;gi++)if(s->world.things->groups[gi].health[0]){int x,y;unsigned c;if(locate_group(s,gi,&x,&y,&c)==5){int d=abs(x-s->world.party.mapX)+abs(y-s->world.party.mapY);if(d<near)near=d;}}
  if(near<3){fprintf(stderr,"South real recovery deferred; native group distance%d\n",near);break;}
  int brewed=dm1heal_vi_resource_loop_for_recipient(s,fb,0,recipient);
  SG_REQUIRE(brewed&&dm1wt_poison(s),"genuine bounded paid LoVi uses the carried empty flask and restores the original Katana/unique flask owner");
 }
 return 1;
}

#endif
