/* Natural southern grave after the northern Iron checkpoint.
 * Actual Thing cells select wall170 from19,20W and wall169 from20,23N;
 * their separate actuator cells0/1 toggle AND166 to match reference0.
 * F0248/F0272 owns its C07SET20,21 output before real Iron282E pickup.
 * Eye43 remains a genuinely moving live group; no Eye kill is claimed. */
#ifndef DM1_PC34_MAP5_SOUTH_GRAVE_ROUTE_REAL_H
#define DM1_PC34_MAP5_SOUTH_GRAVE_ROUTE_REAL_H
#define SG_REQUIRE(c,m) do {if(!(c)){fprintf(stderr,"South grave: %s map%d:%d,%d,d%d GT%u HP%u/%u/%u\n",m,s->world.party.mapIndex,s->world.party.mapX,s->world.party.mapY,s->world.party.direction,s->world.gameTick,s->world.party.champions[0].hp.current,s->world.party.champions[1].hp.current,s->world.party.champions[2].hp.current);dm1m4_frontier(s);return 0;}}while(0)
#include "dm1_pc34_map5_south_grave_return_real.h"
#include "dm1_pc34_map5_south_grave_recovery_real.h"
static int dm1sg_button_approach(M11_GameViewState *s,int gx,int gy,int gd)
{
 static const int ring[8][2]={{17,21},{18,21},{19,21},{19,22},{19,23},{18,23},{17,23},{17,22}};int direction=1;
 for(int decision=0;decision<64&&!pose(s,5,gx,gy,gd);decision++){
  SG_REQUIRE(dm1cavern_wait_step_gate(s)&&dm1wt_poison(s),"real ring movement gates precede every fresh live-Eye replan");
  if(dm1rr_one(s,gx,gy,gd,0)){SG_REQUIRE(dm1rr_one(s,gx,gy,gd,1),"actual now-free required button approach advances one real edge");continue;}
  int at=-1;for(int k=0;k<8;k++)if(s->world.party.mapX==ring[k][0]&&s->world.party.mapY==ring[k][1])at=k;
  SG_REQUIRE(at>=0,"a genuine occupied button target may only be lured inside the actually reached room");int next=(at+direction+8)%8;
  if(dm1m4_group(s,5,ring[next][0],ring[next][1])>=0){direction=-direction;next=(at+direction+8)%8;}
  SG_REQUIRE(dm1m4_group(s,5,ring[next][0],ring[next][1])<0&&dm1rr_one(s,ring[next][0],ring[next][1],gd,1),"only a current empty source corridor creates a finite genuine lure; no Eye pose is installed");
 }
 return pose(s,5,gx,gy,gd);
}

static int dm1_pc34_map5_south_grave_route_real(M11_GameViewState *s,unsigned char *fb)
{
 SG_REQUIRE(pose(s,5,21,16,0)&&dm1wt_poison(s),"resume the real northern grave checkpoint");dm1m4_frontier(s);dm1m4_stats(s,"preSouthernReturn");
 unsigned short retained[3*CHAMPION_SLOT_COUNT];int count=0;
 for(int h=0;h<3;h++)for(int k=0;k<CHAMPION_SLOT_COUNT;k++){unsigned short t=s->world.party.champions[h].inventory[k];if(t!=THING_NONE){SG_REQUIRE(dm1cavern_owners(s,t)==1,"all prior carried lifetimes start unique");retained[count++]=t;if(THING_GET_TYPE(t)==THING_TYPE_JUNK){int amount=dm1_inventory_food_amount_from_icon_pc34(M11_GameView_GetObjectIconIndexForThing(s,t));if(amount>0)fprintf(stderr,"South actual carried food Thing%04x recipientOwner%d slot%d nutrition%d\n",t,h,k,amount);}}}
 SG_REQUIRE(dm1sg_return(s,fb),"actual living-group-aware return and genuine closed north barrier precede southern entry");dm1m4_frontier(s);
 SG_REQUIRE(dm1sg_recover(s,fb),"actual finite paid Vi recovery preserves native inventory and hero owners");
 dm1m4_stats(s,"preSouthernDoor");
 SG_REQUIRE(dm1rr_walk(s,15,22,1),"ordinary free corridor reaches the separate southern button door");
 unsigned char *door=&s->world.dungeon->tiles[5].squareData[16*s->world.dungeon->maps[5].height+22];
 SG_REQUIRE(chain_has(s,5,16,22,0x0048)&&s->world.things->doors[72].button&&dm1topaz_word(s->world.things->rawThingData[0]+72*4+2)==0x0061&&(*door&7)==4&&dm1heal_click(s,fb,167,81),"only the original Door72 source button starts the real south animation");
 for(int q=0;q<64&&(*door&7);q++)SG_REQUIRE(M11_GameView_AdvanceIdleTick(s)!=M11_GAME_INPUT_IGNORED&&dm1wt_poison(s),"native Eye/projectile/door consequences stay live while the actual barrier opens");
 SG_REQUIRE((*door&7)==0,"the actual native Door72 animation really opens the south room");dm1m4_frontier(s);
 const int buttons[2][4]={{170,19,20,3},{169,20,23,0}};int order[2]={0,1},mask=3;
 if(!dm1rr_one(s,19,20,3,0)&&dm1rr_one(s,20,23,0,0)){order[0]=1;order[1]=0;}
 fprintf(stderr,"South actual accessible-button order%d,%d ANDinitial3 GT%u\n",buttons[order[0]][0],buttons[order[1]][0],s->world.gameTick);
 for(int n=0;n<2;n++){
  const int *b=buttons[order[n]];int bit=b[0]==170?0:1;SG_REQUIRE(dm1sg_button_approach(s,b[1],b[2],b[3])&&s->world.things->sensors[b[0]].sensorType==1&&s->world.things->sensors[b[0]].targetMapX==21&&s->world.things->sensors[b[0]].targetMapY==24&&s->world.things->sensors[b[0]].targetCell==bit,"actual source button selects only the two required AND bits");
  int wx=b[0]==170?18:20,wy=b[0]==170?20:22,wallCell=(s->world.party.direction+2)&3;
  int actualCellOwner=0;unsigned short wallThing=F0511_DUNGEON_GetSquareFirstThing_Compat(s->world.dungeon,s->world.things,5,wx,wy);
  for(int guard=0;guard<32&&wallThing!=THING_NONE&&wallThing!=THING_ENDOFLIST;guard++,wallThing=F0512_DUNGEON_GetThingNext_Compat(s->world.things,wallThing))actualCellOwner|=wallThing==(unsigned short)((wallCell<<14)|(THING_TYPE_SENSOR<<10)|b[0]);
  SG_REQUIRE(actualCellOwner&&wallCell==(b[0]==170?1:2)&&dm1g3_sensor(s,b[0],0xfffe,0x0001,0xd0d0,b[0]==170?0xc540:0xc550),"the actual required wall Thing cell faces this precise source stand square; target cell is a separate field");
  M11_GameView_Draw(s,fb,320,200);int x,y,w,h;uint32_t t=s->world.gameTick;
  SG_REQUIRE(M11_GameView_GetD1CWallOrnamentZone(s,&x,&y,&w,&h)&&dm1heal_click(s,fb,x+w/2,33+y+h/2)&&s->world.gameTick==t+1,"actual wall GUI queues the real switch action");
  int queued=0;for(int q=0;q<s->world.timeline.count;q++){const struct TimelineEvent_Compat *e=&s->world.timeline.events[q];queued+=e->kind==TIMELINE_EVENT_SQUARE_STATE&&e->mapIndex==5&&e->mapX==21&&e->mapY==24&&e->aux0==6&&e->aux1==2&&e->cell==bit&&e->fireAtTick==t+1;}
  mask^=1<<bit;
  SG_REQUIRE(queued==1&&M11_GameView_AdvanceIdleTick(s)!=M11_GAME_INPUT_IGNORED&&dm1wt_poison(s)&&s->world.things->sensors[166].sensorData==mask&&dm1topaz_word(s->world.things->rawThingData[3]+166*8+2)==((mask<<7)|5),"actual required C06TOGGLE changes precisely its own AND166 bit in both raw and typed state");
  if(n){int out=0;for(int q=0;q<s->world.timeline.count;q++){const struct TimelineEvent_Compat *e=&s->world.timeline.events[q];out+=e->kind==TIMELINE_EVENT_SQUARE_STATE&&e->mapIndex==5&&e->mapX==20&&e->mapY==21&&e->aux0==7&&e->aux1==0&&e->cell==0&&e->fireAtTick==t+2;}SG_REQUIRE(out==1,"the actual matching AND owns its own outgoing C07SET at dispatchT+Value");}
 }
 SG_REQUIRE(M11_GameView_AdvanceIdleTick(s)!=M11_GAME_INPUT_IGNORED&&dm1wt_poison(s)&&(s->world.dungeon->tiles[5].squareData[20*s->world.dungeon->maps[5].height+21]&4)&&dm1rr_walk(s,21,21,0),"real matching AND output opens the key passage before ordinary crossing");
 SG_REQUIRE(chain_has(s,5,21,21,0x282e)&&dm1cavern_owners(s,0x282e)==1&&s->world.things->junks[46].type==9&&dm1topaz_word(s->world.things->rawThingData[10]+46*4+2)==0x0089,"the third original Iron key has one authentic floor owner before actual pickup");
 int key=0;for(int pick=0;pick<2&&!key;pick++){
  SG_REQUIRE(M11_GameView_HandleInput(s,M12_MENU_INPUT_PICKUP_ITEM)!=M11_GAME_INPUT_IGNORED,"actual floor pickup selects the genuine key/armour stack");unsigned short t=DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(s);
  SG_REQUIRE(dm1cavern_owners(s,t)==1,"every actually selected item has one cursor owner");
  if((t&0x3fff)==0x282e){SG_REQUIRE(s->world.things->junks[46].type==9&&dm1topaz_word(s->world.things->rawThingData[10]+46*4+2)==0x0089&&M11_GameView_GetObjectIconIndexForThing(s,t)==176,"actual third Iron282E has the original raw payload and icon176");key=1;}else SG_REQUIRE((t&0x3fff)==0x1854,"only the original armour1854 shares this real key pile");
  SG_REQUIRE(dm1gem_store(s,fb),"ordinary inventory UI stows the exact selected native item");
 }
 SG_REQUIRE(key&&dm1cavern_owners(s,0x282e)==1&&dm1cavern_owners(s,0x282f)==1&&dm1cavern_owners(s,0x2911)==1,"all three distinct genuine Iron lifetimes are carried without aliasing or duplication");
 for(int k=0;k<count;k++)SG_REQUIRE(dm1cavern_owners(s,retained[k])==1,"all actually carried lifetimes remain unique; the earlier source-consumed coin was already absent at entry");
 dm1m4_stats(s,"actualSouthernGrave");dm1m4_frontier(s);fprintf(stderr,"South grave PASS actual AND166 and third Iron282E GT%u\n",s->world.gameTick);return 1;
}

#undef SG_REQUIRE

#endif
