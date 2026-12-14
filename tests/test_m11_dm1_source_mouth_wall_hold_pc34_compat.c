/* Logical source-owned hold controls: genuine cold native admission, public
 * ingress/consumer, current-state provider independent of accepted history.
 * These tests do not manufacture C040 material or claim original pixel parity. */
#include "dm1_v1_resident_tp_fixture.h"
#include "m11_game_view.h"
#include "dm1_v1_throw_shoot_pc34_compat.h"
static ResidentTpFixture fixture;
static M11_GameViewState view;
static struct DungeonWeapon_Compat weapon;
static unsigned char rawWeapon[4],rawChest[8],rawScroll[4];
static struct DungeonContainer_Compat chest;
static struct DungeonScroll_Compat scroll;
#ifdef M11_DM1_SOURCE_HOLD_PROVIDER_PC34_COMPAT
static struct M11_Dm1CurrentMouseState currentMouse;
static unsigned int mouseReads;
static int mouseIgnoreSeen,mouseEyeSeen,mouseMouthSeen,mouseWallSeen;
#define REQUIRE(c) do {if(!(c)){fprintf(stderr,"hold line%d GT%u q%u mouth%d wall%d visible%d normal%d fault%d\n",__LINE__,view.world.gameTick,view.dm1V1MovementPipeline.commandQueue.count,view.dm1PressingMouth,view.dm1PressingClosedWall,view.dm1VisiblePanel,view.dm1NormalPanel,view.world.pc34NativeTimelineFault);goto cleanup;}}while(0)
static int read_current(void *user,struct M11_Dm1CurrentMouseState *out)
{
    const M11_GameViewState *owner=user;
    if(!owner||!out)return 0;
    ++mouseReads;mouseIgnoreSeen=owner->dm1IgnoreMouseMovements;
    mouseEyeSeen=owner->v1EyePressActive;mouseMouthSeen=owner->dm1PressingMouth;
    mouseWallSeen=owner->dm1PressingClosedWall;
    memcpy(out,&currentMouse,sizeof(*out));return 1;
}
static uint64_t currentClockMs;
static int clockAvailable=1;
static int read_clock(void *user,uint64_t *out)
{
    if(user!=&view || !out || !clockAvailable)return 0;
    *out=currentClockMs;return 1;
}
static M11_GameInputResult advance_clock(uint32_t elapsed)
{
    currentClockMs+=elapsed;
    return M11_GameView_PollDm1SourceHoldClock(&view);
}
static void bind_mouse(int buttons)
{
    const struct M11_Dm1CurrentMouseProvider provider={read_current,&view};
    currentMouse.x=64;currentMouse.y=54;currentMouse.buttons=buttons;mouseReads=0;
    mouseIgnoreSeen=mouseEyeSeen=mouseMouthSeen=mouseWallSeen=0;
    M11_GameView_BindDm1CurrentMouse(&view,&provider);
}
#else
#define REQUIRE(c) do {if(!(c)){fprintf(stderr,"baseline hold line%d GT%u q%u open%04x fault%d\n",__LINE__,view.world.gameTick,view.dm1V1MovementPipeline.commandQueue.count,view.v1OpenChestThing,view.world.pc34NativeTimelineFault);goto cleanup;}}while(0)
#endif
static int admitted_view_options_with_leader(int mode,M11_GameSourceKind kind,int partyCount,int candidate,int withChest,int heroDirection,int terminal,int leader,int panelKind,int lowHp,int frontKind)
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
    if(panelKind==2){
        memset(&scroll,0,sizeof(scroll));memset(rawScroll,0,sizeof(rawScroll));
        scroll.next=THING_ENDOFLIST;scroll.closed=1;
        rt_word(rawScroll,scroll.next);rt_word(rawScroll+2,1u<<10);
        fixture.things.scrolls=&scroll;
        fixture.things.scrollCount=fixture.things.thingCounts[THING_TYPE_SCROLL]=1;
        fixture.dungeon.header.thingCounts[THING_TYPE_SCROLL]=1;
        fixture.things.rawThingData[THING_TYPE_SCROLL]=rawScroll;
        hero->inventory[CHAMPION_SLOT_ACTION_HAND]=THING_TYPE_SCROLL<<10;
    }
    if(lowHp)hero->hp.current=1;
    if(frontKind)fixture.squares[0][1]=(unsigned char)frontKind;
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
    /* CHAMPION.C F0300:582/F0301:614 preserve carried weight through
     * slot/leader-hand/G0425 exchanges. Declare canonical cold inventory
     * loads before lifecycle/native admission; never repair after input. */
    for(int c=0;c<CHAMPION_MAX_PARTY;c++) {
        struct ChampionState_Compat *champion=&fixture.world.party.champions[c];
        if(!champion->present)continue;
        unsigned int totalLoad=0;
        for(int slot=0;slot<CHAMPION_SLOT_COUNT;slot++) {
            int weight=0;
            RT_CHECK(dm1_v1_dungeon_get_object_weight_f0140_pc34(
                &fixture.things,champion->inventory[slot],&weight));
            totalLoad+=(unsigned int)weight;
        }
        champion->load=(unsigned short)totalLoad;
    }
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
    if(candidate){
        view.inventoryPanelActive=1;view.dm1InventoryChampionOrdinal=1;
#ifdef M11_DM1_SOURCE_HOLD_PROVIDER_PC34_COMPAT
        view.dm1VisiblePanel=view.dm1NormalPanel=M11_DM1_PANEL_CANDIDATE;
#endif
    }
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

#ifdef M11_DM1_SOURCE_HOLD_PROVIDER_PC34_COMPAT
static int cold(int panelKind,int candidate,int lowHp,int frontKind)
{
    if(!admitted_view_options_with_leader(M12_PRESENTATION_V1_ORIGINAL,
        M11_GAME_SOURCE_BUILTIN_CATALOG,2,candidate,panelKind==1,DIR_NORTH,0,0,
        panelKind,lowHp,frontKind))return 0;
    if(!M11_GameView_BindI34EVgaFoodClock(&view,25175000u,359200u))return 0;
    currentClockMs=0;clockAvailable=1;
    const struct M11_Dm1SourceHoldClockProvider clock={read_clock,&view};
    if(!M11_GameView_BindDm1SourceHoldClock(&view,&clock))return 0;
    bind_mouse(2);return 1;
}
static int panel_hold_case(int panelKind,int candidate)
{
    int ok=0;
    if(!cold(panelKind,candidate,0,0))return 0;
    if(!candidate){
        REQUIRE(M11_GameView_HandleInput(&view,M12_MENU_INPUT_CHAMPION_1_INVENTORY)!=M11_GAME_INPUT_IGNORED);
        REQUIRE(view.inventoryPanelActive&&view.dm1InventoryChampionOrdinal==1);
    }
    const int normal=candidate?M11_DM1_PANEL_CANDIDATE:
        (panelKind==1?M11_DM1_PANEL_CHEST:M11_DM1_PANEL_SCROLL);
    REQUIRE(view.dm1NormalPanel==normal&&view.dm1VisiblePanel==normal);
    if(panelKind==1)REQUIRE(view.v1OpenChestThing==(THING_TYPE_CONTAINER<<10)&&view.v1OpenChestSlotsValid);
    const uint32_t tick=view.world.gameTick,rng=view.world.masterRng.seed;
    REQUIRE(M11_GameView_HandlePointerButton(&view,64,54,2)!=M11_GAME_INPUT_IGNORED);
    REQUIRE(mouseReads==1&&mouseIgnoreSeen&&mouseMouthSeen&&view.dm1PressingMouth&&!view.v1FoodCommandPending&&
        view.dm1IgnoreMouseMovements&&M11_GameView_Dm1SourcePointerHidden(&view));
    REQUIRE(view.dm1VisiblePanel==M11_DM1_PANEL_FOOD&&view.dm1NormalPanel==normal&&
        view.v1FoodWaterPanelActive&&view.v1OpenChestThing==THING_NONE);
    REQUIRE(view.world.gameTick==tick&&view.world.masterRng.seed==rng&&!view.world.pc34NativeTimelineFault);
    if(panelKind==1)REQUIRE(chest.next==THING_ENDOFLIST&&chest.slot==THING_ENDOFLIST&&
        (rawChest[0]|((unsigned)rawChest[1]<<8))==THING_ENDOFLIST&&(rawChest[2]|((unsigned)rawChest[3]<<8))==THING_ENDOFLIST);
    const int px=view.pointerX,py=view.pointerY;
    (void)M11_GameView_HandlePointerMove(&view,200,100);
    REQUIRE(view.pointerX==px&&view.pointerY==py);
    /* The current FOOD panel does not make C081 adopt a FOOD command owner.
     * Candidate material is deliberately not fabricated in this logical test. */
    if(candidate){
        (void)M11_GameView_HandlePointerButton(&view,130,115,2);
        REQUIRE(view.candidateMirrorPanelActive&&view.candidateMirrorPartyIndex==0&&
            view.dm1NormalPanel==M11_DM1_PANEL_CANDIDATE);
    }
    currentMouse.buttons=0;
    REQUIRE(M11_GameView_HandlePointerButtonRelease(&view,64,54,2)!=M11_GAME_INPUT_IGNORED);
    REQUIRE(!view.dm1PressingMouth&&!view.dm1IgnoreMouseMovements&&
        !M11_GameView_Dm1SourcePointerHidden(&view)&&!view.v1FoodCommandPending);
    REQUIRE(view.dm1VisiblePanel==normal&&view.dm1NormalPanel==normal&&!view.v1FoodWaterPanelActive);
    if(candidate)REQUIRE(view.candidateMirrorPanelActive&&view.candidateMirrorPartyIndex==0);
    if(panelKind==1)REQUIRE(view.v1OpenChestThing==(THING_TYPE_CONTAINER<<10)&&view.v1OpenChestSlotsValid);
    if(panelKind==2)REQUIRE(view.v1ScrollPanelActive&&view.v1ScrollPanelThing==(THING_TYPE_SCROLL<<10));
    REQUIRE(view.world.gameTick==tick&&view.world.masterRng.seed==rng&&!view.world.pc34NativeTimelineFault);
    ok=1;
cleanup:view.world.ownsDungeon=0;M11_GameView_Shutdown(&view);return ok;
}
static int current_state_case(int missing,int gated)
{
    int ok=0;
    if(!cold(1,0,0,0))return 0;
    REQUIRE(M11_GameView_HandleInput(&view,M12_MENU_INPUT_CHAMPION_1_INVENTORY)!=M11_GAME_INPUT_IGNORED);
    if(missing)M11_GameView_BindDm1CurrentMouse(&view,NULL);
    const uint32_t tick=view.world.gameTick,rng=view.world.masterRng.seed;
    if(gated){
        /* A real older ordinary command is consumed by this ingress;
         * accepted C070 remains in FIFO without an invented cooldown. */
        REQUIRE(DM1_V1_InputCommandQueue_EnqueueCommandPc34Compat(
            &view.dm1V1MovementPipeline.commandQueue,141,0,0));
    }
    currentMouse.buttons=gated?2:0;
    (void)M11_GameView_HandlePointerButton(&view,64,54,2);
    if(gated){
        REQUIRE(!view.dm1PressingMouth&&!mouseReads&&view.dm1V1MovementPipeline.commandQueue.count==1&&
            view.dm1V1MovementPipeline.commandQueue.commands[0].command==70);
        currentMouse.buttons=0;
        (void)M11_GameView_PollDm1SourceCommands(&view);
        REQUIRE(mouseReads==1);
    }
    REQUIRE(!view.dm1PressingMouth&&!view.dm1IgnoreMouseMovements&&
        !view.v1FoodCommandPending&&!view.world.pc34NativeTimelineFault);
    REQUIRE(view.v1OpenChestThing==(THING_TYPE_CONTAINER<<10));
    (void)M11_GameView_HandlePointerButtonRelease(&view,64,54,2);
    REQUIRE(!view.dm1PressingMouth&&!view.dm1V1MovementPipeline.commandQueue.count);
    REQUIRE(mouseReads==(missing?0u:1u)&&view.world.gameTick==tick&&view.world.masterRng.seed==rng);
    if(!missing)REQUIRE(mouseIgnoreSeen&&mouseMouthSeen);
    ok=1;
cleanup:view.world.ownsDungeon=0;M11_GameView_Shutdown(&view);return ok;
}
static int already_food_case(void)
{
    int ok=0;
    if(!cold(0,0,0,0))return 0;
    REQUIRE(M11_GameView_HandleInput(&view,M12_MENU_INPUT_CHAMPION_1_INVENTORY)!=M11_GAME_INPUT_IGNORED);
    REQUIRE(view.v1FoodWaterPanelActive&&view.dm1VisiblePanel==M11_DM1_PANEL_FOOD);
    (void)M11_GameView_HandlePointerButton(&view,64,54,2);
    REQUIRE(!mouseReads&&!view.dm1PressingMouth&&!view.v1FoodCommandPending);
    REQUIRE(view.dm1VisiblePanel==M11_DM1_PANEL_FOOD&&view.dm1NormalPanel==M11_DM1_PANEL_FOOD);
    ok=1;
cleanup:view.world.ownsDungeon=0;M11_GameView_Shutdown(&view);return ok;
}
static int held_nonfood_case(void)
{
    int ok=0;
    if(!cold(1,0,0,0))return 0;
    REQUIRE(M11_GameView_HandlePointerButton(&view,8,14,2)!=M11_GAME_INPUT_IGNORED);
    REQUIRE(M11_GameView_GetV1LeaderHandThing(&view)==(THING_TYPE_WEAPON<<10));
    (void)M11_GameView_HandlePointerButtonRelease(&view,8,14,2);
    REQUIRE(M11_GameView_HandleInput(&view,M12_MENU_INPUT_CHAMPION_1_INVENTORY)!=M11_GAME_INPUT_IGNORED);
    (void)M11_GameView_HandlePointerButton(&view,64,54,2);
    REQUIRE(!mouseReads&&!view.dm1PressingMouth&&!view.v1FoodCommandPending&&
        M11_GameView_GetV1LeaderHandThing(&view)==(THING_TYPE_WEAPON<<10));
    ok=1;
cleanup:view.world.ownsDungeon=0;M11_GameView_Shutdown(&view);return ok;
}
static int candidate_parent_case(int x,int y,int expected)
{
    int ok=0;
    if(!cold(0,1,0,0))return 0;
    struct Dm1V1InputCommandQueuePc34Compat *q=&view.dm1V1MovementPipeline.commandQueue;
    /* Declared producer-lock protocol, not a native clock/AI repair.
     * F0357 must replay this one UNACCEPTED point against the current list. */
    q->locked=1;
    REQUIRE(M11_GameView_HandlePointerButton(&view,x,y,2)!=M11_GAME_INPUT_IGNORED);
    REQUIRE(!q->count&&q->pendingClickPresent&&!mouseReads);
    M11_GameView_DiscardDm1SourceInput(&view);
    REQUIRE(!q->locked&&!q->pendingClickPresent&&q->count==1&&
        q->commands[0].command==expected&&q->commands[0].x==x&&q->commands[0].y==y);
    REQUIRE(view.candidateMirrorPanelActive&&view.dm1NormalPanel==M11_DM1_PANEL_CANDIDATE);
    const int accepted=q->commands[0].command;
    (void)M11_GameView_HandleInput(&view,M12_MENU_INPUT_GRAPHICS_POPUP);
    REQUIRE(q->commands[0].command==accepted&&q->commands[0].x==x&&q->commands[0].y==y);
    ok=1;
cleanup:view.world.ownsDungeon=0;M11_GameView_Shutdown(&view);return ok;
}
static int pending_current_list_case(void)
{
    int ok=0;
    if(!cold(1,0,0,0))return 0;
    REQUIRE(M11_GameView_HandleInput(&view,M12_MENU_INPUT_CHAMPION_1_INVENTORY)!=M11_GAME_INPUT_IGNORED);
    struct Dm1V1InputCommandQueuePc34Compat *q=&view.dm1V1MovementPipeline.commandQueue;
    q->locked=1;
    REQUIRE(M11_GameView_HandlePointerButton(&view,64,54,2)!=M11_GAME_INPUT_IGNORED);
    REQUIRE(q->pendingClickPresent&&!q->count&&!mouseReads);
    /* The existing public inventory helper changes the active list;
     * its source caller's F0357 then resolves a point, not an old parent. */
    (void)M11_GameView_ToggleInventoryPanel(&view);
    REQUIRE(!view.inventoryPanelActive);
    M11_GameView_DiscardDm1SourceInput(&view);
    REQUIRE(!q->locked&&!q->pendingClickPresent&&q->count==1&&
        q->commands[0].command==80&&q->commands[0].x==64&&q->commands[0].y==54);
    REQUIRE(!view.dm1PressingMouth&&!mouseReads);
    ok=1;
cleanup:view.world.ownsDungeon=0;M11_GameView_Shutdown(&view);return ok;
}
/* Literal phase-zero VGA deadlines: 15,29,43,58,72,86,100,115 ms. */
static int complete_eye_delay(void)
{
    static const uint32_t elapsed[8]={15,14,14,15,14,14,14,15};
    const uint32_t tick=view.world.gameTick,rng=view.world.masterRng.seed;
    for(unsigned int i=0;i<8;i++) {
        DM1_V1_VBlankTiming_Update(&view.vblankTiming,elapsed[i]);
        const M11_GameInputResult rc=advance_clock(elapsed[i]);
        if(view.world.gameTick!=tick || view.world.masterRng.seed!=rng ||
           view.dm1EyeDelayRemaining!=7u-i || view.dm1EyeDelayPending!=(i<7) ||
           view.dm1EyeLookingIcon!=(i==7) ||
           (i<7 && rc!=M11_GAME_INPUT_IGNORED))return 0;
    }
    return 1;
}
static int eye_clock_owner_case(int freeRunning)
{
    int ok=0;
    if(!cold(1,0,0,0))return 0;
    REQUIRE(M11_GameView_HandleInput(&view,M12_MENU_INPUT_CHAMPION_1_INVENTORY)!=M11_GAME_INPUT_IGNORED);
    if(freeRunning)(void)advance_clock(10);
    const uint32_t tick=view.world.gameTick,rng=view.world.masterRng.seed;
    const int ticking=view.vblankTiming.gameTimeTicking;
    REQUIRE(M11_GameView_HandlePointerButton(&view,20,54,2)!=M11_GAME_INPUT_IGNORED);
    REQUIRE(view.dm1EyeDelayPending&&view.dm1EyeDelayRemaining==8&&!view.v1ChampionStatsPanelActive);
    REQUIRE(!M11_GameView_BindI34EVgaFoodClock(&view,25175000u,359200u));
    currentMouse.buttons=0;
    (void)M11_GameView_HandlePointerButtonRelease(&view,20,54,2);
    struct Dm1V1InputCommandQueuePc34Compat *q=&view.dm1V1MovementPipeline.commandQueue;
    REQUIRE(q->count==1&&q->commands[0].command==254);
    /* 114 ms after phase zero, or 104 after the declared 10 ms prephase:
     * exactly seven source VGA edges have elapsed, independent of PAL/PIT. */
    (void)advance_clock(freeRunning?104:114);
    REQUIRE(view.dm1EyeDelayRemaining==1&&view.dm1EyeDelayPending&&!view.v1ChampionStatsPanelActive);
    REQUIRE(M11_GameView_PollDm1SourceCommands(&view)==M11_GAME_INPUT_IGNORED);
    REQUIRE(M11_GameView_AdvanceIdleTick(&view)==M11_GAME_INPUT_IGNORED);
    REQUIRE(view.world.gameTick==tick&&view.world.masterRng.seed==rng&&q->count==1&&
        view.vblankTiming.gameTimeTicking==ticking&&!view.v1FoodCommandPending);
    (void)advance_clock(1);
    REQUIRE(!view.dm1EyeDelayPending&&!view.dm1EyeDelayRemaining&&view.v1ChampionStatsPanelActive&&q->count==1);
    REQUIRE(view.world.gameTick==tick&&view.world.masterRng.seed==rng&&view.vblankTiming.gameTimeTicking==ticking);
    REQUIRE(M11_GameView_PollDm1SourceCommands(&view)!=M11_GAME_INPUT_IGNORED);
    REQUIRE(!q->count&&!view.v1EyePressActive&&view.v1OpenChestThing==(THING_TYPE_CONTAINER<<10));
    ok=1;
cleanup:view.world.ownsDungeon=0;M11_GameView_Shutdown(&view);return ok;
}
static int hold_clock_frozen_owner_case(void)
{
    int ok=0;
    if(!cold(1,0,0,0))return 0;
    REQUIRE(M11_GameView_HandleInput(&view,M12_MENU_INPUT_FREEZE_TOGGLE)!=M11_GAME_INPUT_IGNORED);
    REQUIRE(M11_GameView_Dm1OriginalFrozen(&view)&&!view.vblankTiming.gameTimeTicking);
    const uint32_t tick=view.world.gameTick,rng=view.world.masterRng.seed;
    (void)advance_clock(115);
    REQUIRE(M11_GameView_Dm1OriginalFrozen(&view)&&!view.vblankTiming.gameTimeTicking&&
        view.world.gameTick==tick&&view.world.masterRng.seed==rng&&!view.dm1EyeDelayPending);
    REQUIRE(M11_GameView_HandleInput(&view,M12_MENU_INPUT_FREEZE_TOGGLE)!=M11_GAME_INPUT_IGNORED);
    REQUIRE(!M11_GameView_Dm1OriginalFrozen(&view)&&view.vblankTiming.gameTimeTicking);
    ok=1;
cleanup:view.world.ownsDungeon=0;M11_GameView_Shutdown(&view);return ok;
}
/* Frontend order: the loop clock is polled at10, but actual F0352 starts
 * later at100. A queued DOWN is not the acquisition timestamp. */
static int eye_acquisition_clock_case(int gated)
{
    int ok=0;
    if(!cold(1,0,0,0))return 0;
    uint32_t movementTick=0;
    int movementGate=0;
    if(gated) {
        (void)advance_clock(10);
        /* COMMAND.C G0459:636 and PANEL.C F0355:2446: movement belongs
         * to the dungeon list; opening inventory disables that list. */
        REQUIRE(!view.inventoryPanelActive);
        REQUIRE(M11_GameView_HandleInput(&view,M12_MENU_INPUT_UP)!=M11_GAME_INPUT_IGNORED);
        REQUIRE(view.world.party.mapY==1&&view.dm1V1MovementPipeline.disabledMovementTicks>0);
        movementTick=view.world.gameTick;
        movementGate=view.dm1V1MovementPipeline.disabledMovementTicks;
    }
    REQUIRE(M11_GameView_HandleInput(&view,M12_MENU_INPUT_CHAMPION_1_INVENTORY)!=M11_GAME_INPUT_IGNORED);
    if(!gated)(void)advance_clock(10);
    if(gated) {
        REQUIRE(view.inventoryPanelActive&&view.world.gameTick==movementTick&&
            view.world.party.mapY==1&&view.dm1V1MovementPipeline.disabledMovementTicks==movementGate);
        /* A rejected inventory UP may redraw a widget; it must not move,
         * consume source time, change the real gate or create a parent. */
        (void)M11_GameView_HandleInput(&view,M12_MENU_INPUT_UP);
        REQUIRE(view.world.party.mapY==1&&view.world.gameTick==movementTick&&
            view.dm1V1MovementPipeline.disabledMovementTicks==movementGate&&
            !view.dm1V1MovementPipeline.commandQueue.count);
        /* Constructed previously accepted C003 parent, not a physical
         * keyboard claim under the now inactive movement list. */
        REQUIRE(DM1_V1_InputCommandQueue_EnqueueCommandPc34Compat(
            &view.dm1V1MovementPipeline.commandQueue,3,0,0));
        REQUIRE(view.dm1V1MovementPipeline.commandQueue.count==1&&
            view.dm1V1MovementPipeline.commandQueue.commands[0].command==3);
    }
    if(!gated)currentClockMs=100; /* Later in the same frontend iteration. */
    REQUIRE(M11_GameView_HandlePointerButton(&view,20,54,2)!=M11_GAME_INPUT_IGNORED);
    if(gated) {
        REQUIRE(!view.dm1EyeDelayPending&&view.dm1SourceHoldLastMs==10&&
            view.dm1V1MovementPipeline.commandQueue.count==2);
        currentClockMs=100;
        int started=0;
        for(int n=0;n<16&&!started;n++) {
            const uint32_t before=view.world.gameTick;
            (void)M11_GameView_AdvanceIdleTick(&view);
            if(view.dm1EyeDelayPending) {
                /* The very Idle call consuming C071 must not run a WAIT. */
                REQUIRE(view.world.gameTick==before);started=1;
            }
        }
        REQUIRE(started);
    }
    REQUIRE(view.dm1EyeDelayPending&&view.dm1EyeDelayRemaining==8&&
        view.dm1SourceHoldLastMs==100&&view.dm1SourceHoldVblankPhase==3100000u);
    const uint32_t tick=view.world.gameTick,rng=view.world.masterRng.seed;
    currentClockMs=214;
    (void)M11_GameView_PollDm1SourceHoldClock(&view);
    REQUIRE(view.dm1EyeDelayPending&&view.dm1EyeDelayRemaining==1&&!view.v1ChampionStatsPanelActive);
    currentClockMs=215;
    (void)M11_GameView_PollDm1SourceHoldClock(&view);
    REQUIRE(!view.dm1EyeDelayPending&&view.v1ChampionStatsPanelActive&&
        view.world.gameTick==tick&&view.world.masterRng.seed==rng&&!view.world.pc34NativeTimelineFault);
    ok=1;
cleanup:view.world.ownsDungeon=0;M11_GameView_Shutdown(&view);return ok;
}
static int missing_hold_clock_case(void)
{
    int ok=0;
    if(!cold(1,0,0,0))return 0;
    REQUIRE(M11_GameView_HandleInput(&view,M12_MENU_INPUT_CHAMPION_1_INVENTORY)!=M11_GAME_INPUT_IGNORED);
    (void)M11_GameView_BindDm1SourceHoldClock(&view,NULL);
    const uint32_t tick=view.world.gameTick,rng=view.world.masterRng.seed;
    (void)M11_GameView_HandlePointerButton(&view,20,54,2);
    REQUIRE(!view.dm1EyeDelayPending&&!view.v1EyePressActive&&!view.dm1IgnoreMouseMovements&&
        !view.dm1SourcePointerHidden&&!mouseReads&&view.world.gameTick==tick&&view.world.masterRng.seed==rng);
    ok=1;
cleanup:view.world.ownsDungeon=0;M11_GameView_Shutdown(&view);return ok;
}
/* Bind succeeds; only the later acquisition read fails or regresses. */
static int eye_clock_failure_case(int regress,int mouthOwner)
{
    static struct GameWorld_Compat before;
    unsigned char beforeChest[sizeof(rawChest)],beforeWeapon[sizeof(rawWeapon)];
    int ok=0;
    if(!cold(1,0,0,0))return 0;
    REQUIRE(M11_GameView_HandleInput(&view,M12_MENU_INPUT_CHAMPION_1_INVENTORY)!=M11_GAME_INPUT_IGNORED);
    (void)advance_clock(10);
    REQUIRE(view.dm1SourceHoldClockValid&&view.dm1SourceHoldLastMs==10);
    if(mouthOwner) {
        REQUIRE(M11_GameView_HandlePointerButton(&view,64,54,2)!=M11_GAME_INPUT_IGNORED);
        REQUIRE(view.dm1PressingMouth&&view.dm1SourcePointerHidden&&view.dm1IgnoreMouseMovements);
    }
    struct Dm1V1InputCommandQueuePc34Compat *q=&view.dm1V1MovementPipeline.commandQueue;
    REQUIRE(DM1_V1_InputCommandQueue_EnqueueMouseCommandPc34Compat(q,71,20,54,2));
    REQUIRE(DM1_V1_InputCommandQueue_EnqueueCommandPc34Compat(q,141,0,0));
    REQUIRE(DM1_V1_InputCommandQueue_EnqueueMouseCommandPc34Compat(q,254,20,54,DM1_V1_BUTTON_LEFT_UP));
    memcpy(&before,&view.world,sizeof(before));
    memcpy(beforeChest,rawChest,sizeof(beforeChest));memcpy(beforeWeapon,rawWeapon,sizeof(beforeWeapon));
    const int normal=view.dm1NormalPanel,visible=view.dm1VisiblePanel;
    if(regress)currentClockMs=9;else clockAvailable=0;
    REQUIRE(M11_GameView_PollDm1SourceCommands(&view)==M11_GAME_INPUT_IGNORED);
    REQUIRE(!view.dm1SourceHoldClockValid&&view.dm1SourceHoldLastMs==10&&
        !view.v1EyePressActive&&!view.dm1EyeLookingIcon&&!view.dm1EyeDelayPending&&!view.dm1EyeDelayRemaining);
    REQUIRE(view.dm1PressingMouth==mouthOwner&&view.dm1IgnoreMouseMovements==mouthOwner&&
        view.dm1SourcePointerHidden==mouthOwner&&view.dm1NormalPanel==normal&&view.dm1VisiblePanel==visible);
    REQUIRE(q->count==1&&q->commands[0].command==254); /* Earned F0357 retained, not rolled back. */
    REQUIRE(!memcmp(&before,&view.world,sizeof(before))&&!memcmp(beforeChest,rawChest,sizeof(beforeChest))&&
        !memcmp(beforeWeapon,rawWeapon,sizeof(beforeWeapon))&&!view.world.pc34NativeTimelineFault);
    currentMouse.buttons=0;
    (void)M11_GameView_PollDm1SourceCommands(&view);
    REQUIRE(!q->count&&!view.dm1PressingMouth&&!view.dm1IgnoreMouseMovements&&!view.dm1SourcePointerHidden);
    clockAvailable=1;currentClockMs=100;
    const struct M11_Dm1SourceHoldClockProvider recovered={read_clock,&view};
    REQUIRE(M11_GameView_BindDm1SourceHoldClock(&view,&recovered));
    REQUIRE(view.dm1SourceHoldClockValid&&!view.dm1EyeDelayPending&&!view.world.pc34NativeTimelineFault);
    ok=1;
cleanup:view.world.ownsDungeon=0;M11_GameView_Shutdown(&view);return ok;
}
static int eye_pending_clock_failure_case(int regress)
{
    static struct GameWorld_Compat before;
    int ok=0;
    if(!cold(1,0,0,0))return 0;
    REQUIRE(M11_GameView_HandleInput(&view,M12_MENU_INPUT_CHAMPION_1_INVENTORY)!=M11_GAME_INPUT_IGNORED);
    (void)advance_clock(10);
    REQUIRE(M11_GameView_HandlePointerButton(&view,20,54,2)!=M11_GAME_INPUT_IGNORED);
    REQUIRE(view.dm1EyeDelayPending&&view.dm1EyeDelayRemaining==8);
    (void)advance_clock(5);
    REQUIRE(view.dm1EyeDelayRemaining==7&&view.dm1SourceHoldLastMs==15&&
        view.dm1SourceHoldVblankPhase==18425000u&&!view.v1ChampionStatsPanelActive);
    currentMouse.buttons=0;
    (void)M11_GameView_HandlePointerButtonRelease(&view,20,54,2);
    struct Dm1V1InputCommandQueuePc34Compat *q=&view.dm1V1MovementPipeline.commandQueue;
    REQUIRE(q->count==1&&q->commands[0].command==254);
    memcpy(&before,&view.world,sizeof(before));
    const unsigned short openChest=view.v1OpenChestThing;
    const int normal=view.dm1NormalPanel,visible=view.dm1VisiblePanel;
    if(regress)currentClockMs=14;else clockAvailable=0;
    REQUIRE(M11_GameView_PollDm1SourceHoldClock(&view)==M11_GAME_INPUT_IGNORED);
    REQUIRE(!view.dm1SourceHoldClockValid&&view.dm1SourceHoldLastMs==15&&
        view.dm1SourceHoldVblankPhase==18425000u&&!view.dm1EyeDelayPending&&!view.dm1EyeDelayRemaining&&
        !view.v1EyePressActive&&!view.dm1EyeLookingIcon&&!view.dm1IgnoreMouseMovements&&!view.dm1SourcePointerHidden);
    REQUIRE(q->count==1&&q->commands[0].command==254&&!view.v1ChampionStatsPanelActive&&
        view.v1OpenChestThing==openChest&&view.dm1NormalPanel==normal&&view.dm1VisiblePanel==visible&&
        !memcmp(&before,&view.world,sizeof(before))&&!view.world.pc34NativeTimelineFault);
    (void)M11_GameView_PollDm1SourceCommands(&view);
    REQUIRE(!q->count&&!view.dm1EyeDelayPending&&!view.dm1SourcePointerHidden);
    clockAvailable=1;currentClockMs=100;
    const struct M11_Dm1SourceHoldClockProvider recovered={read_clock,&view};
    REQUIRE(M11_GameView_BindDm1SourceHoldClock(&view,&recovered));
    REQUIRE(view.dm1SourceHoldClockValid&&!view.dm1EyeDelayPending&&
        view.dm1SourceHoldVblankPhase==18425000u&&!view.v1ChampionStatsPanelActive);
    ok=1;
cleanup:view.world.ownsDungeon=0;M11_GameView_Shutdown(&view);return ok;
}
static int eye_mouth_release_case(void)
{
    int ok=0;
    if(!cold(1,0,0,0))return 0;
    REQUIRE(M11_GameView_HandleInput(&view,M12_MENU_INPUT_CHAMPION_1_INVENTORY)!=M11_GAME_INPUT_IGNORED);
    const uint32_t tick=view.world.gameTick;
    REQUIRE(M11_GameView_HandlePointerButton(&view,20,54,2)!=M11_GAME_INPUT_IGNORED);
    REQUIRE(complete_eye_delay());
    REQUIRE(view.v1EyePressActive&&view.v1ChampionStatsPanelActive&&
        view.dm1VisiblePanel==M11_DM1_PANEL_STATISTICS&&view.dm1NormalPanel==M11_DM1_PANEL_CHEST);
    REQUIRE(M11_GameView_HandlePointerButton(&view,64,54,2)!=M11_GAME_INPUT_IGNORED);
    REQUIRE(view.v1EyePressActive&&view.dm1PressingMouth&&view.dm1VisiblePanel==M11_DM1_PANEL_FOOD);
    (void)M11_GameView_HandleInput(&view,M12_MENU_INPUT_SAVE_GAME);
    (void)M11_GameView_HandleInput(&view,M12_MENU_INPUT_FREEZE_TOGGLE);
    REQUIRE(!view.dialogOverlayActive&&!M11_GameView_Dm1OriginalFrozen(&view)&&
        view.v1EyePressActive&&view.dm1PressingMouth);
    currentMouse.buttons=0;
    (void)M11_GameView_HandlePointerButtonRelease(&view,64,54,2);
    REQUIRE(!view.v1EyePressActive&&!view.dm1PressingMouth&&!view.dm1IgnoreMouseMovements&&
        !view.dm1SourcePointerHidden&&!view.v1ChampionStatsPanelActive&&
        view.v1OpenChestThing==(THING_TYPE_CONTAINER<<10)&&view.v1OpenChestSlotsValid);
    REQUIRE(view.dm1VisiblePanel==M11_DM1_PANEL_CHEST&&view.dm1NormalPanel==M11_DM1_PANEL_CHEST&&
        view.world.gameTick==tick&&!view.world.pc34NativeTimelineFault);
    ok=1;
cleanup:view.world.ownsDungeon=0;M11_GameView_Shutdown(&view);return ok;
}
static int source_child_cache_case(int eye)
{
    int ok=0;
    if(!cold(1,0,0,0))return 0;
    REQUIRE(M11_GameView_HandleInput(&view,M12_MENU_INPUT_CHAMPION_1_INVENTORY)!=M11_GAME_INPUT_IGNORED);
    REQUIRE(M11_GameView_HandlePointerButton(&view,eye?20:64,54,2)!=M11_GAME_INPUT_IGNORED);
    if(eye)REQUIRE(complete_eye_delay());
    const int visible=eye?M11_DM1_PANEL_STATISTICS:M11_DM1_PANEL_FOOD;
    REQUIRE((eye?view.v1EyePressActive:view.dm1PressingMouth)&&view.dm1ClosedChestSlotsChampionOrdinal==1&&
        view.v1OpenChestThing==THING_NONE&&!view.v1OpenChestSlotsValid&&
        view.v1OpenChestSlotsOwner==THING_NONE);
    const uint32_t tick=view.world.gameTick,rng=view.world.masterRng.seed;
    const unsigned short load=view.world.party.champions[0].load;
    const unsigned short next=weapon.next;
    struct Dm1V1InputCommandQueuePc34Compat *q=&view.dm1V1MovementPipeline.commandQueue;
    /* Public source-command ingress represents previously accepted parents;
     * no direct child-handler call or physical-driver positive is fabricated. */
    REQUIRE(DM1_V1_InputCommandQueue_EnqueueMouseCommandPc34Compat(q,28,8,94,2));
    REQUIRE(M11_GameView_PollDm1SourceCommands(&view)!=M11_GAME_INPUT_IGNORED);
    REQUIRE(view.world.party.champions[0].inventory[CHAMPION_SLOT_HAND_LEFT]==THING_NONE&&
        M11_GameView_GetV1LeaderHandThing(&view)==(THING_TYPE_WEAPON<<10));
    REQUIRE(view.dm1VisiblePanel==visible&&view.v1FoodWaterPanelActive==!eye);
    REQUIRE(DM1_V1_InputCommandQueue_EnqueueMouseCommandPc34Compat(q,81,120,94,2));
    REQUIRE(M11_GameView_PollDm1SourceCommands(&view)!=M11_GAME_INPUT_IGNORED);
    REQUIRE(M11_GameView_GetV1LeaderHandThing(&view)==THING_NONE&&
        view.v1OpenChestSlots[0]==(THING_TYPE_WEAPON<<10)&&view.v1OpenChestThing==THING_NONE);
    REQUIRE(view.dm1NormalPanel==M11_DM1_PANEL_CHEST&&view.dm1VisiblePanel==visible&&
        view.v1FoodWaterPanelActive==!eye&&chest.slot==THING_ENDOFLIST&&weapon.next==next);
    REQUIRE(view.world.party.champions[0].load==load);
    REQUIRE(DM1_V1_InputCommandQueue_EnqueueMouseCommandPc34Compat(q,81,120,94,2));
    REQUIRE(M11_GameView_PollDm1SourceCommands(&view)!=M11_GAME_INPUT_IGNORED);
    REQUIRE(view.v1OpenChestSlots[0]==THING_NONE&&M11_GameView_GetV1LeaderHandThing(&view)==(THING_TYPE_WEAPON<<10));
    REQUIRE(view.world.party.champions[0].load==load&&view.world.gameTick==tick&&
        view.world.masterRng.seed==rng&&!view.world.pc34NativeTimelineFault);
    currentMouse.buttons=0;
    (void)M11_GameView_HandlePointerButtonRelease(&view,120,94,2);
    REQUIRE(!view.v1EyePressActive&&!view.dm1PressingMouth&&!view.dm1ClosedChestSlotsChampionOrdinal&&
        view.v1OpenChestThing==(THING_TYPE_CONTAINER<<10)&&
        view.v1OpenChestSlots[0]==THING_NONE&&
        M11_GameView_GetV1LeaderHandThing(&view)==(THING_TYPE_WEAPON<<10));
    REQUIRE(chest.slot==THING_ENDOFLIST&&weapon.next==next&&
        (rawChest[2]|((unsigned)rawChest[3]<<8))==THING_ENDOFLIST&&
        (rawWeapon[0]|((unsigned)rawWeapon[1]<<8))==next);
    ok=1;
cleanup:view.world.ownsDungeon=0;M11_GameView_Shutdown(&view);return ok;
}
static int eye_current_case(int missing,int queued)
{
    int ok=0;
    if(!cold(1,0,0,0))return 0;
    REQUIRE(M11_GameView_HandleInput(&view,M12_MENU_INPUT_CHAMPION_1_INVENTORY)!=M11_GAME_INPUT_IGNORED);
    const uint32_t tick=view.world.gameTick,rng=view.world.masterRng.seed;
    if(missing)M11_GameView_BindDm1CurrentMouse(&view,NULL);
    if(queued)REQUIRE(DM1_V1_InputCommandQueue_EnqueueCommandPc34Compat(
        &view.dm1V1MovementPipeline.commandQueue,141,0,0));
    currentMouse.buttons=queued?2:0;
    (void)M11_GameView_HandlePointerButton(&view,20,54,2);
    if(queued){
        REQUIRE(!mouseReads&&!view.v1EyePressActive&&
            view.dm1V1MovementPipeline.commandQueue.count==1&&
            view.dm1V1MovementPipeline.commandQueue.commands[0].command==71);
        currentMouse.buttons=0;
        (void)M11_GameView_PollDm1SourceCommands(&view);
    }
    if(!missing)REQUIRE(mouseIgnoreSeen&&mouseEyeSeen);
    REQUIRE(mouseReads==(missing?0u:1u)&&!view.v1EyePressActive&&!view.dm1IgnoreMouseMovements&&
        !view.dm1SourcePointerHidden&&!view.v1ChampionStatsPanelActive&&
        view.v1OpenChestThing==(THING_TYPE_CONTAINER<<10)&&view.v1OpenChestSlotsValid);
    REQUIRE(view.world.gameTick==tick&&view.world.masterRng.seed==rng&&!view.world.pc34NativeTimelineFault);
    ok=1;
cleanup:view.world.ownsDungeon=0;M11_GameView_Shutdown(&view);return ok;
}
static int eye_discard_case(void)
{
    int ok=0;
    if(!cold(1,0,0,0))return 0;
    REQUIRE(M11_GameView_HandleInput(&view,M12_MENU_INPUT_CHAMPION_1_INVENTORY)!=M11_GAME_INPUT_IGNORED);
    struct Dm1V1InputCommandQueuePc34Compat *q=&view.dm1V1MovementPipeline.commandQueue;
    REQUIRE(DM1_V1_InputCommandQueue_EnqueueMouseCommandPc34Compat(q,71,20,54,2));
    REQUIRE(DM1_V1_InputCommandQueue_EnqueueCommandPc34Compat(q,141,0,0));
    REQUIRE(DM1_V1_InputCommandQueue_EnqueueMouseCommandPc34Compat(q,254,20,54,DM1_V1_BUTTON_LEFT_UP));
    const uint32_t tick=view.world.gameTick;
    REQUIRE(M11_GameView_PollDm1SourceCommands(&view)!=M11_GAME_INPUT_IGNORED);
    REQUIRE(mouseReads==1&&mouseIgnoreSeen&&mouseEyeSeen&&view.v1EyePressActive&&view.dm1IgnoreMouseMovements&&view.dm1SourcePointerHidden);
    REQUIRE(q->count==1&&q->commands[0].command==254&&view.dm1EyeDelayPending&&
        !view.v1ChampionStatsPanelActive);
    currentMouse.buttons=0;
    REQUIRE(M11_GameView_PollDm1SourceCommands(&view)==M11_GAME_INPUT_IGNORED);
    REQUIRE(M11_GameView_AdvanceIdleTick(&view)==M11_GAME_INPUT_IGNORED);
    REQUIRE(q->count==1&&view.world.gameTick==tick);
    REQUIRE(complete_eye_delay());
    REQUIRE(view.v1ChampionStatsPanelActive&&q->count==1);
    currentMouse.buttons=0;
    REQUIRE(M11_GameView_PollDm1SourceCommands(&view)!=M11_GAME_INPUT_IGNORED);
    REQUIRE(!q->count&&!view.v1EyePressActive&&!view.dm1IgnoreMouseMovements&&!view.dm1SourcePointerHidden&&
        view.v1OpenChestThing==(THING_TYPE_CONTAINER<<10)&&view.world.gameTick==tick);
    ok=1;
cleanup:view.world.ownsDungeon=0;M11_GameView_Shutdown(&view);return ok;
}
static int wall_case(int square,int left,int missing,int noParty)
{
    int ok=0;
    if(noParty){
        if(!admitted_view_options_with_leader(M12_PRESENTATION_V1_ORIGINAL,
            M11_GAME_SOURCE_BUILTIN_CATALOG,0,0,0,DIR_NORTH,0,-1,0,0,square))return 0;
        bind_mouse(left);
    }else if(!cold(0,0,0,square))return 0;
    currentMouse.buttons=left;
    if(missing)M11_GameView_BindDm1CurrentMouse(&view,NULL);
    const uint32_t tick=view.world.gameTick,rng=view.world.masterRng.seed;
    const unsigned char oldSquare=fixture.squares[0][1];
    const int audio=view.audioEventCount;
    const int closedImaginary=(oldSquare>>5)==DUNGEON_ELEMENT_FAKEWALL&&
        (oldSquare&1)&&!(oldSquare&4);
    const int effectiveWall=(oldSquare>>5)==DUNGEON_ELEMENT_WALL||
        ((oldSquare>>5)==DUNGEON_ELEMENT_FAKEWALL&&!(oldSquare&4));
    /* Screen(64,60) -> viewport(64,27), authentic C745 and outside C05. */
    (void)M11_GameView_HandlePointerButton(&view,64,60,2);
    REQUIRE(!view.world.pc34NativeTimelineFault&&fixture.squares[0][1]==oldSquare);
    REQUIRE(view.world.masterRng.seed==rng);
    if(noParty||!effectiveWall){
        REQUIRE(view.world.gameTick==tick&&!view.dm1PressingClosedWall&&!view.dm1SourcePointerHidden);
    }else{
        REQUIRE(view.world.gameTick==tick+1&&view.world.timeline.nowTick==tick+1&&
            view.vblankTiming.stopWaitingForInput);
        REQUIRE(view.dm1PressingClosedWall==(closedImaginary&&left&&!missing));
        REQUIRE(view.dm1IgnoreMouseMovements==view.dm1PressingClosedWall&&
            view.dm1SourcePointerHidden==view.dm1PressingClosedWall);
        if(closedImaginary){
            REQUIRE(view.audioEventCount==audio);
            if(!missing)REQUIRE(mouseIgnoreSeen&&mouseWallSeen);
        }
        else REQUIRE(view.audioEventCount>audio);
        if(view.dm1PressingClosedWall){
            const uint32_t heldTick=view.world.gameTick;
            (void)M11_GameView_HandlePointerButton(&view,64,60,2);
            REQUIRE(view.world.gameTick==heldTick&&view.dm1PressingClosedWall);
        }
        currentMouse.buttons=0;
        (void)M11_GameView_HandlePointerButtonRelease(&view,64,60,2);
        REQUIRE(!view.dm1PressingClosedWall&&!view.dm1IgnoreMouseMovements&&!view.dm1SourcePointerHidden);
        REQUIRE(view.world.gameTick==tick+1);
    }
    REQUIRE(!view.v1FoodCommandPending);
    ok=1;
cleanup:view.world.ownsDungeon=0;M11_GameView_Shutdown(&view);return ok;
}
static int wall_front_change_case(void)
{
    int ok=0;
    if(!cold(0,0,0,(DUNGEON_ELEMENT_FAKEWALL<<5)|1))return 0;
    REQUIRE(M11_GameView_HandlePointerButton(&view,64,60,2)!=M11_GAME_INPUT_IGNORED);
    REQUIRE(view.dm1PressingClosedWall);
    const uint32_t tick=view.world.gameTick;
    REQUIRE(M11_GameView_HandleInput(&view,M12_MENU_INPUT_LEFT)!=M11_GAME_INPUT_IGNORED);
    REQUIRE(view.world.party.direction==DIR_WEST&&view.world.gameTick==tick+1);
    REQUIRE(!view.dm1PressingClosedWall&&!view.dm1IgnoreMouseMovements&&
        !view.dm1SourcePointerHidden&&!view.world.pc34NativeTimelineFault);
    REQUIRE(fixture.squares[0][1]==((DUNGEON_ELEMENT_FAKEWALL<<5)|1));
    ok=1;
cleanup:view.world.ownsDungeon=0;M11_GameView_Shutdown(&view);return ok;
}
static int zone_case(void)
{
    DM1_V1_LayoutZoneRectPc34 a,b;
    if(!dm1_v1_wall_knock_zone_pc34(745,&a)||!dm1_v1_wall_knock_zone_pc34(746,&b))return 0;
    if(a.x!=32||a.y!=14||a.w!=80||a.h!=56||b.x!=112||b.y!=14||b.w!=80||b.h!=56)return 0;
    if(!dm1_v1_wall_knock_point_pc34(32,14)||!dm1_v1_wall_knock_point_pc34(111,69)||
       !dm1_v1_wall_knock_point_pc34(112,14)||!dm1_v1_wall_knock_point_pc34(191,69)||
       dm1_v1_wall_knock_point_pc34(31,14)||dm1_v1_wall_knock_point_pc34(192,69)||
       dm1_v1_wall_knock_point_pc34(32,13)||dm1_v1_wall_knock_point_pc34(191,70))return 0;
    return 1;
}
static int death_case(int wall)
{
    int ok=0;
    struct TickResult_Compat producer;
    if(!cold(1,0,1,wall==1?193:0))return 0;
    if(wall==1){
        REQUIRE(M11_GameView_HandlePointerButton(&view,64,60,2)!=M11_GAME_INPUT_IGNORED);
        REQUIRE(view.dm1PressingClosedWall);
    }else{
        REQUIRE(M11_GameView_HandleInput(&view,M12_MENU_INPUT_CHAMPION_1_INVENTORY)!=M11_GAME_INPUT_IGNORED);
        REQUIRE(M11_GameView_HandlePointerButton(&view,wall==2?20:64,54,2)!=M11_GAME_INPUT_IGNORED);
        if(wall==2){REQUIRE(view.v1EyePressActive);REQUIRE(complete_eye_delay());}
        else REQUIRE(view.dm1PressingMouth);
    }
    REQUIRE(view.world.party.activeChampionIndex==0&&view.world.party.champions[0].hp.current==1);
    memset(&producer,0,sizeof(producer));
    REQUIRE(F0322_ORCH_PoisonChampionWithContext_Compat(&view.world,0,2,&producer,NULL));
    REQUIRE(view.world.party.champions[0].hp.current==1);
    (void)M11_GameView_AdvanceIdleTick(&view);
    REQUIRE(!view.world.pc34NativeTimelineFault&&!view.world.party.champions[0].hp.current);
    REQUIRE(!view.v1EyePressActive&&!view.dm1PressingMouth&&!view.dm1PressingClosedWall&&!view.dm1IgnoreMouseMovements&&
        !view.dm1SourcePointerHidden&&!view.inventoryPanelActive&&
        view.v1OpenChestThing==THING_NONE&&view.world.party.activeChampionIndex==1);
    REQUIRE(view.world.party.champions[0].inventory[CHAMPION_SLOT_ACTION_HAND]==THING_NONE);
    /* The real death/drop path, not C254's normal-panel reopener, owns it. */
    REQUIRE(chest.next!=THING_NONE);
    ok=1;
cleanup:view.world.ownsDungeon=0;M11_GameView_Shutdown(&view);return ok;
}
static int rejected_boundary_case(void)
{
    static M11_GameViewState before;
    int ok=0;
    if(!cold(1,0,0,0))return 0;
    REQUIRE(M11_GameView_HandleInput(&view,M12_MENU_INPUT_CHAMPION_1_INVENTORY)!=M11_GAME_INPUT_IGNORED);
    /* A declared terminal invalid boundary is a negative admission fixture,
     * never a repair of a successful gameplay case. */
    view.world.pc34NativeTimelineFault=1;
    memcpy(&before,&view,sizeof(before));
    REQUIRE(M11_GameView_HandlePointerButton(&view,64,54,2)==M11_GAME_INPUT_IGNORED);
    REQUIRE(M11_GameView_HandlePointerMove(&view,200,100)==M11_GAME_INPUT_IGNORED);
    REQUIRE(M11_GameView_HandlePointerButtonRelease(&view,64,54,2)==M11_GAME_INPUT_IGNORED);
    REQUIRE(mouseReads==0&&!memcmp(&before,&view,sizeof(before)));
    ok=1;
cleanup:view.world.ownsDungeon=0;M11_GameView_Shutdown(&view);return ok;
}
int main(void)
{
    if(!panel_hold_case(1,0)||!panel_hold_case(2,0)||!panel_hold_case(0,1)||
       !current_state_case(1,0)||!current_state_case(0,0)||!current_state_case(0,1)||
       !already_food_case()||!held_nonfood_case()||!death_case(0)||!death_case(1)||!death_case(2)||!rejected_boundary_case()||
       !candidate_parent_case(64,54,70)||!candidate_parent_case(20,54,71)||
       !candidate_parent_case(130,115,81)||!pending_current_list_case()||!eye_mouth_release_case()||!source_child_cache_case(0)||!source_child_cache_case(1)||
       !eye_pending_clock_failure_case(0)||!eye_pending_clock_failure_case(1)||!eye_clock_failure_case(0,0)||!eye_clock_failure_case(1,0)||!eye_clock_failure_case(0,1)||!missing_hold_clock_case()||!eye_acquisition_clock_case(0)||!eye_acquisition_clock_case(1)||!hold_clock_frozen_owner_case()||!eye_clock_owner_case(0)||!eye_clock_owner_case(1)||!eye_current_case(1,0)||!eye_current_case(0,0)||!eye_current_case(0,1)||!eye_discard_case()||
       !zone_case()||!wall_case(193,2,0,0)||!wall_case(193,0,0,0)||
       !wall_case(193,2,1,0)||!wall_case(193,2,0,1)||!wall_case(197,2,0,0)||
       !wall_case(192,2,0,0)||!wall_case(256,2,0,0)||!wall_front_change_case())return 1;
    puts("DM1 source mouth/wall holds: logical controls PASS");return 0;
}
#else
/* The SAME source file can compile against coherent old headers/runtime.
 * It demonstrates the missing source LEFT_UP restoration through old public
 * APIs; it is not a physical-driver or original-pixel positive claim. */
int main(void)
{
    int ok=0;
    if(!admitted_view_options_with_leader(M12_PRESENTATION_V1_ORIGINAL,
        M11_GAME_SOURCE_BUILTIN_CATALOG,2,0,1,DIR_NORTH,0,0,1,0,0))return 1;
    REQUIRE(M11_GameView_HandleInput(&view,M12_MENU_INPUT_CHAMPION_1_INVENTORY)!=M11_GAME_INPUT_IGNORED);
    REQUIRE(view.inventoryPanelActive&&view.v1OpenChestThing==(THING_TYPE_CONTAINER<<10)&&view.v1OpenChestSlotsValid);
    const uint32_t tick=view.world.gameTick;
    REQUIRE(M11_GameView_HandlePointerButton(&view,64,54,2)!=M11_GAME_INPUT_IGNORED);
    REQUIRE(view.v1FoodWaterPanelActive&&view.v1OpenChestThing==THING_NONE);
    (void)M11_GameView_HandlePointerButtonRelease(&view,64,54,2);
    REQUIRE(view.v1OpenChestThing==(THING_TYPE_CONTAINER<<10)&&view.v1OpenChestSlotsValid&&
        !view.v1FoodWaterPanelActive&&view.world.gameTick==tick&&!view.world.pc34NativeTimelineFault);
    ok=1;
cleanup:view.world.ownsDungeon=0;M11_GameView_Shutdown(&view);return ok?0:1;
}
#endif
