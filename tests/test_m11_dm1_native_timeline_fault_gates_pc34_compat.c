/* Native source phases must reject public input before frontend mutation.
 * These constructed boundaries deliberately mark an unfinished/faulted scope;
 * no transient receipt is used to admit an orphan or to claim campaign proof.
 * GAMELOOP.C F0261/F0380 ordering is owned by F0884, not a second M11 tick.
 */
#include "m11_game_view.h"
#include "memory_tick_orchestrator_pc34_compat.h"
#include "menu_input_m12.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static M11_GameViewState *state;
static M11_GameViewState *before;
static const char *boundary;

#define REQUIRE(c) do { if (!(c)) { \
    fprintf(stderr, "FAIL native M11 %s: %s\n", boundary, #c); return 0; \
} } while (0)

#define REJECT_UNCHANGED(call) do { \
    memcpy(before, state, sizeof(*before)); \
    REQUIRE((call) == 0); \
    REQUIRE(!memcmp(before, state, sizeof(*before))); \
} while (0)

#define VOID_UNCHANGED(call) do { \
    memcpy(before, state, sizeof(*before)); \
    call; \
    REQUIRE(!memcmp(before, state, sizeof(*before))); \
} while (0)

static int prepare(void)
{
    memset(state, 0, sizeof(*state));
    REQUIRE(F0730_TIMELINE_InitNativePC34_Compat(&state->world.timeline, 100, 8));
    state->world.gameTick = 100;
    state->world.newPartyMapIndex = -1;
    state->world.masterRng.seed = UINT32_C(0x13572468);
    state->active = 1;
    state->sourceKind = M11_GAME_SOURCE_DIRECT_DUNGEON;
    memcpy(state->sourceId, "dm1", 4);
    state->lastWorldHash = UINT32_C(0xabcddcba);
    state->lastTickResult.worldHashPost = UINT32_C(0x10203040);
    state->lastTickResult.emissionCount = 1;
    state->lastTickResult.emissions[0].kind = EMIT_PARTY_DEAD;
    state->pointerPositionKnown = 1;
    state->pointerX = 17;
    state->pointerY = 23;
    state->animTick = 31;
    state->damageFlashTimer = 7;
    state->v1FoodCommandPending = 1;
    state->v1MouthAnimationDelayRemaining = 2;
    state->v1MouthAnimationFrameCount = 2;
    state->v1FoodVblankHzNumerator = 70;
    state->v1FoodVblankHzDenominator = 1;
    state->v1FoodVblankPhase = 9;
    state->actingChampionOrdinal = 1;
    state->spellBuffer.runeCount = 3;
    REQUIRE(F0884_ORCH_SourceInputBoundaryReady_Compat(&state->world));
    return 1;
}

static int check_public_gates(void)
{
    REQUIRE(!F0884_ORCH_SourceInputBoundaryReady_Compat(&state->world));
    REJECT_UNCHANGED(M11_GameView_HandleInput(state, M12_MENU_INPUT_REST_TOGGLE));
    REJECT_UNCHANGED(M11_GameView_HandlePointer(state, 80, 90, 1));
    REJECT_UNCHANGED(M11_GameView_HandlePointerButton(state, 81, 91,
        M11_DM1_MOUSE_MASK_LEFT));
    REJECT_UNCHANGED(M11_GameView_HandlePointerButtonRelease(state, 82, 92,
        M11_DM1_MOUSE_MASK_LEFT));
    REJECT_UNCHANGED(M11_GameView_HandlePointerMove(state, 83, 93));
    REJECT_UNCHANGED(M11_GameView_HandleTouchEvent(state, M11_TOUCH_EVENT_DOWN,
        84, 94, 1000));
    REJECT_UNCHANGED(M11_GameView_AdvanceIdleTick(state));
    REJECT_UNCHANGED(M11_GameView_AdvanceDm1Pc34EndgameClockMs(state, 1000));
    REJECT_UNCHANGED(M11_GameView_AdvanceFoodSourceVblank(state));
    REJECT_UNCHANGED(M11_GameView_AdvanceFoodClockMs(state, 1000));
    REJECT_UNCHANGED(M11_GameView_CastSpell(state));
    REJECT_UNCHANGED(M11_GameView_TriggerActionRow(state, 0));
    REJECT_UNCHANGED(M11_GameView_TriggerNonMeleeActionByIndex(state, 0, 0));
    REJECT_UNCHANGED(M11_GameView_PickupItem(state));
    REJECT_UNCHANGED(M11_GameView_DropItem(state));
    VOID_UNCHANGED(M11_GameView_TickAnimation(state));
    VOID_UNCHANGED(M11_GameView_ProcessTickEmissions(state));
    VOID_UNCHANGED(M11_GameView_AdvanceProjectilesOnce(state));
    VOID_UNCHANGED(M11_GameView_AdvanceExplosionsOnce(state));
    return 1;
}

static int test_blocked_boundaries(void)
{
    boundary = "latched fault";
    REQUIRE(prepare());
    state->world.pc34NativeTimelineFault = 1;
    REQUIRE(check_public_gates());

    boundary = "F0261 dispatch reentry";
    REQUIRE(prepare());
    state->world.pc34NativeDispatchActive = 1;
    REQUIRE(check_public_gates());

    boundary = "current projectile reentry";
    REQUIRE(prepare());
    state->world.pc34CurrentProjectileEvent.phase = DM1_CURRENT_PROJECTILE_EVENT_POPPED;
    state->world.pc34CurrentProjectileEvent.projectileIndex = 2;
    REQUIRE(check_public_gates());

    boundary = "queued impact reentry";
    REQUIRE(prepare());
    state->world.pc34QueuedProjectileImpacts[3].phase = DM1_QUEUED_PROJECTILE_IMPACT_LINKED;
    state->world.pc34QueuedProjectileImpacts[3].projectileIndex = 3;
    REQUIRE(check_public_gates());

    boundary = "malformed future source binding";
    REQUIRE(prepare());
    {
        struct DM1_Event_V1 source;
        struct TimelineEvent_Compat payload;
        int physical;
        memset(&source, 0, sizeof(source));
        memset(&payload, 0, sizeof(payload));
        source.type = DM1_EVENT_FAKEWALL;
        source.map_time = DM1_MAP_TIME_MAKE(0, 200);
        source.c_effect = DM1_EFFECT_CLEAR;
        payload.kind = TIMELINE_EVENT_SQUARE_STATE;
        payload.fireAtTick = 200;
        payload.aux0 = DM1_EVENT_FAKEWALL;
        payload.aux1 = DM1_EFFECT_CLEAR;
        REQUIRE(F0733_TIMELINE_NativeSchedule_Compat(&state->world.timeline,
            &source, &payload, &physical));
        REQUIRE(F0884_ORCH_SourceInputBoundaryReady_Compat(&state->world));
        /* Corrupt only the sidecar after an actual valid insertion. */
        state->world.timeline.events[physical].mapX = 1;
    }
    REQUIRE(check_public_gates());
    return 1;
}

static int test_stable_and_compact_controls(void)
{
    boundary = "stable native control";
    REQUIRE(prepare());
    (void)M11_GameView_HandlePointerMove(state, 90, 91);
    REQUIRE(state->pointerX == 90 && state->pointerY == 91);
    M11_GameView_TickAnimation(state);
    REQUIRE(state->animTick == 32 && !state->world.pc34NativeTimelineFault);

    boundary = "compact control";
    REQUIRE(prepare());
    REQUIRE(F0720_TIMELINE_Init_Compat(&state->world.timeline, 100));
    state->world.pc34NativeTimelineFault = 1;
    (void)M11_GameView_HandlePointerMove(state, 92, 93);
    REQUIRE(state->pointerX == 92 && state->pointerY == 93);
    M11_GameView_TickAnimation(state);
    REQUIRE(state->animTick == 32);
    return 1;
}

int main(void)
{
    int ok;
    state = calloc(1, sizeof(*state));
    before = calloc(1, sizeof(*before));
    if (!state || !before) {
        free(before);
        free(state);
        return 1;
    }
    ok = test_blocked_boundaries() && test_stable_and_compact_controls();
    free(before);
    free(state);
    if (!ok) return 1;
    puts("PASS native M11 fault/reentry/future-binding gates preserve World, UI, hashes and clocks");
    return 0;
}
