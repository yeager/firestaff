/* Actual natural northern grave branch. Original room button73, consumed
 * GoldCoin127 lock164 and fakewall20,16 must all be actual source owners. */
#ifndef DM1_PC34_MAP5_NORTH_GRAVE_ROUTE_REAL_H
#define DM1_PC34_MAP5_NORTH_GRAVE_ROUTE_REAL_H
#define MK_REQUIRE(c,m) do {if(!(c)){fprintf(stderr,"North grave: %s map%d:%d,%d,d%d GT%u HP%u/%u/%u\n",m,s->world.party.mapIndex,s->world.party.mapX,s->world.party.mapY,s->world.party.direction,s->world.gameTick,s->world.party.champions[0].hp.current,s->world.party.champions[1].hp.current,s->world.party.champions[2].hp.current);dm1m4_frontier(s);return 0;}}while(0)
static int dm1grave_enter(M11_GameViewState *s,unsigned char *fb)
{
 struct DungeonGroup_Compat *g=&s->world.things->groups[44];
 unsigned char *door=&s->world.dungeon->tiles[5].squareData[16*s->world.dungeon->maps[5].height+17];
 MK_REQUIRE(dm1wt_front_formation(s,fb),"actual F0070 input places CHANI/IAIDO in front and WUUF behind for the live Skeleton frontier");
 for(int phase=0;phase<256;phase++){
  MK_REQUIRE(dm1wt_poison(s)&&dm1cavern_wait_step_gate(s),"native health/poison and genuine movement gates remain live during the finite grave approach");
  if(dm1rr_one(s,17,18,2,0)){
   if(dm1rr_walk(s,17,18,2))return 1;
   fprintf(stderr,"Grave actual replan after failed moving-blocker waypoint phase%d GT%u party%d,%d,d%d door%d\n",phase,s->world.gameTick,s->world.party.mapX,s->world.party.mapY,s->world.party.direction,*door&7);
   continue;
  }
  int x=-1,y=-1;unsigned cells;int map=locate_group(s,44,&x,&y,&cells),pending=0;
  for(int q=0;q<dm1wt_event_rows(s);q++){struct TimelineEvent_Compat e;if(dm1wt_event_at(s,q,&e))pending+=e.kind==TIMELINE_EVENT_DOOR_ANIMATE&&e.mapIndex==5&&e.mapX==16&&e.mapY==17;}
  if(phase%16==0)fprintf(stderr,"Grave actual bounded Door73 phase%d GT%u Skeleton44 map%d pose%d,%d count%d HP%u/%u door%d pending%d party%u/%u/%u\n",phase,s->world.gameTick,map,x,y,g->count+1,g->health[0],g->health[1],*door&7,pending,s->world.party.champions[0].hp.current,s->world.party.champions[1].hp.current,s->world.party.champions[2].hp.current);
  if(((*door&7)==0&&map==5&&x==16&&y==17&&!pending)||((*door&7)==4&&!pending)){
   MK_REQUIRE(dm1heal_click(s,fb,167,81),"only the actual visible button closes on a real door-square occupant or reopens the truly closed barrier");
  }else {uint32_t before=s->world.gameTick;(void)M11_GameView_AdvanceIdleTick(s);MK_REQUIRE(s->world.gameTick==before+1&&dm1wt_poison(s)&&s->world.party.mapIndex==5,"ordinary source AI/door phases advance one actual living-party tick without installing a pose or guaranteed damage");}
 }
 dm1m4_frontier(s);return 0;
}
static int dm1_pc34_map5_north_grave_route_real(M11_GameViewState *s,unsigned char *fb)
{
 MK_REQUIRE(pose(s,5,14,20,1)&&dm1wt_poison(s)&&dm1cavern_owners(s,0x2911)==1,"resume actual Iron68 with the real Iron key and living party");dm1m4_frontier(s);
 unsigned short retained[3*CHAMPION_SLOT_COUNT];int count=0;
 for(int h=0;h<3;h++)for(int k=0;k<CHAMPION_SLOT_COUNT;k++){unsigned short t=s->world.party.champions[h].inventory[k];if(t!=THING_NONE){MK_REQUIRE(dm1cavern_owners(s,t)==1,"every prior carried lifetime starts unique");retained[count++]=t;}}
 MK_REQUIRE(dm1rr_walk(s,15,17,1),"real eastern corridor reaches the northern grave button against current native C04 owners");
 unsigned char *door=&s->world.dungeon->tiles[5].squareData[16*s->world.dungeon->maps[5].height+17],doorRaw[4];memcpy(doorRaw,s->world.things->rawThingData[0]+73*4,4);
 MK_REQUIRE(chain_has(s,5,16,17,0x0049)&&s->world.things->doors[73].button&&dm1topaz_word(doorRaw+2)==0x0061&&(*door&7)==4,"actual Door73 has its real original button and wooden source properties");
 MK_REQUIRE(dm1heal_click(s,fb,167,81),"actual rendered Door73 button begins native C01 animation");
 for(int n=0;n<64&&(*door&7);n++)MK_REQUIRE(M11_GameView_AdvanceIdleTick(s)!=M11_GAME_INPUT_IGNORED&&dm1wt_poison(s),"native door/creature/projectile phases stay live during the actual button animation");
 if((*door&7)!=0){int pending=0;for(int q=0;q<dm1wt_event_rows(s);q++){struct TimelineEvent_Compat e;if(dm1wt_event_at(s,q,&e))pending+=e.kind==TIMELINE_EVENT_DOOR_ANIMATE&&e.mapIndex==5&&e.mapX==16&&e.mapY==17;}fprintf(stderr,"North grave: Door73 did not open after button state%d pending%d byte%02x GT%u\n",*door&7,pending,*door,s->world.gameTick);}
 MK_REQUIRE((*door&7)==0&&dm1grave_enter(s,fb),"real north grave is reached only through its actually open door and current free edges");
 dm1m4_frontier(s);
 MK_REQUIRE(chain_has(s,5,17,19,0x0ca4)&&dm1g3_sensor(s,164,0xfffe,0x3f84,0x30c4,0x8500)&&dm1gem_retrieve(s,fb,0x282d)&&M11_GameView_GetObjectIconIndexForThing(s,0x282d)==127,"genuine once-only GoldCoin127 crack164 receives the actual recovered riddle coin");
 unsigned char *lock=s->world.things->rawThingData[3]+164*8,*coin=s->world.things->rawThingData[10]+45*4;unsigned char coinPayload[2];memcpy(coinPayload,coin+2,2);
 M11_GameView_Draw(s,fb,320,200);uint32_t t=s->world.gameTick;
 int mx=0,my=0,elem=0,ord=0,portrait=0,inscription=0,floorOrd=0;
 DM1_WallOrnamentHostMaterialReceiptPc34 material;DM1_WallOrnamentZoneBlitPc34 zone;
 MK_REQUIRE(M11_GameView_ProbeViewportRenderMetadata(s,1,0,&mx,&my,&elem,&ord,&portrait,&inscription,&floorOrd)&&
  mx==17&&my==19&&elem==DUNGEON_ELEMENT_WALL&&ord>0&&ord<=16&&
  s->ornamentCacheLoaded[5]&&s->dm1PcWallOrnamentLayoutStatus>0,
  "original grave crack has a rendered front-wall ornament");
 int global=s->wallOrnamentIndices[5][ord-1];
 int set=dm1_v1_wall_ornament_coord_set_index_pc34(global);
 MK_REQUIRE(set>=0&&set<=8&&dm1_v1_wall_ornament_native_material_pc34(global,12,&material),
  "original crack ornament resolves to its PC34 F0791 graphic and coordinate set");
 const M11_AssetSlot *slot=M11_AssetLoader_Load(&s->assetLoader,(unsigned)material.plan.graphicIndex);
 MK_REQUIRE(slot&&slot->loaded&&dm1_v1_wall_ornament_layout_zone_pc34(
  s->dm1PcWallOrnamentLayout[set*15+14],slot->width,slot->height,&zone),
  "original crack material resolves to its native clickable rectangle");
 fprintf(stderr,"North grave native crack front%d,%d ord%d global%d set%d zone%d,%d,%d,%d T%u\n",
  mx,my,ord,global,set,zone.dstX,zone.dstY,zone.width,zone.height,t);
 MK_REQUIRE(dm1heal_click(s,fb,zone.dstX+zone.width/2,33+zone.dstY+zone.height/2)&&
  s->world.gameTick==t+1&&DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)==THING_NONE,
  "the real crack consumes the actual coin and ends one source input phase");
 MK_REQUIRE(s->world.things->sensors[164].sensorType==0&&dm1topaz_word(lock+2)==0x3f80&&dm1cavern_owners(s,0x282d)==0&&s->world.things->junks[45].next==THING_NONE&&dm1topaz_word(coin)==THING_NONE&&memcmp(coinPayload,coin+2,2)==0,"native OnceOnly disables only the lock type and retires the unique real coin without changing its payload");
 int queued=0;for(int q=0;q<dm1wt_event_rows(s);q++){struct TimelineEvent_Compat e;if(dm1wt_event_at(s,q,&e))queued+=e.kind==TIMELINE_EVENT_SQUARE_STATE&&e.mapIndex==5&&e.mapX==20&&e.mapY==16&&e.aux0==DM1_EVENT_FAKEWALL&&e.aux1==0&&e.cell==0&&e.fireAtTick==t+1;}
 MK_REQUIRE(queued==1,"the actual spent coin owns one C07SET fakewall20,16 at sourceT+1");
 MK_REQUIRE(M11_GameView_AdvanceIdleTick(s)!=M11_GAME_INPUT_IGNORED&&dm1wt_poison(s)&&(s->world.dungeon->tiles[5].squareData[20*s->world.dungeon->maps[5].height+16]&4)&&dm1rr_walk(s,21,16,0),"native C07 opens the real key passage before ordinary fresh-C04-aware crossing");
 MK_REQUIRE(chain_has(s,5,21,16,0x282f)&&dm1cavern_owners(s,0x282f)==1&&s->world.things->junks[47].type==9&&dm1topaz_word(s->world.things->rawThingData[10]+47*4+2)==0x0089,"original second Iron282F has its actual subtype9 payload and one floor owner");
 MK_REQUIRE(M11_GameView_HandleInput(s,M12_MENU_INPUT_PICKUP_ITEM)!=M11_GAME_INPUT_IGNORED&&(DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)&0x3fff)==0x282f&&M11_GameView_GetObjectIconIndexForThing(s,0x282f)==176&&!chain_has(s,5,21,16,0x282f)&&dm1gem_store(s,fb)&&dm1cavern_owners(s,0x282f)==1,"ordinary source pickup/stow carries the exact second Iron176, never an installed replacement");
 for(int k=0;k<count;k++)MK_REQUIRE(dm1cavern_owners(s,retained[k])==((retained[k]&0x3fff)==0x282d?0:1),"only the proven source-consumed coin is exempt from the original owner conservation");
 MK_REQUIRE(dm1wt_poison(s)&&dm1cavern_owners(s,0x2911)==1,"both genuine Iron keys remain owned and all three heroes survive");
 dm1m4_stats(s,"actualNorthernGrave");fprintf(stderr,"Grave PASS actual Coin282D consumption and second Iron282F/key176 GT%u\n",s->world.gameTick);return 1;
}
#undef MK_REQUIRE
#endif
