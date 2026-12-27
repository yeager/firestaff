#ifndef DM1_PC34_MAP5_THREE_IRON_REAL_H
#define DM1_PC34_MAP5_THREE_IRON_REAL_H
/* Natural original-media continuation; all movement and item actions use public input. */
#define TI_REQUIRE(c,m) do {if(!(c)){fprintf(stderr,"Three Iron: %s map%d:%d,%d,d%d GT%u HP%u/%u/%u\n",m,s->world.party.mapIndex,s->world.party.mapX,s->world.party.mapY,s->world.party.direction,s->world.gameTick,s->world.party.champions[0].hp.current,s->world.party.champions[1].hp.current,s->world.party.champions[2].hp.current);dm1m4_frontier(s);return 0;}}while(0)
static int dm1_pc34_map5_three_iron_real(M11_GameViewState *s,unsigned char *fb)
{
 TI_REQUIRE(pose(s,5,21,21,0)&&dm1wt_poison(s),"resume the authentic southern grave endpoint");dm1m4_frontier(s);
 if(getenv("FIRESTAFF_TEST_DM1_NORMAL_RESOURCES")&&s->world.party.champions[2].hp.current<24)
  TI_REQUIRE(dm1cavern_drink_ready_vi(s,fb,2)&&dm1wt_poison(s),"the genuine pre-brewed Vi heals the wounded companion without idle ticks");
 unsigned short retained[3*CHAMPION_SLOT_COUNT],spent[3]={0x2911,0x282f,0x282e};int count=0;
 for(int h=0;h<3;h++)for(int k=0;k<CHAMPION_SLOT_COUNT;k++){unsigned short t=s->world.party.champions[h].inventory[k];if(t!=THING_NONE){TI_REQUIRE(dm1cavern_owners(s,t)==1,"all prior inventory lifetimes start genuinely unique");retained[count++]=t;}}
 /* Source wall cells and actual target squares are independent fields. */
 const int locks[3][8]={{202,15,14,1,16,14,75,13},{172,17,14,1,18,14,76,13},{264,22,12,0,22,11,99,12}};
 const int doorX[3]={16,18,23};
 for(int n=0;n<3;n++){
  const int *a=locks[n];TI_REQUIRE(dm1rr_walk(s,a[1],a[2],a[3]),"ordinary current-C04-aware corridor reaches the real Iron keyhole");
  const struct DungeonSensor_Compat *v=&s->world.things->sensors[a[0]];unsigned char *raw=s->world.things->rawThingData[3]+a[0]*8,expected[8];memcpy(expected,raw,8);expected[2]&=0x80;
  unsigned char *key=s->world.things->rawThingData[10]+THING_GET_INDEX(spent[n])*4,payload[2];memcpy(payload,key+2,2);
  unsigned char *door=s->world.things->rawThingData[0]+a[6]*4,props[2];memcpy(props,door+2,2);
  int dx=doorX[n],dy=a[7];unsigned char *square=&s->world.dungeon->tiles[5].squareData[dx*s->world.dungeon->maps[5].height+dy];
  TI_REQUIRE(v->sensorType==4&&v->sensorData==176&&v->onceOnly&&v->effect==0&&v->value==1&&v->targetMapX==dx&&v->targetMapY==dy&&dm1topaz_word(raw+2)==0x5804&&dm1topaz_word(raw+4)==0xc0c4&&chain_has(s,5,a[4],a[5],(unsigned short)(0x0c00|a[0]))&&(*square&7)==4&&!s->world.things->doors[a[6]].button,"actual C004Once Iron176/Value1 owns the genuine buttonless closed target door");
  TI_REQUIRE(dm1gem_retrieve(s,fb,spent[n])&&M11_GameView_GetObjectIconIndexForThing(s,spent[n])==176&&dm1cavern_owners(s,spent[n])==1&&dm1topaz_word(key+2)==0x0089,"only the actual individually owned original Iron key enters the real cursor");
  M11_GameView_Draw(s,fb,320,200);int x,y,w,h;uint32_t t=s->world.gameTick;
  TI_REQUIRE(M11_GameView_GetD1CWallOrnamentZone(s,&x,&y,&w,&h)&&dm1heal_click(s,fb,x+w/2,33+y+h/2)&&s->world.gameTick==t+1&&DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)==THING_NONE,"actual rendered lock click spends the real Iron and ends one source input phase");
  TI_REQUIRE(s->world.things->sensors[a[0]].sensorType==0&&memcmp(expected,raw,8)==0&&dm1cavern_owners(s,spent[n])==0&&s->world.things->junks[THING_GET_INDEX(spent[n])].next==THING_NONE&&dm1topaz_word(key)==THING_NONE&&memcmp(payload,key+2,2)==0,"Once disables only native source type and exact raw/typed key retirement removes that unique lifetime");
  int queued=0;for(int q=0;q<dm1wt_event_rows(s);q++){struct TimelineEvent_Compat e;if(dm1wt_event_at(s,q,&e))queued+=e.kind==TIMELINE_EVENT_SQUARE_STATE&&e.mapIndex==5&&e.mapX==dx&&e.mapY==dy&&e.aux0==DM1_EVENT_DOOR&&e.aux1==0&&e.cell==0&&e.fireAtTick==t+1;}
  TI_REQUIRE(queued==1,"the actual spent Iron owns exactly one C10SET at source commandT+1 and canonical nonwall cell0");
  for(int phase=0;phase<64&&(*square&7);phase++)TI_REQUIRE(M11_GameView_AdvanceIdleTick(s)!=M11_GAME_INPUT_IGNORED&&dm1wt_poison(s),"real C10/C01 and all NPC/projectile phases must actually open the owned door");
  TI_REQUIRE((*square&7)==0&&memcmp(props,door+2,2)==0&&dm1topaz_word(door)==s->world.things->doors[a[6]].next,"actual native door fully opens with unchanged properties and congruent structural raw/typed Next");
  fprintf(stderr,"Three Iron actual key%04x lock%d commandT%u C10due%u Door%d openPost%u\n",spent[n],a[0],t,t+1,a[6],s->world.gameTick);
  if(n==0)TI_REQUIRE(dm1rr_walk(s,17,13,1),"ordinary input really crosses opened Door75");
  if(n==1)TI_REQUIRE(dm1rr_walk(s,20,13,0),"ordinary input really crosses opened Door76");
 }
 TI_REQUIRE(dm1rr_walk(s,25,12,0),"ordinary source corridor crosses actually opened Door99 beyond the third Iron lock");
 for(int k=0;k<count;k++){int consumed=0;for(int n=0;n<3;n++)consumed|=(retained[k]&0x3fff)==spent[n];TI_REQUIRE(dm1cavern_owners(s,retained[k])==(consumed?0:1),"only the three individually proven native Iron consumptions are exempt from old owner conservation");}
 dm1m4_stats(s,"actualThreeIron");dm1m4_frontier(s);fprintf(stderr,"Three Iron PASS genuine locks202/172/264 and passage map5:25,12N GT%u\n",s->world.gameTick);return 1;
}
#undef TI_REQUIRE

#endif
