/* Source-shaped synthetic public F0224 regression. No original-media claim.
 * DUNGEON.C F0166:2135-2137 clears fresh C15; PROJEXPL.C F0224:982-984
 * assigns only Type=C050, leaving Centered/Attack zero and Thing cell0. */
#define main unused_action_fixture_main
#include "test_m11_action_stamina_runtime_pc34_compat.c"
#undef main
#include "dm1_v1_dungeon_thing_data_pc34_compat.h"
#include "dm1_v1_viewport_runtime_materialization_pc34_compat.h"
#define CHECK(x) do{if(!(x)){fprintf(stderr,"FAIL %d %s\n",__LINE__,#x);close_fixture_audio();return 1;}}while(0)
static M11_GameViewState state;
static struct DungeonDatState_Compat dungeon;
static struct DungeonMapDesc_Compat maps[1];
static struct DungeonMapTiles_Compat tiles[1];
static struct DungeonThings_Compat things;
static struct DungeonExplosion_Compat c15[8];
static unsigned char raw[32],squares[25];
static unsigned short heads[26],columns[5];
static void setup(void){
 seed_state(&state,100,41);attach_fluxcage_c15_source_fixture(&state,&dungeon,maps,tiles,squares,heads,columns,&things,c15,raw,5,5);
 for(int i=0;i<26;i++)heads[i]=THING_NONE;
 for(int i=0;i<8;i++){c15[i].next=THING_NONE;raw[4*i]=raw[4*i+1]=255;}
 things.explosionCount=things.thingCounts[15]=dungeon.header.thingCounts[15]=8;dungeon.header.squareFirstThingCount=26;dungeon.loaded=1;
 state.world.party.mapIndex=state.world.partyMapIndex=0;state.world.party.mapX=2;state.world.party.mapY=3;state.world.party.direction=state.world.party.champions[0].direction=0;
}
static int create(struct TimelineEvent_Compat *out){
 int guard=0;while(state.actionDisabledTicks[0]&&guard++<64)(void)M11_GameView_AdvanceIdleTick(&state);
 uint32_t t=state.world.gameTick;int stamina=state.world.party.champions[0].stamina.current;
 fprintf(stderr,"Create admission active%d candidate%d count%d present%d HP%d disabled%d guard%d GT%u GameWon%d sourceKind%d\n",state.active,state.candidateMirrorPanelActive,state.world.party.championCount,state.world.party.champions[0].present,state.world.party.champions[0].hp.current,state.actionDisabledTicks[0],guard,state.world.gameTick,state.world.gameWon,state.sourceKind);
 CHECK(M11_GameView_TriggerNonMeleeActionByIndex(&state,0,DM1_ACTION_FLUXCAGE));
 CHECK(state.world.gameTick==t+1&&state.world.party.champions[0].hp.current>0&&state.world.party.champions[0].actionIndex==DM1_ACTION_FLUXCAGE&&state.actionDisabledTicks[0]==action_disabled_ticks_for_test(DM1_ACTION_FLUXCAGE)-1);
 int base=dm1_v1_graphic560_action_stamina_get_pc34(DM1_ACTION_FLUXCAGE);
 CHECK(stamina-state.world.party.champions[0].stamina.current>=base&&stamina-state.world.party.champions[0].stamina.current<=base+1);
 int n=0;for(int i=0;i<state.world.timeline.count;i++){
  const struct TimelineEvent_Compat *e=state.world.timeline.events+i;
  if(e->kind==TIMELINE_EVENT_REMOVE_FLUXCAGE&&e->fireAtTick==t+100){*out=*e;n++;}
 }
 CHECK(n==1&&out->mapIndex==0&&out->mapX==2&&out->mapY==2&&out->cell==0&&THING_GET_TYPE(out->aux2)==15&&THING_GET_CELL(out->aux2)==0);
 int index=THING_GET_INDEX(out->aux2),slot=out->aux0;
 CHECK(index<8&&slot>=0&&slot<EXPLOSION_LIST_CAPACITY&&c15[index].next==THING_ENDOFLIST&&read_u16_le_for_test(raw+4*index)==THING_ENDOFLIST);
 CHECK((uint32_t)out->aux3==dm1_v1_c24_fluxcage_owner_fingerprint_pc34(raw+4*index,4)&&out->aux3!=0&&state.world.explosions.entries[slot].sourceC15Fingerprint==(uint32_t)out->aux3);
 fprintf(stderr,"Actual F0224 Thing%04x rawPayload%02x%02x typedAttack%d centered%d liveAttack%d centered%d cell%d sourceT%u due%u\n",out->aux2,raw[4*index+3],raw[4*index+2],c15[index].attack,c15[index].centered,state.world.explosions.entries[slot].attack,state.world.explosions.entries[slot].centered,state.world.explosions.entries[slot].cell,t,out->fireAtTick);
 return 0;
}
static int zero_payload(const struct TimelineEvent_Compat *event){
 int i=THING_GET_INDEX(event->aux2),slot=event->aux0;
 CHECK(raw[4*i+2]==C050_EXPLOSION_FLUXCAGE&&raw[4*i+3]==0&&c15[i].type==C050_EXPLOSION_FLUXCAGE&&!c15[i].attack&&!c15[i].centered);
 CHECK(!state.world.explosions.entries[slot].attack&&!state.world.explosions.entries[slot].centered&&state.world.explosions.entries[slot].cell==0);
 return 0;
}
int main(int argc,char **argv){
 const char *mode=argc>1?argv[1]:"birth";setup();CHECK(!strcmp(mode,"birth")||!strcmp(mode,"multiple"));
 struct TimelineEvent_Compat older,newer;CHECK(!create(&newer)&&!zero_payload(&newer));
 CHECK(dm1_v1_viewport_runtime_fluxcage_source_bound_pc34(&dungeon,&things,&state.world.explosions,0,2,2));
 if(!strcmp(mode,"multiple")){
  older=newer;CHECK(!create(&newer)&&!zero_payload(&newer));
  int i=THING_GET_INDEX(older.aux2);
  CHECK(older.aux2!=newer.aux2&&older.aux0!=newer.aux0&&older.fireAtTick<newer.fireAtTick);
  CHECK(c15[i].next==(unsigned short)newer.aux2&&read_u16_le_for_test(raw+4*i)==newer.aux2&&!zero_payload(&older));
  CHECK(dm1_v1_c24_fluxcage_owner_fingerprint_pc34(raw+4*i,4)==(uint32_t)older.aux3);
  int guard=0;while(state.world.gameTick<=older.fireAtTick&&guard++<150)(void)M11_GameView_AdvanceIdleTick(&state);
  CHECK(c15[i].next==THING_NONE&&read_u16_le_for_test(raw+4*i)==THING_NONE&&!state.world.explosions.entries[older.aux0].reserved0&&c15[THING_GET_INDEX(newer.aux2)].next==THING_ENDOFLIST&&state.world.explosions.entries[newer.aux0].reserved0);
  CHECK(dm1_v1_viewport_runtime_fluxcage_source_bound_pc34(&dungeon,&things,&state.world.explosions,0,2,2));
 }
 int guard=0;while(state.world.gameTick<=newer.fireAtTick&&guard++<150)(void)M11_GameView_AdvanceIdleTick(&state);
 int i=THING_GET_INDEX(newer.aux2);
 CHECK(c15[i].next==THING_NONE&&read_u16_le_for_test(raw+4*i)==THING_NONE&&!state.world.explosions.entries[newer.aux0].reserved0&&F0511_DUNGEON_GetSquareFirstThing_Compat(&dungeon,&things,0,2,2)==THING_ENDOFLIST);
 CHECK(!dm1_v1_viewport_runtime_fluxcage_source_bound_pc34(&dungeon,&things,&state.world.explosions,0,2,2));
 fprintf(stderr,"PASS %s zero native/runtime payload, exact C24, F0407 and due retirement\n",mode);close_fixture_audio();return 0;
}
