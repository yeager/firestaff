/* Original DOS SKSAVE3.bak supplies the target, map, AI and CAII record.
 * Only the adjacent party pose, caster statistics and the target's hit points
 * change in memory. The target takes the impact and the explosion that
 * follows it (skmove.cpp:1738-1765, then CREATE_CLOUD). */
#include "dm2_v1_boot.h"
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

/* The source fails some casts at random; every try draws again. */
static int cast_fireball(const uint8_t *runes,
                         DM2_V1_RuntimeSpellCastReceipt *cast)
{
    for (int attempt = 0; attempt < 500; ++attempt) {
        if (!dm2_v1_runtime_set_spell_runes(3, runes, 3) ||
            !dm2_v1_runtime_cast_spell_player(3, 0, cast)) return 0;
        if (cast->cast.cast_success) return 1;
    }
    return 0;
}

int main(void)
{
    const char *archive = getenv("FIRESTAFF_DM2_DOS_ROOT");
    const char *save = getenv("FIRESTAFF_DM2_SKSAVE3_BAK");
    DM2_V1_BootStartupLaunch launch = {0};
    DM2_V1_GameLoadRuntimeSessionCandidate *candidate;
    DM2_V1_RuntimeSpellCastReceipt cast = {0};
    DM2_V1_CreatureScheduleReceipt schedule = {0};
    DM2_V1_RuntimeMissileImpactReceipt impact = {0};
    DM2_V1_RuntimeCreatureRecordReceipt before = {0};
    DM2_V1_RuntimeCreatureRecordReceipt after = {0};
    DM2_V1_RuntimeCreatureDamageReceipt wound = {0};
    DM2_V1_G1DirectMissileReceipt missile = {0};
    DM2_V1_G1FlyingItemSelectorReceipt selector = {0};
    DM2_V1_G1MissileTimerReceipt timer = {0};
    uint8_t runes[4] = {0x60 /* Lo, power 1 */, DM2_RUNE_FUL, DM2_RUNE_IR, 0};
    int stage = 0, ok = 0, pending = 0;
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
            &candidate->dungeon, 34, 5, 4) == 0x1003);
    {
        uint8_t *record = dm2_v1_record_pool_address_mut(
            &candidate->record_pools, 0x1003);
        const DM2_AIDefinition *ai = NULL;
        REQUIRE(record &&
            dm2_v1_creature_ai_spec_flags(record[4], &ai_flags) &&
            dm2_v1_creature_ai_spec_def(record[4], &ai) && ai &&
            ai->ArmorClass != 0xffu &&
            (ai_flags & (DM2_AIFLAG_ABSORBS_MISSILE |
                         DM2_AIFLAG_REFLECTOR |
                         DM2_AIFLAG_NONMATERIAL)) == 0 &&
            dm2_v1_dungeon_get_square_type(&candidate->dungeon,
                34, 5, 5) == 1);
        record[6] = 200; /* enough to survive the explosion */
        record[7] = 0;
    }
    stage = 2;
    /* Select the original target map; the archive stays read-only. */
    REQUIRE(dm2_v1_game_load_runtime_session_candidate_change_current_map_to(
        candidate, 34));
    candidate->party.hero[3].skill[0][3] = 65536;
    candidate->party.hero[3].curMP = 999;
    candidate->party.hero[3].maxMP = 999;
    REQUIRE(dm2_v1_boot_commit_sksave_resume_session(launch.profile));
    stage = 3;
    dm2_v1_runtime_set_position(34, 5, 5, 0);
    REQUIRE(dm2_v1_runtime_activate_action_hand(3, 0) &&
        cast_fireball(runes, &cast) &&
        cast.valid && cast.applied && cast.cast.cast_success &&
        cast.cast.spell_index == 16 && cast.timer_enqueued &&
        dm2_v1_runtime_live_missile_selector_receipt(
            cast.missile_record, &missile, &selector) &&
        dm2_v1_runtime_live_missile_timer_receipt(
            cast.missile_record, &timer));
    stage = 5;
    REQUIRE(dm2_v1_runtime_creature_record_receipt(0x1003, &before) &&
        before.valid && before.caii_slot != 255 && before.hp == 200);
    REQUIRE(dm2_v1_runtime_schedule_creature_at(34, 5, 4, &schedule) &&
        schedule.valid && schedule.enqueued);
    for (int tick = 0; tick < 8; ++tick) {
        dm2_v1_runtime_tick();
        dm2_v1_runtime_last_missile_impact_receipt(&impact);
        if (impact.valid) break;
    }
    REQUIRE(impact.valid && impact.creature_record == 0x1003 &&
        impact.hp_applied &&
        impact.missile_consumed && impact.damage_amount > 0 &&
        impact.damage_amount < before.hp &&
        impact.missile_record == cast.missile_record &&
        !dm2_v1_runtime_live_missile_timer_receipt(
            cast.missile_record, &timer));
    /* ATTACK_CREATURE queues damage in CAII; THINK_CREATURE transfers that
     * exact amount to DB4 HP on its source timer. */
    stage = 5;
    REQUIRE(dm2_v1_runtime_creature_record_receipt(0x1003, &after) &&
        after.valid && after.hp == before.hp &&
        after.pending_damage > impact.damage_amount);
    pending = after.pending_damage;
    stage = 6;
    memset(&schedule, 0, sizeof(schedule));
    REQUIRE(dm2_v1_runtime_schedule_creature_at(34, 5, 4, &schedule) &&
        schedule.valid && schedule.enqueued);
    for (int tick = 0; tick < 32; ++tick) {
        dm2_v1_runtime_tick();
        memset(&after, 0, sizeof(after));
        if (dm2_v1_runtime_creature_record_receipt(0x1003, &after) &&
            after.hp < before.hp) break;
    }
    REQUIRE(after.valid && after.hp > 0 &&
        before.hp - after.hp == pending &&
        after.pending_damage == 0 &&
        dm2_v1_runtime_last_creature_damage_receipt(&wound) &&
        wound.valid && wound.creature_record == 0x1003 &&
        wound.wound_applied && !wound.lethal &&
        wound.pending_damage == pending &&
        wound.hp_before == before.hp && wound.hp_after == after.hp);
    ok = 1;
done:
    if (!ok) fprintf(stderr,
        "FAIL: DOS Fireball fixture stage=%d HP=%u->%u pending=%u\n",
        stage, before.hp, after.hp, after.pending_damage);
    dm2_v1_boot_startup_launch_cleanup(&launch);
    if (ok) printf("PASS: original DOS DB4 Fireball reduces HP %u -> %u\n",
                   before.hp, after.hp);
    return ok ? 0 : 1;
#undef REQUIRE
}
