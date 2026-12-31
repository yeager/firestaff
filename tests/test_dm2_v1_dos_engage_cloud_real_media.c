/* Exercise the retail CREATE_CLOUD hand row through its compacted menu.
 * Only the live hand is seeded. The original media remains unchanged. */
#include "dm2_v1_boot.h"
#include "dm2_v1_runtime.h"
#include "dm2_v1_skproject_core.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

extern void dm2_v1_runtime_test_hand_skill_exp(int, int);
extern int dm2_v1_runtime_test_clear_hand_cooldown(int, int);
extern int dm2_v1_runtime_test_hand_menu_slot(int, int, int);
extern int dm2_v1_runtime_test_fill_enchant_timer_queue(void);
extern uint32_t dm2_v1_runtime_test_timer_queue_fingerprint(void);
extern uint32_t dm2_v1_runtime_test_hand_dispatch_fingerprint(void);

int main(void)
{
    const char *archive = getenv("FIRESTAFF_DM2_DOS_ROOT");
    const char *save = getenv("FIRESTAFF_DM2_SKSAVE1");
    DM2_V1_BootStartupLaunch launch = {0};
    DM2_V1_EngageCommandReceipt receipt;
    const DM2_V1_DungeonData *dungeon;
    const DM2_V1_RecordPoolSet *pools;
    const DM2_V1_AssetLoader *loader;
    DM2_V1_SourceTimer timers[DM2_V1_SOURCE_TIMER_MAX];
    uint16_t indices[DM2_V1_SOURCE_TIMER_MAX];
    uint16_t selected = 0xffffu;
    int menu = -1, map, x, y, found = 0, ok = 0;
    int16_t original_head, cloud = -1;
    uint32_t now, queue_before;
#define REQUIRE(c) do { if (!(c)) { fprintf(stderr, "FAIL line %d: %s\n", __LINE__, #c); goto done; } } while (0)
    if (!archive || !save) return 77;
    REQUIRE(dm2_v1_boot_startup_launch_alloc(archive, &launch) && launch.profile);
    REQUIRE(dm2_v1_boot_prepare_sksave_resume_path(&launch, save) &&
            dm2_v1_boot_commit_sksave_resume_session(launch.profile));
    REQUIRE(dm2_v1_runtime_live_missile_selector_context(&dungeon, &pools, &loader));
    REQUIRE(dm2_v1_runtime_activate_action_hand(0, 0));
    for (int type = 5; type <= 10 && menu < 0; ++type) {
        for (int index = 0; index < 1024 && menu < 0; ++index) {
            uint16_t item = (uint16_t)((type << 10) | index);
            if (!dm2_v1_record_pool_address(pools, item) ||
                !dm2_v1_dungeon_get_thing_record(dungeon, item, NULL, NULL, NULL))
                continue;
            REQUIRE(dm2_v1_runtime_set_champion_inventory_object(0, 0, item) == 0);
            menu = dm2_v1_runtime_test_hand_menu_slot(0, 0, 7);
            if (menu >= 0) selected = item;
        }
    }
    REQUIRE(menu >= 0 && selected != 0xffffu);
    map = ((DM2_V1_GameState *)launch.profile->dm2_state)->current_level;
    x = dm2_v1_runtime_get_party_x();
    y = dm2_v1_runtime_get_party_y();
    original_head = (int16_t)dm2_v1_dungeon_get_first_thing(dungeon, map, x, y);
    now = (uint32_t)dm2_v1_runtime_get_tick_count();
    REQUIRE(dm2_v1_runtime_test_clear_hand_cooldown(0, 0));
    {
        int32_t before[20], after;
        int changed = 0;
        for (int skill = 0; skill < 20; ++skill)
            REQUIRE(dm2_v1_runtime_get_source_hero_skill_exp(0, skill, &before[skill]));
        dm2_v1_runtime_test_hand_skill_exp(7, 12);
        REQUIRE(dm2_v1_runtime_proceed_hand_command(menu, &receipt));
        REQUIRE(receipt.cloud_created && !receipt.fail_closed &&
                receipt.skill_exp_gained == 12);
        for (int skill = 0; skill < 20; ++skill) {
            REQUIRE(dm2_v1_runtime_get_source_hero_skill_exp(0, skill, &after));
            if (after > before[skill]) ++changed;
        }
        REQUIRE(changed > 0);
    }
    {
        size_t count = dm2_v1_runtime_copy_source_timers(timers, indices, DM2_V1_SOURCE_TIMER_MAX);
        for (size_t i = 0; i < count; ++i) {
            if (timers[i].type != DM2_V1_TIMER_PROCESS_CLOUD ||
                dm2_v1_source_timer_tick(&timers[i]) != ((now + 2u) & DM2_V1_SOURCE_TIMER_TICK_MASK) ||
                timers[i].value_a != (int16_t)((x & 255) | ((y & 255) << 8))) continue;
            cloud = timers[i].value_b;
            ++found;
        }
    }
    REQUIRE(found == 1 && dm2_v1_record_handle_pool(cloud) == 15);
    {
        const uint8_t *record = dm2_v1_record_pool_address(pools, cloud);
        /* The high byte is the strength (c_cloud.cpp:204-208). */
        REQUIRE(record && record[2] == 0x8e && record[3] / 2 == 2);
    }
    /* The source cloud expires after max(2, field5) / 2 ticks. */
    dm2_v1_runtime_tick();
    dm2_v1_runtime_tick();
    REQUIRE((int16_t)dm2_v1_dungeon_get_first_thing(dungeon, map, x, y) == original_head);
    /* Hand field 5 is a word, unlike the bounded spell power. Verify
     * the 256 boundary retains the source's full power / 2 duration. */
    {
        DM2_V1_EngageCommandRequest request = {0};
        size_t count;
        found = 0;
        now = (uint32_t)dm2_v1_runtime_get_tick_count();
        request.hero_alive = 1;
        request.hero_hp = 1;
        request.hero_index = 0;
        request.party_x = (int16_t)x;
        request.party_y = (int16_t)y;
        request.cmd.action_id = 7;
        request.cmd.delay = 256;
        REQUIRE(dm2_v1_runtime_engage_command(&request, &receipt));
        count = dm2_v1_runtime_copy_source_timers(timers, indices, DM2_V1_SOURCE_TIMER_MAX);
        for (size_t i = 0; i < count; ++i)
            if (timers[i].type == DM2_V1_TIMER_PROCESS_CLOUD &&
                dm2_v1_source_timer_tick(&timers[i]) == ((now + 128u) & DM2_V1_SOURCE_TIMER_TICK_MASK) &&
                timers[i].value_a == (int16_t)((x & 255) | ((y & 255) << 8))) ++found;
        REQUIRE(found == 1);
        original_head = (int16_t)dm2_v1_dungeon_get_first_thing(dungeon, map, x, y);
    }
    REQUIRE(dm2_v1_runtime_test_fill_enchant_timer_queue());
    queue_before = dm2_v1_runtime_test_timer_queue_fingerprint();
    REQUIRE(dm2_v1_runtime_test_clear_hand_cooldown(0, 0));
    {
        uint32_t hand_before = dm2_v1_runtime_test_hand_dispatch_fingerprint();
        const uint8_t *record = dm2_v1_record_pool_address(pools, (int16_t)selected);
        uint8_t record_before[4];
        REQUIRE(record);
        memcpy(record_before, record, sizeof(record_before));
        REQUIRE(!dm2_v1_runtime_proceed_hand_command(menu, &receipt));
        REQUIRE(receipt.fail_closed && !receipt.cloud_created);
        REQUIRE(dm2_v1_runtime_test_hand_dispatch_fingerprint() == hand_before);
        record = dm2_v1_record_pool_address(pools, (int16_t)selected);
        REQUIRE(record && !memcmp(record, record_before, sizeof(record_before)));
    }
    REQUIRE(dm2_v1_runtime_test_timer_queue_fingerprint() == queue_before);
    REQUIRE((int16_t)dm2_v1_dungeon_get_first_thing(dungeon, map, x, y) == original_head);
    puts("PASS: retail cloud hand action, expiry and full-queue rejection");
    ok = 1;
done:
    dm2_v1_boot_startup_launch_cleanup(&launch);
    return ok ? 0 : 1;
#undef REQUIRE
}
