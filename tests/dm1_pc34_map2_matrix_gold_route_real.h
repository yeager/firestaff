/* Natural PC34 Matrix. MOVESENS.C F0275:1400 processes both C001 owners;
 * F0272:1191 disables OnceOnly before F0270/F0271:1090-1150 rotates the
 * same-cell list. DEFS.H MEDIA016 Local.Multiple is word6 >>4, not C10 XP.
 * TIMELINE.C F0242:820-870 applies delayed SET to the genuine fake wall. */
#ifndef DM1_PC34_MAP2_MATRIX_GOLD_ROUTE_REAL_H
#define DM1_PC34_MAP2_MATRIX_GOLD_ROUTE_REAL_H
#define MATRIX_REQUIRE(c,m) do {if(!(c)){fprintf(stderr,"Matrix route: %s at %d:(%d,%d,d%d) tick%u HP%u/%u/%u\n",m,s->world.party.mapIndex,s->world.party.mapX,s->world.party.mapY,s->world.party.direction,s->world.gameTick,s->world.party.champions[0].hp.current,s->world.party.champions[1].hp.current,s->world.party.champions[2].hp.current);return 0;}}while(0)
static int dm1matrix_events(const M11_GameViewState *s,int x,int y,int effect,uint32_t when)
{
 int n=0;
 int native=F0729_TIMELINE_IsNativePC34_Compat(&s->world.timeline);
 int rows=native?F0720c_TIMELINE_GetCapacity_Compat(&s->world.timeline):s->world.timeline.count;
 for(int i=0;i<rows;i++) {
  struct TimelineEvent_Compat payload;struct DM1_Event_V1 source;
  if(native) {if(!F0731_TIMELINE_NativeSlotLookup_Compat(&s->world.timeline,i,&source,&payload))continue;}
  else payload=s->world.timeline.events[i];
  const struct TimelineEvent_Compat *e=&payload;
  n+=e->kind==TIMELINE_EVENT_SQUARE_STATE&&e->mapIndex==2&&e->mapX==x&&e->mapY==y&&e->aux1==effect&&e->fireAtTick==when;
 }
 return n;
}
static int dm1matrix_path(M11_GameViewState *s,const int route[][3],int count)
{
 for(int i=0;i<count;i++)MATRIX_REQUIRE(dm1central_walk(s,route[i][0],route[i][1],route[i][2])&&dm1iron_party_alive(s),"ordinary live-occupancy-aware route avoids actual active teleporters");
 return 1;
}
static int dm1_pc34_map2_matrix_gold_route_real(M11_GameViewState *s,unsigned char *fb)
{
 static const unsigned short retained[]={0x2401,0x28d2,0x28d1,0x1c05,0x1c04,0x2819,0x2818};
 unsigned short katana=s->world.party.champions[1].inventory[CHAMPION_SLOT_ACTION_HAND],flask=THING_NONE;
 for(int slot=0;slot<CHAMPION_SLOT_COUNT;slot++) {
  unsigned short t=s->world.party.champions[2].inventory[slot];
  if(t!=THING_NONE&&THING_GET_TYPE(t)==THING_TYPE_POTION&&s->world.things->potions[THING_GET_INDEX(t)].type==20){flask=t;break;}
 }
 MATRIX_REQUIRE(pose(s,2,14,17,0)&&flask!=THING_NONE&&DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)==THING_NONE,"resume actual central chest endpoint with original empty flask and cursor");
 for(unsigned i=0;i<sizeof(retained)/sizeof(retained[0]);i++)MATRIX_REQUIRE(dm1central_owners(s,retained[i])==1,"retain original central chest and all its actual contents");
 MATRIX_REQUIRE(dm1central_walk(s,13,12,0)&&chain_has(s,2,13,11,23)&&(dm1central_square(s,13,11)&7)==4&&s->world.things->doors[23].button&&dm1topaz_word(s->world.things->rawThingData[THING_TYPE_DOOR]+23*4+2)==0x60,"reach original closed Matrix button door");
 unsigned char doorRaw[4];memcpy(doorRaw,s->world.things->rawThingData[THING_TYPE_DOOR]+23*4,4);
 /* A real button needs a timeline slot. Do not mask reaction-event
  * duplication by increasing queue capacity or discarding live events. */
 MATRIX_REQUIRE(s->world.timeline.count<TIMELINE_QUEUE_CAPACITY,
  "actual native timeline retains room for the original door event");
 MATRIX_REQUIRE(dm1heal_click(s,fb,167,81),"click the actual Matrix door button");
 idle(s,16);
 MATRIX_REQUIRE((dm1central_square(s,13,11)&7)==0&&memcmp(doorRaw,s->world.things->rawThingData[THING_TYPE_DOOR]+23*4,4)==0,"actual door animation opens without editing its original record");
 static const int outward[][3]={{13,10,3},{9,10,0},{9,4,3},{7,4,0},{7,2,3},{1,2,2},{1,6,3},{0,6,0}};
 MATRIX_REQUIRE(dm1matrix_path(s,outward,(int)(sizeof(outward)/sizeof(outward[0]))),"walk genuine Matrix corridors to the south wall face");
 struct DungeonSensor_Compat local=s->world.things->sensors[600],remote=s->world.things->sensors[79];
 unsigned char *lr=s->world.things->rawThingData[THING_TYPE_SENSOR]+600*8,*rr=s->world.things->rawThingData[THING_TYPE_SENSOR]+79*8;
 unsigned char expectedLocal[8],expectedRemote[8];memcpy(expectedLocal,lr,8);memcpy(expectedRemote,rr,8);
 MATRIX_REQUIRE(local.sensorType==1&&local.sensorData==0&&local.onceOnly&&local.localEffect&&local.localMultiple==1&&dm1topaz_word(lr+6)==0x10&&
  remote.sensorType==1&&!remote.onceOnly&&!remote.localEffect&&remote.effect==0&&remote.value==1&&remote.targetMapX==0&&remote.targetMapY==9&&
  F0511_DUNGEON_GetSquareFirstThing_Compat(s->world.dungeon,s->world.things,2,0,5)==0x8e58&&local.next==0x8c4f&&remote.next==THING_ENDOFLIST&&
  dm1central_square(s,0,9)==0xc0,"exact original C001 local OnceOnly/CLEAR rotation then delayed remote SET owners on packed south cell2");
 expectedLocal[0]=0xfe;expectedLocal[1]=0xff;expectedLocal[2]&=0x80;
 expectedRemote[0]=0x58;expectedRemote[1]=0x8e;
 unsigned long xp[3][CHAMPION_SKILL_COUNT];
 for(int hero=0;hero<3;hero++)memcpy(xp[hero],s->world.party.champions[hero].skillExperience,sizeof(xp[hero]));
 M11_GameView_Draw(s,fb,320,200);int x,y,w,h;
 MATRIX_REQUIRE(M11_GameView_GetD1CWallOrnamentZone(s,&x,&y,&w,&h),"actual original south wall ornament hitbox");
 uint32_t tick=s->world.gameTick;
 MATRIX_REQUIRE(dm1matrix_events(s,0,9,0,tick+1)==0&&dm1heal_click(s,fb,x+w/2,33+y+h/2)&&dm1matrix_events(s,0,9,0,tick+1)==1,"one real click queues exactly one delayed remote fakewall SET");
 fprintf(stderr,"actual Matrix switch head%04x localtype%u multiple%u localnext%04x remotenext%04x tick%u\n",F0511_DUNGEON_GetSquareFirstThing_Compat(s->world.dungeon,s->world.things,2,0,5),s->world.things->sensors[600].sensorType,s->world.things->sensors[600].localMultiple,s->world.things->sensors[600].next,s->world.things->sensors[79].next,s->world.gameTick);
 MATRIX_REQUIRE(F0511_DUNGEON_GetSquareFirstThing_Compat(s->world.dungeon,s->world.things,2,0,5)==0x8c4f&&s->world.things->sensors[600].sensorType==0&&s->world.things->sensors[600].next==THING_ENDOFLIST&&s->world.things->sensors[79].next==0x8e58&&memcmp(lr,expectedLocal,8)==0&&memcmp(rr,expectedRemote,8)==0,"source OnceOnly disables600 and source localMultiple1 rotates its raw/typed owner behind79");
 for(int hero=0;hero<3;hero++)MATRIX_REQUIRE(memcmp(xp[hero],s->world.party.champions[hero].skillExperience,sizeof(xp[hero]))==0,"Multiple1 rotates owners and grants no C10 Steal experience");
 idle(s,2);
 MATRIX_REQUIRE(dm1central_square(s,0,9)==0xc4,"actual delayed SET opens the original fakewall");
 static const int keyPath[][3]={{1,6,2},{1,9,3},{0,9,2}};
 MATRIX_REQUIRE(dm1matrix_path(s,keyPath,3),"ordinary crossing reaches the original key pile through opened fakewall");
 static const unsigned short pile[]={0x280d,0x9872,0x9871,0xd446};
 for(int i=0;i<4;i++)MATRIX_REQUIRE(chain_has(s,2,0,10,pile[i])&&dm1central_owners(s,pile[i])==1&&F0512_DUNGEON_GetThingNext_Compat(s->world.things,pile[i])==(i==3?THING_ENDOFLIST:pile[i+1]),"original Gold and three equipment objects retain exact initial floor chain");
 MATRIX_REQUIRE(dm1_v1_dungeon_get_object_type_pc34(s->world.things,0x280d)==184&&s->world.things->junks[13].type==17,"real Gold Key280d is Junk17 canonical184");
 for(int attempt=0;attempt<4;attempt++) {
  M11_Dm1FloorItemHostPresentationReceipt r;M11_GameView_Draw(s,fb,320,200);M11_GameView_GetDm1FloorItemHostPresentationReceipt(&r);
  MATRIX_REQUIRE(r.valid&&r.floorItemLane&&dm1heal_click(s,fb,r.destinationX+r.destinationW/2,r.destinationY+r.destinationH/2),"pick the actual rendered floor owner");
  unsigned short t=DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s);int known=0;
  for(int i=0;i<4;i++)known|=(t&0x3fff)==(pile[i]&0x3fff);
  MATRIX_REQUIRE(known&&!chain_has(s,2,0,10,t)&&dm1central_owners(s,t)==1,"genuine floor pickup keeps one physical owner");
  if((t&0x3fff)==0x280d)break;
  MATRIX_REQUIRE(dm1gold_store_hand(s,fb),"preserve other real pile equipment through ordinary inventory UI");
 }
 MATRIX_REQUIRE((DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)&0x3fff)==0x280d,"actual pointer obtains original Gold Key");
 static const int back[][3]={{1,9,0},{1,2,1},{7,2,2},{7,4,1},{9,4,2},{9,10,1},{13,10,2},{13,12,1},{14,17,0}};
 MATRIX_REQUIRE(dm1matrix_path(s,back,(int)(sizeof(back)/sizeof(back[0]))),"reverse real Matrix route to central room with the genuine key");
 for(int i=0;i<4;i++)MATRIX_REQUIRE(dm1central_owners(s,pile[i])==1,"all original key-pile objects retain single ownership after return");
 for(unsigned i=0;i<sizeof(retained)/sizeof(retained[0]);i++)MATRIX_REQUIRE(dm1central_owners(s,retained[i])==1,"original central chest contents survive the genuine Matrix branch");
 MATRIX_REQUIRE(dm1iron_party_alive(s)&&s->world.party.champions[1].inventory[CHAMPION_SLOT_ACTION_HAND]==katana&&dm1central_owners(s,katana)==1&&dm1central_owners(s,flask)==1,"living party retains real Katana and original flask");
 /* Carry the genuinely picked key to the first original exit lock.
  * MOVESENS.C F0275:1413/1527 and F0272:1191 retain consumption/OnceOnly. */
 unsigned char otherLocks[2][8],otherDoors[2][4];
 for(int i=0;i<2;i++) {
  memcpy(otherLocks[i],s->world.things->rawThingData[THING_TYPE_SENSOR]+(12+i)*8,8);
  memcpy(otherDoors[i],s->world.things->rawThingData[THING_TYPE_DOOR]+(30+i)*4,4);
 }
 static const int exitPath[][3]={{14,20,1},{15,20,2},{15,30,1},{21,30,0}};
 MATRIX_REQUIRE(dm1matrix_path(s,exitPath,4),"carry the actual original Gold through the real central corridor to first exit lock");
 unsigned char *keyRaw=s->world.things->rawThingData[THING_TYPE_JUNK]+13*4;
 unsigned char *lockRaw=s->world.things->rawThingData[THING_TYPE_SENSOR]+11*8;
 unsigned char lockExpected[8],keyPayload[2];memcpy(lockExpected,lockRaw,8);memcpy(keyPayload,keyRaw+2,2);
 lockExpected[2]&=0x80;
 const struct DungeonSensor_Compat lock=s->world.things->sensors[11];
 MATRIX_REQUIRE((DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)&0x3fff)==0x280d&&
  dm1central_owners(s,0x280d)==1&&dm1topaz_word(keyRaw)==THING_ENDOFLIST&&
  lock.sensorType==4&&lock.sensorData==184&&lock.onceOnly&&!lock.localEffect&&!lock.revertEffect&&
  lock.effect==0&&lock.value==1&&lock.targetMapX==22&&lock.targetMapY==30&&
  chain_has(s,2,21,29,0x8c0b)&&(dm1central_square(s,22,30)&7)==4,
  "original canonical184 held key and OnceOnly C004 eleven own the actual closed first exit door");
 M11_GameView_Draw(s,fb,320,200);
 MATRIX_REQUIRE(M11_GameView_GetD1CWallOrnamentZone(s,&x,&y,&w,&h),"first Gold lock exposes its actual south-face source hitbox");
 tick=s->world.gameTick;
 MATRIX_REQUIRE(dm1matrix_events(s,22,30,0,tick+1)==0&&dm1heal_click(s,fb,x+w/2,33+y+h/2)&&
  dm1matrix_events(s,22,30,0,tick+1)==1&&DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)==THING_NONE&&
  dm1central_owners(s,0x280d)==0&&dm1topaz_word(keyRaw)==THING_NONE&&s->world.things->junks[13].next==THING_NONE&&
  memcmp(keyRaw+2,keyPayload,2)==0&&s->world.things->sensors[11].sensorType==0&&memcmp(lockRaw,lockExpected,8)==0,
  "ordinary original Gold use consumes exactly its real raw/typed key, disables OnceOnly eleven and queues exact delay1 SET");
 idle(s,16);
 MATRIX_REQUIRE((dm1central_square(s,22,30)&7)==0&&input(s,M12_MENU_INPUT_TURN_RIGHT)&&
  input(s,M12_MENU_INPUT_UP)&&pose(s,2,22,30,1)&&dm1iron_party_alive(s),
  "real delayed SET and door animation admit the living party across original first Gold door29");
 for(int i=0;i<2;i++)MATRIX_REQUIRE((dm1central_square(s,24+i*2,30)&7)==4&&
  memcmp(otherLocks[i],s->world.things->rawThingData[THING_TYPE_SENSOR]+(12+i)*8,8)==0&&
  memcmp(otherDoors[i],s->world.things->rawThingData[THING_TYPE_DOOR]+(30+i)*4,4)==0&&s->world.things->sensors[12+i].sensorType==4,
  "the two later original Gold locks and closed doors remain untouched controls");
 for(unsigned i=0;i<sizeof(retained)/sizeof(retained[0]);i++)MATRIX_REQUIRE(dm1central_owners(s,retained[i])==1,"original chest and food/coin/scroll owners survive first Gold passage");
 for(int i=1;i<4;i++)MATRIX_REQUIRE(dm1central_owners(s,pile[i])==1,"all three original Matrix equipment-pile owners survive key consumption");
 MATRIX_REQUIRE(dm1central_owners(s,katana)==1&&s->world.party.champions[1].inventory[CHAMPION_SLOT_ACTION_HAND]==katana&&
  dm1central_owners(s,flask)==1&&s->world.things->potions[THING_GET_INDEX(flask)].type==20,
  "first Gold passage retains the genuine Katana and original empty flask");
 fprintf(stderr,"actual Matrix first Gold endpoint map2=22,30,E tick%u HP%u/%u/%u\n",s->world.gameTick,s->world.party.champions[0].hp.current,s->world.party.champions[1].hp.current,s->world.party.champions[2].hp.current);
 return 1;
}
#undef MATRIX_REQUIRE
#endif
