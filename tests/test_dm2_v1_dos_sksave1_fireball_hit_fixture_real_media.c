/* Original DOS SKSAVE1 DB4 and an in-memory strengthened caster.
 * The retail Fireball rejection baseline remains a separate test. The
 * original DB4 0x1091 absorbs missiles, so use nonabsorbing DB4 0x1012. */
#include "dm2_v1_boot.h"
#include "dm2_v1_caii_alloc_pc34_compat.h"
#include "dm2_v1_creature.h"
#include "dm2_v1_game_load_world_owner.h"
#include "dm2_v1_runtime.h"
#include "dm2_v1_spell.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int readable(const char *path)
{
    FILE *file = path ? fopen(path, "rb") : NULL;
    if (!file) return 0;
    fclose(file);
    return 1;
}

int main(void)
{
    const char *archive = getenv("FIRESTAFF_DM2_DOS_ROOT");
    const char *save = getenv("FIRESTAFF_DM2_SKSAVE1");
    DM2_V1_BootStartupLaunch launch = {0};
    DM2_V1_GameLoadRuntimeSessionCandidate *candidate;
    DM2_V1_GameLoadMoverecCaiiReceipt activation = {0};
    DM2_V1_RuntimeSpellCastReceipt cast = {0};
    DM2_V1_CreatureScheduleReceipt schedule = {0};
    DM2_V1_RuntimeMissileImpactReceipt impact = {0};
    DM2_V1_RuntimeCreatureRecordReceipt before = {0};
    DM2_V1_RuntimeCreatureRecordReceipt after = {0};
    DM2_V1_G1DirectMissileReceipt missile = {0};
    DM2_V1_G1FlyingItemSelectorReceipt selector = {0};
    DM2_V1_G1MissileTimerReceipt timer = {0};
    uint8_t runes[4] = {DM2_RUNE_YA, DM2_RUNE_FUL, DM2_RUNE_IR, 0};
    int original_map, stage = 0, ok = 0;
    uint16_t ai_flags = 0;
#define REQUIRE(cond) do { if (!(cond)) goto done; } while (0)
    if (!archive || !save || !readable(archive)) return 77;
    stage = 1;
    REQUIRE(dm2_v1_boot_startup_launch_alloc(archive, &launch) &&
        launch.profile && dm2_v1_boot_prepare_sksave_resume_path(&launch, save));
    candidate = (DM2_V1_GameLoadRuntimeSessionCandidate *)
        launch.profile->game_load_runtime_session_candidate;
    REQUIRE(candidate && candidate->party.heros_in_party >= 4 &&
        dm2_v1_get_creature_at(&candidate->record_pools,
            &candidate->dungeon, 25, 6, 4) == 0x1012);
    {
        const uint8_t *record = dm2_v1_record_pool_address(
            &candidate->record_pools, 0x1012);
        REQUIRE(record &&
            dm2_v1_creature_ai_spec_flags(record[4], &ai_flags) &&
            (ai_flags & (DM2_AIFLAG_ABSORBS_MISSILE |
                         DM2_AIFLAG_REFLECTOR |
                         DM2_AIFLAG_NONMATERIAL)) == 0 &&
            dm2_v1_dungeon_get_square_type(&candidate->dungeon,
                25, 6, 5) == 1);
    }
    stage = 2;
    original_map = candidate->current_map;
    REQUIRE(dm2_v1_game_load_runtime_session_candidate_change_current_map_to(
        candidate, 25) &&
        dm2_v1_game_load_runtime_session_candidate_activate_moverec_caii(
            candidate, 0x1012, 6, 4, &activation) &&
        activation.valid && activation.allocation_performed &&
        dm2_v1_game_load_runtime_session_candidate_change_current_map_to(
            candidate, original_map));
    candidate->party.hero[3].skill[0][3] = 65536;
    candidate->party.hero[3].curMP = 999;
    candidate->party.hero[3].maxMP = 999;
    REQUIRE(dm2_v1_boot_commit_sksave_resume_session(launch.profile));
    stage = 3;
    dm2_v1_runtime_set_position(25, 6, 5, 0);
    REQUIRE(dm2_v1_runtime_activate_action_hand(3, 0) &&
        dm2_v1_runtime_set_spell_runes(3, runes, 3) &&
        dm2_v1_runtime_cast_spell_player(3, 0, &cast) &&
        cast.valid && cast.applied && cast.cast.cast_success &&
        cast.cast.spell_index == 16 && cast.timer_enqueued &&
        dm2_v1_runtime_live_missile_selector_receipt(
            cast.missile_record, &missile, &selector) &&
        dm2_v1_runtime_live_missile_timer_receipt(
            cast.missile_record, &timer));
    stage = 4;
    REQUIRE(dm2_v1_runtime_creature_record_receipt(0x1012, &before) &&
        before.valid && before.caii_slot != 255 && before.hp > 0);
    REQUIRE(dm2_v1_runtime_schedule_creature_at(25, 6, 4, &schedule) &&
        schedule.valid && schedule.enqueued);
    for (int tick = 0; tick < 8; ++tick) {
        dm2_v1_runtime_tick();
        dm2_v1_runtime_last_missile_impact_receipt(&impact);
        if (impact.valid) break;
    }
    REQUIRE(impact.valid && impact.creature_record == 0x1012 &&
        impact.destination_hit && impact.hp_applied &&
        impact.missile_consumed && impact.damage_amount == 4 &&
        impact.missile_record == cast.missile_record &&
        !dm2_v1_runtime_live_missile_timer_receipt(
            cast.missile_record, &timer));
    /* ATTACK_CREATURE queues damage in CAII. The later think/HP handoff is
     * a separate postcondition and is not established by this cast. */
    stage = 5;
    REQUIRE(dm2_v1_runtime_creature_record_receipt(0x1012, &after) &&
        after.valid && after.hp == before.hp &&
        after.pending_damage == impact.damage_amount);
    ok = 1;
done:
    if (!ok) fprintf(stderr, "FAIL: DOS Fireball fixture stage=%d\n", stage);
    dm2_v1_boot_startup_launch_cleanup(&launch);
    if (ok) printf("PASS: original DOS DB4 Fireball queues %u damage\n",
                   after.pending_damage);
    return ok ? 0 : 1;
#undef REQUIRE
}
