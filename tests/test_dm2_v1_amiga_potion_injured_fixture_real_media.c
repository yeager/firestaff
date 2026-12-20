/* Original Amiga New Game potion with an injured in-memory hero fixture. */
#include "dm2_v1_boot.h"
#include "dm2_v1_game_load_world_owner.h"
#include "dm2_v1_party.h"
#include "dm2_v1_record_pool_pc34_compat.h"
#include "dm2_v1_runtime.h"
#include "dm2_v1_skproject_core.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int floor_has_potion(const DM2_V1_DungeonData *dungeon)
{
    int16_t link = (int16_t)dm2_v1_dungeon_get_first_thing(
        dungeon, 24, 2, 1);
    for (int step = 0; step < 256 &&
         link != DM2_V1_RECORD_HANDLE_NULL &&
         link != DM2_V1_RECORD_HANDLE_END; ++step) {
        if (((uint16_t)link & 0x3fffu) == 0x201eu) return 1;
        link = (int16_t)dm2_v1_dungeon_get_next_thing(
            dungeon, (uint16_t)link);
    }
    return 0;
}

static int detach_original_potion(
    DM2_V1_GameLoadRuntimeSessionCandidate *candidate,
    DM2_V1_DungeonData *live_dungeon)
{
    int16_t cursor, previous = DM2_V1_RECORD_HANDLE_NULL;
    int16_t next = DM2_V1_RECORD_HANDLE_END;
    uint8_t *raw_record, *live_record, *pool_record;
    int steps = 0;
    if (!candidate || !live_dungeon ||
        !floor_has_potion(&candidate->dungeon) ||
        !floor_has_potion(live_dungeon)) return 0;
    cursor = (int16_t)dm2_v1_dungeon_get_first_thing(
        &candidate->dungeon, 24, 2, 1);
    while (cursor != DM2_V1_RECORD_HANDLE_NULL &&
           cursor != DM2_V1_RECORD_HANDLE_END &&
           steps++ < 256) {
        if (!dm2_v1_record_pool_next_link(
                &candidate->record_pools, cursor, &next)) return 0;
        if (cursor == 0x601e) break;
        previous = cursor;
        cursor = next;
    }
    if (cursor != 0x601e ||
        previous == DM2_V1_RECORD_HANDLE_NULL ||
        dm2_v1_dungeon_get_first_thing(&candidate->dungeon, 24, 2, 1) !=
            dm2_v1_dungeon_get_first_thing(live_dungeon, 24, 2, 1) ||
        !dm2_v1_record_pool_cut_from_tile(
            &candidate->record_pools, &candidate->dungeon,
            24, 2, 1, 0x601e)) return 0;
    raw_record = (uint8_t *)(uintptr_t)dm2_v1_dungeon_get_thing_record(
        &candidate->dungeon, (uint16_t)previous, NULL, NULL, NULL);
    live_record = (uint8_t *)(uintptr_t)dm2_v1_dungeon_get_thing_record(
        live_dungeon, (uint16_t)previous, NULL, NULL, NULL);
    pool_record = dm2_v1_record_pool_address_mut(
        &candidate->record_pools, previous);
    if (!raw_record || !live_record || !pool_record) return 0;
    memcpy(raw_record, pool_record, 2u);
    memcpy(live_record, pool_record, 2u);
    raw_record = (uint8_t *)(uintptr_t)dm2_v1_dungeon_get_thing_record(
        &candidate->dungeon, 0x601eu, NULL, NULL, NULL);
    live_record = (uint8_t *)(uintptr_t)dm2_v1_dungeon_get_thing_record(
        live_dungeon, 0x601eu, NULL, NULL, NULL);
    pool_record = dm2_v1_record_pool_address_mut(
        &candidate->record_pools, 0x601e);
    if (!raw_record || !live_record || !pool_record) return 0;
    memcpy(raw_record, pool_record, 2u);
    memcpy(live_record, pool_record, 2u);
    return !floor_has_potion(&candidate->dungeon) &&
           !floor_has_potion(live_dungeon);
}

static int check_case(const char *root, int missing_hp, int expect_clamp,
                      int16_t bodyflag, uint32_t seed,
                      int16_t expected_bodyflag, uint32_t expected_seed)
{
    DM2_V1_BootStartupLaunch launch = {0};
    DM2_V1_GameLoadRuntimeSessionCandidate *candidate;
    DM2_V1_DungeonData *live_dungeon;
    DM2_V1_RuntimeSourceHeroStateReceipt before = {0}, after = {0};
    DM2_V1_SessionState snapshot = {0};
    DM2_V1_Hero snapshot_hero;
    DM2_V1_SkprojectQueryCls2Receipt cls2_receipt = {0};
    const DM2_V1_DungeonData *dungeon = NULL;
    const DM2_V1_RecordPoolSet *pools = NULL;
    const DM2_V1_AssetLoader *loader = NULL;
    const uint8_t *record, *flask_pool, *flask_raw;
    uint32_t seed_before = 0, seed_after = 0;
    uint16_t potion_word, flask;
    uint8_t cls2 = 0xffu;
    int power, divisor, gain, injured_hp, expected_hp, stage = 0, ok = 0;
#define REQUIRE(condition) do { if (!(condition)) goto done; } while (0)
    stage = 1;
    REQUIRE(dm2_v1_boot_startup_launch_alloc(root, &launch) &&
        launch.profile && launch.profile->platform == DM2_PLATFORM_AMIGA_EN &&
        dm2_v1_boot_prepare_new_game_world(launch.profile));
    candidate = (DM2_V1_GameLoadRuntimeSessionCandidate *)
        launch.profile->game_load_runtime_session_candidate;
    live_dungeon = (DM2_V1_DungeonData *)launch.profile->dungeon_data;
    REQUIRE(candidate && live_dungeon && candidate->party.heros_in_party == 1 &&
        candidate->party.hero[0].curHP == candidate->party.hero[0].maxHP &&
        candidate->party.hero[0].maxHP == 830 &&
        candidate->party.hero[0].maxHP > missing_hp &&
        candidate->party.hero[0].bodyflag == 0 &&
        candidate->leader_hand_record == -1 &&
        floor_has_potion(&candidate->dungeon) &&
        (record = dm2_v1_record_pool_address(
            &candidate->record_pools, 0x601e)) != NULL);
    potion_word = candidate->record_pools.source_words_big_endian
        ? (uint16_t)(((uint16_t)record[2] << 8) | record[3])
        : (uint16_t)(record[2] | ((uint16_t)record[3] << 8));
    power = potion_word & 0xff;
    REQUIRE(((potion_word >> 8) & 0x7f) - 6 == 8 && power == 15);
    /* SPX v4 skchamp.cpp:1400-1405,1503-1506: divide before the final
     * maximum-HP clamp. The original hero and DB8 power anchor this rule. */
    divisor = ((511 - power) / (((power + 1) >> 3) + 32)) >> 1;
    REQUIRE(divisor > 0);
    gain = candidate->party.hero[0].maxHP / divisor;
    expected_hp = candidate->party.hero[0].maxHP - missing_hp + gain;
    if (expected_hp > candidate->party.hero[0].maxHP)
        expected_hp = candidate->party.hero[0].maxHP;
    REQUIRE((expected_hp == candidate->party.hero[0].maxHP) == expect_clamp);

    stage = 2;
    /* This is a separate in-memory fixture. Detach the original DB8 from its
     * original tile before publishing it in the source leader hand. */
    REQUIRE(detach_original_potion(candidate, live_dungeon));
    candidate->leader_hand_record = 0x601e;
    injured_hp = candidate->party.hero[0].maxHP - missing_hp;
    candidate->party.hero[0].curHP = (int16_t)injured_hp;
    candidate->party.hero[0].bodyflag = bodyflag;
    candidate->caii_rng.random = seed;
    REQUIRE(dm2_v1_boot_commit_new_game_session(launch.profile) &&
        dm2_v1_runtime_activate_action_hand(0, 0) &&
        dm2_v1_runtime_get_leader_hand_object() == 0x601eu &&
        dm2_v1_runtime_get_source_hero_state(0, &before) &&
        before.cur_hp == injured_hp &&
        dm2_v1_runtime_get_source_rng_seed(&seed_before) &&
        seed_before == seed);

    stage = 3;
    REQUIRE(dm2_v1_runtime_consume_potion_from_leader_hand());
    stage = 31;
    REQUIRE(
        dm2_v1_runtime_get_source_hero_state(0, &after) &&
        dm2_v1_runtime_get_source_rng_seed(&seed_after) &&
        after.cur_hp == expected_hp && seed_after == expected_seed &&
        after.cur_mp == before.cur_mp &&
        after.cur_stamina == before.cur_stamina &&
        after.water == before.water && after.poison == before.poison &&
        after.poisoned == before.poisoned &&
        dm2_v1_runtime_get_session_snapshot(&snapshot));
    stage = 32;
    flask = (uint16_t)dm2_v1_runtime_get_leader_hand_object();
    memcpy(&snapshot_hero, snapshot.original_champion_records[0],
           sizeof(snapshot_hero));
    REQUIRE(flask != 0xffffu && flask != 0x601eu &&
        snapshot_hero.curHP == expected_hp &&
        snapshot_hero.bodyflag == expected_bodyflag &&
        snapshot.original_leader_hand_object == flask &&
        dm2_v1_runtime_live_missile_selector_context(
            &dungeon, &pools, &loader) && dungeon && pools && loader &&
        !floor_has_potion(dungeon) &&
        dm2_v1_skproject_query_cls2_from_record(
            flask, pools, &cls2, &cls2_receipt) && cls2 == 0x14u &&
        (flask_pool = dm2_v1_record_pool_address(
            pools, (int16_t)flask)) != NULL &&
        (flask_raw = dm2_v1_dungeon_get_thing_record(
            dungeon, flask, NULL, NULL, NULL)) != NULL &&
        memcmp(flask_pool, flask_raw, 4u) == 0);
    ok = 1;
done:
    if (!ok) fprintf(stderr,
        "FAIL: Amiga injured potion stage=%d missing=%d body=%04x seed=%08x\n",
        stage, missing_hp, (unsigned)(uint16_t)bodyflag, seed);
    dm2_v1_boot_startup_launch_cleanup(&launch);
    if (ok) printf("PASS: Amiga original potion heals %d -> %d (power %d)\n",
                   before.cur_hp, after.cur_hp, power);
    return ok;
#undef REQUIRE
}

int main(void)
{
    const char *root = getenv("FIRESTAFF_DM2_AMIGA_ROOT");
    FILE *file;
    if (!root || !(file = fopen(root, "rb"))) return 77;
    fclose(file);
    /* SPX v4 skchamp.cpp:1453-1467 makes zero first-pass draws for power 15,
     * then at most nine single draws. Seed 227 keeps bit 0 set through all
     * nine draws; a DOS-style tenth draw would clear it. */
    return check_case(root, 400, 0, 0, 0u, 0, 0u) &&
           check_case(root, 1, 1, 0, 0u, 0, 0u) &&
           check_case(root, 400, 0, 1, 0u, 0, 11u) &&
           check_case(root, 400, 0, 1, 227u, 1, 0xf527037au) ? 0 : 1;
}
