/* Natural campaign continuation from map4(1,8,W) to map5(6,20,E).
 * The 25 existing carried lifetimes and separately owned Stars are conserved.
 * Original Bow49/Mirror134/BlueGem129/GoldCoin127 cross the real exit;
 * the next Riddle Room itself is deliberately outside this checkpoint. */
#ifndef DM1_PC34_MAP4_RIDDLE_ITEMS_ROUTE_REAL_H
#define DM1_PC34_MAP4_RIDDLE_ITEMS_ROUTE_REAL_H
#include "dm1_pc34_map4_native_navigation_real.h"
#include "dm1_pc34_des_ven_cast_real.h"
#include "dm1_pc34_map4_bow_mirror_route_real.h"
#include "dm1_pc34_map4_closed_grate_poison_real.h"
#include "dm1_pc34_map4_treasure_exit_route_real.h"
static int dm1_pc34_map4_riddle_items_route_real(M11_GameViewState *s,unsigned char *fb)
{
 dm1m4_plate547_entries=0;dm1m4_plate547_last_command=dm1m4_plate547_last_due=0;
 if(getenv("FIRESTAFF_TEST_DM1_EARLY_COMBAT_ASSIST")&&
    !dm1fd_apply_early_combat_assist_for_test(s,"map4-campaign-route"))return 0;
 M4_REQUIRE(pose(s,4,1,8,3)&&dm1wt_poison(s),"resume only the actual proven map4 checkpoint");dm1m4_frontier(s);
 unsigned short retained[3*CHAMPION_SLOT_COUNT];int retainedCount=0;for(int h=0;h<3;h++)for(int slot=0;slot<CHAMPION_SLOT_COUNT;slot++){unsigned short t=s->world.party.champions[h].inventory[slot];if(t!=THING_NONE){M4_REQUIRE(dm1cavern_owners(s,t)==1,"every original carried owner is authentic before the Bow/Mirror excursion");retained[retainedCount++]=t;}}

 fprintf(stderr,"Map4 actual carried inventory lifetimes%d before riddle-items excursion\n",retainedCount);
 M4_REQUIRE(dm1m4_bow_mirror_route(s,fb),"actual upper Bow shortcut and original Mirror portal puzzle");
 for(int k=0;k<retainedCount;k++)M4_REQUIRE(dm1cavern_owners(s,retained[k])==1,"the actual shortcut and Mirror puzzle preserve every original carried owner");
 M4_REQUIRE(dm1cavern_owners(s,0x287c)==1&&dm1cavern_owners(s,0x28fe)==1&&dm1cavern_owners(s,0x143d)==1&&dm1cavern_owners(s,0x2015)==1&&chain_has(s,2,17,4,0x1462)&&dm1cavern_owners(s,0x1462)==1&&chain_has(s,3,7,5,0x144a)&&dm1cavern_owners(s,0x144a)==1,"actual Gold/Ra/Teowand/flask and both separately owned Stars are never spent or duplicated");
 dm1m4_frontier(s);fprintf(stderr,"Map4 actual Bow/Mirror and western Door44 frontier GT%u\n",s->world.gameTick);
 M4_REQUIRE(dm1m4_closed_grate_poison(s,fb),"actual native Door44/Couatl frontier");
 M4_REQUIRE(dm1m4_blue_gem_route(s,fb),"actual store lever/pit/doors/BlueGem progression");
 M4_REQUIRE(dm1m4_treasure_exit(s,fb),"actual four riddle items, pit return, Door60 and map5 handoff");
 for(int k=0;k<retainedCount;k++)M4_REQUIRE(dm1cavern_owners(s,retained[k])==1,"native ranged spell use retains every pre-existing equipment/key/flask lifetime");return 1;
}
#undef M4_REQUIRE

#endif
