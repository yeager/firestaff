/* Native display lifetime uses actual F0889/F0887 emissions. The fixture
 * has no original graphics and makes no ordinary native-boot parity claim. */
#define main native_damage_core_unused_main
#include "test_dm1_native_damage_hide_pc34_compat.c"
#undef main
#include "m11_game_view.h"
static M11_GameViewState slow, fast, frozen;
static int slowInitialized, fastInitialized;
static void shutdown_view(M11_GameViewState *view, int *initialized)
{
    if (*initialized) {
        /* The fixture owns the dungeon/raw/typed storage. Only the live
         * view owns its frontend resources; frozen is a borrowed snapshot. */
        M11_GameView_Shutdown(view);
        *initialized = 0;
    }
}
static void reset_view(M11_GameViewState *view)
{
    int *initialized = view == &slow ? &slowInitialized : &fastInitialized;
    shutdown_view(view, initialized);
    M11_GameView_Init(view);
    *initialized = 1;
}
static int init_view(M11_GameViewState *view)
{
    reset_view(view);
    view->active = 1; view->world = f.world; view->world.ownsDungeon = 0;
    view->world.pendingChampionCombat[0].damageApplied = 9;
    view->world.pendingChampionCombat[0].woundMaskAdded = COMBAT_WOUND_TORSO;
    memset(&view->lastTickResult, 0, sizeof(view->lastTickResult));
    F0889_ORCH_ApplyPendingDamage_Compat(&view->world, &view->lastTickResult);
    M11_GameView_ProcessTickEmissions(view);
    RT_CHECK(view->world.pc34ChampionDamageEvents[0].active &&
             view->championDamageTimer[0] > 0 && view->championDamageAmount[0] == 9);
    return 1;
}
static int dispatch_view(M11_GameViewState *view, unsigned tick)
{
    DM1RuntimeContext_Compat context;
    memset(&context, 0, sizeof(context));
    context.projectileSourceProfileBound = 1; context.projectileSourceProfile = DM1_F0216_SOURCE_PC34;
    RT_CHECK(F0724_TIMELINE_Tick_Compat(&view->world.timeline, tick - view->world.timeline.nowTick));
    view->world.gameTick = tick;
    memset(&view->lastTickResult, 0, sizeof(view->lastTickResult));
    int count = F0887_ORCH_DispatchTimelineEventsWithContext_Compat(
        &view->world, &view->lastTickResult, &context);
    M11_GameView_ProcessTickEmissions(view);
    return count;
}
static int test_native_frame_independent_overlay(void)
{
    int timer;
    RT_CHECK(damage_fixture(8) && init_view(&slow) && init_view(&fast));
    timer = slow.championDamageTimer[0];
    for (int frame = 0; frame < 3; ++frame) M11_GameView_TickAnimation(&slow);
    for (int frame = 0; frame < 300; ++frame) M11_GameView_TickAnimation(&fast);
    RT_CHECK(slow.world.gameTick == 100 && fast.world.gameTick == 100 &&
             slow.championDamageTimer[0] == timer && fast.championDamageTimer[0] == timer &&
             slow.championDamageAmount[0] == 9 && fast.championDamageAmount[0] == 9);
    RT_CHECK(dispatch_view(&slow, 104) == 0 && dispatch_view(&fast, 104) == 0 &&
             slow.championDamageTimer[0] == timer && fast.championDamageTimer[0] == timer);
    RT_CHECK(dispatch_view(&slow, 105) == 1 && dispatch_view(&fast, 105) == 1 &&
             slow.championDamageTimer[0] == 0 && fast.championDamageTimer[0] == 0 &&
             slow.championDamageAmount[0] == 0 && fast.championDamageAmount[0] == 0 &&
             !DM1_PC34_C12_HasState(&slow.world) && !DM1_PC34_C12_HasState(&fast.world));
    return 1;
}
static int test_native_overlay_fault_and_owner_gates(void)
{
    RT_CHECK(damage_fixture(8) && init_view(&slow));
    slow.world.pc34NativeTimelineFault = 1; frozen = slow;
    M11_GameView_TickAnimation(&slow); M11_GameView_ProcessTickEmissions(&slow);
    RT_CHECK(M11_GameView_AdvanceIdleTick(&slow) == M11_GAME_INPUT_IGNORED &&
             M11_GameView_HandleInput(&slow, M12_MENU_INPUT_ACTION) == M11_GAME_INPUT_IGNORED &&
             !memcmp(&frozen, &slow, sizeof(slow)));
    RT_CHECK(damage_fixture(8) && init_view(&slow));
    ++slow.world.pc34ChampionDamageEvents[0].physicalSlot; frozen = slow;
    M11_GameView_TickAnimation(&slow); M11_GameView_ProcessTickEmissions(&slow);
    RT_CHECK(M11_GameView_AdvanceIdleTick(&slow) == M11_GAME_INPUT_IGNORED &&
             M11_GameView_HandleInput(&slow, M12_MENU_INPUT_ACTION) == M11_GAME_INPUT_IGNORED &&
             !memcmp(&frozen, &slow, sizeof(slow)));
    return 1;
}
static struct DungeonJunk_Compat spareBones[2];
static unsigned char spareBonesRaw[8];
static struct DungeonWeapon_Compat carriedWeapon;
static unsigned char carriedWeaponRaw[4];
static int setup_fresh_idle_view(int stagedDamage)
{
    RT_CHECK(damage_fixture(2));
    f.squares[0][8] = DUNGEON_ELEMENT_CORRIDOR << 5;
    f.world.party.championCount = 2;
    f.world.party.champions[1].present = 1;
    f.world.party.champions[1].hp.current = f.world.party.champions[1].hp.maximum = 100;
    for (int hero = 0; hero < 2; ++hero) for (int slot = 0; slot < CHAMPION_SLOT_COUNT; ++slot)
        f.world.party.champions[hero].inventory[slot] = THING_NONE;
    memset(spareBones, 0, sizeof(spareBones)); memset(spareBonesRaw, 0, sizeof(spareBonesRaw));
    for (int i = 0; i < 2; ++i) {
        spareBones[i].next = THING_NONE; rt_word(spareBonesRaw + 4*i, THING_NONE);
    }
    f.things.junks = spareBones; f.things.junkCount = 2;
    f.things.thingCounts[THING_TYPE_JUNK] = f.dungeon.header.thingCounts[THING_TYPE_JUNK] = 2;
    f.things.rawThingData[THING_TYPE_JUNK] = spareBonesRaw;
    memset(&carriedWeapon, 0, sizeof(carriedWeapon)); memset(carriedWeaponRaw, 0, sizeof(carriedWeaponRaw));
    carriedWeapon.next = THING_ENDOFLIST; carriedWeapon.type = 8; /* source dagger */
    rt_word(carriedWeaponRaw, THING_ENDOFLIST); rt_word(carriedWeaponRaw + 2, 8);
    f.things.weapons = &carriedWeapon; f.things.weaponCount = 1;
    f.things.thingCounts[THING_TYPE_WEAPON] = f.dungeon.header.thingCounts[THING_TYPE_WEAPON] = 1;
    f.things.rawThingData[THING_TYPE_WEAPON] = carriedWeaponRaw;
    f.world.party.champions[0].inventory[CHAMPION_SLOT_HAND_LEFT] = THING_TYPE_WEAPON << 10;
    reset_view(&slow); slow.active = 1; slow.world = f.world; slow.world.ownsDungeon = 0;
    strcpy(slow.sourceId, "dm1");
    for (int i = 0; i < 2; ++i)
        RT_CHECK(DM1_V1_F0230_ScheduleChampionHurtC20Pc34Compat(&slow.world, 0));
    if (stagedDamage) {
        slow.world.pendingChampionCombat[0].damageApplied = 110;
        slow.world.pendingChampionCombat[1].damageApplied = 7;
    }
    return 1;
}
static int test_fresh_idle_fault_stops_source_death_and_ui_tails(void)
{
    unsigned char bonesBefore[8], c15Before[4];
    unsigned short headsBefore[8], columnsBefore[7];
    struct TimelineQueue_Compat queueBefore;
    struct RngState_Compat rng;
    unsigned animBefore;
    /* The same unblocked public idle entry must accept the no-damage
     * control. This is not a test of a pre-existing fault/invalid owner. */
    RT_CHECK(setup_fresh_idle_view(0));
    RT_CHECK(M11_GameView_AdvanceIdleTick(&slow) == M11_GAME_INPUT_REDRAW && slow.world.gameTick == 101);
    RT_CHECK(setup_fresh_idle_view(1));
    RT_CHECK(!slow.world.pc34NativeTimelineFault && DM1_PC34_C12_Validate(&slow.world));
    slow.lastWorldHash = UINT32_C(0x5eed1234); animBefore = slow.animTick;
    queueBefore = slow.world.timeline; rng = slow.world.masterRng;
    memcpy(bonesBefore, spareBonesRaw, sizeof(bonesBefore)); memcpy(c15Before, f.rawC15, sizeof(c15Before));
    memcpy(headsBefore, f.heads, sizeof(headsBefore)); memcpy(columnsBefore, f.columns, sizeof(columnsBefore));
    RT_CHECK(M11_GameView_AdvanceIdleTick(&slow) == M11_GAME_INPUT_IGNORED);
    /* Actual F0320 committed lethal hero0 and nonlethal hero1 HP before
     * hero1's mandatory new C12 hit the full queue. Stop before F0319's
     * bones/smoke/drop owner and every post-fault clock/hash/animation tail. */
    RT_CHECK(slow.world.pc34NativeTimelineFault && slow.world.party.champions[0].hp.current == 0 &&
             slow.world.party.champions[1].hp.current == 93 &&
             !DM1_PC34_C12_HasState(&slow.world) && slow.world.gameTick == 100 &&
             slow.world.timeline.nowTick == 100 && slow.world.timeline.nativePool.gameTick == 100 &&
             slow.lastWorldHash == UINT32_C(0x5eed1234) && slow.animTick == animBefore &&
             !slow.championDeathHandledMask && !slow.championDamageTimer[0] && !slow.championDamageTimer[1] &&
             slow.world.party.champions[0].inventory[CHAMPION_SLOT_HAND_LEFT] == (THING_TYPE_WEAPON << 10) &&
             carriedWeapon.next == THING_ENDOFLIST && rt_read(carriedWeaponRaw) == THING_ENDOFLIST &&
             !memcmp(&queueBefore, &slow.world.timeline, sizeof(queueBefore)) &&
             !memcmp(&rng, &slow.world.masterRng, sizeof(rng)) &&
             !memcmp(bonesBefore, spareBonesRaw, sizeof(bonesBefore)) &&
             !memcmp(c15Before, f.rawC15, sizeof(c15Before)) &&
             !memcmp(headsBefore, f.heads, sizeof(headsBefore)) &&
             !memcmp(columnsBefore, f.columns, sizeof(columnsBefore)));
    for (int i = 0; i < 2; ++i) RT_CHECK(spareBones[i].next == THING_NONE);
    return 1;
}

int main(void)
{
    int passed = test_fresh_idle_fault_stops_source_death_and_ui_tails() &&
        test_native_frame_independent_overlay() && test_native_overlay_fault_and_owner_gates();
    /* Also release initialized views when an assertion returned early. */
    shutdown_view(&fast, &fastInitialized);
    shutdown_view(&slow, &slowInitialized);
    if (passed) puts("PASS native C12 M11 damage overlay follows source ticks, not presentation frames");
    return passed ? 0 : 1;
}
