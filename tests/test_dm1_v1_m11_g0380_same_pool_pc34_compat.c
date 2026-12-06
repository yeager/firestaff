/* V4: synthetic quicksave SAME-POOL integration. No new-pool/media claim.
 * Calls the public M11 loader; does not copy its adoption implementation.
 * Requires coherent stage5 World ABI, reader, session and M11 objects. */
#define _POSIX_C_SOURCE 200809L
#include "m11_game_view.h"
#include "dm1_g0380_bounded_reader.h"
#include "dm1_v1_resident_tp_fixture.h"
#include <stdlib.h>
#include "dm1_v1_test_process_io_pc34_compat.h"
unsigned short G2157_;
unsigned char *G2159_puc_Bitmap_Source, *G2160_puc_Bitmap_Destination;
#define CHECK(x) do { if(!(x)){fprintf(stderr,"FAIL %d: %s\n",__LINE__,#x);return 1;} } while(0)
static ResidentTpFixture fixture;
static M11_GameViewState view;
static struct GameWorld_Compat beforeFailedLoad;
enum { OLD_TYPE_A=17, NEW_TYPE_B=19 };
static int read_type(const struct GameWorld_Compat *w,int wanted)
{
    DM1G0380RawPool pools[16];DM1G0380ReadReceipt r;uint8_t allowed[1];
    memset(pools,0,sizeof(pools));allowed[0]=(uint8_t)wanted;
    if(!w->things)return 0;
    pools[THING_TYPE_GROUP].bytes=w->things->rawThingData[THING_TYPE_GROUP];
    pools[THING_TYPE_GROUP].recordCount=w->things->groupCount;
    pools[THING_TYPE_GROUP].stride=16;
    pools[THING_TYPE_GROUP].byteCount=(size_t)w->things->groupCount*16;
    return dm1_g0380_read_allowed(pools,w->pc34F0209CurrentGroupThing,
        DM1_G0380_ENCODED_TYPE_INDEX,DM1_G0380_NATIVE_LE,allowed,1,&r)&&r.allowed;
}
static int setup(void)
{
    if(!rt_init(&fixture,0))return 0;
    M11_GameView_Init(&view);view.active=1;
    view.sourceKind=M11_GAME_SOURCE_BUILTIN_CATALOG;strcpy(view.sourceId,"dm1");
    view.world=fixture.world;
    view.leaderHandThing=THING_NONE;view.v1OpenChestThing=THING_NONE;
    /* Group remains source-shaped; typed/raw and active type agree. */
    fixture.groups[0].creatureType=NEW_TYPE_B;rt_group_raw(&fixture,0);
    view.world.creatureAI[0].creatureType=NEW_TYPE_B;
    return 1;
}
int main(int argc,char **argv)
{
    unsigned char *oldPool;unsigned short oldThing;unsigned char oldPhase;
    CHECK(argc==2); /* Caller supplies an owned scratch path, never /tmp. */
    CHECK(setenv("FIRESTAFF_QUICKSAVE_PATH",argv[1],1)==0);
    CHECK(setup());
    CHECK(view.world.pc34F0209CurrentGroupPhase==DM1_G0380_PHASE_BOOT_ZERO);
    CHECK(view.world.pc34F0209CurrentGroupThing==0);
    CHECK(F0891_ORCH_WorldHash_Compat(&view.world,&view.lastWorldHash));
    CHECK(M11_GameView_QuickSave(&view));
    oldPool=view.world.things->rawThingData[THING_TYPE_GROUP];
    fixture.groups[0].creatureType=OLD_TYPE_A;rt_group_raw(&fixture,0);
    view.world.creatureAI[0].creatureType=OLD_TYPE_A;
    view.world.pc34F0209CurrentGroupThing=0x9000; /* full C04, cell2 */
    view.world.pc34F0209CurrentGroupPhase=DM1_G0380_PHASE_PARTY_1997;
    CHECK(read_type(&view.world,OLD_TYPE_A));
    CHECK(M11_GameView_LoadDm1SavePath(&view,argv[1],NULL));
    CHECK(view.world.things->rawThingData[THING_TYPE_GROUP]==oldPool);
    CHECK(view.world.things->groups[0].creatureType==OLD_TYPE_A);
    CHECK(view.world.pc34F0209CurrentGroupThing==0x9000);
    CHECK(view.world.pc34F0209CurrentGroupPhase==DM1_G0380_PHASE_PARTY_1997);
    CHECK(read_type(&view.world,OLD_TYPE_A));CHECK(!read_type(&view.world,NEW_TYPE_B));
    oldPool=view.world.things->rawThingData[THING_TYPE_GROUP];
    oldThing=view.world.pc34F0209CurrentGroupThing;
    oldPhase=view.world.pc34F0209CurrentGroupPhase;
    beforeFailedLoad=view.world;
    CHECK(!M11_GameView_LoadDm1OriginalPc34SaveBytes(&view,(const uint8_t *)"bad",3,NULL));
    CHECK(memcmp(&view.world,&beforeFailedLoad,sizeof(view.world))==0);
    CHECK(view.active&&view.sourceKind==M11_GAME_SOURCE_BUILTIN_CATALOG);
    CHECK(strcmp(view.sourceId,"dm1")==0);
    CHECK(view.world.things->rawThingData[THING_TYPE_GROUP]==oldPool);
    CHECK(view.world.pc34F0209CurrentGroupThing==oldThing);
    CHECK(view.world.pc34F0209CurrentGroupPhase==oldPhase);
    CHECK(read_type(&view.world,OLD_TYPE_A));
    M11_GameView_Shutdown(&view);
    CHECK(setup()); /* Actual F0881, not a save-provided session phase. */
    CHECK(M11_GameView_LoadDm1SavePath(&view,argv[1],NULL));
    CHECK(view.world.pc34F0209CurrentGroupThing==0);
    CHECK(view.world.pc34F0209CurrentGroupPhase==DM1_G0380_PHASE_BOOT_ZERO);
    M11_GameView_Shutdown(&view);
    CHECK(setup());strcpy(view.sourceId,"csb");
    view.world.pc34F0209CurrentGroupThing=0x9000;
    view.world.pc34F0209CurrentGroupPhase=DM1_G0380_PHASE_PARTY_1997;
    /* Shared builtin catalog must not carry the DM1 program receipt.
     * F0898 restores no transient G0380 fields, so memset yields UNBOUND,
     * not the DM1 F0881 BOOT phase. apply(carry0) must leave it untouched. */
    CHECK(M11_GameView_QuickLoad(&view));
    fprintf(stderr,"CSB shared-catalog loaded phase%u Thing%04x (deserialized transient fields, no DM1 carry)\n",view.world.pc34F0209CurrentGroupPhase,view.world.pc34F0209CurrentGroupThing);
    CHECK(view.world.pc34F0209CurrentGroupThing==0);
    CHECK(view.world.pc34F0209CurrentGroupPhase==DM1_G0380_PHASE_UNBOUND);
    M11_GameView_Shutdown(&view);
    CHECK(unlink(argv[1])==0);
    puts("PASS public M11 same-pool adoption/failure/fresh/CSB scope");
    return 0;
}
