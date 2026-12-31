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
    uint16_t ai_flags = 0;
    int ok = 0;
    int16_t creature;

#define REQUIRE(c, message) do { if (!(c)) { \
    fprintf(stderr, "FAIL: %s\n", message); goto done; } } while (0)
    if (!archive || !save) return 77;
    REQUIRE(dm2_v1_boot_startup_launch_alloc(archive, &launch) &&
            launch.profile && dm2_v1_boot_prepare_sksave_resume_path(
                &launch, save), "prepare original SKSAVE1");
    candidate = (DM2_V1_GameLoadRuntimeSessionCandidate *)
        launch.profile->game_load_runtime_session_candidate;
    /* Loading numbers the records anew (READ_SKSAVE_DUNGEON), so the handle
     * has to be looked up. */
    creature = candidate ? dm2_v1_get_creature_at(&candidate->record_pools,
        &candidate->dungeon, 34, 4, 5) : DM2_V1_RECORD_HANDLE_NULL;
    REQUIRE(!DM2_V1_RECORD_HANDLE_IS_NONE(creature) &&
            dm2_v1_dungeon_get_square_type(&candidate->dungeon, 34, 5, 5) == 1 &&
            dm2_v1_get_creature_at(&candidate->record_pools,
                &candidate->dungeon, 34, 5, 5) == DM2_V1_RECORD_HANDLE_NULL,
            "saved DB4 and empty floor destination");
    {
        const uint8_t *record = dm2_v1_record_pool_address(
            &candidate->record_pools, creature);
        REQUIRE(record && dm2_v1_creature_ai_spec_flags(record[4], &ai_flags) &&
                (ai_flags & 1u) == 0u,
                "saved DB4 permits moverec CAII timer update");
    }
    REQUIRE(dm2_v1_boot_commit_sksave_resume_session(launch.profile),
            "commit original session");
    REQUIRE(dm2_v1_runtime_creature_record_receipt(creature, &before) &&
            before.caii_slot != 255,
            "saved DB4 retains active CAII slot");
    dm2_v1_runtime_set_position(3, 1, 7, 0);
    timer.ticks_and_map = (34u << 24) |
        (((uint32_t)dm2_v1_runtime_get_tick_count() + 1u) &
         DM2_V1_SOURCE_TIMER_TICK_MASK);
    timer.type = 0x3cu;
    timer.value_a = (int16_t)(5u | (5u << 8));
    timer.value_b = creature;
    REQUIRE(dm2_v1_runtime_enqueue_source_timer(&timer, 0u) ==
            DM2_V1_SOURCE_TIMER_OK, "queue source MOVE_RECORD_TO timer");
    dm2_v1_runtime_tick();
    REQUIRE(dm2_v1_runtime_last_proceed_timers_receipt(&dispatch) &&
            dispatch.type_dispatched_tally[0x3c] == 1 &&
            dispatch.type_rejected_tally[0x3c] == 0 &&
            dm2_v1_runtime_dynamic_move_timer_consumptions() >= 1 &&
            dm2_v1_runtime_dynamic_move_successes() ==
                dm2_v1_runtime_dynamic_move_timer_consumptions() &&
            dm2_v1_runtime_dynamic_move_last_failure() == 0,
            "production MOVE_RECORD_TO dispatch");
    REQUIRE(dm2_v1_runtime_query_creature_at(34, 5, 5,
                &after.record_handle) && after.record_handle == creature &&
            dm2_v1_runtime_creature_record_receipt(creature, &after) &&
            after.caii_slot == before.caii_slot &&
            after.hp == before.hp &&
            dm2_v1_runtime_query_creature_at(34, 4, 5,
                &after.record_handle) &&
            after.record_handle == DM2_V1_RECORD_HANDLE_NULL,
            "moved original DB4 retained its CAII slot");
    puts("PASS: original SKSAVE1 active DB4 moved through 0x3c timer with CAII intact");
    ok = 1;
done:
    dm2_v1_boot_startup_launch_cleanup(&launch);
    return ok ? 0 : 1;
#undef REQUIRE
}
