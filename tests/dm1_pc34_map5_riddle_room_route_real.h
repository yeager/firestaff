/* Actual PC34 Riddle Room placements and retrieval, with all prior owners.
 * MOVESENS.C F0276:1763-1793 matches the placed object's F0032 icon and wall
 * cell; Revert/HOLD emits CLEAR. TIMELINE.C F0248:1203-1212 decrements both
 * genuine C006 owners and M041_SET_DATA changes raw Type_Data. A counter
 * starting at zero is latched, so all four objects can be retrieved after
 * the fourth placement without resurrecting either countdown.
 * This checkpoint does not claim the next Iron key or Door68 passage. */
#ifndef DM1_PC34_MAP5_RIDDLE_ROOM_ROUTE_REAL_H
#define DM1_PC34_MAP5_RIDDLE_ROOM_ROUTE_REAL_H
#include "dm1_pc34_map5_native_navigation_real.h"
static int dm1rr_counter_output(M11_GameViewState *s,int index,uint32_t dispatchT)
{
 const unsigned char *raw=s->world.things->rawThingData[3]+index*8;
 unsigned remote=dm1topaz_word(raw+4),target=dm1topaz_word(raw+6);
 int x=(target>>6)&31,y=target>>11,value=(remote>>7)&15,effect=(remote>>3)&3;
 int tile=s->world.dungeon->tiles[5].squareData[x*s->world.dungeon->maps[5].height+y]>>5;
 int kind=tile==DUNGEON_ELEMENT_WALL?DM1_EVENT_WALL:tile==DUNGEON_ELEMENT_DOOR?DM1_EVENT_DOOR:-1;
 int cell=tile==DUNGEON_ELEMENT_WALL?(target>>4)&3:0;
 RR_REQUIRE((index==135&&remote==0x0080&&target==0xa340&&kind==DM1_EVENT_DOOR&&cell==0)||(index==616&&remote==0x0088&&target==0x9b70&&kind==DM1_EVENT_WALL&&cell==3),"the zero counter's own original target word/tile and Value define its outgoing source event");
 int found=0;for(int q=0;q<dm1wt_event_rows(s);q++){
  struct TimelineEvent_Compat payload;if(!dm1wt_event_at(s,q,&payload))continue;
  const struct TimelineEvent_Compat *e=&payload;
  found+=e->kind==TIMELINE_EVENT_SQUARE_STATE&&e->mapIndex==5&&e->mapX==x&&e->mapY==y&&e->aux0==kind&&e->aux1==effect&&e->cell==cell&&e->fireAtTick==dispatchT+value;
 }
 RR_REQUIRE(found==1,"the actual zero transition owns exactly one outgoing C06/C10 event at F0248dispatchT+Value, distinct from the incoming placement event");
 fprintf(stderr,"Riddle actual counter%d outgoingC%02d effect%d target%d,%d cell%d sourceDispatchT%u due%u\n",index,kind,effect,x,y,cell,dispatchT,dispatchT+value);return 1;
}
static int dm1_pc34_map5_riddle_room_route_real(M11_GameViewState *s,unsigned char *fb)
{
 RR_REQUIRE(pose(s,5,6,20,1)&&dm1wt_poison(s),"resume the real map5 entry with all three living heroes");dm1m4_frontier(s);
 unsigned short retained[3*CHAMPION_SLOT_COUNT];int count=0;
 for(int h=0;h<3;h++)for(int k=0;k<CHAMPION_SLOT_COUNT;k++){unsigned short t=s->world.party.champions[h].inventory[k];if(t!=THING_NONE){RR_REQUIRE(dm1cavern_owners(s,t)==1,"all genuinely carried prerequisites have unique original owners");retained[count++]=t;}}
 /* Clockwise from the northwest alcove: Mirror, Bow, Gem, Coin. */
 static const int alcoves[4][7]={{9,18,0,9,17,138,134},{12,22,2,12,23,137,49},{9,22,2,9,23,136,129},{12,18,0,12,17,139,127}};
 const unsigned short items[4]={0x2895,0x1424,0x2830,0x282d};
 unsigned char door[4];memcpy(door,s->world.things->rawThingData[0]+68*4,4);
 RR_REQUIRE(dm1g3_sensor(s,616,0xcc87,0x0206,0x0088,0x9b70)&&dm1g3_sensor(s,135,0xfffe,0x0186,0x0080,0xa340),"original four/three native countdown owners retain exact data and outgoing targets");
 for(int n=0;n<4;n++){
  const int *a=alcoves[n];RR_REQUIRE(dm1rr_walk(s,a[0],a[1],a[2]),"ordinary room floors reach the actual riddle alcove against live creatures");
  const struct DungeonSensor_Compat *v=&s->world.things->sensors[a[5]];unsigned char sensor[8];memcpy(sensor,s->world.things->rawThingData[3]+a[5]*8,8);
  RR_REQUIRE(v->sensorType==2&&v->sensorData==a[6]&&v->revertEffect&&v->effect==3&&v->value==1&&v->targetMapX==13&&v->targetMapY==23&&dm1gem_retrieve(s,fb,items[n])&&M11_GameView_GetObjectIconIndexForThing(s,items[n])==a[6],"actual wallC002/RevertHOLD requires the exact real carried F0032 icon");
  M11_GameView_Draw(s,fb,320,200);int x,y,w,h;uint32_t t=s->world.gameTick;
  RR_REQUIRE(M11_GameView_GetD1CWallOrnamentZone(s,&x,&y,&w,&h)&&dm1heal_click(s,fb,x+w/2,33+y+h/2),"real rendered alcove accepts the actual cursor object through F0374");
  RR_REQUIRE(s->world.gameTick==t+1&&DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)==THING_NONE&&chain_has(s,5,a[3],a[4],items[n])&&dm1cavern_owners(s,items[n])==1,"exact object transfers to the real alcove with one owner and one command phase");
  int events=0;for(int q=0;q<dm1wt_event_rows(s);q++){struct TimelineEvent_Compat e;if(dm1wt_event_at(s,q,&e))events+=e.kind==TIMELINE_EVENT_SQUARE_STATE&&e.mapIndex==5&&e.mapX==13&&e.mapY==23&&e.aux0==6&&e.aux1==1&&e.cell==((dm1topaz_word(sensor+6)>>4)&3)&&e.fireAtTick==t+1;}
  RR_REQUIRE(events==1,"the real object placement queues one native wall C06CLEAR at commandT+1 and the original target cell");
  uint32_t dispatchT=s->world.gameTick;
  RR_REQUIRE(M11_GameView_AdvanceIdleTick(s)!=M11_GAME_INPUT_IGNORED&&dm1wt_poison(s)&&s->world.things->sensors[616].sensorData==3-n&&s->world.things->sensors[135].sensorData==(n<3?2-n:0),"actual F0248 consumes each matching placement, preserving countdown zero latch");
  if(n==2)RR_REQUIRE(dm1rr_counter_output(s,135,dispatchT),"third genuine placement triggers countdown135 own Door68SET output");
  if(n==3)RR_REQUIRE(dm1rr_counter_output(s,616,dispatchT),"fourth genuine placement triggers countdown616 own wallCLEAR output");
  fprintf(stderr,"Riddle actual countdown616 typed%d rawTypeData%04x countdown135 typed%d rawTypeData%04x GT%u\n",s->world.things->sensors[616].sensorData,dm1topaz_word(s->world.things->rawThingData[3]+616*8+2),s->world.things->sensors[135].sensorData,dm1topaz_word(s->world.things->rawThingData[3]+135*8+2),s->world.gameTick);
  RR_REQUIRE(dm1topaz_word(s->world.things->rawThingData[3]+616*8+2)==((3-n)<<7|6)&&dm1topaz_word(s->world.things->rawThingData[3]+135*8+2)==((n<3?2-n:0)<<7|6),"native countdown changes agree in raw and typed C03");
  fprintf(stderr,"Riddle actual placement icon%d Thing%04x commandT%u counter616=%d counter135=%d\n",a[6],items[n],t,s->world.things->sensors[616].sensorData,s->world.things->sensors[135].sensorData);
 }
 for(int n=0;n<4;n++){
  const int *a=alcoves[n];RR_REQUIRE(dm1rr_walk(s,a[0],a[1],a[2]),"actual riddle items remain reachable after all four genuine placements");
  M11_Dm1FloorItemHostPresentationReceipt receipt;M11_GameView_Draw(s,fb,320,200);M11_GameView_GetDm1AlcoveItemHostPresentationReceipt(&receipt);
  RR_REQUIRE(receipt.valid&&receipt.destinationPixelsChanged&&dm1heal_click(s,fb,receipt.destinationX+receipt.destinationW/2,receipt.destinationY+receipt.destinationH/2)&&(DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s)&0x3fff)==items[n]&&!chain_has(s,5,a[3],a[4],items[n])&&dm1gem_store(s,fb)&&dm1cavern_owners(s,items[n])==1,"actual rendered alcove pickup returns the exact prerequisite to one real backpack owner");
 }
 for(int k=0;k<count;k++)RR_REQUIRE(dm1cavern_owners(s,retained[k])==1,"the solved riddle preserves all actual prior carried owners");
 RR_REQUIRE(s->world.things->sensors[616].sensorData==0&&s->world.things->sensors[135].sensorData==0&&dm1topaz_word(s->world.things->rawThingData[3]+616*8+2)==0x0006&&dm1topaz_word(s->world.things->rawThingData[3]+135*8+2)==0x0006&&memcmp(door,s->world.things->rawThingData[0]+68*4,4)==0,"retrieval never increments latched zero countdowns or rewrites original door properties");
 dm1m4_stats(s,"actualRiddleSolved");fprintf(stderr,"Riddle PASS actual four alcoves and native countdown latch GT%u; next key not yet claimed\n",s->world.gameTick);return 1;
}
#undef RR_REQUIRE
#endif
