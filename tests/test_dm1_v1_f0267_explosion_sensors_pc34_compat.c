/* Controlled native source owners, not an original-media/campaign claim. */
#include "memory_tick_orchestrator_pc34_compat.h"
#include "dm1_v1_movement_edition_policy_pc34_compat.h"
#include "dm1_v1_event_timer_pc34_compat.h"
#include "csb_v1_projectile_speed_pc34_compat.h"
#include <stdio.h>
#include <string.h>
#define CHECK(x) do {if(!(x)){fprintf(stderr,"FAIL %s:%d %s\n",name,__LINE__,#x);return 0;}}while(0)
static int layout;
static int sensorKind=1;
static struct {
 struct GameWorld_Compat w;
 struct DungeonDatState_Compat d;
 struct DungeonThings_Compat t;
 struct DungeonMapDesc_Compat map;
 struct DungeonMapTiles_Compat tile;
 struct DungeonTextString_Compat texts[65];
 unsigned char rawText[65*4];
 struct DungeonSensor_Compat sensors[2];
 struct DungeonDoor_Compat doors[2];
 struct DungeonExplosion_Compat c15[1];
 struct DungeonProjectile_Compat c14[1];
 struct DungeonWeapon_Compat weapon[1];
 struct DungeonGroup_Compat group[1];
 unsigned char squares[4],rawS[16],rawD[8],raw15[4],raw14[8],rawW[4],rawG[16];
 unsigned short heads[4],columns[4];
} f;
static void word(unsigned char*p,unsigned v){p[0]=(unsigned char)v;p[1]=(unsigned char)(v>>8);}
static unsigned rd(const unsigned char*p){return p[0]|((unsigned)p[1]<<8);}
static void setup(int early,int weight,int wall,int sensorCell) {
 memset(&f,0,sizeof(f));
 f.w.dungeon=&f.d;f.w.things=&f.t;f.w.gameTick=f.w.timeline.nowTick=100;
 f.w.partyMapIndex=f.w.party.mapIndex=0;f.w.party.mapX=3;f.w.masterRng.seed=123;
 f.d.loaded=f.d.tilesLoaded=1;f.d.header.mapCount=1;f.d.maps=&f.map;f.d.tiles=&f.tile;
 f.map.width=4;f.map.height=1;f.tile.squareData=f.squares;f.tile.squareCount=4;
 f.d.dungeonColumnCount=4;f.d.columnsCumulativeSquareFirstThingCount=f.columns;
 f.d.header.squareFirstThingCount=4;f.t.squareFirstThings=f.heads;f.t.squareFirstThingCount=4;f.t.loaded=1;
 f.d.dm1MoveExplosionLevitationPolicy=early?DM1_MOVE_EXPLOSION_EARLY_FALLS:DM1_MOVE_EXPLOSION_LATER_LEVITATES;
 for(int x=0;x<4;x++){f.columns[x]=(unsigned short)x;f.squares[x]=0x30;}
 f.squares[1]=(unsigned char)(wall?0x10:0x30);f.squares[2]=f.squares[3]=0x94;
 f.heads[0]=THING_TYPE_SENSOR<<10;f.heads[1]=(unsigned short)((THING_TYPE_SENSOR<<10)|1|(sensorCell<<14));
 f.heads[2]=0;f.heads[3]=1;
 f.t.sensors=f.sensors;f.t.sensorCount=f.t.thingCounts[3]=2;f.t.rawThingData[3]=f.rawS;
 f.t.doors=f.doors;f.t.doorCount=f.t.thingCounts[0]=2;f.t.rawThingData[0]=f.rawD;
 for(int i=0;i<2;i++){
  struct DungeonSensor_Compat*s=f.sensors+i;s->next=THING_ENDOFLIST;s->sensorType=(unsigned char)sensorKind;
  s->effect=DM1_EFFECT_HOLD;s->value=4;s->targetMapX=(unsigned char)(2+i);
  word(f.rawS+i*8,s->next);word(f.rawS+i*8+2,(unsigned)sensorKind);word(f.rawS+i*8+4,(3<<3)|(4<<7));word(f.rawS+i*8+6,(2+i)<<6);
  f.doors[i].next=THING_ENDOFLIST;word(f.rawD+i*4,THING_ENDOFLIST);
 }
 memset(f.raw15,0xff,sizeof(f.raw15));f.c15[0].next=THING_NONE;
 f.t.explosions=f.c15;f.t.explosionCount=f.t.thingCounts[15]=1;f.t.rawThingData[15]=f.raw15;
 memset(f.raw14,0xff,sizeof(f.raw14));f.c14[0].next=f.c14[0].slot=f.c14[0].eventIndex=THING_NONE;
 f.t.projectiles=f.c14;f.t.projectileCount=f.t.thingCounts[14]=1;f.t.rawThingData[14]=f.raw14;
 if(weight==1){
  f.t.weapons=f.weapon;f.t.weaponCount=f.t.thingCounts[5]=1;f.t.rawThingData[5]=f.rawW;
  f.weapon[0].next=THING_ENDOFLIST;f.weapon[0].type=32;word(f.rawW,THING_ENDOFLIST);word(f.rawW+2,32);
  f.sensors[1].next=THING_TYPE_WEAPON<<10;word(f.rawS+8,f.sensors[1].next);
 }else if(weight==2){
  f.t.groups=f.group;f.t.groupCount=f.t.thingCounts[4]=1;f.t.rawThingData[4]=f.rawG;
  f.group[0].next=f.group[0].slot=THING_ENDOFLIST;f.group[0].creatureType=11;f.group[0].cells=255;f.group[0].health[0]=30;
  word(f.rawG,THING_ENDOFLIST);word(f.rawG+2,THING_ENDOFLIST);f.rawG[4]=11;f.rawG[5]=255;word(f.rawG+6,30);
  f.sensors[1].next=THING_TYPE_GROUP<<10;word(f.rawS+8,f.sensors[1].next);
 }else if(weight==3){
  f.w.party.mapX=1;f.w.party.championCount=1;f.w.party.champions[0].present=1;f.w.party.champions[0].hp.current=f.w.party.champions[0].hp.maximum=40;
 }
 if(layout==1||layout==3){
  f.t.textStrings=f.texts;f.t.textStringCount=f.t.thingCounts[2]=65;f.t.rawThingData[2]=f.rawText;
  f.heads[1]=THING_TYPE_TEXTSTRING<<10;
  for(int i=0;i<65;i++){
   unsigned short next=i==64?(unsigned short)((THING_TYPE_SENSOR<<10)|1):(unsigned short)((THING_TYPE_TEXTSTRING<<10)|(i+1));
   if(layout==3&&i==64)next=THING_TYPE_TEXTSTRING<<10;
   f.texts[i].next=next;word(f.rawText+i*4,next);
  }
 }else if(layout==2){
  f.squares[1]=0x20;f.heads[1]=0;f.heads[2]=1;f.heads[3]=THING_NONE;
  f.columns[1]=f.columns[2]=1;f.columns[3]=2;
 }
 for(int i=0;i<16;i++)f.d.header.thingCounts[i]=f.t.thingCounts[i];
}
static int run(const char*name,int early,int weight,int wall,int sensorCell,int cell,int projectile) {
 setup(early,weight,wall,sensorCell);unsigned short thing;
 if(projectile){
  struct ProjectileCreateInput_Compat in={0};int slot=-1;
  csb_v1_projectile_speed_normalization_set(0);
  in.category=PROJECTILE_CATEGORY_MAGICAL;in.subtype=PROJECTILE_SUBTYPE_HARM_NON_MATERIAL;
  in.ownerKind=PROJECTILE_OWNER_CHAMPION;in.ownerIndex=0;in.cell=cell;in.direction=1;
  in.kineticEnergy=80;in.attack=40;in.stepEnergy=10;in.firstMoveGraceFlag=1;in.currentTick=100;in.associatedThing=0xff83;
  CHECK(F0212_ORCH_CreateSourceProjectile_Compat(&f.w,&in,&slot));CHECK(slot==0);
  thing=(unsigned short)((THING_TYPE_PROJECTILE<<10)|(cell<<14));
 }else{
  struct ExplosionCreateInput_Compat in={0};in.explosionType=C040_EXPLOSION_SMOKE;in.attack=110;
  in.cell=cell;in.centered=0;in.currentTick=100;in.ownerKind=in.ownerIndex=in.creatorProjectileSlot=-1;
  CHECK(F0887_ORCH_CreateSourceExplosion_Compat(&f.w,&in,cell));
  thing=(unsigned short)((THING_TYPE_EXPLOSION<<10)|(cell<<14));
 }
 CHECK(f.w.timeline.count==1); /* Creation never executes a floor sensor. */
 unsigned rng=f.w.masterRng.seed;struct F0267ThingMoveRequestPc34Compat req={0};struct F0267ThingMoveResultPc34Compat move;
 req.thing=thing;req.destinationMapX=1;
 CHECK(F0267_MOVE_MoveThingOnLoadedChain_Compat(&f.w,&req,&move)&&move.moved);
 int expectedDest=!projectile&&!weight&&layout!=2&&(!wall||sensorCell==cell)&&
  (wall?(sensorKind==1||sensorKind==3):sensorKind==1);
 int expectedSource=!projectile&&early;
 fprintf(stderr,"%s source%d dest%d expected%d/%d events%d\n",name,move.sourceSensorPasses,move.destinationSensorPasses,expectedSource,expectedDest,f.w.timeline.count);
 CHECK(move.sourceSensorPasses==expectedSource&&move.destinationSensorPasses==expectedDest);
 CHECK(f.w.masterRng.seed==rng&&f.w.timeline.count==1+expectedSource+expectedDest);
 int from=0,to=0;
 for(int i=0;i<f.w.timeline.count;i++){
  const struct TimelineEvent_Compat*e=f.w.timeline.events+i;
  if(e->kind!=TIMELINE_EVENT_SQUARE_STATE)continue;
  CHECK(e->fireAtTick==104&&e->aux0==DM1_EVENT_DOOR&&e->mapIndex==0);
  if(e->mapX==2){CHECK(e->aux1==DM1_EFFECT_CLEAR);++from;}
  else if(e->mapX==3){CHECK(e->aux1==DM1_EFFECT_SET);++to;}else CHECK(0);
 }
 CHECK(from==expectedSource&&to==expectedDest);
 CHECK(f.sensors[0].sensorType==sensorKind&&f.sensors[1].sensorType==sensorKind&&rd(f.rawS+2)==(unsigned)sensorKind&&rd(f.rawS+10)==(unsigned)sensorKind);
 if(!projectile){
  CHECK(f.w.explosions.count==1&&f.w.explosions.entries[0].mapX==1);
  struct TickResult_Compat result;
  for(int t=101;t<=103;t++){f.w.gameTick=(unsigned)t;memset(&result,0,sizeof(result));CHECK(F0887_ORCH_DispatchTimelineEvents_Compat(&f.w,&result)>=1);}
  CHECK(f.w.explosions.count==0&&f.c15[0].next==THING_NONE&&rd(f.raw15)==THING_NONE);
  CHECK(f.w.timeline.count==expectedSource+expectedDest);
 }
 return 1;
}
static int negative_cycle(void){
 const char*name="cycle-rejects-before-mutation";layout=3;setup(0,0,0,0);
 struct ExplosionCreateInput_Compat in={0};in.explosionType=C040_EXPLOSION_SMOKE;in.attack=110;
 in.currentTick=100;in.ownerKind=in.ownerIndex=in.creatorProjectileSlot=-1;
 CHECK(F0887_ORCH_CreateSourceExplosion_Compat(&f.w,&in,0));
 static unsigned char before[sizeof(f)];memcpy(before,&f,sizeof(f));
 struct F0267ThingMoveRequestPc34Compat req={0};struct F0267ThingMoveResultPc34Compat move;
 req.thing=THING_TYPE_EXPLOSION<<10;req.destinationMapX=1;
 CHECK(!F0267_MOVE_MoveThingOnLoadedChain_Compat(&f.w,&req,&move));
 CHECK(!memcmp(before,&f,sizeof(f)));fprintf(stderr,"%s PASS\n",name);return 1;
}
int main(void){
 int ok=1;
 ok&=run("later-destination-BUG29",0,0,0,0,0,0);
 ok&=run("early-source-and-destination",1,0,0,0,0,0);
 ok&=run("retained-object",0,1,0,0,0,0);
 ok&=run("retained-group",0,2,0,0,0,0);
 ok&=run("retained-party",0,3,0,0,0,0);
 ok&=run("wall-cell-match",0,0,1,1,1,0);
 ok&=run("wall-cell-mismatch",0,0,1,0,1,0);
 ok&=run("C14-still-excluded",0,0,0,0,0,1);
 layout=1;ok&=run("65-text-destination-prefix",0,0,0,0,0,0);
 layout=2;ok&=run("empty-compact-no-neighbor-sensor",0,0,0,0,0,0);
 ok&=negative_cycle();
 layout=0;
 sensorKind=2;ok&=run("floor-C002-excludes-C15",0,0,0,0,0,0);
 sensorKind=4;ok&=run("floor-C004-no-object-type",0,0,0,0,0,0);
 sensorKind=7;ok&=run("floor-C007-excludes-C15",0,0,0,0,0,0);
 sensorKind=2;ok&=run("wall-C002-no-object-type",0,0,1,1,1,0);
 sensorKind=3;ok&=run("wall-C003-no-different-object",0,0,1,1,1,0);
 return !ok;
}
