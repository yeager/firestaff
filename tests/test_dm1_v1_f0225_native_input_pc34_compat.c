/* Native compact/raw/typed fixtures, no original-media claim.
 * Link with the real compact list reader/linker and source C15 producer.
 * No substitutes for F0511/F0512/F0514/F0887 are defined here. */
#include "dm1_v1_f0225_native_input_pc34_compat.h"
#include "memory_tick_orchestrator_pc34_compat.h"
#include "dm1_v1_endgame_system_pc34_compat.h"
#include <stdio.h>
#include <string.h>

#define CHECK(c) do { if(!(c)) { fprintf(stderr,"FAIL %s:%d: %s\n",__func__,__LINE__,#c);return 0; } } while(0)
#define CHAOS_THING ((unsigned short)(THING_TYPE_GROUP<<10))
#define JUNK_COUNT 70
struct Fixture {
    struct GameWorld_Compat world;
    struct DungeonDatState_Compat dungeon;
    struct DungeonThings_Compat things;
    struct DungeonMapDesc_Compat map;
    struct DungeonMapTiles_Compat tile;
    struct DungeonGroup_Compat group;
    struct DungeonExplosion_Compat c15[4];
    struct DungeonJunk_Compat junk[JUNK_COUNT];
    unsigned char squares[9],rawGroup[16],rawC15[16],rawJunk[4*JUNK_COUNT];
    unsigned short sft[9],columns[3];
};
static struct Fixture f,before;
static void word(unsigned char *p,unsigned short n)
{ p[0]=(unsigned char)n;p[1]=(unsigned char)(n>>8); }
static int setup(int chaosX,int chaosY,int linkChaos)
{
    memset(&f,0,sizeof(f));
    CHECK(F0881_WORLD_InitDefault_Compat(&f.world,1));
    f.world.party.mapIndex=-1;f.world.partyMapIndex=-1;
    f.world.gameTick=100;
    f.world.dungeon=&f.dungeon;f.world.things=&f.things;
    f.dungeon.loaded=f.dungeon.tilesLoaded=f.things.loaded=1;
    f.dungeon.header.mapCount=1;f.map.width=f.map.height=3;
    f.dungeon.maps=&f.map;f.dungeon.tiles=&f.tile;
    f.tile.squareData=f.squares;f.tile.squareCount=9;
    memset(f.squares,DUNGEON_ELEMENT_CORRIDOR<<5,sizeof(f.squares));
    f.dungeon.dungeonColumnCount=3;
    f.dungeon.columnsCumulativeSquareFirstThingCount=f.columns;
    f.dungeon.header.squareFirstThingCount=9;
    f.things.squareFirstThingCount=9;f.things.squareFirstThings=f.sft;
    for(int i=0;i<9;i++)f.sft[i]=THING_NONE;
    f.things.groups=&f.group;f.things.groupCount=1;
    f.things.rawThingData[THING_TYPE_GROUP]=f.rawGroup;
    f.things.thingCounts[THING_TYPE_GROUP]=1;
    f.group.next=f.group.slot=THING_ENDOFLIST;
    f.group.creatureType=DM1_CREATURE_LORD_CHAOS_ID;
    f.group.health[0]=100;
    word(f.rawGroup,f.group.next);word(f.rawGroup+2,f.group.slot);
    f.rawGroup[4]=f.group.creatureType;word(f.rawGroup+6,100);
    f.things.explosions=f.c15;f.things.explosionCount=4;
    f.things.rawThingData[THING_TYPE_EXPLOSION]=f.rawC15;
    f.things.thingCounts[THING_TYPE_EXPLOSION]=4;
    memset(f.rawC15,0xff,sizeof(f.rawC15));
    for(int i=0;i<4;i++)f.c15[i].next=THING_NONE;
    f.things.junks=f.junk;f.things.junkCount=JUNK_COUNT;
    f.things.rawThingData[THING_TYPE_JUNK]=f.rawJunk;
    f.things.thingCounts[THING_TYPE_JUNK]=JUNK_COUNT;
    for(int i=0;i<JUNK_COUNT;i++){
        f.junk[i].next=THING_ENDOFLIST;
        word(f.rawJunk+4*i,THING_ENDOFLIST);
    }
    if(linkChaos)CHECK(F0514_DUNGEON_LinkThingToList_Compat(
        &f.dungeon,&f.things,CHAOS_THING,THING_ENDOFLIST,0,chaosX,chaosY));
    return 1;
}
static int cage(int x,int y,int cell)
{
    struct ExplosionCreateInput_Compat input;
    memset(&input,0,sizeof(input));
    input.explosionType=C050_EXPLOSION_FLUXCAGE;input.attack=255;
    input.mapIndex=0;input.mapX=x;input.mapY=y;input.cell=cell;
    input.currentTick=(int)f.world.gameTick;
    CHECK(F0887_ORCH_CreateSourceExplosion_Compat(&f.world,&input,cell));
    CHECK(F0511_DUNGEON_GetSquareFirstThing_Compat(
        &f.dungeon,&f.things,0,x,y)!=THING_ENDOFLIST);
    return 1;
}
static int read_checked(int x,int y,int success,DM1_F0225NativeInputPc34 *result)
{
    DM1_F0225NativeInputPc34 out,sentinel;
    memset(&out,0xa5,sizeof(out));memcpy(&sentinel,&out,sizeof(out));
    memcpy(&before,&f,sizeof(f));
    int rc=DM1_F0225_ReadNativeInputPc34(&f.dungeon,&f.things,0,x,y,&out);
    /* Covers every reachable fixture allocation, pointers, pools, queue,
     * runtime-only mirrors, RNG and world scalars, including failure paths. */
    CHECK(memcmp(&f,&before,sizeof(f))==0);
    CHECK(rc==success);
    if(!success)CHECK(memcmp(&out,&sentinel,sizeof(out))==0);
    if(result)memcpy(result,&out,sizeof(out));
    return 1;
}
static int native_cage_without_runtime_mirror(void)
{
    DM1_F0225NativeInputPc34 out;
    CHECK(setup(1,1,1));CHECK(cage(0,1,2));
    CHECK(f.world.timeline.count==1);
    /* The real producer published native compact C15/typed/raw and C25.
     * Remove only the host mirror in this RAM fixture before the read. */
    memset(&f.world.explosions,0,sizeof(f.world.explosions));
    CHECK(read_checked(1,1,1,&out));CHECK(out.chaosThing==CHAOS_THING);
    CHECK(out.nativeCages[0]==1);
    for(int i=0;i<4;i++)CHECK(out.sourceAllowed[i]==1);
    for(int i=1;i<4;i++)CHECK(out.nativeCages[i]==0);
    return 1;
}
static int host_only_cage_is_ignored(void)
{
    DM1_F0225NativeInputPc34 out;struct ExplosionCreateInput_Compat input;
    struct TimelineEvent_Compat event;int slot=-1;
    CHECK(setup(1,1,1));memset(&input,0,sizeof(input));
    input.explosionType=C050_EXPLOSION_FLUXCAGE;input.attack=255;
    input.mapIndex=0;input.mapX=0;input.mapY=1;input.cell=2;input.currentTick=100;
    /* Real low-level host producer deliberately has no native C15 owner. */
    CHECK(F0821_EXPLOSION_Create_Compat(&input,&f.world.explosions,&slot,&event));
    CHECK(slot>=0);CHECK(F0511_DUNGEON_GetSquareFirstThing_Compat(
        &f.dungeon,&f.things,0,0,1)==THING_ENDOFLIST);
    CHECK(read_checked(1,1,1,&out));CHECK(out.chaosThing==CHAOS_THING);
    for(int i=0;i<4;i++)CHECK(out.nativeCages[i]==0);
    return 1;
}
static int source_element_admission(void)
{
    DM1_F0225NativeInputPc34 out;
    CHECK(setup(1,1,1));
    f.squares[0*3+1]=(DUNGEON_ELEMENT_DOOR<<5)|4; /* Fully closed. */
    f.squares[2*3+1]=(DUNGEON_ELEMENT_FAKEWALL<<5)|4; /* Open fake wall. */
    f.squares[1*3+0]=DUNGEON_ELEMENT_STAIRS<<5;
    f.squares[1*3+2]=DUNGEON_ELEMENT_WALL<<5;
    CHECK(cage(0,1,0));CHECK(cage(2,1,1));
    CHECK(read_checked(1,1,1,&out));
    CHECK(out.sourceAllowed[0]==1&&out.nativeCages[0]==1);
    CHECK(out.sourceAllowed[1]==0&&out.nativeCages[1]==1);
    CHECK(out.sourceAllowed[2]==0&&out.nativeCages[2]==0);
    CHECK(out.sourceAllowed[3]==0&&out.nativeCages[3]==0);
    return 1;
}
static int boundary_is_denied_wall(void)
{
    DM1_F0225NativeInputPc34 out;
    CHECK(setup(0,0,1));CHECK(read_checked(0,0,1,&out));
    CHECK(out.chaosThing==CHAOS_THING);
    CHECK(out.sourceAllowed[0]==0&&out.sourceAllowed[2]==0);
    CHECK(out.sourceAllowed[1]==1&&out.sourceAllowed[3]==1);
    for(int i=0;i<4;i++)CHECK(out.nativeCages[i]==0);
    return 1;
}
static int no_chaos_is_success(void)
{
    DM1_F0225NativeInputPc34 out;
    CHECK(setup(1,1,0));CHECK(cage(0,1,0));
    CHECK(read_checked(1,1,1,&out));CHECK(out.chaosThing==THING_NONE);
    for(int i=0;i<4;i++)CHECK(out.nativeCages[i]==0&&out.sourceAllowed[i]==0);
    /* A real coherent non-Chaos C04 is also a valid F0222 miss. */
    f.group.creatureType=15;f.rawGroup[4]=15;
    CHECK(F0514_DUNGEON_LinkThingToList_Compat(
        &f.dungeon,&f.things,CHAOS_THING,THING_ENDOFLIST,0,1,1));
    CHECK(read_checked(1,1,1,&out));CHECK(out.chaosThing==THING_NONE);
    return 1;
}
static int malformed_group_is_not_no_chaos(void)
{
    CHECK(setup(1,1,1));f.group.health[0]++;
    CHECK(read_checked(1,1,0,NULL));
    CHECK(setup(1,1,1));f.group.next=THING_NONE;
    CHECK(read_checked(1,1,0,NULL));
    CHECK(setup(1,1,1));word(f.rawGroup,CHAOS_THING);f.group.next=CHAOS_THING;
    CHECK(read_checked(1,1,0,NULL)); /* Coherent Next but cyclic owner. */
    return 1;
}
static int second_list_failure_keeps_output_atomic(void)
{
    CHECK(setup(1,1,1));CHECK(cage(0,1,0));CHECK(cage(2,1,1));
    unsigned short east=F0511_DUNGEON_GetSquareFirstThing_Compat(
        &f.dungeon,&f.things,0,2,1);int i=THING_GET_INDEX(east);
    f.c15[i].attack++; /* West was valid and already fills local result. */
    CHECK(read_checked(1,1,0,NULL));
    CHECK(setup(1,1,1));CHECK(cage(0,1,0));CHECK(cage(2,1,1));
    east=F0511_DUNGEON_GetSquareFirstThing_Compat(&f.dungeon,&f.things,0,2,1);
    f.c15[THING_GET_INDEX(east)].next=THING_NONE;
    CHECK(read_checked(1,1,0,NULL));
    return 1;
}
static int cross_square_alias_is_rejected(void)
{
    CHECK(setup(1,1,1));CHECK(cage(0,1,0));CHECK(cage(2,1,1));
    unsigned short west=F0511_DUNGEON_GetSquareFirstThing_Compat(
        &f.dungeon,&f.things,0,0,1);
    int eastIndex=F0510_DUNGEON_GetSquareFirstThingIndex_Compat(&f.dungeon,0,2,1);
    CHECK(eastIndex>=0&&eastIndex<9);
    f.sft[eastIndex]=(unsigned short)(west^0xc000u); /* Same bare owner, different cell. */
    CHECK(read_checked(1,1,0,NULL));
    return 1;
}
static int valid_chain_longer_than_64(void)
{
    DM1_F0225NativeInputPc34 out;
    CHECK(setup(1,1,0));
    for(int i=0;i<JUNK_COUNT;i++)CHECK(F0514_DUNGEON_LinkThingToList_Compat(
        &f.dungeon,&f.things,(unsigned short)((THING_TYPE_JUNK<<10)|i),
        THING_ENDOFLIST,0,1,1));
    CHECK(F0514_DUNGEON_LinkThingToList_Compat(
        &f.dungeon,&f.things,CHAOS_THING,THING_ENDOFLIST,0,1,1));
    CHECK(cage(0,1,2));
    CHECK(F0511_DUNGEON_GetSquareFirstThing_Compat(
        &f.dungeon,&f.things,0,1,1)==(THING_TYPE_JUNK<<10));
    CHECK(read_checked(1,1,1,&out));
    CHECK(out.chaosThing==CHAOS_THING&&out.nativeCages[0]==1);
    return 1;
}
static int center_c15_payload_is_validated(void)
{
    DM1_F0225NativeInputPc34 out;
    CHECK(setup(1,1,1));CHECK(cage(1,1,0));
    CHECK(read_checked(1,1,1,&out));
    CHECK(out.chaosThing==CHAOS_THING);
    for(int i=0;i<4;i++)CHECK(out.nativeCages[i]==0);
    f.c15[0].attack++;
    CHECK(read_checked(1,1,0,NULL));
    return 1;
}
static int neighbor_chain_longer_than_64(void)
{
    DM1_F0225NativeInputPc34 out;
    CHECK(setup(1,1,1));
    for(int i=0;i<JUNK_COUNT;i++)CHECK(F0514_DUNGEON_LinkThingToList_Compat(
        &f.dungeon,&f.things,(unsigned short)((THING_TYPE_JUNK<<10)|i),
        THING_ENDOFLIST,0,0,1));
    CHECK(cage(0,1,2));
    CHECK(read_checked(1,1,1,&out));
    CHECK(out.chaosThing==CHAOS_THING&&out.nativeCages[0]==1);
    return 1;
}
static int invalid_compact_shape_is_atomic(void)
{
    CHECK(setup(1,1,1));f.columns[2]++;
    CHECK(read_checked(1,1,0,NULL));
    CHECK(setup(1,1,1));f.dungeon.header.squareFirstThingCount=8;
    CHECK(read_checked(1,1,0,NULL));
    CHECK(setup(1,1,1));f.map.width=33;
    CHECK(read_checked(1,1,0,NULL));
    return 1;
}
int main(void)
{
    int passed=0,failed=0;
#define RUN(test) do { if(test()){++passed;puts("PASS " #test);}else ++failed; } while(0)
    RUN(native_cage_without_runtime_mirror);
    RUN(host_only_cage_is_ignored);
    RUN(source_element_admission);
    RUN(boundary_is_denied_wall);
    RUN(no_chaos_is_success);
    RUN(malformed_group_is_not_no_chaos);
    RUN(second_list_failure_keeps_output_atomic);
    RUN(cross_square_alias_is_rejected);
    RUN(valid_chain_longer_than_64);
    RUN(center_c15_payload_is_validated);
    RUN(neighbor_chain_longer_than_64);
    RUN(invalid_compact_shape_is_atomic);
#undef RUN
    printf("F0225 native input: %d passed, %d failed\n",passed,failed);
    return failed?1:0;
}
