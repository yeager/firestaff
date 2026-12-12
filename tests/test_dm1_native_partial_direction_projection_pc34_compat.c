/* Actual native queued F0217 and F0241/F0191 partial deaths. All source
 * groups/directions/HP/seed are cold declarations; no clock/AI/raw repairs. */
#include "dm1_v1_resident_tp_fixture.h"
#include "dm1_v1_f0267_group_physical_pc34_compat.h"
#include "dm1_pc34_door_square_native_timeline.h"
static ResidentTpFixture f;
static struct DungeonExplosion_Compat c15[4];
static unsigned char raw15[16];
static struct DungeonDoor_Compat door;
static unsigned char rawDoor[4];
static struct DungeonWeapon_Compat dagger;
static unsigned char rawDagger[4];
static DM1RuntimeContext_Compat context;
static struct TickResult_Compat result;
static int setup(int doorCase)
{
    RT_CHECK(rt_init(&f,0));
    /* Mummy10 for physical/door damage; Ghost8 for the cold TP case.
     * Both are authentic quarter-square source types with four E4 cells. */
    f.groups[0].creatureType=(unsigned char)(doorCase==2?8:10);
    f.groups[0].count=3;f.groups[0].cells=0xe4;f.groups[0].direction=DIR_EAST;
    for(int i=0;i<4;i++)f.groups[0].health[i]=(unsigned short)(i==1?1:1000);
    rt_group_raw(&f,0);
    f.maps[0].allowedCreatureTypes[0]=f.maps[1].allowedCreatureTypes[0]=f.groups[0].creatureType;
    f.world.party.mapX=f.world.party.mapY=0;f.world.party.champions[0].cell=0;
    f.world.party.champions[0].stamina.current=f.world.party.champions[0].stamina.maximum=500;
    f.world.party.champions[0].food=f.world.party.champions[0].water=1500;
    f.world.masterRng.seed=2;
    memset(c15,0,sizeof(c15));memset(raw15,0xff,sizeof(raw15));
    for(int i=0;i<4;i++){c15[i].next=THING_NONE;c15[i].type=127;c15[i].centered=1;c15[i].attack=255;}
    f.things.explosions=c15;f.things.explosionCount=f.things.thingCounts[15]=f.dungeon.header.thingCounts[15]=4;
    f.things.rawThingData[15]=raw15;
    if(doorCase==0) {
        /* Ordinary allocated C05 dagger, declared before real F0195.
         * F0212 takes ownership through C14.Slot; no manual floor owner. */
        memset(&dagger,0,sizeof(dagger));memset(rawDagger,0,sizeof(rawDagger));
        dagger.next=THING_ENDOFLIST;dagger.type=8;
        rt_word(rawDagger,dagger.next);rt_word(rawDagger+2,dagger.type);
        f.things.weapons=&dagger;
        f.things.weaponCount=f.things.thingCounts[5]=f.dungeon.header.thingCounts[5]=1;
        f.things.rawThingData[5]=rawDagger;
    }
    if(doorCase==1) {
        /* Source-loaded horizontal door in its first closing state, with
         * the actual C04 behind its C00 list owner. No fake damage receipt. */
        memset(&door,0,sizeof(door));door.next=THING_TYPE_GROUP<<10;door.button=1;
        rt_word(rawDoor,door.next);rt_word(rawDoor+2,1u<<6);
        f.things.doors=&door;f.things.doorCount=f.things.thingCounts[0]=f.dungeon.header.thingCounts[0]=1;
        f.things.rawThingData[0]=rawDoor;
        f.things.teleporterCount=f.things.thingCounts[1]=f.dungeon.header.thingCounts[1]=0;
        f.heads[0]=0;f.squares[0][4]=(DUNGEON_ELEMENT_DOOR<<5)|DUNGEON_SQUARE_MASK_THING_LIST|1;
    }
    if(doorCase==2) {
        /* Cold self-targeted, relative quarter-turn TP. The four live
         * directions must rotate from packed55, never from scalar1. */
        f.squares[0][4]|=8;
        f.tp.targetMapY=1;
        rt_word(f.rawTp+2,1|(1<<5)|(1<<10)|(3<<13));
    }
    RT_CHECK(F0859_LIFECYCLE_Init_Compat(&f.world.lifecycle,&f.world.party));
    RT_CHECK(F0196_DM1_GROUP_InitializeActiveGroups_Compat(&f.world));
    RT_CHECK(F0730_TIMELINE_InitNativePC34_Compat(&f.world.timeline,100,32));
    memset(&result,0,sizeof(result));
    RT_CHECK(F0195_DM1_GROUP_AddAllActiveGroupsWithResult_Compat(&f.world,&result)==1);
    RT_CHECK(f.world.pc34ActiveGroupSourceSlotValid[0]&&f.world.pc34ActiveGroupSourceSlot[0]==0&&
        f.rawGroups[5]==0&&f.groups[0].direction==DIR_EAST&&
        ((rt_read(f.rawGroups+14)>>8)&3)==DIR_EAST&&
        f.world.pc34ActiveGroupDirections[0]==0x55&&f.world.creatureAI[0].groupDirection==DIR_EAST);
    memset(&context,0,sizeof(context));context.leaderHandThing=THING_NONE;
    context.projectileSourceProfileBound=1;context.projectileSourceProfile=DM1_F0216_SOURCE_PC34;
    return 1;
}
static int source_phase(void)
{
    struct TickInput_Compat input={0};input.command=CMD_NONE;
    memset(&result,0,sizeof(result));result.preTick=f.world.gameTick;
    RT_CHECK(F0884_ORCH_ApplySourceFrameCommand_Compat(&f.world,&input,&result)==ORCH_OK);
    RT_CHECK(F0884_ORCH_EndSourceInputPhaseWithContext_Compat(
        &f.world,&result,NULL,NULL,NULL,&context)==ORCH_OK);
    return 1;
}
static int coherent_partial(const char *owner,int reaction)
{
    int reactions=0,physical=-1;struct DM1_Event_V1 source;struct TimelineEvent_Compat payload;
    fprintf(stderr,"PARTIAL_DIR %s T%u fault%d count%d cells%02x AIcells%02x scalar%d packed%02x stored%d rawStored%d\n",
        owner,f.world.gameTick,f.world.pc34NativeTimelineFault,f.groups[0].count,f.groups[0].cells,
        f.world.creatureAI[0].groupCells,f.world.creatureAI[0].groupDirection,
        f.world.pc34ActiveGroupDirections[0],f.groups[0].direction,(rt_read(f.rawGroups+14)>>8)&3);
    RT_CHECK(!f.world.pc34NativeTimelineFault&&f.groups[0].count==2&&
        ((rt_read(f.rawGroups+14)>>5)&3)==2&&f.groups[0].cells==0x38&&
        f.world.creatureAI[0].groupCells==f.groups[0].cells&&
        f.world.pc34ActiveGroupDirections[0]==0x55&&f.world.creatureAI[0].groupDirection==DIR_EAST&&
        f.groups[0].direction==DIR_EAST&&((rt_read(f.rawGroups+14)>>8)&3)==DIR_EAST&&
        f.rawGroups[5]==0&&f.world.pc34ActiveGroupSourceSlot[0]==0&&
        f.world.pc34ActiveGroupHistory[0].valid&&f.world.pc34ActiveGroupHistory[0].groupThingIndex==0);
    /* Source keeps the retired fourth HP lane stale. Do not clear/repair it. */
    for(int i=0;i<4;i++)RT_CHECK(rt_read(f.rawGroups+6+2*i)==f.groups[0].health[i]);
    for(int first=0;F0732_TIMELINE_NativeNextSlot_Compat(&f.world.timeline,first,&physical,&source,&payload);first=physical+1)
        reactions+=source.type==reaction&&payload.kind==TIMELINE_EVENT_CREATURE_REACTION&&payload.aux0==0;
    RT_CHECK(reactions==1&&F0729a_TIMELINE_ValidateNativePC34_Compat(&f.world.timeline));
    /* Genuine open100/101 phases retain the pending source C37/reaction;
     * their order and direction changes are owned by the real dispatcher. */
    RT_CHECK(source_phase()&&source_phase()&&!f.world.pc34NativeTimelineFault);
    return 1;
}
static int projectile_partial(void)
{
    struct ProjectileCreateInput_Compat launch={0};
    DM1_F0267GroupPhysicalRequestPc34 move={0};int slot=-1,sourceReturn=-1;
    RT_CHECK(setup(0));
    launch.category=PROJECTILE_CATEGORY_KINETIC;launch.subtype=PROJECTILE_SUBTYPE_KINETIC_ARROW;
    launch.ownerKind=PROJECTILE_OWNER_CHAMPION;launch.ownerIndex=0;launch.mapIndex=0;
    launch.mapX=launch.mapY=1;launch.cell=1;launch.direction=DIR_EAST;
    launch.kineticEnergy=72;launch.attack=44;launch.stepEnergy=3;launch.currentTick=100;
    launch.associatedThing=THING_TYPE_WEAPON<<10;launch.attackTypeCode=COMBAT_ATTACK_BLUNT;
    RT_CHECK(F0212_ORCH_CreateSourceProjectile_Compat(&f.world,&launch,&slot)&&slot==0);
    /* F0267's real source-square F0266 precheck invokes bound F0217 on
     * the still-queued actual C49. No event is popped or retimed by test. */
    move.groupThing=THING_TYPE_GROUP<<10;move.sourceMapX=move.sourceMapY=1;
    move.destinationMapX=move.destinationMapY=1;
    memset(&result,0,sizeof(result));
    RT_CHECK(F0267_DM1_GROUP_MovePhysicalWithContext_Compat(&f.world,&move,&result,&context,&sourceReturn));
    RT_CHECK(sourceReturn==0&&f.c14.next==THING_NONE&&rt_read(f.rawC14)==THING_NONE);
    RT_CHECK(coherent_partial("queued-F0217",DM1_EVENT_REACTION_HIT_BY_PROJECTILE));
    return 1;
}
static int door_partial(void)
{
    struct TimelineEvent_Compat event={0};
    RT_CHECK(setup(1));
    event.kind=TIMELINE_EVENT_DOOR_ANIMATE;event.fireAtTick=100;
    event.mapX=event.mapY=1;event.aux0=-1;event.aux1=DM1_EFFECT_CLEAR;
    RT_CHECK(F0890i_ORCH_ScheduleEventWithC14Rebase_Compat(&f.world,&event));
    memset(&result,0,sizeof(result));
    RT_CHECK(F0887_ORCH_DispatchTimelineEventsWithContext_Compat(&f.world,&result,&context)==1);
    RT_CHECK(coherent_partial("actual-F0241-F0191",DM1_EVENT_REACTION_DANGER_ON_SQUARE));
    return 1;
}
static int teleporter_rotation(void)
{
    DM1_F0267GroupPhysicalRequestPc34 move={0};int sourceReturn=-1;
    RT_CHECK(setup(2));
    move.groupThing=THING_TYPE_GROUP<<10;
    move.sourceMapX=move.sourceMapY=move.destinationMapX=move.destinationMapY=1;
    memset(&result,0,sizeof(result));
    RT_CHECK(F0267_DM1_GROUP_MovePhysicalWithContext_Compat(
        &f.world,&move,&result,&context,&sourceReturn));
    RT_CHECK(!f.world.pc34NativeTimelineFault&&f.groups[0].count==3&&
        f.world.pc34ActiveGroupDirections[0]==0xaa&&
        f.world.creatureAI[0].groupDirection==DIR_SOUTH&&
        f.groups[0].direction==DIR_EAST&&((rt_read(f.rawGroups+14)>>8)&3)==DIR_EAST&&
        f.groups[0].cells==0x39&&f.world.creatureAI[0].groupCells==0x39&&
        f.world.pc34ActiveGroupSourceSlotValid[0]&&
        f.world.pc34ActiveGroupSourceSlot[0]==0&&f.rawGroups[5]==0&&
        F0729a_TIMELINE_ValidateNativePC34_Compat(&f.world.timeline));
    for(int i=0;i<4;i++)RT_CHECK(f.groups[0].health[i]==(i==1?1:1000)&&
        rt_read(f.rawGroups+6+2*i)==f.groups[0].health[i]);
    return 1;
}
int main(void)
{
    if(!projectile_partial()||!door_partial()||!teleporter_rotation())return 1;
    puts("PASS native partial projectile/door packed direction and scalar projection");return 0;
}
