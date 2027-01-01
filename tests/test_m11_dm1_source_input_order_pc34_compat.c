/* Public M11 ingress regression. All world declarations precede genuine
 * F0196/F0730/F0195 admission; no cooldown/clock/RNG repairs follow it. */
#include "dm1_v1_resident_tp_fixture.h"
#include "m11_game_view.h"
#include "dm1_v1_layout_zones_pc34_compat.h"
static ResidentTpFixture fixture;
static M11_GameViewState view;
static struct DungeonWeapon_Compat weapon;
static unsigned char rawWeapon[4],rawChest[8];
static struct DungeonContainer_Compat chest;
#define REQUIRE(c) do {if(!(c)){fprintf(stderr,"source input line%d GT%u pose%d,%d,%d queue%u fault%d\n",__LINE__,view.world.gameTick,view.world.party.mapX,view.world.party.mapY,view.world.party.direction,view.dm1V1MovementPipeline.commandQueue.count,view.world.pc34NativeTimelineFault);goto cleanup;}}while(0)
static int admitted_view_options_with_leader(int mode,M11_GameSourceKind kind,int partyCount,int candidate,int withChest,int heroDirection,int terminal,int leader)
{
    struct TickResult_Compat boot={0};
    RT_CHECK(rt_init(&fixture,0));
    memset(fixture.squares[0],DUNGEON_ELEMENT_CORRIDOR<<5,9);
    fixture.squares[0][4]=(DUNGEON_ELEMENT_TELEPORTER<<5)|DUNGEON_SQUARE_MASK_THING_LIST;
    fixture.tp.next=THING_ENDOFLIST;rt_word(fixture.rawTp,fixture.tp.next);
    fixture.groups[0].next=THING_NONE;
    memset(fixture.groups[0].health,0,sizeof(fixture.groups[0].health));rt_group_raw(&fixture,0);
    fixture.world.party.mapX=0;fixture.world.party.mapY=2;fixture.world.party.direction=DIR_NORTH;
    struct ChampionState_Compat *hero=&fixture.world.party.champions[0];
    F0600_CHAMPION_InitEmpty_Compat(hero);hero->present=1;hero->cell=0;hero->direction=heroDirection;
    memcpy(hero->name,"TEST",5);hero->hp.current=hero->hp.maximum=500;
    hero->stamina.current=hero->stamina.maximum=500;hero->food=hero->water=1500;
    for(int s=0;s<CHAMPION_ATTR_COUNT;s++)hero->attributes[s]=hero->attributeMaximums[s]=50;
    fixture.world.party.championCount=2;
    fixture.world.party.champions[1]=*hero;
    fixture.world.party.champions[1].cell=1;
    memset(&weapon,0,sizeof(weapon));weapon.next=THING_ENDOFLIST;weapon.type=8;
    rt_word(rawWeapon,weapon.next);rt_word(rawWeapon+2,weapon.type);
    fixture.things.weapons=&weapon;
    fixture.things.weaponCount=fixture.things.thingCounts[THING_TYPE_WEAPON]=1;
    fixture.dungeon.header.thingCounts[THING_TYPE_WEAPON]=1;
    fixture.things.rawThingData[THING_TYPE_WEAPON]=rawWeapon;
    hero->inventory[CHAMPION_SLOT_HAND_LEFT]=THING_TYPE_WEAPON<<10;
    if(withChest){
        memset(&chest,0,sizeof(chest));memset(rawChest,0,sizeof(rawChest));
        chest.next=chest.slot=THING_ENDOFLIST;
        rt_word(rawChest,chest.next);rt_word(rawChest+2,chest.slot);
        fixture.things.containers=&chest;
        fixture.things.containerCount=fixture.things.thingCounts[THING_TYPE_CONTAINER]=1;
        fixture.dungeon.header.thingCounts[THING_TYPE_CONTAINER]=1;
        fixture.things.rawThingData[THING_TYPE_CONTAINER]=rawChest;
        hero->inventory[CHAMPION_SLOT_ACTION_HAND]=THING_TYPE_CONTAINER<<10;
    }
    fixture.world.party.championCount=partyCount;
    if(partyCount==0){
        F0600_CHAMPION_InitEmpty_Compat(hero);
        F0600_CHAMPION_InitEmpty_Compat(&fixture.world.party.champions[1]);
        weapon.next=THING_NONE;rt_word(rawWeapon,weapon.next);
    }
    if(terminal==4){
        fixture.world.partyDead=1;fixture.world.party.activeChampionIndex=-1;
        hero->hp.current=fixture.world.party.champions[1].hp.current=0;
        hero->inventory[CHAMPION_SLOT_HAND_LEFT]=THING_NONE;
        weapon.next=THING_NONE;rt_word(rawWeapon,weapon.next);
    }else if(terminal)fixture.world.gameWon=1;
    /* MOUSESET.C F0069 selects HAND only for an actual leader. Declare
     * this owner cold, before lifecycle/native source admission. */
    if(terminal!=4)fixture.world.party.activeChampionIndex=leader;
    RT_CHECK(F0859_LIFECYCLE_Init_Compat(&fixture.world.lifecycle,&fixture.world.party));
    RT_CHECK(F0196_DM1_GROUP_InitializeActiveGroups_Compat(&fixture.world));
    RT_CHECK(F0730_TIMELINE_InitNativePC34_Compat(&fixture.world.timeline,100,16));
    RT_CHECK(F0195_DM1_GROUP_AddAllActiveGroupsWithResult_Compat(&fixture.world,&boot)==0);
    M11_GameView_Init(&view);view.active=1;view.world=fixture.world;view.world.ownsDungeon=0;
    view.sourceKind=kind;strcpy(view.sourceId,"dm1");
    strcpy(view.bootAssetMd5,"fa6b1aa29e191418713bf2cda93d962e");
    view.presentationMode=mode;
    view.candidateMirrorPanelActive=candidate;
    view.candidateMirrorOrdinal=candidate?0:-1;
    view.candidateMirrorPartyIndex=candidate?0:-1;
    DM1_V1_VBlankTiming_ConfigurePc34(&view.vblankTiming);
    if(terminal==4)view.partyDead=1;
    else if(terminal){
        view.gameWon=1;view.gameWonTick=view.world.gameTick;
        view.endgameCalledWithTrue=1;
        view.endgameFinalHandoffReady=terminal!=2;
        view.endgameF0444PresentationPhase=terminal==1?3:(terminal==3?2:(terminal==5?1:0));
        view.endgameRestartAllowed=terminal==3;
        if(terminal==2){view.dm1Pc34F0446Phase=1;view.endgameFuseSequenceDelayRemainingTicks=10;}
    }
    return 1;
}
static int admitted_view_options(int mode,M11_GameSourceKind kind,int partyCount,int candidate,int withChest,int heroDirection,int terminal)
{
    return admitted_view_options_with_leader(mode,kind,partyCount,candidate,withChest,heroDirection,terminal,-1);
}
static int admitted_view(int mode,M11_GameSourceKind kind)
{
    return admitted_view_options(mode,kind,2,0,0,DIR_NORTH,0);
}
#ifdef DM1_V1_TYPED_COMMAND_METADATA_PC34_COMPAT
static int held_weapon_owners(void)
{
    const unsigned short target=THING_TYPE_WEAPON<<10;
    int owners=M11_GameView_GetV1LeaderHandThing(&view)==target;
    for(int h=0;h<view.world.party.championCount;h++)
        for(size_t slot=0;slot<sizeof(view.world.party.champions[h].inventory)/sizeof(unsigned short);slot++)
            owners+=view.world.party.champions[h].inventory[slot]==target;
    for(int m=0;m<2;m++)for(int x=0;x<fixture.maps[m].width;x++)for(int y=0;y<fixture.maps[m].height;y++){
        unsigned short t=F0511_DUNGEON_GetSquareFirstThing_Compat(view.world.dungeon,view.world.things,m,x,y);
        int scanned=0;
        while(t!=THING_NONE&&t!=THING_ENDOFLIST&&scanned++<64){
            owners+=THING_GET_TYPE(t)==THING_TYPE_WEAPON&&THING_GET_INDEX(t)==0;
            t=F0512_DUNGEON_GetThingNext_Compat(view.world.things,t);
        }
        if(scanned>=64)return -1;
    }
    return owners;
}
static int release_case(int formation)
{
    int ok=0,x=0,y=0,w=0,h=0,tx=0,ty=0;
    if(!admitted_view(M12_PRESENTATION_V1_ORIGINAL,M11_GAME_SOURCE_BUILTIN_CATALOG))return 0;
    if(formation){
        DM1_V1_LayoutZoneRectPc34 source,target;
        REQUIRE(dm1_v1_champion_icon_rect_pc34(0,&source));
        REQUIRE(dm1_v1_champion_icon_rect_pc34(1,&target));
        x=source.x;y=source.y;tx=target.x;ty=target.y;
    }else{
        REQUIRE(M11_GameView_HandleInput(&view,M12_MENU_INPUT_CHAMPION_2_INVENTORY)!=M11_GAME_INPUT_IGNORED);
        REQUIRE(view.inventoryPanelActive);
        REQUIRE(M11_GameView_GetV1StatusHandSlotBoxZone(0,0,&x,&y,&w,&h));
        REQUIRE(M11_GameView_GetV1StatusHandSlotBoxZone(0,1,&tx,&ty,&w,&h));
    }
    REQUIRE(M11_GameView_HandlePointerButton(&view,x,y,DM1_V1_BUTTON_LEFT)!=M11_GAME_INPUT_IGNORED);
    if(formation) REQUIRE(view.dm1HeldChampionIconOrdinal==1);
    else REQUIRE(view.v1InventoryDragActive&&view.v1InventoryDragSourceSlotBox==0&&
        M11_GameView_GetV1LeaderHandThing(&view)==(THING_TYPE_WEAPON<<10)&&
        view.world.party.champions[0].inventory[CHAMPION_SLOT_HAND_LEFT]==THING_NONE);
    /* Five accepted semantic host presentation adapters occupy ordinary
     * capacity without changing party direction under a held icon. The
     * optional drop gets no reserved privilege; cleanup still does. */
    for(int i=0;i<5;i++)REQUIRE(DM1_V1_InputCommandQueue_EnqueueHostGameplayPc34Compat(
        &view.dm1V1MovementPipeline.commandQueue,M12_MENU_INPUT_MAP_TOGGLE));
    REQUIRE(M11_GameView_HandlePointerButtonRelease(&view,tx,ty,DM1_V1_BUTTON_LEFT)!=M11_GAME_INPUT_IGNORED);
    REQUIRE(view.dm1V1MovementPipeline.commandQueue.droppedFullCount==1);
    M11_GameView_DiscardDm1SourceInput(&view);
    REQUIRE(view.dm1V1MovementPipeline.commandQueue.count==1&&
        view.dm1V1MovementPipeline.commandQueue.commands[0].command==254);
    (void)M11_GameView_PollDm1SourceCommands(&view);
    REQUIRE(!view.world.pc34NativeTimelineFault&&!view.dm1V1MovementPipeline.commandQueue.count);
    if(formation){
        /* LEFT_UP is source254 even for a formation drag. Losing the
         * optional ordinary drop does not invent source129/restore. */
        REQUIRE(view.dm1HeldChampionIconOrdinal==1&&
            view.world.party.champions[0].cell==0&&view.world.party.champions[1].cell==1);
        REQUIRE(M11_GameView_HandlePointerMove(&view,100,50)!=M11_GAME_INPUT_IGNORED);
        REQUIRE(!view.dm1HeldChampionIconOrdinal&&!view.dm1V1MovementPipeline.commandQueue.count&&
            view.world.party.champions[0].cell==0&&view.world.party.champions[1].cell==1);
    }
    else REQUIRE(!view.v1InventoryDragActive&&M11_GameView_GetV1LeaderHandThing(&view)==(THING_TYPE_WEAPON<<10)&&
        view.world.party.champions[0].inventory[CHAMPION_SLOT_HAND_LEFT]==THING_NONE&&
        view.world.party.champions[0].inventory[CHAMPION_SLOT_HAND_RIGHT]==THING_NONE);
    ok=1;
cleanup:
    view.world.ownsDungeon=0;M11_GameView_Shutdown(&view);
    return ok;
}
static int gated_bound_event_case(void)
{
    int ok=0;
    DM1_V1_LayoutZoneRectPc34 icon;
    if(!admitted_view_options_with_leader(M12_PRESENTATION_V1_ORIGINAL,
        M11_GAME_SOURCE_BUILTIN_CATALOG,2,0,0,DIR_NORTH,0,0))return 0;
    REQUIRE(view.world.party.activeChampionIndex==0&&view.world.party.championCount==2&&
        M11_GameView_GetV1LeaderHandThing(&view)==THING_NONE);
    REQUIRE(dm1_v1_champion_icon_rect_pc34(0,&icon));
    REQUIRE(M11_GameView_HandlePointerButton(&view,icon.x,icon.y,DM1_V1_BUTTON_LEFT)!=M11_GAME_INPUT_IGNORED);
    REQUIRE(view.dm1HeldChampionIconOrdinal==1&&view.dm1SourceMouseBound.active&&
        view.dm1SourceMouseBound.event==33);
    REQUIRE(M11_GameView_HandleInput(&view,M12_MENU_INPUT_UP)!=M11_GAME_INPUT_IGNORED);
    REQUIRE(view.world.party.mapY==1&&view.dm1V1MovementPipeline.disabledMovementTicks>0);
    (void)M11_GameView_HandleInput(&view,M12_MENU_INPUT_UP);
    REQUIRE(view.dm1V1MovementPipeline.commandQueue.count==1&&
        view.dm1V1MovementPipeline.commandQueue.commands[0].command==3);
    unsigned tick=view.world.gameTick;
    (void)M11_GameView_HandlePointerMove(&view,100,50);
    REQUIRE(view.dm1V1MovementPipeline.commandQueue.count==2&&
        view.dm1V1MovementPipeline.commandQueue.commands[1].command==129&&
        view.dm1SourceMouseBound.event==32&&view.pointerX==100&&view.pointerY==50);
    (void)M11_GameView_HandlePointerMove(&view,110,60);
    (void)M11_GameView_HandlePointerMove(&view,120,70);
    REQUIRE(view.dm1V1MovementPipeline.commandQueue.count==2&&view.pointerX==120&&view.pointerY==70);
    /* A REAL G2052 region crossing fires C32, rearms the held-icon C33
     * box, and legitimately emits another129 at this outside point. */
    (void)M11_GameView_HandlePointerMove(&view,230,50);
    REQUIRE(view.dm1V1MovementPipeline.commandQueue.count==3&&
        view.dm1V1MovementPipeline.commandQueue.commands[2].command==129&&
        view.dm1SourceMouseBound.event==32&&view.dm1SourceMouseBound.box[0]==224);
    (void)M11_GameView_HandlePointerMove(&view,240,60);
    REQUIRE(view.dm1V1MovementPipeline.commandQueue.count==3);
    REQUIRE(M11_GameView_HandlePointerButtonRelease(&view,240,60,DM1_V1_BUTTON_LEFT)!=M11_GAME_INPUT_IGNORED);
    REQUIRE(view.dm1V1MovementPipeline.commandQueue.count==4&&
        view.dm1V1MovementPipeline.commandQueue.commands[3].command==254&&
        view.dm1HeldChampionIconOrdinal==1&&view.world.gameTick==tick);
    for(int i=0;i<64&&view.dm1V1MovementPipeline.commandQueue.count;i++){
        (void)M11_GameView_AdvanceIdleTick(&view);
        REQUIRE(!view.world.pc34NativeTimelineFault);
    }
    REQUIRE(!view.dm1V1MovementPipeline.commandQueue.count&&!view.dm1HeldChampionIconOrdinal&&
        view.world.party.mapX==0&&view.world.party.mapY==0&&
        view.world.party.champions[0].cell==0&&view.world.party.champions[1].cell==1);
    ok=1;
cleanup:
    view.world.ownsDungeon=0;M11_GameView_Shutdown(&view);
    return ok;
}
static int gated_arrow_bound_event_case(void)
{
    int ok=0;
    DM1_V1_LayoutZoneRectPc34 icon;
    if(!admitted_view(M12_PRESENTATION_V1_ORIGINAL,M11_GAME_SOURCE_BUILTIN_CATALOG))return 0;
    /* F0069: empty hand + no leader means ARROW. F0781:721-724 then
     * does not install G2052's normal C32 region after the actual C33. */
    REQUIRE(view.world.party.activeChampionIndex==-1&&view.world.party.championCount==2&&
        M11_GameView_GetV1LeaderHandThing(&view)==THING_NONE);
    REQUIRE(dm1_v1_champion_icon_rect_pc34(0,&icon));
    REQUIRE(M11_GameView_HandlePointerButton(&view,icon.x,icon.y,DM1_V1_BUTTON_LEFT)!=M11_GAME_INPUT_IGNORED);
    REQUIRE(view.dm1HeldChampionIconOrdinal==1&&view.dm1SourceMouseBound.active&&
        view.dm1SourceMouseBound.event==33);
    REQUIRE(M11_GameView_HandleInput(&view,M12_MENU_INPUT_UP)!=M11_GAME_INPUT_IGNORED);
    REQUIRE(view.world.party.mapY==1&&view.dm1V1MovementPipeline.disabledMovementTicks>0);
    (void)M11_GameView_HandleInput(&view,M12_MENU_INPUT_UP);
    REQUIRE(view.dm1V1MovementPipeline.commandQueue.count==1&&
        view.dm1V1MovementPipeline.commandQueue.commands[0].command==3);
    unsigned tick=view.world.gameTick;
    (void)M11_GameView_HandlePointerMove(&view,100,50);
    REQUIRE(view.dm1V1MovementPipeline.commandQueue.count==2&&
        view.dm1V1MovementPipeline.commandQueue.commands[1].command==129&&
        !view.dm1SourceMouseBound.active&&view.dm1SourceMouseBound.event==33&&
        view.pointerX==100&&view.pointerY==50);
    (void)M11_GameView_HandlePointerMove(&view,110,60);
    (void)M11_GameView_HandlePointerMove(&view,230,50);
    (void)M11_GameView_HandlePointerMove(&view,240,60);
    REQUIRE(view.dm1V1MovementPipeline.commandQueue.count==2&&
        !view.dm1SourceMouseBound.active&&view.dm1SourceMouseBound.event==33&&
        view.pointerX==240&&view.pointerY==60&&view.world.gameTick==tick);
    REQUIRE(M11_GameView_HandlePointerButtonRelease(&view,240,60,DM1_V1_BUTTON_LEFT)!=M11_GAME_INPUT_IGNORED);
    REQUIRE(view.dm1V1MovementPipeline.commandQueue.count==3&&
        view.dm1V1MovementPipeline.commandQueue.commands[2].command==254&&
        view.dm1HeldChampionIconOrdinal==1&&view.world.gameTick==tick);
    for(int i=0;i<64&&view.dm1V1MovementPipeline.commandQueue.count;i++){
        (void)M11_GameView_AdvanceIdleTick(&view);
        REQUIRE(!view.world.pc34NativeTimelineFault);
    }
    REQUIRE(!view.dm1V1MovementPipeline.commandQueue.count&&!view.dm1HeldChampionIconOrdinal&&
        view.world.party.mapX==0&&view.world.party.mapY==0&&
        view.world.party.champions[0].cell==0&&view.world.party.champions[1].cell==1);
    ok=1;
cleanup:
    view.world.ownsDungeon=0;M11_GameView_Shutdown(&view);
    return ok;
}
static int legacy_transition_case(void)
{
    int ok=0,pendingInput=0;
    struct Dm1V1PendingMotionQueuePc34Compat legacy;
    if(!admitted_view(M12_PRESENTATION_V22_MODERN,M11_GAME_SOURCE_BUILTIN_CATALOG))return 0;
    DM1_V1_PendingMotionQueue_InitPc34Compat(&legacy);
    REQUIRE(DM1_V1_PendingMotionQueue_PushPc34Compat(&legacy,M12_MENU_INPUT_UP));
    M11_GameView_SetLegacyDm1PendingMotionCount(&view,
        DM1_V1_PendingMotionQueue_CountPc34Compat(&legacy));
    REQUIRE(view.dm1LegacyPendingMotionCount==1&&!M11_GameView_UsesDm1SourceCommandQueue(&view));
    /* The real Modern->Original popup request is rejected before opening:
     * its older movement must not become popup navigation. */
    REQUIRE(M11_GameView_HandleInput(&view,M12_MENU_INPUT_GRAPHICS_POPUP)==M11_GAME_INPUT_IGNORED);
    REQUIRE(!view.graphicsPopupActive&&view.presentationMode==M12_PRESENTATION_V22_MODERN);
    REQUIRE(DM1_V1_PendingMotionQueue_PopPc34Compat(&legacy,&pendingInput));
    M11_GameView_SetLegacyDm1PendingMotionCount(&view,
        DM1_V1_PendingMotionQueue_CountPc34Compat(&legacy));
    /* F0380: a step at the head of the queue waits for G0310, and for G0311
     * in the direction of the last projectile hit. A turn never waits. */
    view.dm1V1MovementPipeline.disabledMovementTicks=1;
    REQUIRE(!M11_GameView_Dm1WaitingStepReady(&view,M12_MENU_INPUT_UP));
    REQUIRE(M11_GameView_Dm1WaitingStepReady(&view,M12_MENU_INPUT_TURN_LEFT));
    view.dm1V1MovementPipeline.disabledMovementTicks=0;
    view.dm1V1MovementPipeline.projectileDisabledMovementTicks=1;
    view.dm1V1MovementPipeline.lastProjectileDisabledMovementDirection=view.world.party.direction;
    REQUIRE(!M11_GameView_Dm1WaitingStepReady(&view,M12_MENU_INPUT_UP));
    REQUIRE(M11_GameView_Dm1WaitingStepReady(&view,M12_MENU_INPUT_DOWN));
    view.dm1V1MovementPipeline.projectileDisabledMovementTicks=0;
    REQUIRE(M11_GameView_Dm1WaitingStepReady(&view,M12_MENU_INPUT_UP));
    (void)M11_GameView_HandleInput(&view,(M12_MenuInput)pendingInput);
    REQUIRE(view.world.party.mapX==0&&view.world.party.mapY==1&&!view.world.pc34NativeTimelineFault);
    REQUIRE(!view.dm1LegacyPendingMotionCount);
    REQUIRE(M11_GameView_HandleInput(&view,M12_MENU_INPUT_GRAPHICS_POPUP)!=M11_GAME_INPUT_IGNORED);
    REQUIRE(view.graphicsPopupActive);
    /* Do not persist a real user configuration from a component fixture. */
    REQUIRE(M11_GameView_HandleInput(&view,M12_MENU_INPUT_BACK)!=M11_GAME_INPUT_IGNORED);
    ok=1;
cleanup:
    view.world.ownsDungeon=0;M11_GameView_Shutdown(&view);
    return ok;
}
static int freeze_ingress_case(int direct)
{
    int ok=0;
    if(!admitted_view(M12_PRESENTATION_V1_ORIGINAL,direct?M11_GAME_SOURCE_DIRECT_DUNGEON:M11_GAME_SOURCE_BUILTIN_CATALOG))return 0;
    unsigned tick=view.world.gameTick;
    REQUIRE(M11_GameView_HandleInput(&view,M12_MENU_INPUT_FREEZE_TOGGLE)!=M11_GAME_INPUT_IGNORED);
    REQUIRE(M11_GameView_Dm1OriginalFrozen(&view)&&view.world.gameTick==tick);
    REQUIRE(M11_GameView_HandleInput(&view,M12_MENU_INPUT_UP)==M11_GAME_INPUT_IGNORED);
    REQUIRE(M11_GameView_AdvanceIdleTick(&view)==M11_GAME_INPUT_IGNORED);
    REQUIRE(view.world.gameTick==tick&&!view.world.pc34NativeTimelineFault);
    REQUIRE(M11_GameView_HandleInput(&view,M12_MENU_INPUT_GRAPHICS_POPUP)!=M11_GAME_INPUT_IGNORED);
    (void)M11_GameView_HandleInput(&view,M12_MENU_INPUT_RIGHT);
    REQUIRE(view.presentationMode==M12_PRESENTATION_V1_ORIGINAL&&M11_GameView_Dm1OriginalFrozen(&view));
    REQUIRE(M11_GameView_HandleInput(&view,M12_MENU_INPUT_BACK)!=M11_GAME_INPUT_IGNORED);
    REQUIRE(DM1_V1_InputCommandQueue_EnqueueMouseCommandPc34Compat(
        &view.dm1V1MovementPipeline.commandQueue,254,1,1,DM1_V1_BUTTON_LEFT_UP));
    REQUIRE(M11_GameView_HandleInput(&view,M12_MENU_INPUT_FREEZE_TOGGLE)!=M11_GAME_INPUT_IGNORED);
    REQUIRE(M11_GameView_Dm1OriginalFrozen(&view)&&view.world.gameTick==tick&&
        view.dm1V1MovementPipeline.commandQueue.count==1&&
        view.dm1V1MovementPipeline.commandQueue.commands[0].command==148);
    REQUIRE(M11_GameView_PollDm1SourceCommands(&view)!=M11_GAME_INPUT_IGNORED);
    REQUIRE(!M11_GameView_Dm1OriginalFrozen(&view)&&view.world.gameTick==tick);
    (void)M11_GameView_AdvanceIdleTick(&view);
    REQUIRE(view.world.gameTick==tick+1&&view.world.timeline.nowTick==tick+1&&
        !view.world.pc34NativeTimelineFault);
    tick=view.world.gameTick;
    REQUIRE(M11_GameView_HandleInput(&view,M12_MENU_INPUT_FREEZE_TOGGLE)!=M11_GAME_INPUT_IGNORED);
    REQUIRE(M11_GameView_Dm1OriginalFrozen(&view));
    REQUIRE(M11_GameView_HandlePointerButton(&view,200,100,DM1_V1_BUTTON_LEFT)!=M11_GAME_INPUT_IGNORED);
    REQUIRE(!M11_GameView_Dm1OriginalFrozen(&view)&&view.world.gameTick==tick);
    REQUIRE(!view.dm1V1MovementPipeline.commandQueue.count&&!view.world.pc34NativeTimelineFault);
    REQUIRE(M11_GameView_HandleInput(&view,M12_MENU_INPUT_FREEZE_TOGGLE)!=M11_GAME_INPUT_IGNORED);
    REQUIRE(M11_GameView_Dm1OriginalFrozen(&view));
    REQUIRE(M11_GameView_HandlePointer(&view,200,100,1)!=M11_GAME_INPUT_IGNORED);
    REQUIRE(!M11_GameView_Dm1OriginalFrozen(&view)&&view.world.gameTick==tick);
    ok=1;
cleanup:
    view.world.ownsDungeon=0;M11_GameView_Shutdown(&view);
    return ok;
}
static int eye_consumer_boundary_case(void)
{
    int ok=0;
    if(!admitted_view(M12_PRESENTATION_V1_ORIGINAL,M11_GAME_SOURCE_BUILTIN_CATALOG))return 0;
    /* Declared UI-owner control, not a claim that C071 pixels were drawn.
     * World/native admission is genuine; no world/timer/HP repair follows. */
    view.inventoryPanelActive=1;view.dm1InventoryChampionOrdinal=1;view.v1EyePressActive=1;
    unsigned tick=view.world.gameTick;
    REQUIRE(DM1_V1_InputCommandQueue_EnqueueMouseCommandPc34Compat(
        &view.dm1V1MovementPipeline.commandQueue,129,1,1,DM1_V1_MOUSE_EVENT_LEAVE_CHAMPION_ICON_REGION));
    REQUIRE(M11_GameView_HandleInput(&view,M12_MENU_INPUT_SAVE_GAME)!=M11_GAME_INPUT_IGNORED);
    REQUIRE(view.dm1V1MovementPipeline.commandQueue.count==1&&
        view.dm1V1MovementPipeline.commandQueue.commands[0].command==140);
    REQUIRE(M11_GameView_PollDm1SourceCommands(&view)==M11_GAME_INPUT_IGNORED);
    REQUIRE(!view.dialogOverlayActive&&view.inventoryPanelActive&&view.dm1InventoryChampionOrdinal==1&&view.v1EyePressActive);
    REQUIRE(DM1_V1_InputCommandQueue_EnqueueMouseCommandPc34Compat(
        &view.dm1V1MovementPipeline.commandQueue,129,1,1,DM1_V1_MOUSE_EVENT_LEAVE_CHAMPION_ICON_REGION));
    REQUIRE(M11_GameView_HandlePointerButton(&view,10,10,DM1_V1_BUTTON_RIGHT)!=M11_GAME_INPUT_IGNORED);
    REQUIRE(view.dm1V1MovementPipeline.commandQueue.count==1&&
        view.dm1V1MovementPipeline.commandQueue.commands[0].command==7);
    REQUIRE(M11_GameView_PollDm1SourceCommands(&view)==M11_GAME_INPUT_IGNORED);
    REQUIRE(view.inventoryPanelActive&&view.dm1InventoryChampionOrdinal==1&&view.v1EyePressActive);
    REQUIRE(M11_GameView_HandlePointerButtonRelease(&view,10,10,DM1_V1_BUTTON_LEFT)!=M11_GAME_INPUT_IGNORED);
    REQUIRE(!view.v1EyePressActive&&view.inventoryPanelActive&&view.dm1InventoryChampionOrdinal==1&&
        !view.dm1V1MovementPipeline.commandQueue.count&&view.world.gameTick==tick&&!view.world.pc34NativeTimelineFault);
    ok=1;
cleanup:
    view.world.ownsDungeon=0;M11_GameView_Shutdown(&view);
    return ok;
}
static int icon_owned_release_case(int forcedPresentation)
{
    static struct GameWorld_Compat frozenAfterTransition;
    int ok=0,x=0,y=0,w=0,h=0;
    DM1_V1_LayoutZoneRectPc34 icon;
    if(!admitted_view_options(M12_PRESENTATION_V1_ORIGINAL,M11_GAME_SOURCE_BUILTIN_CATALOG,
        2,0,0,DIR_EAST,0))return 0;
    REQUIRE(M11_GameView_GetV1StatusHandSlotBoxZone(0,0,&x,&y,&w,&h));
    REQUIRE(M11_GameView_HandlePointerButton(&view,x,y,DM1_V1_BUTTON_LEFT)!=M11_GAME_INPUT_IGNORED);
    REQUIRE(M11_GameView_GetV1LeaderHandThing(&view)==(THING_TYPE_WEAPON<<10)&&
        view.world.party.champions[0].inventory[CHAMPION_SLOT_HAND_LEFT]==THING_NONE&&held_weapon_owners()==1);
    REQUIRE(dm1_v1_champion_icon_rect_pc34(0,&icon));
    REQUIRE(M11_GameView_HandlePointerButton(&view,icon.x,icon.y,DM1_V1_BUTTON_LEFT)!=M11_GAME_INPUT_IGNORED);
    REQUIRE(view.dm1HeldChampionIconOrdinal==1&&view.world.party.champions[0].direction==DIR_EAST);
    unsigned tick=view.world.gameTick;
    if(forcedPresentation){
        /* Intentional host-only perturbation; existing source ownership
         * must still finish canonical129 without a new pickup path. */
        view.presentationMode=M12_PRESENTATION_V22_MODERN;view.showDebugHUD=1;
        REQUIRE(M11_GameView_HandlePointerMove(&view,100,50)!=M11_GAME_INPUT_IGNORED);
    }else{
        REQUIRE(M11_GameView_HandleInput(&view,M12_MENU_INPUT_FREEZE_TOGGLE)!=M11_GAME_INPUT_IGNORED);
        REQUIRE(M11_GameView_Dm1OriginalFrozen(&view));
    }
    REQUIRE(!view.dm1HeldChampionIconOrdinal&&view.world.party.champions[0].direction==DIR_NORTH&&
        view.world.party.champions[0].cell==0&&view.world.party.champions[1].cell==1&&
        M11_GameView_GetV1LeaderHandThing(&view)==(THING_TYPE_WEAPON<<10)&&
        view.world.party.champions[0].inventory[CHAMPION_SLOT_HAND_LEFT]==THING_NONE&&
        weapon.next==THING_ENDOFLIST&&rt_read(rawWeapon)==THING_ENDOFLIST&&
        view.world.gameTick==tick&&!view.world.pc34NativeTimelineFault&&
        (view.dm1C71IconBoundMask&1u)!=0&&held_weapon_owners()==1);
    if(!forcedPresentation){
        /* F0456's Direction/dirty-icon transition above is intentional.
         * Quiescence is asserted only AFTER that real source release. */
        frozenAfterTransition=view.world;
        for(int i=0;i<3;i++)REQUIRE(M11_GameView_AdvanceIdleTick(&view)==M11_GAME_INPUT_IGNORED);
        REQUIRE(!memcmp(&frozenAfterTransition,&view.world,sizeof(view.world)));
        REQUIRE(M11_GameView_HandleInput(&view,M12_MENU_INPUT_FREEZE_TOGGLE)!=M11_GAME_INPUT_IGNORED);
        REQUIRE(!M11_GameView_Dm1OriginalFrozen(&view)&&view.world.gameTick==tick);
    }
    ok=1;
cleanup:
    view.world.ownsDungeon=0;M11_GameView_Shutdown(&view);
    return ok;
}
static int save_modal_case(int pending)
{
    int ok=0;
    if(!admitted_view_options(M12_PRESENTATION_V1_ORIGINAL,M11_GAME_SOURCE_BUILTIN_CATALOG,2,0,1,DIR_NORTH,0))return 0;
    unsigned tick=view.world.gameTick;
    const uint32_t rng=view.world.masterRng.seed;
    REQUIRE(M11_GameView_HandleInput(&view,M12_MENU_INPUT_CHAMPION_1_INVENTORY)!=M11_GAME_INPUT_IGNORED);
    REQUIRE(view.inventoryPanelActive&&view.dm1InventoryChampionOrdinal==1&&
        view.v1OpenChestThing==(THING_TYPE_CONTAINER<<10));
    REQUIRE(DM1_V1_InputCommandQueue_EnqueueCommandPc34Compat(&view.dm1V1MovementPipeline.commandQueue,140,0,0));
    if(pending)REQUIRE(DM1_V1_InputCommandQueue_EnqueueCommandPc34Compat(&view.dm1V1MovementPipeline.commandQueue,7,43,0));
    REQUIRE(M11_GameView_PollDm1SourceCommands(&view)!=M11_GAME_INPUT_IGNORED);
    /* DIALOG.C F0424:348/538 discards on entering/leaving its lists;
     * COMMAND.C F0357:1304-1352 retains129/254, not ordinary C007.
     * This replaces the old port's incorrect C007-survives-dialog oracle. */
    REQUIRE(view.dialogOverlayActive&&view.dm1SaveDiskMenuStage!=0&&
        view.inventoryPanelActive&&view.dm1InventoryChampionOrdinal==1&&
        view.dm1V1MovementPipeline.commandQueue.count==0&&view.world.gameTick==tick&&
        view.v1OpenChestThing==THING_NONE&&chest.slot==THING_ENDOFLIST&&
        rt_read(rawChest+2)==THING_ENDOFLIST);
    if(!pending){
        REQUIRE(M11_GameView_HandleInput(&view,M12_MENU_INPUT_GRAPHICS_POPUP)!=M11_GAME_INPUT_IGNORED);
        (void)M11_GameView_HandleInput(&view,M12_MENU_INPUT_RIGHT);
        REQUIRE(view.presentationMode==M12_PRESENTATION_V1_ORIGINAL&&view.dialogOverlayActive&&
            !view.dm1V1MovementPipeline.commandQueue.count&&view.world.gameTick==tick);
        REQUIRE(M11_GameView_HandleInput(&view,M12_MENU_INPUT_BACK)!=M11_GAME_INPUT_IGNORED);
        REQUIRE(!view.graphicsPopupActive&&view.dialogOverlayActive);
    }
    /* Real timing-service progression is permitted while inline F0433
     * owns the source loop. No private clock or source event is repaired. */
    for(int i=0;i<8;i++){
        (void)DM1_V1_VBlankTiming_Update(&view.vblankTiming,250);
        REQUIRE(M11_GameView_AdvanceIdleTick(&view)==M11_GAME_INPUT_IGNORED);
        REQUIRE(M11_GameView_PollDm1SourceCommands(&view)==M11_GAME_INPUT_IGNORED);
        REQUIRE(view.world.gameTick==tick&&view.world.timeline.nowTick==tick&&
            view.dm1V1MovementPipeline.commandQueue.count==0);
    }
    REQUIRE(M11_GameView_HandleInput(&view,M12_MENU_INPUT_BACK)!=M11_GAME_INPUT_IGNORED);
    REQUIRE(!view.dialogOverlayActive&&!view.dm1SaveDiskMenuStage&&view.inventoryPanelActive&&
        view.dm1InventoryChampionOrdinal==1&&view.world.gameTick==tick&&
        view.v1OpenChestThing==(THING_TYPE_CONTAINER<<10)&&chest.slot==THING_ENDOFLIST&&
        rt_read(rawChest+2)==THING_ENDOFLIST);
    if(pending){
        /* The old C007 is gone. Only a new accepted post after Cancel
         * may close inventory; neither operation consumes GT or RNG. */
        REQUIRE(M11_GameView_PollDm1SourceCommands(&view)==M11_GAME_INPUT_IGNORED);
        REQUIRE(view.inventoryPanelActive&&view.dm1InventoryChampionOrdinal==1&&
            !view.dm1V1MovementPipeline.commandQueue.count&&view.world.gameTick==tick&&
            view.world.masterRng.seed==rng);
        REQUIRE(DM1_V1_InputCommandQueue_EnqueueCommandPc34Compat(
            &view.dm1V1MovementPipeline.commandQueue,7,43,0));
        REQUIRE(M11_GameView_PollDm1SourceCommands(&view)!=M11_GAME_INPUT_IGNORED);
        REQUIRE(!view.inventoryPanelActive&&!view.dm1InventoryChampionOrdinal&&
            view.world.gameTick==tick&&view.world.masterRng.seed==rng);
    }else REQUIRE(view.inventoryPanelActive&&view.dm1InventoryChampionOrdinal==1);
    REQUIRE(!view.dm1V1MovementPipeline.commandQueue.count&&view.world.gameTick==tick);
    (void)M11_GameView_AdvanceIdleTick(&view);
    REQUIRE(view.world.gameTick==tick+1&&view.world.timeline.nowTick==tick+1&&!view.world.pc34NativeTimelineFault);
    ok=1;
cleanup:
    view.world.ownsDungeon=0;M11_GameView_Shutdown(&view);
    return ok;
}
static int save_negative_case(int noParty)
{
    static struct GameWorld_Compat before;
    int ok=0;
    if(!admitted_view_options(M12_PRESENTATION_V1_ORIGINAL,M11_GAME_SOURCE_BUILTIN_CATALOG,
        noParty?0:2,noParty?0:1,0,DIR_NORTH,0))return 0;
    before=view.world;
    int panel=view.inventoryPanelActive,ordinal=view.dm1InventoryChampionOrdinal;
    unsigned short chest=view.v1OpenChestThing;
    REQUIRE(DM1_V1_InputCommandQueue_EnqueueCommandPc34Compat(&view.dm1V1MovementPipeline.commandQueue,140,0,0));
    REQUIRE(M11_GameView_PollDm1SourceCommands(&view)==M11_GAME_INPUT_IGNORED);
    REQUIRE(!memcmp(&before,&view.world,sizeof(before))&&!view.dialogOverlayActive&&
        !view.dm1SaveDiskMenuStage&&view.inventoryPanelActive==panel&&
        view.dm1InventoryChampionOrdinal==ordinal&&view.v1OpenChestThing==chest&&
        !view.dm1V1MovementPipeline.commandQueue.count);
    ok=1;
cleanup:
    view.world.ownsDungeon=0;M11_GameView_Shutdown(&view);
    return ok;
}
static int terminal_routing_case(int terminal,int pointer)
{
    static struct GameWorld_Compat before;
    int ok=0,x=50,y=10,w=0,h=0;
    if(!admitted_view_options(M12_PRESENTATION_V1_ORIGINAL,M11_GAME_SOURCE_BUILTIN_CATALOG,
        2,0,0,DIR_NORTH,terminal))return 0;
    /* Declared terminal adapter contexts only: no FUSE, authentic frame,
     * or earned rendered-input-stage receipt is manufactured here. */
    before=view.world;
    int phaseBefore=view.endgameF0444PresentationPhase;
    REQUIRE(M11_GameView_Dm1SourceTerminalInputOwned(&view)&&
        !M11_GameView_InputConsumesDm1V1SourceTick(&view,M12_MENU_INPUT_UP));
    if(terminal==2){
        REQUIRE(DM1_V1_InputCommandQueue_EnqueueCommandPc34Compat(
            &view.dm1V1MovementPipeline.commandQueue,3,0,0));
        REQUIRE(M11_GameView_PollDm1SourceCommands(&view)==M11_GAME_INPUT_IGNORED);
        REQUIRE(M11_GameView_HandleInput(&view,M12_MENU_INPUT_UP)==M11_GAME_INPUT_IGNORED);
        REQUIRE(M11_GameView_HandlePointerButton(&view,50,10,DM1_V1_BUTTON_LEFT)==M11_GAME_INPUT_IGNORED);
        REQUIRE(M11_GameView_HandleInput(&view,M12_MENU_INPUT_BACK)==M11_GAME_INPUT_IGNORED);
        REQUIRE(view.dm1V1MovementPipeline.commandQueue.count==1&&
            view.dm1V1MovementPipeline.commandQueue.commands[0].command==3&&
            view.dm1SourceF0444InputStage==M11_DM1_F0444_INPUT_BEFORE_WAIT);
    }else if(terminal==4){
        REQUIRE(M11_GameView_HandleInput(&view,M12_MENU_INPUT_UP)==M11_GAME_INPUT_IGNORED);
        REQUIRE(M11_GameView_HandleInput(&view,M12_MENU_INPUT_INVENTORY_TOGGLE)==M11_GAME_INPUT_IGNORED);
        REQUIRE(M11_GameView_HandlePointerButton(&view,50,10,DM1_V1_BUTTON_LEFT)==M11_GAME_INPUT_IGNORED);
        REQUIRE(!view.inventoryPanelActive&&!view.dm1V1MovementPipeline.commandQueue.count);
        REQUIRE(M11_GameView_HandleInput(&view,M12_MENU_INPUT_BACK)==M11_GAME_INPUT_RETURN_TO_MENU);
    }else{
        if(terminal==3)REQUIRE(M11_GameView_GetV1EndgameQuitBox(0,&x,&y,&w,&h));
        M11_GameInputResult result=pointer?M11_GameView_HandlePointerButton(
            &view,x,y,DM1_V1_BUTTON_LEFT):M11_GameView_HandleInput(&view,M12_MENU_INPUT_UP);
        /* A declared UI phase is not an authenticated rendered wait.
         * Early credits input and restart clicks must remain held out. */
        REQUIRE(result==M11_GAME_INPUT_IGNORED&&!view.inventoryPanelActive&&
            !view.dm1V1MovementPipeline.commandQueue.count&&
            view.dm1SourceF0444InputStage==M11_DM1_F0444_INPUT_BEFORE_WAIT);
        REQUIRE(M11_GameView_HandleInput(&view,M12_MENU_INPUT_BACK)==M11_GAME_INPUT_IGNORED);
    }
    REQUIRE(!memcmp(&before,&view.world,sizeof(before))&&!view.world.pc34NativeTimelineFault&&
        view.endgameF0444PresentationPhase==phaseBefore);
    ok=1;
cleanup:
    view.world.ownsDungeon=0;M11_GameView_Shutdown(&view);
    return ok;
}
static int rest_close_case(void)
{
    int ok=0;
    if(!admitted_view(M12_PRESENTATION_V1_ORIGINAL,M11_GAME_SOURCE_BUILTIN_CATALOG))return 0;
    unsigned tick=view.world.gameTick;
    REQUIRE(M11_GameView_HandleInput(&view,M12_MENU_INPUT_CHAMPION_1_INVENTORY)!=M11_GAME_INPUT_IGNORED);
    REQUIRE(view.inventoryPanelActive&&view.dm1InventoryChampionOrdinal==1);
    REQUIRE(M11_GameView_HandleInput(&view,M12_MENU_INPUT_REST_TOGGLE)!=M11_GAME_INPUT_IGNORED);
    REQUIRE(!view.inventoryPanelActive&&!view.dm1InventoryChampionOrdinal&&
        view.resting&&view.world.partyIsResting&&view.world.lifecycle.rest.isResting&&
        view.world.gameTick==tick&&!view.world.pc34NativeTimelineFault);
    ok=1;
cleanup:
    view.world.ownsDungeon=0;M11_GameView_Shutdown(&view);
    return ok;
}
#endif
static int ordering_case(void)
{
    int ok=0;
    if(!admitted_view(M12_PRESENTATION_V1_ORIGINAL,M11_GAME_SOURCE_BUILTIN_CATALOG))return 0;
    REQUIRE(M11_GameView_HandleInput(&view,M12_MENU_INPUT_UP)!=M11_GAME_INPUT_IGNORED);
    REQUIRE(view.world.party.mapX==0&&view.world.party.mapY==1);
    REQUIRE(view.dm1V1MovementPipeline.disabledMovementTicks>0);
    (void)M11_GameView_HandleInput(&view,M12_MENU_INPUT_UP);
    (void)M11_GameView_HandleInput(&view,M12_MENU_INPUT_TURN_RIGHT);
    REQUIRE(M11_GameView_HandlePointerButton(&view,10,10,DM1_V1_BUTTON_RIGHT)!=M11_GAME_INPUT_IGNORED);
    /* The old host movement-only queue lets this click open inventory now.
     * Accepted translation, turn and parent C007 must retain source order. */
    REQUIRE(!view.inventoryPanelActive&&view.world.party.mapY==1&&view.world.party.direction==DIR_NORTH);
    REQUIRE(view.dm1V1MovementPipeline.commandQueue.count==3);
    REQUIRE(view.dm1V1MovementPipeline.commandQueue.commands[0].command==3);
    REQUIRE(view.dm1V1MovementPipeline.commandQueue.commands[1].command==2);
    REQUIRE(view.dm1V1MovementPipeline.commandQueue.commands[2].command==7);
    /* The real host graphics UI remains immediate. Its mode mutation is
     * rejected while the three accepted gameplay parents own the FIFO. */
    REQUIRE(M11_GameView_HandleInput(&view,M12_MENU_INPUT_GRAPHICS_POPUP)!=M11_GAME_INPUT_IGNORED);
    REQUIRE(view.graphicsPopupActive);
    (void)M11_GameView_HandleInput(&view,M12_MENU_INPUT_RIGHT);
    REQUIRE(view.presentationMode==M12_PRESENTATION_V1_ORIGINAL);
    REQUIRE(view.dm1V1MovementPipeline.commandQueue.count==3&&!view.inventoryPanelActive);
    REQUIRE(M11_GameView_HandleInput(&view,M12_MENU_INPUT_BACK)!=M11_GAME_INPUT_IGNORED);
    REQUIRE(!view.graphicsPopupActive);
    for(int waits=0;waits<64&&!view.inventoryPanelActive;waits++){
        (void)M11_GameView_AdvanceIdleTick(&view);
        REQUIRE(!view.world.pc34NativeTimelineFault);
    }
    REQUIRE(view.world.party.mapX==0&&view.world.party.mapY==0&&view.world.party.direction==DIR_EAST);
    REQUIRE(view.inventoryPanelActive&&view.dm1V1MovementPipeline.commandQueue.count==0);
    puts("M11 accepted gated translation -> turn -> pointer parent PASS");ok=1;
cleanup:
    view.world.ownsDungeon=0;M11_GameView_Shutdown(&view);
    return ok;
}

static int status_name_input_case(void)
{
    int ok=0;
    if(!admitted_view_options_with_leader(M12_PRESENTATION_V1_ORIGINAL,
        M11_GAME_SOURCE_BUILTIN_CATALOG,2,0,0,DIR_NORTH,0,0))return 0;
    REQUIRE(view.world.party.activeChampionIndex==0);
    /* F0367/G0455: the gap below the name is not a leader command. */
    (void)M11_GameView_HandlePointerButton(&view,70,8,DM1_V1_BUTTON_LEFT);
    (void)M11_GameView_PollDm1SourceCommands(&view);
    (void)M11_GameView_HandlePointerButtonRelease(&view,70,8,DM1_V1_BUTTON_LEFT);
    (void)M11_GameView_PollDm1SourceCommands(&view);
    REQUIRE(view.world.party.activeChampionIndex==0&&!view.v1InventoryDragActive);
    (void)M11_GameView_HandlePointerButton(&view,111,6,DM1_V1_BUTTON_LEFT);
    (void)M11_GameView_PollDm1SourceCommands(&view);
    (void)M11_GameView_HandlePointerButtonRelease(&view,111,6,DM1_V1_BUTTON_LEFT);
    (void)M11_GameView_PollDm1SourceCommands(&view);
    REQUIRE(view.world.party.activeChampionIndex==1&&!view.v1InventoryDragActive);
    REQUIRE(!view.world.pc34NativeTimelineFault);
    ok=1;
cleanup:
    view.world.ownsDungeon=0;M11_GameView_Shutdown(&view);
    return ok;
}
int main(void)
{
    if(!ordering_case()||!status_name_input_case())return 1;
#ifdef DM1_V1_TYPED_COMMAND_METADATA_PC34_COMPAT
    if(!release_case(0)||!release_case(1)||!gated_bound_event_case()||!gated_arrow_bound_event_case()||!legacy_transition_case()||!freeze_ingress_case(0)||!freeze_ingress_case(1)||!rest_close_case()||!eye_consumer_boundary_case()||!icon_owned_release_case(0)||!icon_owned_release_case(1)||!save_modal_case(0)||!save_modal_case(1)||!save_negative_case(0)||!save_negative_case(1)||!terminal_routing_case(1,0)||!terminal_routing_case(1,1)||!terminal_routing_case(2,0)||!terminal_routing_case(3,1)||!terminal_routing_case(4,0)||!terminal_routing_case(5,0)||!terminal_routing_case(5,1))return 1;
#endif
    puts("M11 source order/host transition/ordinary drop/reserved cleanup PASS");
    return 0;
}
