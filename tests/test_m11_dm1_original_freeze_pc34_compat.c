/* Constructed native owner/clock controls, not original-media/pixel parity.
 * COMMAND.C C147/C148:2383-2436; GAMELOOP.C:219; F0357:1323-1380.
 * Raw keyboard/mouse list production is tested by its separate typed owner. */
#include "m11_game_view.h"
#include "dm1_v1_resident_tp_fixture.h"
#include "memory_champion_lifecycle_pc34_compat.h"
#include <stdio.h>
#include <string.h>
unsigned short G2157_;
unsigned char *G2159_puc_Bitmap_Source, *G2160_puc_Bitmap_Destination;
static ResidentTpFixture fixture;
static M11_GameViewState view;
static struct GameWorld_Compat before;
static struct DM1_EventQueue_V1 poolBefore;
static ResidentTpFixture pointedBefore;
static struct DungeonJunk_Compat heldJunk;
static unsigned char heldRaw[4];
static unsigned char pixels[320 * 200];

static int setup(void)
{
    RT_CHECK(rt_init(&fixture, 0));
    /* Empty source floor, before any native producer. The test needs no
     * creatures, injected EVENTs, extracted media or renderer assets. */
    fixture.things.groupCount = fixture.things.thingCounts[4] =
        fixture.dungeon.header.thingCounts[4] = 0;
    fixture.things.teleporterCount = fixture.things.thingCounts[1] =
        fixture.dungeon.header.thingCounts[1] = 0;
    fixture.world.creatureAICount = fixture.world.pc34ActiveGroupSourceCount = 0;
    memset(fixture.squares[0], DUNGEON_ELEMENT_CORRIDOR << 5, sizeof(fixture.squares[0]));
    for (int i = 0; i < 8; ++i) fixture.heads[i] = THING_NONE;
    memset(fixture.columns, 0, sizeof(fixture.columns));
    /* A real cold allocated C10 owner, before native producers. */
    memset(&heldJunk, 0, sizeof(heldJunk));
    heldJunk.next = THING_ENDOFLIST;
    rt_word(heldRaw, THING_ENDOFLIST); rt_word(heldRaw + 2, 0);
    fixture.things.junks = &heldJunk;
    fixture.things.junkCount = fixture.things.thingCounts[10] =
        fixture.dungeon.header.thingCounts[10] = 1;
    fixture.things.rawThingData[10] = heldRaw;
    struct ChampionState_Compat *hero = &fixture.world.party.champions[0];
    hero->stamina.current = hero->stamina.maximum = 400;
    hero->food = hero->water = 1500;
    for (int i = 0; i < CHAMPION_ATTR_COUNT; ++i)
        hero->attributes[i] = hero->attributeMaximums[i] = 30;
    RT_CHECK(F0859_LIFECYCLE_Init_Compat(&fixture.world.lifecycle, &fixture.world.party));
    RT_CHECK(F0196_DM1_GROUP_InitializeActiveGroups_Compat(&fixture.world));
    RT_CHECK(F0730_TIMELINE_InitNativePC34_Compat(&fixture.world.timeline, 100, 8));
    /* This declared synthetic program profile exercises the M11 consumer,
     * not the authenticated menu/media constructor or song driver. */
    M11_GameView_Init(&view);
    view.world = fixture.world;
    view.active = 1;
    view.sourceKind = M11_GAME_SOURCE_DIRECT_DUNGEON;
    view.presentationMode = M12_PRESENTATION_V1_ORIGINAL;
    memcpy(view.sourceId, "dm1", 4);
    memcpy(view.bootAssetMd5, "fa6b1aa29e191418713bf2cda93d962e", 33);
    DM1_V1_VBlankTiming_ConfigurePc34(&view.vblankTiming);
    /* Genuine F0322 -> source F0320 publication creates future C75/C12
     * owners before freeze. No EVENT or pool clock is installed by hand. */
    struct TickResult_Compat result = {0};
    struct TickInput_Compat input = {0};
    DM1RuntimeContext_Compat context = {0};
    context.leaderHandThing = THING_NONE;
    context.projectileSourceProfileBound = 1;
    context.projectileSourceProfile = DM1_F0216_SOURCE_PC34;
    RT_CHECK(F0322_ORCH_PoisonChampionWithContext_Compat(&view.world, 0, 2, &result, &context));
    input.command = CMD_NONE;
    RT_CHECK(F0884_ORCH_ApplySourceFrameCommand_Compat(&view.world, &input, &result) == ORCH_OK);
    RT_CHECK(F0884_ORCH_EndSourceInputPhaseWithContext_Compat(
        &view.world, &result, NULL, NULL, NULL, &context) == ORCH_OK);
    RT_CHECK(view.world.gameTick == 101 && view.world.timeline.nowTick == 101 &&
        view.world.timeline.count == 2 && view.world.lifecycle.champions[0].poisonEventCount == 1);
    RT_CHECK(M11_GameView_Dm1OriginalFreezeAvailable(&view));
    RT_CHECK(!M11_GameView_Dm1OriginalFrozen(&view));
    return 1;
}

static int clock_and_negative_inputs(void)
{
    RT_CHECK(setup());
    before = view.world;
    RT_CHECK(M11_GameView_ApplyDm1OriginalFreezeCommand(&view, 148) == M11_GAME_INPUT_IGNORED);
    RT_CHECK(M11_GameView_ApplyDm1OriginalFreezeCommand(&view, 147) == M11_GAME_INPUT_REDRAW);
    RT_CHECK(M11_GameView_Dm1OriginalFrozen(&view) && !view.pauseReasons);
    /* Snapshot after intentional F0456/queue cleanup, before frozen service. */
    before = view.world;
    poolBefore = view.world.timeline.nativePool;
    pointedBefore = fixture;
    int savedPresentation = view.presentationMode;
    view.presentationMode = savedPresentation + 1; /* Host-side mode corruption cannot lose ownership. */
    RT_CHECK(M11_GameView_Dm1OriginalFrozen(&view));
    RT_CHECK(!M11_GameView_Dm1OriginalFreezeAvailable(&view));
    DM1_V1_VBlankTiming_Update(&view.vblankTiming, 330);
    RT_CHECK(view.vblankTiming.stopWaitingForInput);
    RT_CHECK(!M11_GameView_Dm1V1SourceTickReadyForInput(&view));
    RT_CHECK(!M11_GameView_Dm1V1FreshMotionClosesInputWait(&view, M12_MENU_INPUT_UP));
    RT_CHECK(!M11_GameView_InputConsumesDm1V1SourceTick(&view, M12_MENU_INPUT_UP));
    RT_CHECK(M11_GameView_AdvanceIdleTick(&view) == M11_GAME_INPUT_IGNORED);
    RT_CHECK(M11_GameView_HandleInput(&view, M12_MENU_INPUT_UP) == M11_GAME_INPUT_IGNORED);
    RT_CHECK(M11_GameView_HandleInput(&view, M12_MENU_INPUT_ACTION) == M11_GAME_INPUT_IGNORED);
    RT_CHECK(M11_GameView_HandleInput(&view, M12_MENU_INPUT_SAVE_GAME) == M11_GAME_INPUT_IGNORED);
    RT_CHECK(!M11_GameView_CastSpell(&view) && !M11_GameView_UseItem(&view));
    RT_CHECK(memcmp(&before, &view.world, sizeof(before)) == 0);
    RT_CHECK(memcmp(&poolBefore, &view.world.timeline.nativePool, sizeof(poolBefore)) == 0);
    RT_CHECK(memcmp(&pointedBefore, &fixture, sizeof(fixture)) == 0);
    RT_CHECK(M11_GameView_ApplyDm1OriginalFreezeCommand(&view, 147) == M11_GAME_INPUT_IGNORED);
    RT_CHECK(M11_GameView_ApplyDm1OriginalFreezeCommand(&view, 148) == M11_GAME_INPUT_REDRAW);
    RT_CHECK(!M11_GameView_Dm1OriginalFrozen(&view));
    view.presentationMode = savedPresentation;
    RT_CHECK(M11_GameView_Dm1V1SourceTickReadyForInput(&view));
    RT_CHECK(view.vblankTiming.stopWaitingForInput && view.world.gameTick == 101 &&
        view.world.timeline.nowTick == 101 && memcmp(&before, &view.world, sizeof(before)) == 0);
    RT_CHECK(M11_GameView_AdvanceIdleTick(&view) != M11_GAME_INPUT_IGNORED);
    RT_CHECK(view.world.gameTick == 102 && view.world.timeline.nowTick == 102 &&
        view.world.timeline.nativePool.gameTick == 102);
    puts("PASS source freeze gates world; resumed source phase advances exactly once");
    return 1;
}

static int modal_drag_and_renderer(void)
{
    RT_CHECK(setup());
    view.inventoryPanelActive = 1;
    view.dm1InventoryChampionOrdinal = 1;
    view.resting = view.world.partyIsResting = view.world.lifecycle.rest.isResting = 1;
    view.v1EyePressActive = 1;
    RT_CHECK(M11_GameView_ApplyDm1OriginalFreezeCommand(&view, 147) == M11_GAME_INPUT_IGNORED);
    RT_CHECK(view.vblankTiming.gameTimeTicking);
    view.v1EyePressActive = 0;
    view.candidateMirrorRenameActive = 1;
    RT_CHECK(M11_GameView_ApplyDm1OriginalFreezeCommand(&view, 147) == M11_GAME_INPUT_IGNORED);
    view.candidateMirrorRenameActive = 0;
    view.leaderHandThing = (unsigned short)(10 << 10);
    struct DungeonJunk_Compat heldBefore = heldJunk;
    unsigned char rawBefore[4]; memcpy(rawBefore, heldRaw, sizeof(rawBefore));
    view.v1InventoryDragActive = 1;
    view.v1InventoryDragSourceSlotBox = 8;
    RT_CHECK(M11_GameView_ApplyDm1OriginalFreezeCommand(&view, 147) == M11_GAME_INPUT_REDRAW);
    RT_CHECK(!view.v1InventoryDragActive && !view.v1InventoryDragSourceSlotBox);
    RT_CHECK(view.leaderHandThing == (10 << 10) &&
        memcmp(&heldBefore, &heldJunk, sizeof(heldBefore)) == 0 &&
        memcmp(rawBefore, heldRaw, sizeof(rawBefore)) == 0);
    /* CloseChest is intentional transition work; frozen simulation begins here. */
    before = view.world;
    poolBefore = view.world.timeline.nativePool;
    RT_CHECK(view.inventoryPanelActive && view.dm1InventoryChampionOrdinal == 1 && view.resting);
    /* A desktop release has no destination exchange. Source C129/C254
     * cleanup is exercised by its actual typed-dispatch owner separately. */
    /* Combined producer now admits the real reserved C254 before cleanup;
     * accepting that source post requests redraw, with no world phase. */
    RT_CHECK(M11_GameView_HandlePointerButtonRelease(&view, 200, 80, 2) == M11_GAME_INPUT_REDRAW);
    RT_CHECK(memcmp(&before, &view.world, sizeof(before)) == 0);
    memset(pixels, 0x55, sizeof(pixels));
    M11_GameView_Draw(&view, pixels, 320, 200);
    RT_CHECK(pixels[33 * 320] == 0 && pixels[168 * 320 + 223] == 0);
    RT_CHECK(pixels[5 * 320 + 5] == 0x55);
    RT_CHECK(memcmp(&before, &view.world, sizeof(before)) == 0);
    RT_CHECK(M11_GameView_ApplyDm1OriginalFreezeCommand(&view, 148) == M11_GAME_INPUT_REDRAW);
    RT_CHECK(view.leaderHandThing == (10 << 10) &&
        memcmp(&heldBefore, &heldJunk, sizeof(heldBefore)) == 0 &&
        memcmp(rawBefore, heldRaw, sizeof(rawBefore)) == 0);
    RT_CHECK(view.inventoryPanelActive && view.dm1InventoryChampionOrdinal == 1 && view.resting &&
        view.world.partyIsResting && view.world.lifecycle.rest.isResting);
    puts("PASS preserved inventory/REST ownership and no desktop exchange/source drawing RNG");
    return 1;
}

int main(void)
{
    if (!clock_and_negative_inputs() || !modal_drag_and_renderer()) return 1;
    puts("PASS constructed Original C147/C148 consumer controls; raw list/media capture scope separate");
    return 0;
}
