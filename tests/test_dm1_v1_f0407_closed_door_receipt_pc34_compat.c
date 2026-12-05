/* MENU.C F0407:1276/1308-1317: the verified closed-door branch is
 * performed with disable6 even when F0232 cannot destroy or queue it. */
#include "memory_tick_orchestrator_pc34_compat.h"
#include "dm1_v1_action_xp_graphic560_pc34_compat.h"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <string.h>
#include <stdio.h>
static struct GameWorld_Compat w;
static struct DungeonDatState_Compat d;
static struct DungeonThings_Compat t;
static struct DungeonMapDesc_Compat m;
static struct DungeonMapTiles_Compat tiles;
static struct DungeonDoor_Compat door;
static unsigned char sq[9],raw[4];
static unsigned short head[1];
static struct TickInput_Compat in;
static void setup(int destructible) {
 memset(&w,0,sizeof(w));memset(&d,0,sizeof(d));memset(&t,0,sizeof(t));
 memset(&m,0,sizeof(m));memset(&door,0,sizeof(door));memset(&in,0,sizeof(in));
 memset(sq,0x20,sizeof(sq));sq[3]=0x94;head[0]=0;
 raw[0]=0xfe;raw[1]=0xff;raw[2]=0;raw[3]=(unsigned char)destructible;
 door.next=THING_ENDOFLIST;door.meleeDestructible=destructible;
 d.loaded=d.tilesLoaded=1;d.header.mapCount=1;d.maps=&m;d.tiles=&tiles;
 d.header.thingCounts[THING_TYPE_DOOR]=1;
 m.width=m.height=3;m.doorSet0=1;tiles.squareData=sq;tiles.squareCount=9;
 t.loaded=1;t.doors=&door;t.doorCount=t.thingCounts[THING_TYPE_DOOR]=1;
 t.rawThingData[THING_TYPE_DOOR]=raw;t.squareFirstThings=head;t.squareFirstThingCount=1;
 w.dungeon=&d;w.things=&t;w.gameTick=100;w.newPartyMapIndex=-1;w.masterRng.seed=1;
 w.party.mapX=w.party.mapY=1;w.party.championCount=2;
 for(int j=0;j<2;++j) {
  struct ChampionState_Compat* c=&w.party.champions[j];
  c->cell=(unsigned char)j;
  c->present=1;c->hp.current=c->hp.maximum=100;
  c->stamina.current=c->stamina.maximum=1000;c->attributes[CHAMPION_ATTR_STRENGTH]=255;
  for(int i=0;i<CHAMPION_SLOT_COUNT;++i)c->inventory[i]=THING_NONE;
 }
 in.command=CMD_ATTACK;in.commandArg1=1;in.commandArg2=CMD_ATTACK_TARGET_AUTO_GROUP_PC34;
 in.reserved=CMD_ATTACK_CREATURE_AUTO_PC34;
 in.reserved2=CMD_ATTACK_RESERVED2_ACTION_INDEX_VALID|DM1_ACTION_KICK;
}
static void check_receipt(struct TickResult_Compat* r) {
 assert(r->closedDoorMelee.valid && r->closedDoorMelee.championIndex==1 &&
        r->closedDoorMelee.actionIndex==DM1_ACTION_KICK &&
        r->closedDoorMelee.doorThingIndex==0 && r->closedDoorMelee.disabledTicks==6);
 assert(w.gameTick==100 && (sq[3]&7)==4 && door.next==THING_ENDOFLIST);
}
static unsigned int run(int destructible,int full) {
 struct TickResult_Compat r;struct TimelineEvent_Compat old;int c02=0,c20=0;
 setup(destructible);memset(&r,0,sizeof(r));memset(&old,0,sizeof(old));
 old.kind=TIMELINE_EVENT_PLAY_SOUND;old.fireAtTick=900;old.aux0=4;
 for(int i=0;i<(full?TIMELINE_QUEUE_CAPACITY:12);++i) {
  old.fireAtTick=900u+(unsigned)i;assert(F0721_TIMELINE_Schedule_Compat(&w.timeline,&old));
 }
 r.emissionCount=TICK_EMISSION_CAPACITY;
 assert(F0888_ORCH_ApplyPlayerInput_Compat(&w,&in,&r));check_receipt(&r);
 assert(r.emissionCount==TICK_EMISSION_CAPACITY);
 for(int i=0;i<w.timeline.count;++i) {
  const struct TimelineEvent_Compat* e=&w.timeline.events[i];
  if(e->kind==TIMELINE_EVENT_DOOR_DESTRUCTION) {assert(e->fireAtTick==102 && e->mapX==1 && e->mapY==0);++c02;}
  if(e->kind==TIMELINE_EVENT_PLAY_SOUND && e->fireAtTick==101)++c20;
 }
 assert(c20==(full?0:1));assert(c02==(destructible && !full));
 if(!destructible || full)assert(c02==0);
 unsigned int attackSeed=w.masterRng.seed;
 /* Same result object cannot retain a previous successful command. */
 in.command=CMD_NONE;assert(!F0888_ORCH_ApplyPlayerInput_Compat(&w,&in,&r));assert(!r.closedDoorMelee.valid);
 r.closedDoorMelee.valid=1;assert(F0884_ORCH_ApplySourceFrameCommand_Compat(&w,&in,&r)==ORCH_OK);assert(!r.closedDoorMelee.valid);
 r.closedDoorMelee.valid=1;w.partyDead=1;assert(F0884_ORCH_ApplySourceFrameCommand_Compat(&w,&in,&r)==ORCH_PARTY_DEAD);assert(!r.closedDoorMelee.valid);
 return attackSeed;
}
int main(void) {
 struct TickResult_Compat r;
 unsigned int seed=run(1,0);assert(run(0,0)==seed);assert(run(1,1)==seed);
 setup(0);memset(&r,0,sizeof(r));sq[3]=0x20;
 {struct TimelineEvent_Compat old;memset(&old,0,sizeof(old));old.kind=TIMELINE_EVENT_PLAY_SOUND;old.fireAtTick=101;old.aux0=4;assert(F0721_TIMELINE_Schedule_Compat(&w.timeline,&old));}
 (void)F0888_ORCH_ApplyPlayerInput_Compat(&w,&in,&r);assert(!r.closedDoorMelee.valid);
 setup(0);memset(&r,0,sizeof(r));raw[3]=1;
 (void)F0888_ORCH_ApplyPlayerInput_Compat(&w,&in,&r);assert(!r.closedDoorMelee.valid);
 setup(0);memset(&r,0,sizeof(r));in.commandArg1=2;
 (void)F0888_ORCH_ApplyPlayerInput_Compat(&w,&in,&r);assert(!r.closedDoorMelee.valid);
 setup(0);memset(&r,0,sizeof(r));w.party.champions[1].hp.current=0;
 (void)F0888_ORCH_ApplyPlayerInput_Compat(&w,&in,&r);assert(!r.closedDoorMelee.valid);
 puts("PASS native F0407 closed-door command receipt independent of bounded queues");return 0;
}
