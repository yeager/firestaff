/* Real selected-menu NEWGAME, no boot override or resource assistance.
 * Reuses test_m11_direct_launch_prepare_all_games' actual M12 construction.
 * Original media remain local; no synthetic world or startup callback. */
#ifndef _POSIX_C_SOURCE
#define _POSIX_C_SOURCE 200809L
#endif
#include "main_loop_m11.h"
#include "m11_game_view.h"
#include "menu_startup_m12.h"
#include "asset_find_by_hash.h"
#include "memory_dungeon_dat_pc34_compat.h"
#include "memory_movement_pc34_compat.h"
#include "dm1_v1_dungeon_thing_data_pc34_compat.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
unsigned short G2157_;
unsigned char *G2159_puc_Bitmap_Source,*G2160_puc_Bitmap_Destination;
static M11_GameViewState view;
static M12_StartupMenuState menu;
static int test_environment(const char *name,const char *value)
{
#if defined(_WIN32)
 return _putenv_s(name,value?value:"");
#else
 return value?setenv(name,value,1):unsetenv(name);
#endif
}
#define REQUIRE(c,m) do {if(!(c)){fprintf(stderr,"FAIL %s line%d\n",m,__LINE__);goto done;}}while(0)
static int census(void)
{
 const struct GameWorld_Compat *w=&view.world;
 unsigned char seen[1024]={0},slots[DM1_PC34_ACTIVE_GROUP_CAPACITY]={0};
 if(!w->dungeon||!w->things||w->things->groupCount<0||w->things->groupCount>1024||
    !F0729_TIMELINE_IsNativePC34_Compat(&w->timeline)||
    !F0729a_TIMELINE_ValidateNativePC34_Compat(&w->timeline)||
    F0720c_TIMELINE_GetCapacity_Compat(&w->timeline)!=467||w->pc34NativeTimelineFault||
    w->creatureAICount<0||w->creatureAICount>DM1_PC34_ACTIVE_GROUP_CAPACITY||
    w->pc34ActiveGroupSourceCount<w->creatureAICount||
    w->pc34ActiveGroupSourceCount>DM1_PC34_ACTIVE_GROUP_CAPACITY)return 0;
 int physical=0;
 const struct DungeonMapDesc_Compat *map=&w->dungeon->maps[w->partyMapIndex];
 for(int x=0;x<map->width;x++)for(int y=0;y<map->height;y++){
  unsigned short t=F0511_DUNGEON_GetSquareFirstThing_Compat(w->dungeon,w->things,w->partyMapIndex,x,y);
  int n=0;
  for(;t!=THING_ENDOFLIST&&t!=THING_NONE&&n<4096;n++,t=F0512_DUNGEON_GetThingNext_Compat(w->things,t)){
   if(THING_GET_TYPE(t)!=THING_TYPE_GROUP)continue;
   int gi=THING_GET_INDEX(t),found=0;
   if(gi>=w->things->groupCount||seen[gi]++||!w->things->groups[gi].health[0])return 0;
   physical++;
   for(int ai=0;ai<w->creatureAICount;ai++)if(w->creatureAI[ai].reserved0==gi){
    unsigned slot=w->pc34ActiveGroupSourceSlot[ai];
    const unsigned char *raw=dm1_v1_dungeon_get_thing_data_pc34(w->things,t);
    if(found++||!w->pc34ActiveGroupSourceSlotValid[ai]||slot>=DM1_PC34_ACTIVE_GROUP_CAPACITY||slots[slot]++||
       !raw||raw[5]!=slot||w->creatureAI[ai].groupMapIndex!=w->partyMapIndex||
       w->creatureAI[ai].groupMapX!=x||w->creatureAI[ai].groupMapY!=y||
       w->creatureAI[ai].groupCells!=w->things->groups[gi].cells)return 0;
   }
   if(found!=1)return 0;
  }
  if(t!=THING_ENDOFLIST)return 0;
 }
 return physical==w->creatureAICount;
}
int main(void)
{
 const char *archive=getenv("FIRESTAFF_DM1_PC34_ARCHIVE");struct stat st;
 if(!archive||stat(archive,&st)){puts("SKIP authentic PC34 archive missing");return 77;}
 const char *forbidden[]={"FIRESTAFF_TEST_DM1_NATIVE_BOOT","FIRESTAFF_TEST_DM1_NATIVE_FULL_CAMPAIGN",
  "FIRESTAFF_TEST_DM1_NATIVE_ASSISTED","FIRESTAFF_TEST_DM1_EARLY_COMBAT_ASSIST",
  "FIRESTAFF_TEST_DM1_MANA_ASSIST","FIRESTAFF_TEST_DM1_STAMINA_ASSIST"};
 for(size_t i=0;i<sizeof(forbidden)/sizeof(forbidden[0]);i++)if(getenv(forbidden[i])){
  fprintf(stderr,"FAIL inherited flag %s\n",forbidden[i]);return 2;
 }
 int result=1,menuInitialized=0;char graphics[ASSET_PATH_MAX];
 M11_GameView_Init(&view);
 M12_StartupMenu_InitWithDataDir(&menu,archive,"dm1");menuInitialized=1;
 if(menu.view==M12_MENU_VIEW_MESSAGE)M12_StartupMenu_HandleInput(&menu,M12_MENU_INPUT_ACCEPT);
 int version=-1;
 for(size_t i=0;i<M12_AssetStatus_GetVersionCount("dm1");i++){
  const M12_AssetVersionStatus *v=M12_AssetStatus_GetVersion(&menu.assetStatus,"dm1",i);
  if(v&&v->matched&&!strcmp(v->matchedMd5,"fa6b1aa29e191418713bf2cda93d962e")){version=(int)i;break;}
 }
 REQUIRE(version>=0,"catalog authenticates English graphics");
 menu.gameOptions[0].versionIndex=version;
 menu.gameOptions[0].presentationModeIndex=M12_PRESENTATION_V1_ORIGINAL;
 REQUIRE(M11_PrepareDirectLaunchForGame(&menu,"dm1"),"real M12 prepares selected launch");
 REQUIRE(M11_GameView_OpenSelectedMenuEntry(&view,&menu),"actual selected-entry NEWGAME starts");
 fprintf(stderr,"MENU_NATIVE_INITIAL active%d launcher%d backend%d capacity%d heap%d fault%d map%d pose%d,%d,d%d GT%u ACTIVE%d\n",
  view.active,view.startedFromLauncher,view.world.timeline.backend,
  F0720c_TIMELINE_GetCapacity_Compat(&view.world.timeline),
  F0729a_TIMELINE_ValidateNativePC34_Compat(&view.world.timeline),view.world.pc34NativeTimelineFault,
  view.world.party.mapIndex,view.world.party.mapX,view.world.party.mapY,view.world.party.direction,
  view.world.gameTick,view.world.creatureAICount);
 REQUIRE(view.active&&view.startedFromLauncher&&census(),"native467 and actual initial census (empty Hall allowed)");
 /* One real collision-admitted Hall move, no projected pose installed. */
 static const int moves[4]={MOVE_FORWARD,MOVE_RIGHT,MOVE_BACKWARD,MOVE_LEFT};
 static const M12_MenuInput inputs[4]={M12_MENU_INPUT_UP,M12_MENU_INPUT_STRAFE_RIGHT,M12_MENU_INPUT_DOWN,M12_MENU_INPUT_STRAFE_LEFT};
 int moved=0;
 for(int k=0;k<4&&!moved;k++){
  struct MovementResult_Compat edge;
  if(!F0702_MOVEMENT_TryMove_Compat(view.world.dungeon,&view.world.party,moves[k],&edge)||
     edge.newMapIndex!=view.world.party.mapIndex||
     (edge.newMapX==view.world.party.mapX&&edge.newMapY==view.world.party.mapY))continue;
  uint32_t preMoveTick=view.world.gameTick;
  int preX=view.world.party.mapX,preY=view.world.party.mapY,preD=view.world.party.direction;
  int inputResult=M11_GameView_HandleInput(&view,inputs[k]);
  REQUIRE(inputResult!=M11_GAME_INPUT_IGNORED,"actual movement input accepted");
  for(int wait=0;wait<32&&(view.world.party.mapX!=edge.newMapX||view.world.party.mapY!=edge.newMapY);wait++)
   REQUIRE(M11_GameView_AdvanceIdleTick(&view)!=M11_GAME_INPUT_IGNORED,"bounded real movement source ticks");
  fprintf(stderr,"MENU_NATIVE_MOVE input%d result%d pre%d,%d,d%d GT%u post%d,%d,d%d GT%u expected%d,%d,d%d fault%d\n",
   inputs[k],inputResult,preX,preY,preD,preMoveTick,
   view.world.party.mapX,view.world.party.mapY,view.world.party.direction,view.world.gameTick,
   edge.newMapX,edge.newMapY,edge.newDirection,view.world.pc34NativeTimelineFault);
  REQUIRE(view.world.gameTick>preMoveTick&&view.world.party.mapX==edge.newMapX&&
   view.world.party.mapY==edge.newMapY&&view.world.party.direction==edge.newDirection&&census(),
   "actual move advances source time and reaches admitted pose with valid owners");
  moved=1;
 }
 REQUIRE(moved,"original Hall has a genuine movement edge");
 M11_GameView_Shutdown(&view);M11_GameView_Init(&view);
 REQUIRE(asset_find_by_md5(archive,"fa6b1aa29e191418713bf2cda93d962e",graphics,(int)sizeof(graphics),8),"same actual graphics for direct controls");
 M11_GameLaunchSpec spec;memset(&spec,0,sizeof(spec));
 spec.title="DUNGEON MASTER";spec.gameId="dm1";spec.sourceId="dm1";spec.dataDir=archive;
 spec.verifiedAssetMd5="fa6b1aa29e191418713bf2cda93d962e";spec.verifiedAssetPath=graphics;
 spec.presentationMode=M12_PRESENTATION_V1_ORIGINAL;spec.sourceKind=M11_GAME_SOURCE_BUILTIN_CATALOG;
 REQUIRE(M11_GameView_Start(&view,&spec)&&!F0729_TIMELINE_IsNativePC34_Compat(&view.world.timeline),"public direct API keeps compact policy");
 M11_GameView_Shutdown(&view);M11_GameView_Init(&view);
 spec.sourceKind=M11_GAME_SOURCE_CUSTOM_DUNGEON;
 REQUIRE(M11_GameView_Start(&view,&spec)&&!F0729_TIMELINE_IsNativePC34_Compat(&view.world.timeline),"custom owner keeps compact policy");
 M11_GameView_Shutdown(&view);M11_GameView_Init(&view);
 REQUIRE(test_environment("FIRESTAFF_TEST_DM1_NATIVE_BOOT","invalid")==0,"declare explicit negative boot flag");
 int rejected=!M11_GameView_Start(&view,&spec);(void)test_environment("FIRESTAFF_TEST_DM1_NATIVE_BOOT",NULL);
 REQUIRE(rejected,"explicit invalid boot override still fails closed");
 result=0;puts("PASS real menu native NEWGAME and legacy/direct/flag controls");
 done:
 M11_GameView_Shutdown(&view);
 if(menuInitialized)M12_StartupMenu_Destroy(&menu);
 return result;
}
