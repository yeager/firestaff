/* Original SKSAVE1 DB4 moved by the production 0x3c timer dispatcher.
 * The timer is injected into the in-memory session; the archive is read-only. */
#include "dm2_v1_boot.h"
#include "dm2_v1_creature.h"
#include "dm2_v1_game_load_world_owner.h"
#include "dm2_v1_runtime.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(void)
{
    const char *archive = getenv("FIRESTAFF_DM2_DOS_ROOT");
    const char *save = getenv("FIRESTAFF_DM2_SKSAVE1");
    DM2_V1_BootStartupLaunch launch = {0};
    DM2_V1_GameLoadRuntimeSessionCandidate *candidate;
    DM2_V1_RuntimeCreatureRecordReceipt before = {0}, after = {0};
    DM2_V1_SourceTimer timer = {0};
    DM2_V1_ProceedTimersReceipt dispatch = {0};
    DM2_V1_RuntimeCreatureMovementReceipt movement = {0};
    uint32_t rng_before = 0, rng_after = 0;
    uint16_t ai_flags = 0;
    int ok = 0;

#define REQUIRE(c, message) do { if (!(c)) { \
    fprintf(stderr, "FAIL: %s\n", message); goto done; } } while (0)
    if (!archive || !save) return 77;
    REQUIRE(dm2_v1_boot_startup_launch_alloc(archive, &launch) &&
            launch.profile && dm2_v1_boot_prepare_sksave_resume_path(
                &launch, save), "prepare original SKSAVE1");
    candidate = (DM2_V1_GameLoadRuntimeSessionCandidate *)
        launch.profile->game_load_runtime_session_candidate;
    REQUIRE(candidate && dm2_v1_get_creature_at(&candidate->record_pools,
                &candidate->dungeon, 2, 15, 7) == 0x1106 &&
            dm2_v1_dungeon_get_square_type(&candidate->dungeon, 2, 15, 8) == 1 &&
            dm2_v1_get_creature_at(&candidate->record_pools,
                &candidate->dungeon, 2, 15, 8) == DM2_V1_RECORD_HANDLE_NULL,
            "saved DB4 and empty floor destination");
    {
        const uint8_t *record = dm2_v1_record_pool_address(
            &candidate->record_pools, 0x1106);
        REQUIRE(record && dm2_v1_creature_ai_spec_flags(record[4], &ai_flags) &&
                (ai_flags & 1u) == 0u,
                "saved DB4 permits moverec CAII allocation");
    }
    REQUIRE(dm2_v1_boot_commit_sksave_resume_session(launch.profile),
            "commit original session");
    REQUIRE(dm2_v1_runtime_creature_record_receipt(0x1106, &before) &&
            before.caii_slot == 255 &&
            dm2_v1_runtime_get_source_rng_seed(&rng_before),
            "saved DB4 starts inactive");
    dm2_v1_runtime_set_position(2, 1, 1, 0);
    timer.ticks_and_map = (2u << 24) |
        (((uint32_t)dm2_v1_runtime_get_tick_count() + 1u) &
         DM2_V1_SOURCE_TIMER_TICK_MASK);
    timer.type = 0x3cu;
    timer.value_a = (int16_t)(15u | (8u << 8));
    timer.value_b = 0x1106;
    REQUIRE(dm2_v1_runtime_enqueue_source_timer(&timer, 0u) ==
            DM2_V1_SOURCE_TIMER_OK, "queue source MOVE_RECORD_TO timer");
    dm2_v1_runtime_tick();
    REQUIRE(dm2_v1_runtime_last_proceed_timers_receipt(&dispatch) &&
            dispatch.type_dispatched_tally[0x3c] == 1 &&
            dispatch.type_rejected_tally[0x3c] == 0 &&
            dm2_v1_runtime_dynamic_move_timer_consumptions() == 1 &&
            dm2_v1_runtime_dynamic_move_successes() == 1 &&
            dm2_v1_runtime_dynamic_move_last_failure() == 0,
            "production MOVE_RECORD_TO dispatch");
    REQUIRE(dm2_v1_runtime_last_creature_movement_receipt(&movement) &&
            movement.record_handle == 0x1106 &&
            movement.from_map == 2 && movement.from_x == 15 &&
            movement.from_y == 7 && movement.to_map == 2 &&
            movement.to_x == 15 && movement.to_y == 8 &&
            dm2_v1_runtime_get_source_rng_seed(&rng_after) &&
            rng_after == rng_before,
            "source move receipt or session RNG changed");
    REQUIRE(dm2_v1_runtime_query_creature_at(2, 15, 8,
                &after.record_handle) && after.record_handle == 0x1106 &&
            dm2_v1_runtime_creature_record_receipt(0x1106, &after) &&
            after.caii_slot != 255 && after.hp == before.hp &&
            dm2_v1_runtime_query_creature_at(2, 15, 7,
                &after.record_handle) &&
            after.record_handle == DM2_V1_RECORD_HANDLE_NULL,
            "moved original DB4 acquired a CAII slot");
    puts("PASS: original SKSAVE1 DB4 moved and activated through 0x3c timer");
    ok = 1;
done:
    dm2_v1_boot_startup_launch_cleanup(&launch);
    return ok ? 0 : 1;
#undef REQUIRE
}
