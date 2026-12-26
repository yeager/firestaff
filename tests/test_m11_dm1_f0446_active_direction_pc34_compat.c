/* Constructed actual FUSE/F0445/F0446 step1, not original-media END proof.
 * Reuse the public F0225 fixture's source-table types and helpers only. */
#define main retained_f0225_native_owner_main
#include "test_m11_dm1_f0225_native_owner_pc34_compat.c"
#undef main
static unsigned char framebuffer[320*200];
static int active_direction_case(void)
{
    struct TickResult_Compat boot={0};
    unsigned char storedBefore[2];
    int made=0;
    memset(&f,0,sizeof(f));M11_GameView_Init(&f.view);f.view.active=1;
    memcpy(f.view.bootAssetMd5,"fa6b1aa29e191418713bf2cda93d962e",33);
    f.view.sourceKind=M11_GAME_SOURCE_DIRECT_DUNGEON;memcpy(f.view.sourceId,"dm1",4);
    DM1_V1_VBlankTiming_ConfigurePc34(&f.view.vblankTiming);
    f.view.world.gameTick=41;f.view.world.masterRng.seed=2;
    f.view.world.dungeon=&f.dungeon;f.view.world.things=&f.things;f.view.world.ownsDungeon=0;
    f.view.world.party.mapIndex=f.view.world.partyMapIndex=0;f.view.world.newPartyMapIndex=-1;
    f.view.world.party.mapX=f.view.world.party.mapY=2;f.view.world.party.direction=0;
    f.view.world.party.championCount=1;
    struct ChampionState_Compat *hero=f.view.world.party.champions;
    hero->present=1;hero->hp.current=hero->hp.maximum=100;
    hero->stamina.current=hero->stamina.maximum=100;
    hero->food=hero->water=-1;hero->actionIndex=255;memcpy(hero->name,"HALK",5);
    for(int i=0;i<CHAMPION_SLOT_COUNT;i++)hero->inventory[i]=THING_NONE;
    f.dungeon.loaded=f.dungeon.tilesLoaded=f.things.loaded=1;f.dungeon.header.mapCount=1;
    f.dungeon.maps=&f.map;f.dungeon.tiles=&f.tiles;
    f.map.width=f.map.height=5;f.map.creatureTypeCount=1;f.map.allowedCreatureTypes[0]=DM1_CREATURE_LORD_CHAOS_ID;
    f.tiles.squareData=f.squares;f.tiles.squareCount=25;memset(f.squares,DUNGEON_ELEMENT_CORRIDOR<<5,25);
    f.dungeon.columnsCumulativeSquareFirstThingCount=f.columns;f.dungeon.dungeonColumnCount=5;
    for(int i=0;i<20;i++)f.sft[i]=THING_NONE;
    f.things.squareFirstThings=f.sft;f.things.squareFirstThingCount=f.dungeon.header.squareFirstThingCount=20;
    f.things.groups=f.groups;f.things.groupCount=f.things.thingCounts[4]=f.dungeon.header.thingCounts[4]=1;
    f.things.rawThingData[4]=f.rawGroup;
    f.groups[0].next=f.groups[0].slot=THING_ENDOFLIST;
    f.groups[0].creatureType=DM1_CREATURE_LORD_CHAOS_ID;
    f.groups[0].cells=255;f.groups[0].direction=DIR_EAST;f.groups[0].health[0]=10000;
    word(f.rawGroup,THING_ENDOFLIST);word(f.rawGroup+2,THING_ENDOFLIST);
    f.rawGroup[4]=DM1_CREATURE_LORD_CHAOS_ID;f.rawGroup[5]=255;word(f.rawGroup+14,1u<<8);
    for(int i=0;i<4;i++){if(i)f.groups[0].health[i]=(unsigned short)(40+i);word(f.rawGroup+6+2*i,f.groups[0].health[i]);}
    CHECK(F0514_DUNGEON_LinkThingToList_Compat(&f.dungeon,&f.things,thing(4,0),THING_ENDOFLIST,0,2,1),"cold physical Chaos owner");
    f.things.explosions=f.c15;f.things.explosionCount=f.things.thingCounts[15]=f.dungeon.header.thingCounts[15]=72;
    f.things.rawThingData[15]=f.rawC15;
    for(int i=0;i<72;i++){f.c15[i].next=THING_NONE;word(f.rawC15+4*i,THING_NONE);}
    CHECK(F0859_LIFECYCLE_Init_Compat(&f.view.world.lifecycle,&f.view.world.party),"real lifecycle admission");
    CHECK(F0196_DM1_GROUP_InitializeActiveGroups_Compat(&f.view.world)&&
        F0730_TIMELINE_InitNativePC34_Compat(&f.view.world.timeline,41,128)&&
        F0195_DM1_GROUP_AddAllActiveGroupsWithResult_Compat(&f.view.world,&boot)==1,"actual native F0195/C37 admission");
    CHECK(f.view.world.pc34ActiveGroupDirections[0]==1&&f.view.world.creatureAI[0].groupDirection==1&&
        f.rawGroup[5]==f.view.world.pc34ActiveGroupSourceSlot[0],"actual count0 East packed01/scalar1, no manufactured55");
    memcpy(storedBefore,f.rawGroup+14,2);
    CHECK(DM1_PC34_C24CreateFluxcage(&f.view.world,0,1,1,&made)&&made&&
        DM1_PC34_C24CreateFluxcage(&f.view.world,0,2,0,&made)&&made&&
        DM1_PC34_C24CreateFluxcage(&f.view.world,0,3,1,&made)&&made&&
        DM1_PC34_C24CreateFluxcage(&f.view.world,0,2,2,&made)&&made,"four actual native C24 cage births close FUSE");
    CHECK(M11_GameView_TriggerNonMeleeActionByIndex(&f.view,0,DM1_ACTION_FUSE)&&
        f.view.dm1Pc34F0446Phase==1&&f.view.dm1Pc34F0446Step==0,"actual FUSE starts first F0445 before setup");
    M11_GameView_Draw(&f.view,framebuffer,320,200);
    CHECK(f.view.dm1Pc34F0446Phase==2,"actual raster acknowledges first F0445");
    int pitCalls=0,pitRC=M11_GAME_INPUT_IGNORED;
    while(pitCalls<16&&f.view.dm1Pc34F0446Step==0&&f.view.dm1Pc34F0446Phase==2&&
          !f.view.world.pc34NativeTimelineFault) {
        pitRC=M11_GameView_AdvanceDm1Pc34EndgameClockMs(&f.view,55);
        ++pitCalls;
    }
    if(f.view.dm1Pc34F0446Step!=1||f.view.dm1Pc34F0446Phase!=1||f.view.world.pc34NativeTimelineFault) {
        fprintf(stderr,"POSTPIT calls%d rc%d step%d phase%d T%u now%u fault%d remaining%d updates%d vblank%d max%d stop%d PITacc%u VBLacc%u pitMode%d active%d paused%d won%d/%d queue%d/%d valid%d packed%02x scalar%d shields%d/%d/%d mirrors%d/%d/%d\n",
            pitCalls,pitRC,f.view.dm1Pc34F0446Step,f.view.dm1Pc34F0446Phase,
            f.view.world.gameTick,f.view.world.timeline.nowTick,f.view.world.pc34NativeTimelineFault,
            f.view.endgameFuseSequenceFrameReplayRemainingTicks,f.view.endgameFuseSequenceTotalUpdateTicks,
            f.view.vblankTiming.vblankCount,f.view.vblankTiming.maxVBlankCount,f.view.vblankTiming.stopWaitingForInput,
            f.view.vblankTiming.pc34PitAccumulatorMs,f.view.vblankTiming.vblankAccumulatorMs,
            f.view.vblankTiming.pc34PitInputWait,f.view.active,M11_GameView_IsPaused(&f.view),f.view.gameWon,f.view.world.gameWon,
            f.view.world.timeline.count,f.view.world.timeline.capacity,F0729a_TIMELINE_ValidateNativePC34_Compat(&f.view.world.timeline),
            f.view.world.pc34ActiveGroupDirections[0],f.view.world.creatureAI[0].groupDirection,
            f.view.world.magic.fireShieldDefense,f.view.world.magic.spellShieldDefense,f.view.world.magic.partyShieldDefense,
            f.view.world.lifecycle.status.partyFireShieldDefense,f.view.world.lifecycle.status.partySpellShieldDefense,
            f.view.world.lifecycle.status.partyShieldDefense);
    }
    CHECK(f.view.dm1Pc34F0446Step==1&&f.view.dm1Pc34F0446Phase==1&&!f.view.world.pc34NativeTimelineFault,
        "actual PIT clock invokes F0446 setup at second F0445 boundary");
    CHECK(f.view.world.pc34ActiveGroupDirections[0]==DIR_SOUTH&&
        f.view.world.creatureAI[0].groupDirection==DIR_SOUTH,"F0446 requested full packed02 and scalar2");
    CHECK(f.groups[0].direction==DIR_EAST&&!memcmp(storedBefore,f.rawGroup+14,2)&&
        f.rawGroup[5]==f.view.world.pc34ActiveGroupSourceSlot[0]&&
        f.view.world.pc34ActiveGroupSourceSlotValid[0]&&
        f.view.world.creatureAI[0].groupCells==255&&f.groups[0].count==0&&
        f.view.world.creatureAI[0].groupMapX==2&&f.view.world.creatureAI[0].groupMapY==1,
        "stored GROUP direction, actual ACTIVE alias, centered cells and pose preserved");
    for(int i=1;i<4;i++)CHECK(f.groups[0].health[i]==40+i&&
        (unsigned)(f.rawGroup[6+2*i]|((unsigned)f.rawGroup[7+2*i]<<8))==(unsigned)(40+i),"unused HP lanes untouched");
    /* The source retains L1428_ps_Group after setup. Move the physical
     * Thing between draws to distinguish its Type owner from the old square. */
    CHECK(F0515_DUNGEON_UnlinkThingFromList_Compat(&f.dungeon,&f.things,
        thing(4,0),THING_NONE,0,2,1),"unlink retained group");
    CHECK(F0514_DUNGEON_LinkThingToList_Compat(&f.dungeon,&f.things,
        thing(4,0),THING_ENDOFLIST,0,3,1),"relocate retained group");
    f.view.world.creatureAI[0].groupMapX=3;
    for(int frame=0;frame<16&&f.view.dm1Pc34F0446Step<8;frame++) {
        if(f.view.dm1Pc34F0446Phase==1) M11_GameView_Draw(&f.view,framebuffer,320,200);
        for(int pit=0;pit<16&&f.view.dm1Pc34F0446Phase==2;pit++)
            (void)M11_GameView_AdvanceDm1Pc34EndgameClockMs(&f.view,55);
        CHECK(f.view.dm1Pc34F0446Phase>0,"native sequence remains live");
    }
    CHECK(f.view.dm1Pc34F0446Step==8 &&
        f.groups[0].creatureType==DM1_CREATURE_LORD_ORDER_ID &&
        f.rawGroup[4]==DM1_CREATURE_LORD_ORDER_ID &&
        f.view.world.creatureAI[0].creatureType==DM1_CREATURE_LORD_ORDER_ID,
        "F0446 morph writes retained GROUP after physical relocation");
    M11_Audio_Shutdown(&f.view.audioState);return 1;
}
int main(void)
{
    if(!active_direction_case())return 1;
    puts("PASS actual native F0446 requested packed/scalar direction publication");return 0;
}
