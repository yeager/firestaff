/* Synthetic native owners; actual public CMD_ATTACK -> F0231/F0190 ->
 * F0189/F0267 removal, not a direct sensor-evaluator substitute.
 * MOVESENS.C:1624-1641/1665-1667 retains C001 weight from any other
 * object/group/party. Gem96's HOLD+Revert maps empty removal to SET. */
#include "memory_tick_orchestrator_pc34_compat.h"
#include "dm1_v1_action_xp_graphic560_pc34_compat.h"
#include "dm1_v1_creature_ai_behavior_pc34_compat.h"
#include "dm1_v1_skill_experience_pc34_compat.h"
#include "dm1_v1_sensor_trigger_pc34_compat.h"
#include <stdio.h>
#include <string.h>
#define CHECK(c,label) do {if(!(c)){fprintf(stderr,"FAIL F0190 floor-weight retained=%d: %s\n",weight,label);return 0;}}while(0)
static struct GameWorld_Compat w;
static struct DungeonDatState_Compat d;
static struct DungeonThings_Compat t;
static struct DungeonMapDesc_Compat map;
static struct DungeonMapTiles_Compat tiles;
static struct DungeonGroup_Compat g;
static struct DungeonSensor_Compat pad;
static struct DungeonWeapon_Compat weapons[2];
static unsigned char sq[9],rawG[16],rawS[8],rawW[8];
static unsigned short heads[3],cols[3];
static void word(unsigned char* p,unsigned v){p[0]=(unsigned char)v;p[1]=(unsigned char)(v>>8);}
static unsigned rd(const unsigned char* p){return p[0]|((unsigned)p[1]<<8);}
static void setup(int weight) {
 memset(&w,0,sizeof(w));memset(&d,0,sizeof(d));memset(&t,0,sizeof(t));
 memset(&map,0,sizeof(map));memset(&g,0,sizeof(g));memset(&pad,0,sizeof(pad));
 memset(weapons,0,sizeof(weapons));memset(rawG,0,sizeof(rawG));memset(rawS,0,sizeof(rawS));memset(rawW,0,sizeof(rawW));
 memset(sq,0x20,sizeof(sq));sq[7]=0x30;sq[6]=0x40; /* group/pad2,1; closed pit2,0 */
 heads[0]=THING_TYPE_SENSOR<<10;heads[1]=heads[2]=THING_NONE;cols[0]=cols[1]=cols[2]=0;
 pad.next=THING_TYPE_GROUP<<10;pad.sensorType=DM1_SENSOR_FLOOR_THERON_PARTY_CREATURE_OBJECT;
 pad.effect=DM1_EFFECT_HOLD;pad.revertEffect=1;pad.value=1;pad.targetMapX=2;pad.targetMapY=0;
 word(rawS,pad.next);word(rawS+2,1);word(rawS+4,(3<<3)|(1<<5)|(1<<7));word(rawS+6,2<<6);
 g.next=weight?((THING_TYPE_WEAPON<<10)|1):THING_ENDOFLIST;g.slot=THING_ENDOFLIST;
 g.creatureType=10;g.cells=0xff;g.health[0]=1;
 word(rawG,g.next);word(rawG+2,g.slot);rawG[4]=g.creatureType;rawG[5]=g.cells;word(rawG+6,1);
 weapons[0].next=weapons[1].next=THING_ENDOFLIST;weapons[0].type=8;weapons[1].type=32;
 for(int i=0;i<2;++i){word(rawW+i*4,weapons[i].next);word(rawW+i*4+2,weapons[i].type);}
 d.loaded=d.tilesLoaded=1;d.header.mapCount=1;d.maps=&map;d.tiles=&tiles;
 map.width=map.height=3;map.creatureTypeCount=1;map.allowedCreatureTypes[0]=10;
 tiles.squareData=sq;tiles.squareCount=9;d.dungeonColumnCount=3;d.columnsCumulativeSquareFirstThingCount=cols;
 t.loaded=1;t.groups=&g;t.groupCount=t.thingCounts[THING_TYPE_GROUP]=1;t.rawThingData[THING_TYPE_GROUP]=rawG;
 t.sensors=&pad;t.sensorCount=t.thingCounts[THING_TYPE_SENSOR]=1;t.rawThingData[THING_TYPE_SENSOR]=rawS;
 t.weapons=weapons;t.weaponCount=t.thingCounts[THING_TYPE_WEAPON]=2;t.rawThingData[THING_TYPE_WEAPON]=rawW;
 for(int type=0;type<16;++type)d.header.thingCounts[type]=t.thingCounts[type];
 t.squareFirstThings=heads;t.squareFirstThingCount=3;
 w.dungeon=&d;w.things=&t;w.gameTick=100;w.newPartyMapIndex=-1;w.masterRng.seed=2;
 w.partyMapIndex=w.party.mapIndex=0;w.party.mapX=1;w.party.mapY=1;w.party.direction=1;
 w.party.championCount=1;w.party.champions[0].present=1;w.party.champions[0].hp.current=w.party.champions[0].hp.maximum=100;
 w.party.champions[0].stamina.current=w.party.champions[0].stamina.maximum=100;
 w.party.champions[0].attributes[CHAMPION_ATTR_STRENGTH]=100;w.party.champions[0].attributes[CHAMPION_ATTR_DEXTERITY]=100;
 w.party.champions[0].attributes[CHAMPION_ATTR_VITALITY]=100;
 for(int i=0;i<CHAMPION_SLOT_COUNT;++i)w.party.champions[0].inventory[i]=THING_NONE;
 w.party.champions[0].inventory[CHAMPION_SLOT_ACTION_HAND]=THING_TYPE_WEAPON<<10;
 w.lifecycle.champions[0].skills20[DM1_SKILL_IDX_FIGHTER].experience=500;
 w.lifecycle.champions[0].skills20[DM1_SKILL_IDX_SWING].experience=500;
 w.creatureAICount=1;w.creatureAI[0].reserved0=0;w.creatureAI[0].groupMapX=2;w.creatureAI[0].groupMapY=1;
}
static int run(int weight) {
 struct TickInput_Compat input;struct TickResult_Compat result;int killed=0,release=0;
 setup(weight);memset(&input,0,sizeof(input));memset(&result,0,sizeof(result));
 input.command=CMD_ATTACK;input.commandArg2=0;input.reserved2=CMD_ATTACK_RESERVED2_ACTION_INDEX_VALID|DM1_ACTION_SWING;
 CHECK(F0888_ORCH_ApplyPlayerInput_Compat(&w,&input,&result),"public native attack");
 for(int i=0;i<result.emissionCount;++i)killed|=result.emissions[i].kind==EMIT_KILL_NOTIFY&&result.emissions[i].payload[2]==COMBAT_OUTCOME_KILLED_ALL_CREATURES;
 CHECK(killed && !g.health[0] && g.next==THING_NONE && rd(rawG)==THING_NONE && rd(rawG+6)==0,"native final group retirement");
 CHECK(w.creatureAICount==0 && pad.next==(weight?((THING_TYPE_WEAPON<<10)|1):THING_ENDOFLIST),"active group and floor-chain owner");
 CHECK(rd(rawS)==pad.next && (rawS[2]&127)==1 && pad.sensorType==1,"sensor raw/type unchanged");
 if(weight)CHECK(weapons[1].next==THING_ENDOFLIST && rd(rawW+4)==THING_ENDOFLIST && rd(rawW+6)==32,"retained Star raw owner");
 for(int i=0;i<w.timeline.count;++i) {
  const struct TimelineEvent_Compat* e=&w.timeline.events[i];
  if(e->kind==TIMELINE_EVENT_SQUARE_STATE && e->aux0==DM1_EVENT_PIT && e->mapIndex==0 && e->mapX==2 && e->mapY==0) {
   int priority=-1;CHECK(DM1_V1_F0268_EventPriority_Compat(DM1_EFFECT_SET,d.dm1SensorF0268PriorityByEffect,&priority),"native SET priority");
   CHECK(e->fireAtTick==101 && e->aux1==DM1_EFFECT_SET && e->aux4==priority && e->cell==0,"native delayed SET receipt");++release;
  }
 }
 CHECK(release==(!weight),"remaining weight suppresses release");
 CHECK((sq[6]&8)==0,"pit stays closed before deadline");
 if(release){w.gameTick=w.timeline.nowTick=101;memset(&result,0,sizeof(result));(void)F0887_ORCH_DispatchTimelineEvents_Compat(&w,&result);CHECK(sq[6]&8,"empty plate opens on actual dispatch");}
 printf("PASS native final-group death floor retainedObject=%d release=%d\n",weight,release);
 return 1;
}
int main(void){int retained=run(1);int empty=run(0);return !(retained&&empty);}
