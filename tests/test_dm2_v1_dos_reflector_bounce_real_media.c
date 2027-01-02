/* Authentic DOS SKSAVE3.bak supplies the world and target creature. */
#include "dm2_v1_boot.h"
#include "dm2_v1_creature.h"
#include "dm2_v1_game_load_world_owner.h"
#include "dm2_v1_runtime.h"
#include "dm2_v1_spell.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* The source fails some casts at random; every try draws again. */
static int cast_runes(const uint8_t *runes, int count,
                      DM2_V1_RuntimeSpellCastReceipt *cast)
{
    for (int attempt = 0; attempt < 500; ++attempt) {
        if (!dm2_v1_runtime_set_spell_runes(3, runes, count) ||
            !dm2_v1_runtime_cast_spell_player(3, 0, cast)) return 0;
        if (cast->cast.cast_success) return 1;
    }
    return 0;
}

/* Loading numbers the records anew, so the target is looked up. */
static int16_t target;

int main(void)
{
    const char *archive = getenv("FIRESTAFF_DM2_DOS_ROOT");
    const char *save = getenv("FIRESTAFF_DM2_SKSAVE3_BAK");
    DM2_V1_BootStartupLaunch launch = {0};
    DM2_V1_GameLoadRuntimeSessionCandidate *candidate;
    DM2_V1_RuntimeSpellCastReceipt cloud = {0}, fireball = {0};
    DM2_V1_G1MissileTimerReceipt before = {0}, after = {0};
    DM2_V1_RuntimeCreatureRecordReceipt creature_before = {0}, creature_after = {0};
    const DM2_V1_DungeonData *dungeon = NULL;
    const DM2_V1_RecordPoolSet *pools = NULL;
    const DM2_V1_AssetLoader *loader = NULL;
    const uint8_t reflector_runes[] = {0x60 /* Lo, power 1 */, DM2_RUNE_ZO,
                                       DM2_RUNE_BRO, DM2_RUNE_ROS};
    const uint8_t fireball_runes[] = {0x60 /* Lo, power 1 */, DM2_RUNE_FUL, DM2_RUNE_IR};
    int ok = 0, stage = 0, expected_handle;
    uint8_t energy_before = 0u;
#define REQUIRE(expr) do { if (!(expr)) goto done; } while (0)
    if (!archive || !save) return 77;
    REQUIRE(dm2_v1_boot_startup_launch_alloc(archive, &launch) &&
            launch.profile && dm2_v1_boot_prepare_sksave_resume_path(&launch, save));
    candidate = (DM2_V1_GameLoadRuntimeSessionCandidate *)
        launch.profile->game_load_runtime_session_candidate;
    REQUIRE(candidate && candidate->party.heros_in_party >= 4 &&
            (target = dm2_v1_get_creature_at(&candidate->record_pools,
            &candidate->dungeon, 34, 4, 5)) >= 0 &&
        !DM2_V1_RECORD_HANDLE_IS_NONE(target));
    REQUIRE(dm2_v1_game_load_runtime_session_candidate_change_current_map_to(candidate, 34));
    candidate->party.hero[3].skill[0][3] = 65536;
    candidate->party.hero[3].curMP = 999;
    candidate->party.hero[3].maxMP = 999;
    REQUIRE(dm2_v1_boot_commit_sksave_resume_session(launch.profile));
    stage = 1;
    /* A party that comes to a level on a creature's square pushes it away,
     * so this one enters the level elsewhere first. */
    dm2_v1_runtime_set_position(34, 0, 0, 3);
    dm2_v1_runtime_set_position(34, 4, 5, 3);
    REQUIRE(dm2_v1_runtime_activate_action_hand(3, 0) &&
            cast_runes(reflector_runes, 4, &cloud) &&
            cloud.applied && cloud.cast.cast_success && cloud.cast.spell_index == 12);
    stage = 2;
    dm2_v1_runtime_set_position(34, 5, 5, 3);
    REQUIRE(dm2_v1_runtime_get_party_x() == 5 &&
            dm2_v1_runtime_get_party_y() == 5 &&
            dm2_v1_runtime_creature_record_receipt(target, &creature_before) &&
            cast_runes(fireball_runes, 3, &fireball) &&
            fireball.applied && fireball.cast.cast_success &&
            fireball.cast.spell_index == 16 &&
            dm2_v1_runtime_live_missile_timer_receipt(fireball.missile_record, &before) &&
            before.timer_index != 0u &&
            dm2_v1_runtime_live_missile_selector_context(
                &dungeon, &pools, &loader));
    {
        const uint8_t *record = dm2_v1_record_pool_address(
            pools, (int16_t)fireball.missile_record);
        REQUIRE(record && pools->pools[14].record_size >= 8);
        energy_before = record[4];
    }
    {
        /* The quarter that the caster's own place gave it. */
        int record_dir = -1;
        int16_t cursor = (int16_t)dm2_v1_dungeon_get_first_thing(
            dungeon, 34, 5, 5);
        for (int budget = 0; budget < 256 && record_dir < 0 &&
             cursor != DM2_V1_RECORD_HANDLE_NULL &&
             cursor != DM2_V1_RECORD_HANDLE_END; ++budget) {
            if ((((uint16_t)cursor ^ (uint16_t)fireball.missile_record) &
                 0x3fffu) == 0u)
                record_dir = (int)((uint16_t)cursor >> 14);
            REQUIRE(dm2_v1_record_pool_next_link(pools, cursor, &cursor));
        }
        REQUIRE(record_dir >= 0);
        const int reflected_dir = ((before.direction & 1) != (record_dir & 1))
            ? (record_dir + 1) & 3 : (record_dir + 3) & 3;
        expected_handle = (fireball.missile_record & 0x3fff) |
            (reflected_dir << 14);
    }
    {
        DM2_V1_SourceTimer occupied = {0};
        /* Another timer that asks for the projectile's slot gets one of its
         * own, because no two live timers share a slot. The projectile then
         * keeps its slot from step to step. */
        occupied.type = DM2_V1_TIMER_UPDATE_WEATHER;
        occupied.ticks_and_map = (34u << 24) |
            (((uint32_t)dm2_v1_runtime_get_tick_count() + 1000u) &
             DM2_V1_SOURCE_TIMER_TICK_MASK);
        REQUIRE(dm2_v1_runtime_enqueue_source_timer(
            &occupied, before.timer_index) == DM2_V1_SOURCE_TIMER_OK);
    }
    stage = 3;
    for (int tick = 0; tick < 8; ++tick) {
        dm2_v1_runtime_tick();
        dm2_v1_runtime_live_missile_timer_receipt(expected_handle, &after);
        if (after.valid && after.direction ==
            (uint8_t)((before.direction + 2) & 3)) break;
    }
    REQUIRE(after.timer_index == before.timer_index);
    REQUIRE(after.valid && after.map_index == 34 && after.map_x == 5 &&
            after.map_y == 5 && after.direction == (uint8_t)((before.direction + 2) & 3) &&
            dm2_v1_runtime_creature_record_receipt(target, &creature_after) &&
            creature_after.hp == creature_before.hp &&
            creature_after.pending_damage == creature_before.pending_damage);
    {
        int16_t cursor = (int16_t)dm2_v1_dungeon_get_first_thing(
            dungeon, 34, 5, 5);
        int found = 0;
        for (int budget = 0; budget < 256 &&
             cursor != DM2_V1_RECORD_HANDLE_NULL &&
             cursor != DM2_V1_RECORD_HANDLE_END; ++budget) {
            int16_t next;
            REQUIRE(dm2_v1_record_pool_next_link(pools, cursor, &next));
            if ((uint16_t)cursor == (uint16_t)expected_handle) found = 1;
            cursor = next;
        }
        /* The 0x1D launch step costs no energy (sktimprc.cpp:543-585). */
        REQUIRE(found && cursor == DM2_V1_RECORD_HANDLE_END &&
            energy_before > (before.action_word >> 12) &&
            dm2_v1_record_pool_address(pools, (int16_t)expected_handle)[4] ==
                energy_before);
    }
    {
        DM2_V1_SourceTimer timers[DM2_V1_SOURCE_TIMER_MAX];
        uint16_t slots[DM2_V1_SOURCE_TIMER_MAX];
        size_t count = dm2_v1_runtime_copy_source_timers(
            timers, slots, DM2_V1_SOURCE_TIMER_MAX);
        int owners = 0, sentinel = 0, raw_size = 0;
        const uint8_t *raw = dm2_v1_dungeon_get_thing_record(
            dungeon, (uint16_t)expected_handle, NULL, NULL, &raw_size);
        const uint8_t *record = dm2_v1_record_pool_address(
            pools, (int16_t)expected_handle);
        for (size_t i = 0; i < count; ++i) {
            if (slots[i] == after.timer_index) ++owners;
            if (timers[i].type == DM2_V1_TIMER_UPDATE_WEATHER &&
                slots[i] != after.timer_index) ++sentinel;
        }
        REQUIRE(owners == 1 && sentinel >= 1 &&
            record && (uint16_t)(record[6] | ((uint16_t)record[7] << 8)) ==
                after.timer_index &&
            (!raw || (raw_size >= 8 &&
                (uint16_t)(raw[6] | ((uint16_t)raw[7] << 8)) == after.timer_index)));
    }
    stage = 4;
    REQUIRE(dm2_v1_dungeon_get_square_type(dungeon, 34, 6, 5) == 1);
    dm2_v1_runtime_set_position(34, 5, 4, 0);
    dm2_v1_runtime_tick();
    {
        /* sktimprc.cpp:737-765: the quarter turns towards the far side. */
        int old_dir = ((uint16_t)expected_handle >> 14) & 3;
        int next_dir = (((before.direction + 2) & 1) != (old_dir & 1))
            ? (old_dir + 1) & 3 : (old_dir + 3) & 3;
        int next_handle = (expected_handle & 0x3fff) | (next_dir << 14);
        int contains = 0;
        memset(&after, 0, sizeof(after));
        REQUIRE(dm2_v1_runtime_live_missile_timer_receipt(next_handle,
                &after) && after.valid && after.map_index == 34 &&
                after.map_x == 6 && after.map_y == 5 &&
                after.direction == (uint8_t)((before.direction + 2) & 3) &&
                dm2_v1_runtime_tile_chain_mirrors_complete(
                    34, 6, 5, (int16_t)next_handle, &contains) && contains &&
                dm2_v1_record_pool_address(pools,
                    (int16_t)next_handle)[4] ==
                    energy_before - (before.action_word >> 12));
    }
    ok = 1;
done:
    if (!ok) fprintf(stderr, "FAIL: DOS reflector bounce stage=%d direction=%u->%u tile=%u,%u\n",
                     stage, before.direction, after.direction, after.map_x, after.map_y);
    dm2_v1_boot_startup_launch_cleanup(&launch);
    if (ok) puts("PASS: authentic DOS reflector cloud reverses incoming Fireball");
    return ok ? 0 : 1;
#undef REQUIRE
}
