/* Exercise the live CONSUME owner with retail GDAT and record bytes.
 * Only the in-memory hand root is seeded. The archive is never modified. */
#include "dm2_v1_boot.h"
#include "dm2_v1_runtime.h"
#include "dm2_v1_record_pool_pc34_compat.h"
#include "dm2_v1_skproject_core.h"
#include "dm2_v1_item_ops_pc34_compat.h"
#include "dm2_v1_potion_stamina_pc34.h"
#include "dm2_v1_potion_ability_pc34.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

extern int dm2_v1_runtime_test_clear_hand_cooldown(int, int);
extern int dm2_v1_runtime_test_hand_menu_slot(int, int, int);
extern int dm2_v1_runtime_test_seed_consume_heal(int);
extern int dm2_v1_runtime_test_seed_consume_poison(int);
extern int dm2_v1_runtime_test_seed_consume_aura(int);
extern int dm2_v1_runtime_test_seed_consume_injury(int, int16_t, uint32_t);
extern uint32_t dm2_v1_runtime_test_consume_rng(void);
extern int dm2_v1_runtime_test_open_consume_chest(int, int);
extern int dm2_v1_runtime_test_consume_weight(int, int);
extern int dm2_v1_runtime_test_copy_consume_hero(int, DM2_V1_Hero *);

#define REQUIRE(c) do { if (!(c)) { fprintf(stderr, "FAIL line %d: %s\n", __LINE__, #c); goto done; } } while (0)

int main(void)
{
    const char *archive = getenv("FIRESTAFF_DM2_DOS_ROOT");
    const char *save = getenv("FIRESTAFF_DM2_SKSAVE3_BAK");
    DM2_V1_BootStartupLaunch launch = {0};
    const DM2_V1_DungeonData *dungeon;
    const DM2_V1_RecordPoolSet *pools;
    const DM2_V1_AssetLoader *loader;
    DM2_V1_Hero before, after;
    DM2_V1_EngageCommandRequest request = {0};
    DM2_V1_EngageCommandReceipt receipt;
    uint16_t food_item = 0xffffu, water_item = 0xffffu, food_value = 0;
    int result = 1;
    if (!archive || !save) return 77;
    REQUIRE(dm2_v1_boot_startup_launch_alloc(archive, &launch) && launch.profile);
    REQUIRE(dm2_v1_boot_prepare_sksave_resume_path(&launch, save));
    REQUIRE(dm2_v1_boot_commit_sksave_resume_session(launch.profile));
    REQUIRE(dm2_v1_runtime_live_missile_selector_context(&dungeon, &pools, &loader));
    for (int type = 5; type <= 10; ++type) {
        for (int index = 0; index < 1024; ++index) {
            uint16_t item = (uint16_t)((type << 10) | index);
            uint8_t c1, c2;
            uint16_t food = 0, field = 0, w2;
            const uint8_t *record = dm2_v1_record_pool_address(pools, item);
            DM2_V1_SkprojectQueryCls1Receipt r1;
            DM2_V1_SkprojectQueryCls2Receipt r2;
            DM2_V1_SkprojectItemChargeReceipt charge;
            if (!record || !dm2_v1_dungeon_get_thing_record(dungeon, item, NULL, NULL, NULL) ||
                !dm2_v1_skproject_query_cls1_from_record_ex(item, pools, &c1, &r1) || !r1.valid ||
                !dm2_v1_skproject_query_cls2_from_record(item, pools, &c2, &r2) || !r2.valid)
                continue;
            (void)dm2_v1_query_gdat_entry_data_index(loader, c1, c2, DM2_GDAT_ENTRY_TYPE_WORD_VALUE, 3, &food);
            if (food && food_item == 0xffffu) { food_item = item; food_value = food; }
            if (!food && (type == 5 || type == 6 || type == 10) &&
                dm2_v1_query_gdat_entry_data_index(loader, c1, c2, DM2_GDAT_ENTRY_TYPE_WORD_VALUE, 0, &field) &&
                (field & 1u)) {
                w2 = (uint16_t)(record[2] | ((uint16_t)record[3] << 8));
                if (dm2_v1_skproject_add_item_charge(item, &w2, 0, &charge))
                    water_item = item;
            }
        }
    }
    REQUIRE(food_item != 0xffffu && water_item != 0xffffu);
    request.hero_index = 0;
    request.hero_alive = 1;
    request.hero_hp = 1;
    request.hand = 0;
    request.cmd.action_id = 16;
    request.cmd.power_base = 12;
    request.cmd.skill_exp = 8;
    for (int water = 0; water < 2; ++water) {
        uint16_t item = water ? water_item : food_item;
        DM2_V1_SkprojectItemChargeReceipt charge_before = {0}, charge_after = {0};
        uint16_t w2 = 0;
        if (water) {
            const uint8_t *record = dm2_v1_record_pool_address(pools, item);
            REQUIRE(record);
            w2 = (uint16_t)(record[2] | ((uint16_t)record[3] << 8));
            REQUIRE(dm2_v1_skproject_add_item_charge(item, &w2, 0, &charge_before));
        }
        REQUIRE(dm2_v1_runtime_set_champion_inventory_object(0, 0, item) == 0);
        REQUIRE(dm2_v1_runtime_test_copy_consume_hero(0, &before));
        request.item_handle = (int16_t)item;
        REQUIRE(dm2_v1_runtime_engage_command(&request, &receipt));
        REQUIRE(receipt.consumed && !receipt.fail_closed);
        REQUIRE(dm2_v1_runtime_test_copy_consume_hero(0, &after));
        if (water) {
            int expected = before.water + 0x320;
            if (expected > 0x800) expected = 0x800;
            const uint8_t *record = dm2_v1_record_pool_address(pools, item);
            REQUIRE(after.water == expected && (uint16_t)after.item[0] == item);
            REQUIRE(record);
            w2 = (uint16_t)(record[2] | ((uint16_t)record[3] << 8));
            (void)dm2_v1_skproject_add_item_charge(item, &w2, 0, &charge_after);
            REQUIRE(charge_after.valid &&
                    charge_after.new_charge + 1 == charge_before.new_charge);
        } else {
            int expected = before.food + (int16_t)food_value;
            if (expected > 0x800) expected = 0x800;
            REQUIRE(after.food == expected && after.item[0] == -1);
        }
        REQUIRE(after.curHP <= after.maxHP && after.curStamina <= after.maxStamina);
        REQUIRE((after.heroflag & 0x7800) == 0x7800);
    }
    /* Seed each supported immediate potion and verify flask replacement. */
    for (int ordinal = 0; ordinal < 10; ++ordinal) {
        static const int kinds[] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9};
        int kind = kinds[ordinal];
        uint16_t potion = 0xffffu, word = 0;
        for (int i = 0; i < 1024 && potion == 0xffffu; ++i) {
            uint16_t item = (uint16_t)((8 << 10) | i), food = 0, w;
            uint8_t c1, c2;
            const uint8_t *record = dm2_v1_record_pool_address(pools, item);
            DM2_V1_SkprojectQueryCls1Receipt r1;
            DM2_V1_SkprojectQueryCls2Receipt r2;
            if (!record || !dm2_v1_dungeon_get_thing_record(dungeon, item, NULL, NULL, NULL) ||
                !dm2_v1_skproject_query_cls1_from_record_ex(item, pools, &c1, &r1) || !r1.valid ||
                !dm2_v1_skproject_query_cls2_from_record(item, pools, &c2, &r2) || !r2.valid)
                continue;
            (void)dm2_v1_query_gdat_entry_data_index(loader, c1, c2, DM2_GDAT_ENTRY_TYPE_WORD_VALUE, 3, &food);
            w = (uint16_t)(record[2] | ((uint16_t)record[3] << 8));
            if (!food && ((w >> 8) & 0x7fu) == (unsigned)(kind + 6) &&
                (kind == 5 || kind == 8 ? (w & 0xffu) < 35u : (w & 0xffu) != 35u)) { potion = item; word = w; }
        }
        REQUIRE(potion != 0xffffu);
        if (kind == 8) REQUIRE(dm2_v1_runtime_test_seed_consume_injury(0, 1, 29u));
        if (kind == 4) REQUIRE(dm2_v1_runtime_test_seed_consume_poison(0));
        if (kind == 6) REQUIRE(dm2_v1_runtime_test_seed_consume_aura(0));
        int start_tick = dm2_v1_runtime_get_tick_count();
        REQUIRE(dm2_v1_runtime_set_champion_inventory_object(0, 0, potion) == 0);
        REQUIRE(dm2_v1_runtime_test_copy_consume_hero(0, &before));
        after = before;
        if (kind == 8) after.bodyflag = 0;
        REQUIRE(kind == 4 || kind == 6 ? 1 : kind < 4 ? dm2_v1_potion_ability_apply_pc34(potion, word, &after)
                         : kind == 5 ? dm2_v1_potion_stamina_apply_pc34(potion, word, &after)
                         : kind == 7 ? dm2_v1_potion_mana_apply_pc34(potion, word, &after)
                         : kind == 8 ? dm2_v1_potion_heal_apply_pc34(potion, word, &after)
                                     : dm2_v1_potion_water_apply_pc34(potion, word, &after));
        request.item_handle = (int16_t)potion;
        REQUIRE(dm2_v1_runtime_engage_command(&request, &receipt));
        REQUIRE(receipt.consumed && !receipt.fail_closed);
        REQUIRE(dm2_v1_runtime_test_copy_consume_hero(0, &before));
        REQUIRE(before.curStamina == after.curStamina && before.water == after.water &&
                before.curMP == after.curMP && before.curHP == after.curHP);
        REQUIRE(memcmp(before.ability, after.ability, sizeof(before.ability)) == 0);
        if (kind == 6) {
            unsigned base = (word & 255u) / 25u + 8u;
            unsigned power = base + base / 2u;
            DM2_V1_SourceTimer timer;
            REQUIRE(before.ench_aura == 2 && before.ench_power == (int)power);
            REQUIRE(dm2_v1_runtime_get_enchant_timer(0, &timer));
            REQUIRE(timer.type == 0x48u && timer.actor == 1u &&
                    timer.value_a == (int)power &&
                    dm2_v1_source_timer_tick(&timer) ==
                        ((start_tick + power * power) & DM2_V1_SOURCE_TIMER_TICK_MASK));
        }
        if (kind == 4) {
            unsigned power = word & 255u;
            int amount = (int)(power / 25u + 8u + power + (power / 7u) * (power / 7u));
            uint16_t count;
            int32_t remaining;
            REQUIRE(after.poisoned == 2 && after.poison == 10003);
            REQUIRE(before.poisoned == 1 && before.poison == after.poison - amount);
            REQUIRE(dm2_v1_runtime_get_poison_timer_summary(0, &count, &remaining));
            REQUIRE(count == 1 && remaining == before.poison);
        }
        if (kind == 8) REQUIRE(before.curHP > 0 && before.curHP == after.curHP);
        if (kind == 8) {
            uint32_t rng = 29u;
            uint16_t flags = 1u;
            int draws = 0;
            do {
                rng = rng * 0xbb40e62du + 11u;
                flags &= (uint16_t)(rng >> 8);
                ++draws;
            } while (flags == 1u && draws < 10);
            REQUIRE(draws == 4 && (uint16_t)before.bodyflag == flags);
            REQUIRE(dm2_v1_runtime_test_consume_rng() == rng);
        }
        {
            uint16_t flask = (uint16_t)before.item[0];
            uint8_t cls2;
            DM2_V1_SkprojectQueryCls2Receipt r;
            REQUIRE(dm2_v1_record_handle_pool((int16_t)flask) == 8);
            REQUIRE(dm2_v1_skproject_query_cls2_from_record(flask, pools, &cls2, &r) &&
                    r.valid && cls2 == 0x14u);
        }
    }

    /* The selected action hand may hold an open chest. The source weight
     * pass adds its detached/linked contents only for that selected hand. */
    {
        uint16_t chest = 0xffffu;
        int extra = 0;
        for (int index = 0; index < 1024 && chest == 0xffffu; ++index) {
            uint16_t item = (uint16_t)((9 << 10) | index);
            const uint8_t *record = dm2_v1_record_pool_address(pools, item);
            uint8_t cls2;
            uint16_t moneybox = 0xffffu, head;
            DM2_V1_SkprojectQueryCls2Receipt r;
            int sum = 0, n = 0;
            if (!record || (record[4] & 6u) ||
                !dm2_v1_skproject_query_cls2_from_record(item, pools, &cls2, &r) ||
                !r.valid ||
                (dm2_v1_query_gdat_entry_data_index(loader, DM2_GDAT_CATEGORY_CONTAINERS,
                    cls2, DM2_GDAT_ENTRY_TYPE_TEXT, 0x40, &moneybox) && moneybox != 0xffffu))
                continue;
            head = (uint16_t)(record[2] | ((uint16_t)record[3] << 8));
            while (head != 0xfffeu && head != 0xffffu && n < 8) {
                DM2_V1_SourceItemWeightReceipt weight;
                const uint8_t *child = dm2_v1_record_pool_address(pools, head);
                if (!child || !dm2_v1_query_source_item_weight(head, pools, loader, &weight) ||
                    !weight.valid || weight.blocked) { sum = 0; break; }
                sum += weight.final_weight;
                head = (uint16_t)(child[0] | ((uint16_t)child[1] << 8));
                ++n;
            }
            if (sum > 0 && head == 0xfffeu) { chest = item; extra = sum; }
        }
        REQUIRE(chest != 0xffffu && extra > 0);
        /* Move the seeded chest rather than duplicating an existing root. */
        REQUIRE(dm2_v1_runtime_test_copy_consume_hero(0, &before));
        for (int slot = 0; slot < DM2_NUM_ITEMS; ++slot)
            if ((uint16_t)before.item[slot] == chest)
                REQUIRE(dm2_v1_runtime_set_champion_inventory_object(0, (uint8_t)slot, 0xffffu) == 0);
        REQUIRE(dm2_v1_runtime_set_champion_inventory_object(0, 1, chest) == 0);
        REQUIRE(dm2_v1_runtime_test_consume_weight(0, 0));
        REQUIRE(dm2_v1_runtime_test_copy_consume_hero(0, &before));
        REQUIRE(dm2_v1_runtime_test_consume_weight(0, 1));
        REQUIRE(dm2_v1_runtime_test_copy_consume_hero(0, &after));
        /* Closed chest weight already includes linked contents. Opening
         * detaches them and must preserve the same total when selected. */
        REQUIRE(after.weight == before.weight);
        REQUIRE(dm2_v1_runtime_test_open_consume_chest(0, 1));
        REQUIRE(dm2_v1_runtime_test_consume_weight(0, 1));
        REQUIRE(dm2_v1_runtime_test_copy_consume_hero(0, &after));
        REQUIRE(after.weight == before.weight);
        REQUIRE(dm2_v1_runtime_close_open_chest());
    }
    /* Retail EQUIP belongs to an empty hero hand. Exercise the real
     * compacted CMDSTR menu and both source possession priorities. */
    {
        uint16_t flask;
        REQUIRE(dm2_v1_runtime_test_copy_consume_hero(0, &before));
        flask = (uint16_t)before.item[0];
        REQUIRE(flask != 0xffffu && flask != water_item);
        for (int i = 0; i < DM2_NUM_ITEMS; ++i)
            REQUIRE(dm2_v1_runtime_set_champion_inventory_object(0, (uint8_t)i, 0xffffu) == 0);
        for (int hand = 0; hand < 2; ++hand) {
            int primary = hand ? 12 : 11;
            int secondary = hand ? 7 : 6;
            int menu;
            REQUIRE(dm2_v1_runtime_set_champion_inventory_object(0, (uint8_t)hand, 0xffffu) == 0);
            REQUIRE(dm2_v1_runtime_set_champion_inventory_object(0, (uint8_t)primary, water_item) == 0);
            REQUIRE(dm2_v1_runtime_set_champion_inventory_object(0, (uint8_t)secondary, flask) == 0);
            REQUIRE(dm2_v1_runtime_activate_action_hand(0, hand));
            menu = dm2_v1_runtime_test_hand_menu_slot(0, hand, 17);
            REQUIRE(menu >= 0);
            REQUIRE(dm2_v1_runtime_proceed_hand_command(menu, &receipt));
            REQUIRE(receipt.equipped && !receipt.fail_closed);
            REQUIRE(dm2_v1_runtime_test_copy_consume_hero(0, &after));
            REQUIRE((uint16_t)after.item[hand] == (water_item & 0x3fffu) &&
                    after.item[primary] == -1 && (uint16_t)after.item[secondary] == flask);
            REQUIRE(dm2_v1_runtime_set_champion_inventory_object(0, (uint8_t)hand, 0xffffu) == 0);
            REQUIRE(dm2_v1_runtime_set_champion_inventory_object(0, (uint8_t)secondary, 0xffffu) == 0);
        }
        request.cmd.action_id = 17;
        request.item_handle = -1;
        request.hand = 0;
        REQUIRE(dm2_v1_runtime_engage_command(&request, &receipt) &&
                !receipt.equipped && !receipt.fail_closed);
    }
    /* The retail CONSUME row omits CMDSTR fields 0, 3..5, 7 and 9.
     * Execute the real hand menu, including its zero-XP epilogue. */
    {
        int menu;
        REQUIRE(dm2_v1_runtime_set_champion_inventory_object(0, 0, water_item) == 0);
        REQUIRE(dm2_v1_runtime_test_clear_hand_cooldown(0, 0));
        REQUIRE(dm2_v1_runtime_activate_action_hand(0, 0));
        menu = dm2_v1_runtime_test_hand_menu_slot(0, 0, 16);
        REQUIRE(menu >= 0);
        REQUIRE(dm2_v1_runtime_proceed_hand_command(menu, &receipt));
        REQUIRE(receipt.consumed && !receipt.fail_closed &&
                receipt.skill_exp_gained == 0);
    }

    result = 0;
done:
    dm2_v1_boot_startup_launch_cleanup(&launch);
    return result;
}
