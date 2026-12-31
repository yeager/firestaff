#ifndef DM1_PC34_MAP5_SOLID_CORN_REAL_H
#define DM1_PC34_MAP5_SOLID_CORN_REAL_H
#define SC_REQUIRE(c,m) do {if(!(c)){fprintf(stderr,"Solid/Corn: %s map%d:%d,%d,d%d GT%u HP%u/%u/%u\n",m,s->world.party.mapIndex,s->world.party.mapX,s->world.party.mapY,s->world.party.direction,s->world.gameTick,s->world.party.champions[0].hp.current,s->world.party.champions[1].hp.current,s->world.party.champions[2].hp.current);dm1m4_frontier(s);return 0;}}while(0)
static int dm1_pc34_map5_report_downstairs(M11_GameViewState *s)
{
 const struct DungeonMapDesc_Compat *map=&s->world.dungeon->maps[5];int downToSix=0;
 for(int y=0;y<map->height;y++){
  char row[34];for(int x=0;x<map->width;x++){
   unsigned char tile=s->world.dungeon->tiles[5].squareData[x*map->height+y];int gi=dm1m4_group(s,5,x,y);
   int element=(tile>>5)&7;char mark=(char)('0'+element);
   if(gi>=0){int type=s->world.things->groups[gi].creatureType;mark=type==CREATURE_TYPE_WIZARD_EYE?'W':type==CREATURE_TYPE_SKELETON?'S':'G';}
   row[x]=mark;
  }row[map->width]='\0';fprintf(stderr,"Map5 terrain y%02d %s\n",y,row);
 }
 for(int x=0;x<map->width;x++)for(int y=0;y<map->height;y++){
  unsigned char tile=s->world.dungeon->tiles[5].squareData[x*map->height+y];if(((tile>>5)&7)!=DUNGEON_ELEMENT_STAIRS)continue;
  struct PartyState_Compat p=s->world.party;struct StairsTransitionResult_Compat r;p.mapX=x;p.mapY=y;
  int resolved=F0705_MOVEMENT_ResolveStairsTransition_Compat(s->world.dungeon,&p,&r);
  fprintf(stderr,"Map5 stair %d,%d flags%02x resolve%d up%d target%d:%d,%d,d%d\n",x,y,tile,resolved,resolved?r.stairUp:-1,resolved?r.toMapIndex:-1,resolved?r.newMapX:-1,resolved?r.newMapY:-1,resolved?r.newDirection:-1);
  if(resolved&&!r.stairUp&&r.toMapIndex==6)downToSix++;
 }
 return downToSix;
}
static int dm1_pc34_map5_solid_corn_real(M11_GameViewState *s,unsigned char *fb)
{
 SC_REQUIRE(pose(s,5,20,3,3)&&dm1wt_poison(s)&&dm1cavern_owners(s,0x288f)==1,"resume the actual timed Solid checkpoint with its one genuine key");
 unsigned short retained[3*CHAMPION_SLOT_COUNT];int count=0;
 for(int h=0;h<3;h++)for(int k=0;k<CHAMPION_SLOT_COUNT;k++){unsigned short t=s->world.party.champions[h].inventory[k];if(t!=THING_NONE){SC_REQUIRE(dm1cavern_owners(s,t)==1,"remaining original inventory lifetimes start unique");retained[count++]=t;}}
 SC_REQUIRE(dm1rr_walk(s,21,3,2),"ordinary free floor reaches the real reverse pad approach");
 for(int decision=0;decision<96&&!pose(s,5,21,7,2);decision++){
  SC_REQUIRE(dm1wt_poison(s)&&s->world.party.mapIndex==5&&s->world.party.mapX==21&&s->world.party.mapY>=3&&s->world.party.mapY<=6&&s->world.party.direction==2,"only real pad transport or normal source corridor input defines the reverse return");
  if(s->dm1V1MovementPipeline.disabledMovementTicks||s->dm1V1MovementPipeline.projectileDisabledMovementTicks){SC_REQUIRE(M11_GameView_AdvanceIdleTick(s)!=M11_GAME_INPUT_IGNORED,"the actual movement gate and due resident C08 remain live");continue;}
  int before=s->world.party.mapY;uint32_t t=s->world.gameTick;
  SC_REQUIRE(dm1m4_group(s,5,21,before+1)<0&&M11_GameView_HandleInput(s,M12_MENU_INPUT_UP)!=M11_GAME_INPUT_IGNORED&&s->world.gameTick==t+1&&s->world.party.mapIndex==5&&s->world.party.mapX==21&&s->world.party.direction==2&&(s->world.party.mapY==before+1||s->world.party.mapY==7)&&dm1wt_poison(s),"ordinary input either advances one real edge or takes an authentic party pad back to21,7");
 }
 SC_REQUIRE(pose(s,5,21,7,2)&&dm1rr_walk(s,20,8,2)&&dm1gem_retrieve(s,fb,0x288f),"the real recovered Solid reaches its actual southern wall lock");
 /* Atari ST and Amiga have two lock sensors here: 413 stops the ring of
  * teleporters that drives their pads (see dm1_pc34_map5_timed_solid_real). */
 const int wallClock=s->world.things->sensorCount>683;
 SC_REQUIRE((wallClock?dm1g3_sensor(s,683,0x0d93,0x5903,0xc348,0x2570)&&dm1g3_sensor(s,403,0x0d9d,0x5903,0xc348,0x3570)&&dm1g3_sensor(s,413,0x0d94,0x5903,0xc044,0x2ce0):
  dm1g3_sensor(s,413,0x0d94,0x5903,0xc0cc,0x2c80))&&dm1g3_sensor(s,404,0xfffe,0x5904,0xc0c4,0x44c0)&&M11_GameView_GetObjectIconIndexForThing(s,0x288f)==178,"all four original same-cell source sensors see the genuinely held Solid178 before the consuming last owner");
 unsigned char *key=s->world.things->rawThingData[10]+143*4,payload[2];memcpy(payload,key+2,2);
 M11_GameView_Draw(s,fb,320,200);int x,y,w,h;uint32_t t=s->world.gameTick;
 SC_REQUIRE(M11_GameView_GetD1CWallOrnamentZone(s,&x,&y,&w,&h)&&dm1heal_click(s,fb,x+w/2,33+y+h/2)&&s->world.gameTick==t+1&&DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)==THING_NONE,"actual rendered Solid lock processes all four source owners and ends one real input phase");
 SC_REQUIRE((!wallClock||(s->world.things->sensors[683].sensorType==3&&s->world.things->sensors[403].sensorType==3))&&s->world.things->sensors[413].sensorType==0&&s->world.things->sensors[404].sensorType==0&&dm1topaz_word(s->world.things->rawThingData[3]+413*8+2)==0x5900&&dm1topaz_word(s->world.things->rawThingData[3]+404*8+2)==0x5900&&dm1cavern_owners(s,0x288f)==0&&dm1topaz_word(key)==THING_NONE&&s->world.things->junks[143].next==THING_NONE&&memcmp(payload,key+2,2)==0,"Once owners disable only their type and the exact native Solid lifetime is genuinely consumed");
 SC_REQUIRE((!wallClock||(dm1ts_event(s,8,1,21,4,0,t+6)==1&&dm1ts_event(s,8,1,21,6,0,t+6)==1))&&dm1ts_event(s,10,0,19,8,0,t+1)==1,"actual Solid owns both six-tick pad CLEARs and the one-tick native Door126 SET");
 for(int i=0;wallClock&&i<3;i++){int index=i==0?402:i==1?310:127;SC_REQUIRE(s->world.things->sensors[index].sensorData==4&&dm1topaz_word(s->world.things->rawThingData[3]+index*8+2)==0x0205,"the zero-delay own C06SET bit2 immediately breaks all three clock masks in raw and typed state");}
 unsigned char *door=&s->world.dungeon->tiles[5].squareData[19*s->world.dungeon->maps[5].height+8];
 for(int phase=0;phase<64&&((*door&7)||s->world.gameTick<=t+6);phase++)SC_REQUIRE(M11_GameView_AdvanceIdleTick(s)!=M11_GAME_INPUT_IGNORED&&dm1wt_poison(s),"only actual source frames complete the native west door and delayed pad shutdown");
 SC_REQUIRE((*door&7)==0&&(!wallClock||(!(s->world.dungeon->tiles[5].squareData[21*s->world.dungeon->maps[5].height+4]&8)&&!(s->world.dungeon->tiles[5].squareData[21*s->world.dungeon->maps[5].height+6]&8))),"both real pads are now inactive and the actually owned west Door126 is open");
 for(int q=0;wallClock&&q<dm1wt_event_rows(s);q++){struct TimelineEvent_Compat e;if(dm1wt_event_at(s,q,&e))SC_REQUIRE(!(e.kind==TIMELINE_EVENT_SQUARE_STATE&&e.mapIndex==5&&((e.mapX==19&&e.mapY==5&&e.aux0==6)||(e.mapX==21&&(e.mapY==4||e.mapY==6)&&e.aux0==8))),"the source Solid shutdown leaves no stale pad/self-clock events");}
 SC_REQUIRE(dm1rr_walk(s,20,8,3)&&dm1cavern_wait_step_gate(s)&&dm1m4_group(s,5,19,8)<0&&M11_GameView_HandleInput(s,M12_MENU_INPUT_UP)!=M11_GAME_INPUT_IGNORED&&pose(s,5,19,8,3)&&dm1cavern_wait_step_gate(s)&&dm1m4_group(s,5,18,8)<0,"ordinary source movement really crosses the open west door before its one-time floor");
 uint32_t floorT=s->world.gameTick;
 SC_REQUIRE(M11_GameView_HandleInput(s,M12_MENU_INPUT_UP)!=M11_GAME_INPUT_IGNORED&&pose(s,5,18,8,3)&&s->world.gameTick==floorT+1&&s->world.things->sensors[399].sensorType==0&&dm1topaz_word(s->world.things->rawThingData[3]+399*8+2)==0&&dm1ts_event(s,10,0,24,8,0,floorT+1)==1,"actual floor399 Once owns Door130 reopening at translating commandT+1");
 SC_REQUIRE(dm1rr_walk(s,17,8,0)&&s->world.things->doors[123].button&&dm1topaz_word(s->world.things->rawThingData[0]+123*4+2)==0x0067&&dm1heal_click(s,fb,167,81),"the real northern Door123 button is the only resource-room entrance");
 unsigned char *foodDoor=&s->world.dungeon->tiles[5].squareData[17*s->world.dungeon->maps[5].height+7];
 for(int phase=0;phase<64&&(*foodDoor&7);phase++)SC_REQUIRE(M11_GameView_AdvanceIdleTick(s)!=M11_GAME_INPUT_IGNORED&&dm1wt_poison(s),"source C01 really opens the finite Corn room");
 SC_REQUIRE((*foodDoor&7)==0&&dm1rr_walk(s,17,6,0)&&chain_has(s,5,17,6,0x6890)&&dm1cavern_owners(s,0x2890)==1&&s->world.things->junks[144].type==30&&dm1topaz_word(s->world.things->rawThingData[10]+144*4+2)==0x009e,"original finite Corn144/subtype30/icon169 starts as one genuine pile owner");
 int corn=0;unsigned short extra[2];int extras=0;
 for(int pick=0;pick<3&&!corn;pick++){
  SC_REQUIRE(M11_GameView_HandleInput(s,M12_MENU_INPUT_PICKUP_ITEM)!=M11_GAME_INPUT_IGNORED,"ordinary floor input selects only an actual Corn-stack item");unsigned short item=DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s);
  SC_REQUIRE(dm1cavern_owners(s,item)==1,"each real selected pile item has one cursor owner");
  if((item&0x3fff)==0x2890){SC_REQUIRE(M11_GameView_GetObjectIconIndexForThing(s,item)==169&&dm1_inventory_food_amount_from_icon_pc34(169)==600,"actual source Corn has canonical icon169 and exact nutrition600");corn=1;}else{SC_REQUIRE(((item&0x3fff)==0x144b||(item&0x3fff)==0x145d)&&extras<2,"only the two separately owned original weapon identities share the source pile");extra[extras++]=item;}
  SC_REQUIRE(dm1gem_store(s,fb),"actual inventory GUI stows the exact selected native item");
 }
 SC_REQUIRE(corn&&dm1gem_retrieve(s,fb,0x2890),"the exact finite original Corn is genuinely available to the chosen mouth");
 int normalResources=getenv("FIRESTAFF_TEST_DM1_NORMAL_RESOURCES")!=NULL,recipient=1,foodBefore=s->world.party.champions[recipient].food;uint32_t eatT=s->world.gameTick;
 SC_REQUIRE((!normalResources||(s->world.party.champions[recipient].stamina.current<s->world.party.champions[recipient].stamina.maximum&&foodBefore<0))&&dm1heal_open_inventory(s,fb,recipient)&&dm1heal_click(s,fb,64,54),"ordinary selected recipient mouth consumes the unique source Corn");
 for(int blank=0;blank<128&&s->v1FoodCommandPending;blank++){M11_GameView_Draw(s,fb,320,200);if(s->v1FoodAwaitingPresentation)SC_REQUIRE(M11_GameView_AcknowledgeFoodPresentation(s,s->v1FoodPresentationSerial),"headless host acknowledges this exact actual food frame");(void)M11_GameView_AdvanceFoodSourceVblank(s);}
 SC_REQUIRE(!s->v1FoodCommandPending&&s->world.gameTick==eatT&&s->world.party.champions[recipient].food==(foodBefore+600>2048?2048:foodBefore+600)&&dm1cavern_owners(s,0x2890)==0&&dm1topaz_word(s->world.things->rawThingData[10]+144*4)==THING_NONE&&s->world.things->junks[144].next==THING_NONE&&s->world.things->junks[144].type==30&&dm1topaz_word(s->world.things->rawThingData[10]+144*4+2)==0x009e&&dm1heal_close_inventory(s,fb,recipient),"real synchronous F0349 grants exactly600 nutrition to the selected recipient and retires only that raw/typed Corn lifetime");
 for(int k=0;k<count;k++)SC_REQUIRE(dm1cavern_owners(s,retained[k])==((retained[k]&0x3fff)==0x288f?0:1),"only the specifically proven Solid consumption is exempt from previous carried-owner conservation");
 for(int k=0;k<extras;k++)SC_REQUIRE(dm1cavern_owners(s,extra[k])==1,"unrelated original pile weapons remain genuinely owned");
 fprintf(stderr,"Solid/Corn actual consumed Solid288F, source Corn2890 recipient%d food%d->%d eatGT%u\n",recipient,foodBefore,s->world.party.champions[recipient].food,eatT);dm1m4_stats(s,"actualCorn600");dm1m4_frontier(s);SC_REQUIRE(dm1_pc34_map5_report_downstairs(s)>0,"the original loaded PC34 map exposes at least one authentic down stair into map6");return 1;
}
#undef SC_REQUIRE

#endif
