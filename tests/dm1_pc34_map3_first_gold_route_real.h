/* Natural first map3 Gold. MENU.C F0407:1310-1317/PROJEXPL.C F0232
 * owns genuine Axe door destruction; MOVESENS.C F0272/F0276 and
 * TIMELINE.C F0249 own timed party transport and HOLD removal. */
#ifndef DM1_PC34_MAP3_FIRST_GOLD_ROUTE_REAL_H
#define DM1_PC34_MAP3_FIRST_GOLD_ROUTE_REAL_H
#include "dm1_v1_ornament_cache_owner_pc34_compat.h"
#include "dm1_v1_viewport_wall_ornament_ordinal_pc34_compat.h"
#define G3_REQUIRE(c,m) do {if(!(c)){fprintf(stderr,"Map3 first Gold: %s at %d:(%d,%d,d%d) tick%u HP%u/%u/%u\n",m,s->world.party.mapIndex,s->world.party.mapX,s->world.party.mapY,s->world.party.direction,s->world.gameTick,s->world.party.champions[0].hp.current,s->world.party.champions[1].hp.current,s->world.party.champions[2].hp.current);return 0;}}while(0)
static unsigned short dm1g3_original_katana=THING_NONE;
static unsigned char dm1g3_katana_payload[2];
static int dm1g3_events(const M11_GameViewState *s,int kind,int x,int y,int effect,uint32_t due)
{
 int n=0,native=F0729_TIMELINE_IsNativePC34_Compat(&s->world.timeline);
 int rows=native?F0720c_TIMELINE_GetCapacity_Compat(&s->world.timeline):s->world.timeline.count;
 for(int i=0;i<rows;i++){struct TimelineEvent_Compat payload;struct DM1_Event_V1 source;
  if(native){if(!F0731_TIMELINE_NativeSlotLookup_Compat(&s->world.timeline,i,&source,&payload))continue;}
  else payload=s->world.timeline.events[i];
  const struct TimelineEvent_Compat *e=&payload;
  n+=e->kind==kind&&e->mapIndex==3&&e->mapX==x&&e->mapY==y&&(effect<0||e->aux1==effect)&&e->fireAtTick==due;
 }return n;
}
static int dm1g3_reactions(const M11_GameViewState *s,int gi)
{
 int n=0,native=F0729_TIMELINE_IsNativePC34_Compat(&s->world.timeline);
 int rows=native?F0720c_TIMELINE_GetCapacity_Compat(&s->world.timeline):s->world.timeline.count;
 for(int i=0;i<rows;i++){struct TimelineEvent_Compat payload;struct DM1_Event_V1 source;
  if(native){if(!F0731_TIMELINE_NativeSlotLookup_Compat(&s->world.timeline,i,&source,&payload))continue;}
  else payload=s->world.timeline.events[i];
  n+=payload.kind==TIMELINE_EVENT_CREATURE_REACTION&&payload.mapIndex==3&&payload.aux0==gi;
 }return n;
}
static int dm1g3_sensor(M11_GameViewState *s,int i,unsigned a,unsigned b,unsigned c,unsigned d)
{
 const unsigned char *r=s->world.things->rawThingData[THING_TYPE_SENSOR]+i*8;
 return dm1topaz_word(r)==a&&dm1topaz_word(r+2)==b&&dm1topaz_word(r+4)==c&&dm1topaz_word(r+6)==d;
}
/* ReDMCSB DUNVIEW.C F0107/F0635 renders the front ornament through C696;
 * CLIKVIEW.C F0377 accepts its material hit zone, which is narrower and
 * lower than the generic D1C box used by older diagnostic click helpers. */
static int dm1g3_rendered_wall_sensor_click(M11_GameViewState *s,unsigned char *fb,int sensorIndex)
{
 M11_GameView_Draw(s,fb,320,200);
 G3_REQUIRE(sensorIndex>=0&&sensorIndex<s->world.things->sensorCount,
  "original wall sensor index remains in the source C03 table");
 int ordinal=s->world.things->sensors[sensorIndex].ornamentOrdinal;
 int global=-1;
 G3_REQUIRE(ordinal>0&&dm1_v1_ornament_cache_global_index_pc34(s->ornamentCacheLoaded[3],s->wallOrnamentIndices[3],16,ordinal,&global),
  "original wall sensor resolves its source C696 ornament index");
 DM1_WallOrnamentHostMaterialReceiptPc34 material;
 G3_REQUIRE(dm1_v1_wall_ornament_native_material_pc34(global,DM1_V1_VIEW_WALL_D1L_RIGHT_PC34,&material),
  "original wall sensor uses loaded ornament material");
 int set=dm1_v1_wall_ornament_coord_set_index_pc34(global);
 const M11_AssetSlot *slot=M11_AssetLoader_Load(&s->assetLoader,(unsigned)material.plan.graphicIndex);
 DM1_WallOrnamentZoneBlitPc34 zone;
 G3_REQUIRE(set>=0&&set<=8&&slot&&slot->loaded&&slot->pixels&&
  dm1_v1_wall_ornament_layout_zone_pc34(s->dm1PcWallOrnamentLayout[set*15+14],slot->width,slot->height,&zone),
  "original PC34 wall sensor has a rendered C696 hit zone");
 if(sensorIndex==107)G3_REQUIRE(global==7&&material.plan.graphicIndex==274&&
  zone.dstX==105&&zone.dstY==63&&zone.width==12&&zone.height==28,
  "original PC34 TP33 ornament has the exact 12x28 hit zone");
 return dm1heal_click(s,fb,zone.dstX+zone.width/2,33+zone.dstY+zone.height/2);
}
static int dm1g3_equip(M11_GameViewState *s,unsigned char *fb,unsigned short expected,unsigned short replacement)
{
 G3_REQUIRE((s->world.party.champions[1].inventory[CHAMPION_SLOT_ACTION_HAND]&0x3fff)==(expected&0x3fff)&&
  dm1cavern_owners(s,expected)==1&&dm1cavern_owners(s,replacement)==1&&dm1heal_open_inventory(s,fb,1)&&
  dm1heal_click_slot(s,fb,CHAMPION_SLOT_ACTION_HAND)&&
  (DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)&0x3fff)==(expected&0x3fff)&&
  s->world.party.champions[1].inventory[CHAMPION_SLOT_ACTION_HAND]==THING_NONE&&dm1heal_close_inventory(s,fb,1)&&dm1gem_store(s,fb),
  "ordinary inventory UI first stows the genuinely equipped weapon without overwriting any carried owner");
 G3_REQUIRE(dm1gem_retrieve(s,fb,replacement)&&dm1heal_open_inventory(s,fb,1)&&dm1heal_click_slot(s,fb,CHAMPION_SLOT_ACTION_HAND)&&
  (s->world.party.champions[1].inventory[CHAMPION_SLOT_ACTION_HAND]&0x3fff)==(replacement&0x3fff)&&
  DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)==THING_NONE&&dm1heal_close_inventory(s,fb,1)&&
  dm1cavern_owners(s,expected)==1&&dm1cavern_owners(s,replacement)==1,
  "actual replacement weapon occupies IAIDO's source action slot and both original weapons remain uniquely owned");return 1;
}
static int dm1g3_door48(M11_GameViewState *s,unsigned char *fb)
{
 fprintf(stderr,"actual map3 Axe preparation wounds%04x stamina%u/%u mana%u HP%u/%u\n",s->world.party.champions[1].wounds,s->world.party.champions[1].stamina.current,s->world.party.champions[1].stamina.maximum,s->world.party.champions[1].mana.current,s->world.party.champions[1].hp.current,s->world.party.champions[1].hp.maximum);
 for(int dose=0;dose<8&&(s->world.party.champions[1].wounds&2);dose++)
  G3_REQUIRE(dm1cavern_brew_ready_vi(s,fb)&&s->world.things->potions[21].type==14&&dm1time_drink_wound_vi(s,fb,1),
   "genuinely observed action-hand wounds receive an actual paid Vi dose with exact native HP and wound-mask RNG before Axe strength is tested");
 G3_REQUIRE(!(s->world.party.champions[1].wounds&2),"actual Vi wound treatment clears the source F0312 action-hand strength penalty");
 if(s->world.party.champions[1].stamina.current<s->world.party.champions[1].stamina.maximum*3/4) {
  G3_REQUIRE((dm1m3_square(s,22,30)&7)==4&&dm1iron_party_alive(s)&&
   M11_GameView_HandleInput(s,M12_MENU_INPUT_REST_TOGGLE)!=M11_GAME_INPUT_IGNORED&&s->resting,
   "genuine REST behind the still-closed western door begins recovery of the actually exhausted Axe wielder");
  for(int tick=0;tick<1024&&s->resting&&s->world.party.champions[1].stamina.current<s->world.party.champions[1].stamina.maximum*3/4;tick++)
   G3_REQUIRE(M11_GameView_AdvanceIdleTick(s)!=M11_GAME_INPUT_IGNORED&&dm1iron_party_alive(s),
    "all actual native AI, nutrition and wake reactions remain active during finite stamina recovery");
  G3_REQUIRE(s->resting&&s->world.party.champions[1].stamina.current>=s->world.party.champions[1].stamina.maximum*3/4&&
   M11_GameView_HandleInput(s,M12_MENU_INPUT_REST_TOGGLE)!=M11_GAME_INPUT_IGNORED&&!s->resting,
   "ordinary wake follows actual source stamina recovery, without changing champion statistics or native timers");
  fprintf(stderr,"actual map3 Axe rested stamina%u/%u HP%u food%d water%d tick%u\n",s->world.party.champions[1].stamina.current,s->world.party.champions[1].stamina.maximum,s->world.party.champions[1].hp.current,s->world.party.champions[1].food,s->world.party.champions[1].water,s->world.gameTick);
 }
 unsigned char *raw=s->world.things->rawThingData[THING_TYPE_DOOR]+48*4,expected[4];memcpy(expected,raw,4);
 G3_REQUIRE(pose(s,3,23,30,3)&&chain_has(s,3,22,30,0x0030)&&dm1topaz_word(raw)==THING_ENDOFLIST&&dm1topaz_word(raw+2)==0x01a1&&
  !s->world.things->doors[48].button&&s->world.things->doors[48].meleeDestructible&&s->world.things->doors[48].magicDestructible&&
  (dm1m3_square(s,22,30)&7)==4&&dm1g3_equip(s,fb,dm1g3_original_katana,0x141e),
  "original closed Door48 has no button and genuine melee/magic destruction flags; actual Axe replaces the stowed Katana");
 int scheduled=0;uint32_t due=0;
 for(int attempt=0;attempt<32&&!scheduled;attempt++) {
  while(s->actionDisabledTicks[1])G3_REQUIRE(M11_GameView_AdvanceIdleTick(s)!=M11_GAME_INPUT_IGNORED&&dm1iron_party_alive(s),"real source action cooldown expires before another actual Axe strike");
  G3_REQUIRE(dm1gem_formation(s,fb)&&dm1iron_actor_can_reach(s),"real source formation gives IAIDO an unblocked genuine Axe action");
  int x,y,w,h;unsigned char actions[3];
  G3_REQUIRE(M11_GameView_GetV1ActionIconCellZone(1,&x,&y,&w,&h)&&dm1heal_click(s,fb,x+w/2,y+h/2)&&
   M11_GameView_GetActingChampionOrdinal(s)==2&&M11_GameView_GetActingActionIndices(s,actions),"genuine Axe action icon exposes its source G0490 menu");
  int row=-1;for(int i=0;i<3;i++)if(actions[i]==DM1_ACTION_CHOP){row=i;break;}
  if(row<0)for(int i=0;i<3;i++)if(actions[i]==DM1_ACTION_SWING){row=i;break;}
  G3_REQUIRE(row>=0&&M11_GameView_GetV1ActionMenuRowZone(row,&x,&y,&w,&h),"actual available Axe CHOP or SWING is a source closed-door melee action");
  uint32_t tick=s->world.gameTick;unsigned stamina=s->world.party.champions[1].stamina.current;
  int strike=dm1heal_click(s,fb,x+w/2,y+h/2);
  G3_REQUIRE(strike&&s->world.gameTick==tick+1&&M11_GameView_GetActingChampionOrdinal(s)==0&&
   s->world.party.champions[1].stamina.current<stamina&&s->actionDisabledTicks[1]==5&&
   s->lastTickResult.closedDoorMelee.valid&&s->lastTickResult.closedDoorMelee.championIndex==1&&
   s->lastTickResult.closedDoorMelee.actionIndex==actions[row]&&s->lastTickResult.closedDoorMelee.doorThingIndex==48&&
   s->lastTickResult.closedDoorMelee.disabledTicks==6&&memcmp(expected,raw,4)==0,
   "actual source Axe strike completes one input phase, pays real stamina/cooldown and preserves native door data");
  due=tick+2;scheduled=dm1g3_events(s,TIMELINE_EVENT_DOOR_DESTRUCTION,22,30,-1,due);
  G3_REQUIRE(scheduled<=1&&(dm1m3_square(s,22,30)&7)==4,"F0232 leaves the real door closed while zero or one exact native delay2 destruction remains queued");
  fprintf(stderr,"actual map3 Axe action%d commandT%u postT%u C02due%u queued%d stamina%u->%u\n",actions[row],tick,s->world.gameTick,due,scheduled,stamina,s->world.party.champions[1].stamina.current);
 }
 G3_REQUIRE(scheduled==1,"one genuinely successful source-strength Axe strike schedules F0232 C02 destruction at commandT+2");
 while(s->world.gameTick<=due)G3_REQUIRE(M11_GameView_AdvanceIdleTick(s)!=M11_GAME_INPUT_IGNORED&&dm1iron_party_alive(s),"actual source timeline dispatches the due original door destruction");
 G3_REQUIRE((dm1m3_square(s,22,30)&7)==5&&!dm1g3_events(s,TIMELINE_EVENT_DOOR_DESTRUCTION,22,30,-1,due)&&memcmp(expected,raw,4)==0&&
  dm1g3_equip(s,fb,0x141e,dm1g3_original_katana),"native Door48 is genuinely destroyed while its raw record stays unchanged and ordinary UI restores the original Katana");return 1;
}
static int dm1g3_wasp_with_formation(M11_GameViewState *s,unsigned char *fb,int goalX,int goalY,int goalDirection,int (*formation)(M11_GameViewState *,unsigned char *))
{
 struct DungeonGroup_Compat *g=&s->world.things->groups[25];
 G3_REQUIRE(g->creatureType==17&&g->count==0&&g->health[0]>0&&g->slot==THING_ENDOFLIST&&dm1m3_live(s,25),
  "actual first-Gold frontier follows the genuinely living original single Wasp25 rather than its initial source position");
 static const int dx[4]={0,1,0,-1},dy[4]={-1,0,1,0};
 for(int turn=0;turn<256&&g->health[0];turn++){
  G3_REQUIRE(dm1iron_party_alive(s)&&dm1m3_c14(s),"all original champions and source projectile lifetimes survive actual Wasp combat");
  if(turn&&dm1m3_walk_one(s,goalX,goalY,goalDirection,0))return dm1m3_live(s,25);
  int x,y;unsigned cells;G3_REQUIRE(locate_group(s,25,&x,&y,&cells)==3,"actual Wasp native floor owner remains on map3");
  if(abs(x-s->world.party.mapX)+abs(y-s->world.party.mapY)!=1){int approach=0;
   for(int d=0;d<4&&!approach;d++){int ax=x-dx[d],ay=y-dy[d];if(ax>=0&&ay>=0&&ax<32&&ay<32&&dm1m3_walk_one(s,ax,ay,d,0))approach=dm1m3_walk_one(s,ax,ay,d,1);}
   G3_REQUIRE(approach,"genuine unoccupied source corridor reaches the current Wasp frontier");continue;}
  int d=x>s->world.party.mapX?1:x<s->world.party.mapX?3:y>s->world.party.mapY?2:0;
  G3_REQUIRE(dm1cavern_face(s,d)&&(formation?formation(s,fb):dm1gem_formation(s,fb)),"ordinary turns and source pointer formation aim the real party at the live Wasp");
  unsigned hp=g->health[0];int caster=s->world.party.champions[0].mana.current>=13&&!s->actionDisabledTicks[0]?0:s->world.party.champions[2].mana.current>=13&&!s->actionDisabledTicks[2]?2:-1;
  if(caster>=0){int freeNative=-1,freeRuntime=-1;for(int i=0;i<s->world.things->projectileCount&&freeNative<0;i++)if(dm1topaz_word(s->world.things->rawThingData[THING_TYPE_PROJECTILE]+i*8)==THING_NONE)freeNative=i;
   for(int i=0;i<PROJECTILE_LIST_CAPACITY&&freeRuntime<0;i++)if(!s->world.projectiles.entries[i].reserved3)freeRuntime=i;
   G3_REQUIRE(freeNative>=0&&freeNative==freeRuntime&&dm1copper_fireball_for_caster(s,fb,caster),"actual Wasp-directed rune cast follows exact native paid success/practice failure, XP and C14 first-free allocation");
   if(dm1copper_last_cast_created){G3_REQUIRE(dm1copper_last_cast_projectile==freeNative,"actual accepted Wasp spell owns the independently observed first-free native/runtime slot");dm1m3_last_spell=freeNative;}
  }else if(s->actionDisabledTicks[1]){(void)M11_GameView_AdvanceIdleTick(s);continue;}
  else{int zx,zy,w,h;unsigned char actions[3];G3_REQUIRE(dm1iron_actor_can_reach(s)&&M11_GameView_GetV1ActionIconCellZone(1,&zx,&zy,&w,&h)&&
   dm1heal_click(s,fb,zx+w/2,zy+h/2)&&M11_GameView_GetActingChampionOrdinal(s)==2&&M11_GameView_GetActingActionIndices(s,actions)&&actions[0]==DM1_ACTION_SLASH&&
   M11_GameView_GetV1ActionMenuRowZone(0,&zx,&zy,&w,&h)&&dm1heal_click(s,fb,zx+w/2,zy+h/2)&&s->actionDisabledTicks[1]>0,"real source Katana SLASH attacks the adjacent Wasp through ordinary action-row input");}
  G3_REQUIRE(dm1m3_c14(s),"actual Wasp spell impact retires all native raw/typed/runtime projectile owners exactly");
  fprintf(stderr,"actual map3 Wasp25 HP%u->%u party%u/%u/%u tick%u\n",hp,g->health[0],s->world.party.champions[0].hp.current,s->world.party.champions[1].hp.current,s->world.party.champions[2].hp.current,s->world.gameTick);
 }
 const unsigned char *raw=s->world.things->rawThingData[THING_TYPE_GROUP]+25*16;int events=0,active=0;
 events=dm1g3_reactions(s,25);
 for(int i=0;i<s->world.creatureAICount;i++)active+=s->world.creatureAI[i].groupMapIndex==3&&s->world.creatureAI[i].reserved0==25;
 G3_REQUIRE(!g->health[0]&&g->next==THING_NONE&&dm1topaz_word(raw)==THING_NONE&&dm1topaz_word(raw+6)==0&&dm1cavern_owners(s,0x1019)==0&&!events&&!active,
  "genuine original Wasp death frees raw/typed C04, physical ownership, ACTIVE_GROUP and pending native creature events");return 1;
}
static int dm1g3_wasp(M11_GameViewState *s,unsigned char *fb,int goalX,int goalY,int goalDirection)
{
 return dm1g3_wasp_with_formation(s,fb,goalX,goalY,goalDirection,NULL);
}
static int dm1g3_walk(M11_GameViewState *s,unsigned char *fb,int x,int y,int d)
{
 for(int step=0;step<512&&!pose(s,3,x,y,d);step++){
  G3_REQUIRE(dm1iron_party_alive(s),"actual first-Gold navigation preserves all original champions");
  if(dm1m3_walk_one(s,x,y,d,0)){G3_REQUIRE(dm1m3_walk_one(s,x,y,d,1),"real source corridor step replans against current native occupancy");continue;}
  G3_REQUIRE(s->world.things->groups[25].health[0]>0&&dm1g3_wasp(s,fb,x,y,d),"actual Wasp frontier is fought or genuinely bypassed only when it blocks source-passable continuation");
 }
 return pose(s,3,x,y,d);
}
static int dm1_pc34_map3_first_gold_route_real(M11_GameViewState *s,unsigned char *fb)
{
 G3_REQUIRE(pose(s,3,24,31,3)&&dm1iron_party_alive(s)&&DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)==THING_NONE&&
  dm1cavern_owners(s,0x141e)==1&&dm1cavern_owners(s,0x282a)==1&&s->world.things->junks[42].chargeCount==0&&dm1cavern_owners(s,0x2887)==0,
  "resume the authenticated first supply endpoint with actual Axe, finite empty skin and source-retired Cheese");
 dm1g3_original_katana=s->world.party.champions[1].inventory[CHAMPION_SLOT_ACTION_HAND];
 G3_REQUIRE(dm1g3_original_katana!=THING_NONE&&THING_GET_TYPE(dm1g3_original_katana)==THING_TYPE_WEAPON&&
  dm1_v1_dungeon_get_object_subtype_pc34(s->world.things,dm1g3_original_katana)==13&&dm1cavern_owners(s,dm1g3_original_katana)==1,
  "IAIDO's actual original action weapon is the genuinely owned subtype13 Katana, not unrelated source Weapon70/subtype12");
 const unsigned char *katanaRaw=s->world.things->rawThingData[THING_TYPE_WEAPON]+THING_GET_INDEX(dm1g3_original_katana)*4;
 memcpy(dm1g3_katana_payload,katanaRaw+2,2);
 G3_REQUIRE(dm1topaz_word(katanaRaw)==s->world.things->weapons[THING_GET_INDEX(dm1g3_original_katana)].next,"actual original Katana raw/typed native link agrees before ordinary equipment changes");
 fprintf(stderr,"actual map3 original Katana%04x subtype13 payload%04x owners1 before Axe141e equip\n",dm1g3_original_katana,dm1topaz_word(katanaRaw+2));
 unsigned short carried[3*CHAMPION_SLOT_COUNT];int carriedCount=0;
 for(int h=0;h<3;h++)for(int slot=0;slot<CHAMPION_SLOT_COUNT;slot++)if(s->world.party.champions[h].inventory[slot]!=THING_NONE){
  unsigned short t=s->world.party.champions[h].inventory[slot];G3_REQUIRE(dm1cavern_owners(s,t)==1,"all actual initial first-Gold gear has one physical inventory owner");carried[carriedCount++]=t;
 }
 unsigned char chestRaw[8],contentRaw[8][4];unsigned short contents[8];int contentCount=0;
 memcpy(chestRaw,s->world.things->rawThingData[THING_TYPE_CONTAINER]+8,8);
 unsigned short content=s->world.things->containers[1].slot;
 while(content!=THING_NONE&&content!=THING_ENDOFLIST){G3_REQUIRE(contentCount<8&&(THING_GET_TYPE(content)==THING_TYPE_JUNK||THING_GET_TYPE(content)==THING_TYPE_SCROLL),"original carried chest contains only its bounded native remaining scroll/coin chain");
  contents[contentCount]=content;memcpy(contentRaw[contentCount++],s->world.things->rawThingData[THING_GET_TYPE(content)]+THING_GET_INDEX(content)*4,4);content=F0512_DUNGEON_GetThingNext_Compat(s->world.things,content);
 }
 G3_REQUIRE(dm1g3_walk(s,fb,23,30,3)&&dm1g3_door48(s,fb)&&dm1g3_walk(s,fb,18,30,3),"genuine source floors cross only the actually destroyed western Door48");
 G3_REQUIRE(dm1g3_sensor(s,104,0xfffe,0x0003,0x4158,0xf380)&&
  dm1topaz_word(s->world.things->rawThingData[THING_TYPE_TELEPORTER]+33*6)==0x0c68&&
  dm1topaz_word(s->world.things->rawThingData[THING_TYPE_TELEPORTER]+33*6+2)==0xe3cf&&
  dm1topaz_word(s->world.things->rawThingData[THING_TYPE_TELEPORTER]+33*6+4)==0x0300&&dm1m3_square(s,17,30)==0xb4&&
  s->world.things->teleporters[33].scope==3&&s->world.things->teleporters[33].targetMapIndex==3&&s->world.things->teleporters[33].targetMapX==15&&s->world.things->teleporters[33].targetMapY==30&&
  !s->world.things->teleporters[33].rotation&&!s->world.things->teleporters[33].absoluteRotation&&
  dm1topaz_word(s->world.things->rawThingData[THING_TYPE_DOOR]+65*4+2)==0x0020&&
  !s->world.things->doors[65].button&&!s->world.things->doors[65].meleeDestructible&&!s->world.things->doors[65].magicDestructible&&
  (dm1m3_square(s,14,30)&7)==4,"original inactive scope3 TP33 and genuine party HOLD104 own the separate non-destructible Door65");
 G3_REQUIRE(dm1cavern_wait_step_gate(s),"real source gate permits the next actual HOLD entry command");
 uint32_t enter=s->world.gameTick;
 G3_REQUIRE(dm1cavern_command(s,M12_MENU_INPUT_UP)&&pose(s,3,17,30,3)&&s->world.gameTick==enter+1&&
  dm1g3_events(s,TIMELINE_EVENT_SQUARE_STATE,14,30,0,enter+2)==1,
  "actual source party addition to the inactive teleporter plate queues exactly HOLD104 SET at commandT+2");
 for(int wait=0;wait<64&&(dm1m3_square(s,14,30)&7);wait++)G3_REQUIRE(M11_GameView_AdvanceIdleTick(s)!=M11_GAME_INPUT_IGNORED&&dm1iron_party_alive(s),"source door animation genuinely opens Door65 before the timed transfer");
 G3_REQUIRE((dm1m3_square(s,14,30)&7)==0&&dm1cavern_face(s,2)&&
  dm1g3_sensor(s,107,0x0c6a,0x0001,0xb148,0xf440)&&dm1g3_sensor(s,106,0xfffe,0x0001,0xb040,0xf440),
  "the real separate gate is open before touching both exact original south-wall timed TP owners");
 /* The gate stays open while the party stands on the plate. The Wasp may
  * hover in the way out; a player waits until the two squares are free. */
 for(int wait=0;wait<240&&(dm1m3_group(s,14,30)>=0||dm1m3_group(s,13,30)>=0);wait++)
  G3_REQUIRE(M11_GameView_AdvanceIdleTick(s)!=M11_GAME_INPUT_IGNORED&&dm1iron_party_alive(s),"the party waits on the plate for a free way out");
 uint32_t click=s->world.gameTick;unsigned char cells[3],directions[3];for(int h=0;h<3;h++){cells[h]=s->world.party.champions[h].cell;directions[h]=s->world.party.champions[h].direction;}
 int waspOccupant=dm1m3_group(s,15,30)==25;
 unsigned short landingItems[16];int landingItemCount=0;
 if(waspOccupant) {
  G3_REQUIRE(s->world.things->groups[25].creatureType==17&&s->world.things->groups[25].count==0&&
   s->world.things->groups[25].slot==THING_ENDOFLIST&&dm1m3_live(s,25),"actual TP landing initially contains the genuinely owned living Wasp25 with no carried loot");
  unsigned short t=F0511_DUNGEON_GetSquareFirstThing_Compat(s->world.dungeon,s->world.things,3,15,30);
  for(int n=0;t!=THING_NONE&&t!=THING_ENDOFLIST;n++,t=F0512_DUNGEON_GetThingNext_Compat(s->world.things,t)) {
   G3_REQUIRE(n<64,"pre-telefrag destination native chain remains bounded");
   if(THING_GET_TYPE(t)>=THING_TYPE_WEAPON&&THING_GET_TYPE(t)<=THING_TYPE_JUNK){G3_REQUIRE(landingItemCount<16,"bounded pre-existing native landing loot census");landingItems[landingItemCount++]=t;}
  }
 }
 int used=dm1g3_rendered_wall_sensor_click(s,fb,107);
 fprintf(stderr,"actual map3 TP33 click%d sourceT%u postT%u pose%d:%d,%d,d%d TP%02x Door65%u CLEARtp%u CLEARhold%u\n",used,click,s->world.gameTick,s->world.party.mapIndex,s->world.party.mapX,s->world.party.mapY,s->world.party.direction,dm1m3_square(s,17,30),dm1m3_square(s,14,30)&7,
  dm1g3_events(s,TIMELINE_EVENT_SQUARE_STATE,17,30,1,click+2),dm1g3_events(s,TIMELINE_EVENT_SQUARE_STATE,14,30,1,click+2));
 G3_REQUIRE(used&&s->world.gameTick==click+1&&pose(s,3,15,30,2)&&
  dm1g3_events(s,TIMELINE_EVENT_SQUARE_STATE,17,30,0,click)==0&&dm1g3_events(s,TIMELINE_EVENT_SQUARE_STATE,17,30,1,click+2)==1&&
  dm1g3_events(s,TIMELINE_EVENT_SQUARE_STATE,14,30,1,click+2)==1&&dm1m3_square(s,17,30)==0xbc&&(dm1m3_square(s,14,30)&7)==0,
  "actual SET0 dispatch transfers the real party in END(T), consumes its native event and queues exact HOLD104 removal CLEAR alongside timed TP CLEAR at T+2");
 if(waspOccupant) {
  const struct DungeonGroup_Compat *g=&s->world.things->groups[25];const unsigned char *raw=s->world.things->rawThingData[THING_TYPE_GROUP]+25*16;
  int active=0,events=0,items=0;
  for(int i=0;i<s->world.creatureAICount;i++)active+=s->world.creatureAI[i].groupMapIndex==3&&s->world.creatureAI[i].reserved0==25;
  events=dm1g3_reactions(s,25);
  G3_REQUIRE(g->next==THING_NONE&&dm1topaz_word(raw)==THING_NONE&&g->slot==THING_ENDOFLIST&&dm1topaz_word(raw+2)==THING_ENDOFLIST&&
   dm1cavern_owners(s,0x1019)==0&&!active&&!events,"actual occupied party landing performs source F0188/F0189 native raw/typed Wasp deletion, ACTIVE_GROUP and event cleanup without a combat claim");
  for(int h=0;h<4;h++)G3_REQUIRE(!g->health[h]&&!dm1topaz_word(raw+6+h*2),"actual party telefrag clears every original native Wasp health word");
  unsigned short t=F0511_DUNGEON_GetSquareFirstThing_Compat(s->world.dungeon,s->world.things,3,15,30);
  for(int n=0;t!=THING_NONE&&t!=THING_ENDOFLIST;n++,t=F0512_DUNGEON_GetThingNext_Compat(s->world.things,t)) {
   G3_REQUIRE(n<64,"actual post-telefrag destination chain remains bounded");
   if(THING_GET_TYPE(t)>=THING_TYPE_WEAPON&&THING_GET_TYPE(t)<=THING_TYPE_JUNK){int known=0;for(int i=0;i<landingItemCount;i++)known|=(landingItems[i]&0x3fff)==(t&0x3fff);
    G3_REQUIRE(known&&dm1cavern_owners(s,t)==1,"Wasp17 F0186 default has no fixed drops and empty Slot; pre-existing landing loot stays uniquely owned");++items;}
  }
  G3_REQUIRE(items==landingItemCount,"native Wasp telefrag neither loses prior landing items nor fabricates fixed possessions");
  fprintf(stderr,"actual map3 TP33 native Wasp25 telefrag rawTypedFree owners0 active0 events0 noFixedLoot commandT%u\n",click);
 }
 int buzz=0,departureSwitch=0;
 for(int e=0;e<s->lastTickResult.emissionCount;e++){const struct TickEmission_Compat *sound=&s->lastTickResult.emissions[e];if(sound->kind!=EMIT_SOUND_REQUEST&&sound->kind!=EMIT_SOUND_REQUEST_IMMEDIATE)continue;
  buzz+=sound->kind==EMIT_SOUND_REQUEST_IMMEDIATE&&sound->payload[0]==DM1_SND_BUZZ&&sound->payload[1]==15&&sound->payload[2]==30&&sound->payload[3]==3;
  departureSwitch+=sound->kind==EMIT_SOUND_REQUEST&&sound->payload[0]==DM1_SND_SWITCH&&sound->payload[1]==17&&sound->payload[2]==30&&sound->payload[3]==3;
 }
 G3_REQUIRE(buzz==1&&departureSwitch==1,"native F0267 requests one destination TP BUZZ at15,30 and one source HOLD departure SWITCH at17,30, separately from both wall-click sounds");
 for(int h=0;h<3;h++)G3_REQUIRE(s->world.party.champions[h].cell==cells[h]&&s->world.party.champions[h].direction==directions[h],"relative zero-rotation TP preserves every actual champion cell and individual direction");
 G3_REQUIRE(dm1cavern_command(s,M12_MENU_INPUT_STRAFE_RIGHT)&&pose(s,3,14,30,2)&&dm1cavern_command(s,M12_MENU_INPUT_STRAFE_RIGHT)&&pose(s,3,13,30,2)&&dm1iron_party_alive(s),
  "two actual west sidesteps cross the genuinely open gate while source delayed closing and all AI continue");
 static const int toGold[][3]={{13,30,3},{11,30,0},{11,29,3},{10,29,2}};
 for(int i=0;i<4;i++)G3_REQUIRE(dm1g3_walk(s,fb,toGold[i][0],toGold[i][1],toGold[i][2]),"every actual western corridor edge follows live Wasp ownership and original source geometry");
 G3_REQUIRE(DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)==THING_NONE&&dm1g3_sensor(s,352,0x287c,0x5c0d,0x48c4,0x0000)&&
  F0511_DUNGEON_GetSquareFirstThing_Compat(s->world.dungeon,s->world.things,3,10,30)==0x0d60&&
  chain_has(s,3,10,30,0x287c)&&dm1topaz_word(s->world.things->rawThingData[THING_TYPE_JUNK]+124*4)==THING_ENDOFLIST&&
  dm1topaz_word(s->world.things->rawThingData[THING_TYPE_JUNK]+124*4+2)==0x0091&&dm1cavern_owners(s,0x287c)==1&&
  dm1_v1_dungeon_get_object_type_pc34(s->world.things,0x287c)==184,
  "original north-face C013 storage352 holds the one genuine subtype17 canonical184 Gold, not either carried Gold Coin");
 unsigned long xp[3][CHAMPION_SKILL_COUNT];for(int h=0;h<3;h++)memcpy(xp[h],s->world.party.champions[h].skillExperience,sizeof(xp[h]));
 uint32_t pickup=s->world.gameTick;
 G3_REQUIRE(dm1g3_rendered_wall_sensor_click(s,fb,352)&&s->world.gameTick==pickup+1&&
  (DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)&0x3fff)==0x287c&&!chain_has(s,3,10,30,0x287c)&&
  dm1g3_sensor(s,352,0xfffe,0x5c00,0x48c4,0x0000)&&s->world.things->sensors[352].sensorType==0&&s->world.things->sensors[352].sensorData==184&&
  dm1topaz_word(s->world.things->rawThingData[THING_TYPE_JUNK]+124*4)==THING_ENDOFLIST&&
  dm1topaz_word(s->world.things->rawThingData[THING_TYPE_JUNK]+124*4+2)==0x0091&&dm1cavern_owners(s,0x287c)==1,
  "actual empty-hand storage click unlinks just the Gold, disables OnceOnly type while retaining data184, and ends one source input phase");
 for(int h=0;h<3;h++)G3_REQUIRE(memcmp(xp[h],s->world.party.champions[h].skillExperience,sizeof(xp[h]))==0,"C013 localMultiple0 grants no C10 Steal experience");
 G3_REQUIRE(dm1gem_store(s,fb),"genuine Gold moves cursor-to-backpack through ordinary inventory without changing its lifetime");
 static const int toReturn[][3]={{11,29,2},{11,30,1},{13,30,0}};
 for(int i=0;i<3;i++)G3_REQUIRE(dm1g3_walk(s,fb,toReturn[i][0],toReturn[i][1],toReturn[i][2]),"actual western return corridor preserves native Wasp/Gold ownership");
 for(int wait=0;wait<64&&(dm1m3_square(s,14,30)&7)!=0&&(dm1m3_square(s,14,30)&7)!=4;wait++)idle(s,1);
 G3_REQUIRE(dm1g3_sensor(s,273,0x8c69,0x0001,0x8880,0x0010)&&dm1g3_sensor(s,105,0xfffe,0x0001,0x90d0,0xf380)&&
  F0511_DUNGEON_GetSquareFirstThing_Compat(s->world.dungeon,s->world.things,3,13,29)==0x8d11&&dm1m3_square(s,17,30)==0xb4,
  "original return-wall owner remains a real delay1 TOGGLE and the timed party teleporter has actually become inactive");
 if((dm1m3_square(s,14,30)&7)==4){uint32_t toggle=s->world.gameTick;
  for(int h=0;h<3;h++)memcpy(xp[h],s->world.party.champions[h].skillExperience,sizeof(xp[h]));
  G3_REQUIRE(dm1g3_rendered_wall_sensor_click(s,fb,273)&&s->world.gameTick==toggle+1&&dm1g3_events(s,TIMELINE_EVENT_SQUARE_STATE,14,30,2,toggle+1)==1&&
   dm1g3_sensor(s,273,0xfffe,0x0001,0x8880,0x0010)&&dm1g3_sensor(s,105,0x8d11,0x0001,0x90d0,0xf380)&&
   F0511_DUNGEON_GetSquareFirstThing_Compat(s->world.dungeon,s->world.things,3,13,29)==0x8c69,
   "genuine return click queues exact TOGGLE1 and source local273 Multiple1 rotates 105 before 273 without disabling either owner");
  for(int h=0;h<3;h++)G3_REQUIRE(memcmp(xp[h],s->world.party.champions[h].skillExperience,sizeof(xp[h]))==0,"original return localMultiple1 is source CLEAR rotation, not C10 Steal XP");
  for(int wait=0;wait<64&&(dm1m3_square(s,14,30)&7);wait++)idle(s,1);
 }
 G3_REQUIRE((dm1m3_square(s,14,30)&7)==0&&dm1g3_walk(s,fb,23,30,1),"actual return animation opens the gate before real eastward passage through it and the already destroyed Door48");
 idle(s,16);
 G3_REQUIRE(dm1iron_party_alive(s)&&(dm1m3_square(s,22,30)&7)==5&&dm1m3_square(s,17,30)==0xb4&&
  (dm1m3_square(s,14,30)&7)==4&&dm1cavern_owners(s,0x287c)==1&&dm1cavern_owners(s,0x28fe)==1&&
  dm1cavern_owners(s,dm1g3_original_katana)==1&&dm1cavern_owners(s,0x141e)==1&&dm1cavern_owners(s,0x282a)==1&&
  s->world.party.champions[1].inventory[CHAMPION_SLOT_ACTION_HAND]==dm1g3_original_katana&&
  memcmp(dm1g3_katana_payload,katanaRaw+2,2)==0&&dm1topaz_word(katanaRaw)==s->world.things->weapons[THING_GET_INDEX(dm1g3_original_katana)].next&&
  dm1g3_sensor(s,352,0xfffe,0x5c00,0x48c4,0x0000)&&chain_has(s,2,17,4,0x1462)&&dm1cavern_owners(s,0x1462)==1&&
  dm1cavern_owners(s,0x2824)==1&&dm1cavern_owners(s,0x2885)==1&&
  dm1_v1_dungeon_get_object_type_pc34(s->world.things,0x2824)==127&&dm1_v1_dungeon_get_object_type_pc34(s->world.things,0x2885)==127,
  "first genuine Gold survives bounded gate escape with original Ra, both weapons, finite empty skin, left-behind Star and separately owned source Gold Coins preserved");
 for(int i=0;i<carriedCount;i++)G3_REQUIRE(dm1cavern_owners(s,carried[i])==1,"every original carried first-Gold gear, flask, chest and finite empty-skin lifetime remains uniquely owned");
 G3_REQUIRE(memcmp(chestRaw,s->world.things->rawThingData[THING_TYPE_CONTAINER]+8,8)==0&&
  s->world.things->containers[1].slot==dm1topaz_word(chestRaw+2),"original carried chest raw data and typed content head remain exactly unchanged");
 for(int i=0;i<contentCount;i++)G3_REQUIRE(dm1cavern_owners(s,contents[i])==1&&
  memcmp(contentRaw[i],s->world.things->rawThingData[THING_GET_TYPE(contents[i])]+THING_GET_INDEX(contents[i])*4,4)==0,
  "every remaining original chest scroll/coin retains exact raw chain, payload and single native owner");
 if(s->world.things->groups[29].health[0])G3_REQUIRE(dm1m3_live(s,29),"original bypassed Rockpile29 remains source-owned without an invented kill claim");
 fprintf(stderr,"actual map3 first Gold endpoint23,30E tick%u HP%u/%u/%u Gold287cowner1 Axe141e/Katanaowners1 Door48destroyed TP33inactive Door65closed\n",s->world.gameTick,s->world.party.champions[0].hp.current,s->world.party.champions[1].hp.current,s->world.party.champions[2].hp.current);
 return 1;
}
#undef G3_REQUIRE
#endif
