/* test_dm2_v1_spell_cast_player_pc34_compat.c — DM2-007 runtime spell cast
 * slice: live hero rune lookup, resource spending, execution branches, and
 * timer-effect requests.
 *
 * Source: skproject/SKULLWIN/c_events.cpp:2211-2786
 *         skproject/SKWIN/SkWinCore.cpp:17521-17670 (CAST_SPELL_PLAYER)
 */

#include "dm2_v1_spell_cast_player.h"
#include "dm2_v1_spell_timer_handlers_pc34_compat.h"
#include "dm2_v1_projectile_pc34_compat.h"
#include "dm2_v1_timeline.h"

#include "dm2_v1_caii_alloc_pc34_compat.h"
#include "dm2_v1_dungeon_loader.h"
#include "dm2_v1_record_pool_pc34_compat.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Power runes are 0x60 (Lo, 1) to 0x65 (Mon, 6); 0x66 and up are tail runes. */
#define TEST_POWER_MON 0x65

static int g_checks;
static int g_failures;
static DM2_V1_DropRng g_rng;

static void expect_true(int condition, const char *label)
{
    ++g_checks;
    if (!condition) {
        ++g_failures;
        fprintf(stderr, "FAIL: %s\n", label);
    }
}

/* An aura that raises wizardry draws a number inside the query. */
static int g_wizardry_queries;
static int drawing_wizardry(void *context)
{
    ++g_wizardry_queries;
    (void)dm2_v1_drops_rand24((DM2_V1_DropRng *)context);
    return 200;
}

static void set_word(DM2_V1_GdatEntry *entry,
                     int spell_index,
                     int field,
                     uint16_t value)
{
    memset(entry, 0, sizeof(*entry));
    entry->cls1 = DM2_GDAT_CATEGORY_SPELL_DEF;
    entry->cls2 = (uint8_t)spell_index;
    entry->cls3 = DM2_GDAT_ENTRY_TYPE_WORD_VALUE;
    entry->cls4 = (uint8_t)field;
    entry->data_index = value;
}

static void build_extended_receipt(DM2_V1_ExtendedSpellsReceipt *receipt)
{
    DM2_V1_GdatEntry entries[14];
    uint32_t raw_offsets[1] = {0u};
    uint32_t raw_sizes[1] = {12u};
    const uint8_t raw_data[] = "TEST EXTENDED";
    uint16_t original_w6[DM2_V1_EXT_SPELLS_ORIGINAL_COUNT];
    DM2_V1_AssetLoader loader;
    int i;

    memset(entries, 0, sizeof(entries));
    memset(&loader, 0, sizeof(loader));
    for (i = 0; i < DM2_V1_EXT_SPELLS_ORIGINAL_COUNT; ++i) {
        original_w6[i] = (uint16_t)((i & 0x3f) << 4);
    }

    /* Custom spell index 7: FUL BRO NETA (unique extended GENERAL spell).
     * rune1=7 (FUL), rune2=8 (BRO), rune3=9 (NETA), difficulty=5,
     * skill=0x0F, type=GENERAL (3), result=0x0B. */
    set_word(&entries[0], 7, 0x01, DM2_RUNE_FUL);
    set_word(&entries[1], 7, 0x02, DM2_RUNE_BRO);
    set_word(&entries[2], 7, 0x03, DM2_RUNE_NETA);
    set_word(&entries[3], 7, 0x04, 5u);
    set_word(&entries[4], 7, 0x05, 0x0Fu);
    set_word(&entries[5], 7, 0x06, 3u);
    set_word(&entries[6], 7, 0x07, 0x0Bu);

    /* Custom spell index 9: ZO KATH RA (ZoKathRa extended-only summon).
     * rune1=14 (ZO), rune2=10 (KATH), rune3=2 (RA), type=SUMMON (4). */
    set_word(&entries[7], 9, 0x01, DM2_RUNE_ZO);
    set_word(&entries[8], 9, 0x02, DM2_RUNE_KATH);
    set_word(&entries[9], 9, 0x03, DM2_RUNE_RA);
    set_word(&entries[10], 9, 0x04, 8u);
    set_word(&entries[11], 9, 0x05, 0x0Fu);
    set_word(&entries[12], 9, 0x06, 4u);
    set_word(&entries[13], 9, 0x07, 0x21u);

    loader.loaded = 1;
    loader.entries = entries;
    loader.entry_count = (uint16_t)(sizeof(entries) / sizeof(entries[0]));
    loader.raw_offsets = raw_offsets;
    loader.raw_sizes = raw_sizes;
    loader.raw_data_count = 1u;
    loader.data = raw_data;
    loader.data_size = sizeof(raw_data);

    dm2_v1_extended_load_spells_definition(&loader, 1, original_w6,
        DM2_V1_EXT_SPELLS_ORIGINAL_COUNT, receipt);
}

static void test_build_table(void)
{
    DM2_V1_RuntimeSpellTable table;
    DM2_V1_ExtendedSpellsReceipt ext;

    memset(&ext, 0, sizeof(ext));
    dm2_v1_spell_cast_player_build_table(&ext, &table);
    expect_true(table.count == DM2_MAX_SPELL_ORIGINAL,
                "fixed-only table has 34 entries");
    expect_true(table.extended_mode == 0,
                "disabled extended mode marks table non-extended");

    build_extended_receipt(&ext);
    dm2_v1_spell_cast_player_build_table(&ext, &table);
    expect_true(table.extended_mode == 1,
                "extended receipt enables extended mode");
    expect_true(table.count == DM2_MAX_SPELL_ORIGINAL + 2,
                "fixed + two custom spells loaded");
    expect_true(table.records[DM2_MAX_SPELL_ORIGINAL].source == 1,
                "first extended entry marked source=1");
    expect_true(table.records[DM2_MAX_SPELL_ORIGINAL].index ==
                    DM2_MAX_SPELL_ORIGINAL + 7,
                "extended index maps to fixed base + custom index");
}

static void test_lookup_fixed_and_extended(void)
{
    DM2_V1_RuntimeSpellTable table;
    DM2_V1_ExtendedSpellsReceipt ext;
    const uint8_t light[] = {TEST_POWER_MON, DM2_RUNE_FUL, 0};
    const uint8_t fireball[] = {TEST_POWER_MON, DM2_RUNE_FUL, DM2_RUNE_IR, 0};
    const uint8_t extended_custom[] = {DM2_RUNE_FUL, DM2_RUNE_FUL, DM2_RUNE_BRO, DM2_RUNE_NETA, 0};
    const uint8_t extended_zok[] = {DM2_RUNE_FUL, DM2_RUNE_ZO, DM2_RUNE_KATH, DM2_RUNE_RA, 0};
    const uint8_t unknown[] = {TEST_POWER_MON, DM2_RUNE_OH, DM2_RUNE_OH, DM2_RUNE_OH, 0};
    int idx;

    build_extended_receipt(&ext);
    dm2_v1_spell_cast_player_build_table(&ext, &table);

    idx = dm2_v1_spell_cast_player_find_by_runes(&table, light);
    expect_true(idx == 5, "Light (FUL) resolves to fixed index 5");

    idx = dm2_v1_spell_cast_player_find_by_runes(&table, fireball);
    expect_true(idx == 16, "Fireball (FUL IR) resolves to fixed index 16");

    idx = dm2_v1_spell_cast_player_find_by_runes(&table, extended_custom);
    expect_true(idx >= 0 && table.records[idx].source == 1 &&
                    table.records[idx].index == DM2_MAX_SPELL_ORIGINAL + 7,
                "FUL BRO NETA resolves to extended slot 7");

    idx = dm2_v1_spell_cast_player_find_by_runes(&table, extended_zok);
    expect_true(idx >= 0 && table.records[idx].source == 1 &&
                    table.records[idx].index == DM2_MAX_SPELL_ORIGINAL + 9,
                "ZO KATH RA resolves to extended slot 9");

    idx = dm2_v1_spell_cast_player_find_by_runes(&table, unknown);
    expect_true(idx == -1, "unknown rune combination returns -1");
    expect_true(dm2_v1_spell_cast_player_find_by_runes(NULL, light) == -1,
                "NULL table fails closed");
}

static void test_cast_success_branches(void)
{
    DM2_V1_RuntimeSpellTable table;
    DM2_V1_ExtendedSpellsReceipt ext;
    DM2_V1_SpellCastPlayerReceipt r;
    const uint8_t light[] = {TEST_POWER_MON, DM2_RUNE_FUL, 0};
    const uint8_t long_light[] = {TEST_POWER_MON, DM2_RUNE_OH, DM2_RUNE_IR,
                                  DM2_RUNE_RA, 0};
    /* Fixed table stores DES IR SAR as the tail; Mon is the live power rune. */
    const uint8_t darkness[] = {TEST_POWER_MON, DM2_RUNE_DES, DM2_RUNE_IR,
                                DM2_RUNE_SAR, 0};
    const uint8_t invisibility[] = {TEST_POWER_MON, DM2_RUNE_OH,
                                    DM2_RUNE_EW, DM2_RUNE_SAR, 0};
    const uint8_t fireball[] = {TEST_POWER_MON, DM2_RUNE_FUL, DM2_RUNE_IR, 0};
    const uint8_t str_potion[] = {TEST_POWER_MON, DM2_RUNE_FUL, DM2_RUNE_BRO, DM2_RUNE_KU, 0};
    const uint8_t attack_minion[] = {TEST_POWER_MON, DM2_RUNE_ZO, DM2_RUNE_EW, DM2_RUNE_KU, 0};
    const uint8_t reflector[] = {TEST_POWER_MON, DM2_RUNE_ZO, DM2_RUNE_BRO, DM2_RUNE_ROS, 0};
    const uint8_t poison_cloud[] = {TEST_POWER_MON, DM2_RUNE_OH, DM2_RUNE_VEN, 0};
    const uint8_t aura_speed[] = {TEST_POWER_MON, DM2_RUNE_OH, DM2_RUNE_IR,
                                  DM2_RUNE_ROS, 0};
    const uint8_t open_door[] = {TEST_POWER_MON, DM2_RUNE_ZO, 0};

    memset(&ext, 0, sizeof(ext));
    dm2_v1_spell_cast_player_build_table(&ext, &table);

    /* SPELL_DEF byte 5 is a skill index, not a minimum level.
     * Light's skill index exceeds this valid queried level. */
    r = dm2_v1_spell_cast_player(&table, light, 7, 60, &g_rng, 0);
    expect_true(r.cast_success, "skill index is not a level threshold");

    /* Light (GENERAL) */
    r = dm2_v1_spell_cast_player(&table, light, 30, 60, &g_rng, 0);
    expect_true(r.valid && r.found, "Light lookup succeeded");
    expect_true(r.cast_success && r.bp08 == 7, "Light cast succeeds");
    expect_true(r.execution_class == DM2_V1_SPELL_EXEC_GENERAL,
                "Light is GENERAL branch");
    expect_true(r.timer_kind == DM2_V1_SPELL_TIMER_LIGHT,
                "Light requests a light timer");
    expect_true(r.timer_duration > 0, "Light has positive duration");
    /* Mon is power 6: 28 * 9 + 1 = 253, step 31 (c_light.cpp:596-646). */
    expect_true(r.timer_duration == ((31 - 3) << 7) + 2000 &&
                    r.timer_value_a == -8,
                "Light uses the source step and delay");
    expect_true(r.cooldown_ticks > 0, "Light applies cooldown");

    /* Long Light uses the source bright-light delay and the same signed 0x46
     * countdown family, but is a distinct fixed-table spell (index 0). */
    r = dm2_v1_spell_cast_player(&table, long_light, 30, 60, &g_rng, 0);
    expect_true(r.valid && r.found && r.spell_index == 0 && r.cast_success,
                "Long Light resolves fixed spell index 0");
    expect_true(r.timer_kind == DM2_V1_SPELL_TIMER_LIGHT &&
                    r.timer_duration == (23 << 9) + 10000 &&
                    r.timer_value_a == -14,
                "Long Light carries source bright-light 0x46 payload");

    /* Darkness (DES IR SAR, fixed source index 1) shares the source 0x46
     * light-timer family; the timer payload supplies its polarity. */
    r = dm2_v1_spell_cast_player(&table, darkness, 30, 60, &g_rng, 0);
    expect_true(r.valid && r.found && r.spell_index == 1,
                "Darkness lookup resolves fixed spell index 1");
    expect_true(r.cast_success && r.execution_class == DM2_V1_SPELL_EXEC_GENERAL,
                "Darkness follows the GENERAL source branch");
    expect_true(r.timer_kind == DM2_V1_SPELL_TIMER_LIGHT && r.timer_duration > 0,
                "Darkness requests the source light timer family");
    expect_true(r.timer_duration == 384 && r.timer_value_a == 14,
                "Darkness carries the positive source timer-A");

    r = dm2_v1_spell_cast_player(&table, invisibility, 30, 60, &g_rng, 0);
    expect_true(r.valid && r.found && r.spell_index == 3 && r.cast_success,
                "OH EW SAR resolves source Invisibility spell index 3");
    expect_true(r.timer_kind == DM2_V1_SPELL_TIMER_ENCHANTMENT &&
                    r.timer_duration == (r.cast_power + 1) * 32,
                "Invisibility uses the source global 0x47 duration");

    r = dm2_v1_spell_cast_player(&table, open_door, 30, 60, &g_rng, 0);
    expect_true(r.cast_success && r.spell_index == 20 &&
                    r.execution_class == DM2_V1_SPELL_EXEC_MISSILE &&
                    r.timer_kind == DM2_V1_SPELL_TIMER_PROJECTILE &&
                    r.object_effect == DM2_OBJECT_EFFECT_OPEN_DOOR,
                "Open/Close Door follows source MISSILE class and effect 4");

    /* Fireball (MISSILE) */
    r = dm2_v1_spell_cast_player(&table, fireball, 30, 60, &g_rng, 0);
    expect_true(r.cast_success, "Fireball cast succeeds");
    expect_true(r.execution_class == DM2_V1_SPELL_EXEC_MISSILE,
                "Fireball is MISSILE branch");
    expect_true(r.timer_kind == DM2_V1_SPELL_TIMER_PROJECTILE,
                "Fireball requests projectile");
    expect_true(r.effect_strength == 255,
                "missile energy is capped at 255");
    r = dm2_v1_spell_cast_player(&table, fireball, 9, 60, &g_rng, 0);
    expect_true(r.effect_strength == (2 * 9 + 4) * 8,
                "missile energy is ((skill * 2) + 4) * (power + 2)");
    expect_true(r.object_effect == DM2_OBJECT_EFFECT_NONE,
                "Fireball preserves source object-effect value 0");
    expect_true(dm2_v1_spell_resolves_object_effect(14, 0) ==
                    DM2_OBJECT_EFFECT_POISON_CLOUD &&
                dm2_v1_spell_resolves_object_effect(15, 0) ==
                    DM2_OBJECT_EFFECT_LIGHTNING &&
                dm2_v1_spell_resolves_object_effect(19, 0) ==
                    DM2_OBJECT_EFFECT_POISON_BOLT,
                "fixed spell table decodes source missile/cloud effects");
    expect_true(dm2_v1_spell_resolves_object_effect(29, 0) ==
                    DM2_OBJECT_EFFECT_SUMMON_ATTACK_MINION &&
                dm2_v1_spell_resolves_object_effect(30, 0) ==
                    DM2_OBJECT_EFFECT_SUMMON_GUARD_MINION &&
                dm2_v1_spell_resolves_object_effect(31, 0) ==
                    DM2_OBJECT_EFFECT_SUMMON_UHAUL_MINION,
                "fixed spell table decodes source summon selectors");
    expect_true(dm2_v1_spell_resolves_object_effect(34, 0) ==
                    DM2_OBJECT_EFFECT_UNAVAILABLE,
                "out-of-range spell effect remains unavailable");
    expect_true(dm2_v1_spell_timer_object_effect_to_projectile_subtype(
                    DM2_OBJECT_EFFECT_FIREBALL) ==
                    DM2_PROJ_SUBTYPE_MAGICAL_FIREBALL &&
                dm2_v1_spell_timer_object_effect_to_projectile_subtype(
                    DM2_OBJECT_EFFECT_LIGHTNING) ==
                    DM2_PROJ_SUBTYPE_MAGICAL_LIGHTNING &&
                dm2_v1_spell_timer_object_effect_to_projectile_subtype(
                    DM2_OBJECT_EFFECT_POISON_BOLT) ==
                    DM2_PROJ_SUBTYPE_MAGICAL_POISON_BOLT &&
                dm2_v1_spell_timer_object_effect_to_projectile_subtype(
                    DM2_OBJECT_EFFECT_POISON_CLOUD) ==
                    DM2_PROJ_SUBTYPE_MAGICAL_POISON_CLOUD,
                "source object effects map to matching projectile subtypes");

    {
        /* c_events.cpp:2338-2358: each missing level draws, then asks. */
        DM2_V1_DropRng live = g_rng, plain = g_rng;
        int missing, compared = 0;
        r = dm2_v1_spell_cast_player_with_query(&table, fireball, 0,
            drawing_wizardry, &live, &live, 0);
        missing = r.bp08;
        /* 115 is the ceiling, so a draw of 116 or more ends the cast. */
        (void)dm2_v1_drops_rand24(&plain);
        while (compared < missing) {
            const int draw = (int)(dm2_v1_drops_rand24(&plain) & 0x7fu);
            (void)dm2_v1_drops_rand24(&plain);
            ++compared;
            if (draw > 115) break;
        }
        expect_true(missing > 1 && g_wizardry_queries == compared,
                    "wizardry is asked for once per draw");
        expect_true(memcmp(&live, &plain, sizeof(live)) == 0,
                    "the query's own draws follow each level's draw");
    }

    r = dm2_v1_spell_cast_player(&table, reflector, 60, 60, &g_rng, 0);
    expect_true(r.cast_success && r.spell_index == 12 &&
                    r.timer_kind == DM2_V1_SPELL_TIMER_CLOUD &&
                    r.object_effect == 0x0e && r.timer_duration > 0,
                "Spell Reflector follows source reflector-cloud creation");
    r = dm2_v1_spell_cast_player(&table, poison_cloud, 60, 60, &g_rng, 0);
    expect_true(r.cast_success && r.spell_index == 14 &&
                    r.timer_kind == DM2_V1_SPELL_TIMER_PROJECTILE &&
                    r.object_effect == DM2_OBJECT_EFFECT_POISON_CLOUD,
                "Poison Cloud preserves source MISSILE class and effect 7");

    /* Aura of Speed is GENERAL spell 11, but its consumer is the global
     * savegames1.b_04 byte rather than c_hero::ench_aura.  Keep lookup and
     * classification source-correct while leaving the owner gate explicit. */
    r = dm2_v1_spell_cast_player(&table, aura_speed, 60, 60, &g_rng, 0);
    expect_true(r.cast_success && r.spell_index == 11 &&
                    r.execution_class == DM2_V1_SPELL_EXEC_GENERAL &&
                    r.timer_kind == DM2_V1_SPELL_TIMER_AURA,
                "Aura of Speed resolves as source GENERAL spell 11");
    expect_true(r.timer_value_a == 224 && r.timer_duration == 0,
                "Aura of Speed adds (power + 1) * 32 without a timer");

    /* STR Potion (POTION) with flask */
    r = dm2_v1_spell_cast_player(&table, str_potion, 30, 60, &g_rng, 1);
    expect_true(r.cast_success, "STR Potion cast succeeds with flask");
    expect_true(r.execution_class == DM2_V1_SPELL_EXEC_POTION,
                "STR Potion is POTION branch");
    expect_true(r.flask_required && r.flask_consumed,
                "STR Potion consumes flask");

    /* Attack Minion (SUMMON) */
    r = dm2_v1_spell_cast_player(&table, attack_minion, 60, 60, &g_rng, 0);
    expect_true(r.cast_success, "Attack Minion cast succeeds");
    expect_true(r.execution_class == DM2_V1_SPELL_EXEC_SUMMON,
                "Attack Minion is SUMMON branch");
    expect_true(r.timer_kind == DM2_V1_SPELL_TIMER_SUMMON,
                "Attack Minion requests summon timer");
    expect_true(r.timer_duration > 0, "Summon has positive duration");
}

static void test_cast_failure_paths(void)
{
    DM2_V1_RuntimeSpellTable table;
    DM2_V1_ExtendedSpellsReceipt ext;
    DM2_V1_SpellCastPlayerReceipt r;
    const uint8_t fireball[] = {TEST_POWER_MON, DM2_RUNE_FUL, DM2_RUNE_IR, 0};
    const uint8_t str_potion[] = {TEST_POWER_MON, DM2_RUNE_FUL, DM2_RUNE_BRO, DM2_RUNE_KU, 0};

    memset(&ext, 0, sizeof(ext));
    dm2_v1_spell_cast_player_build_table(&ext, &table);

    /* Insufficient skill */
    r = dm2_v1_spell_cast_player(&table, fireball, 5, -15, &g_rng, 0);
    expect_true(!r.cast_success, "low skill fails cast");
    /* Skill 0x10 belongs to the wizard class; 0x13 with status 1 - 5. */
    expect_true(r.failure.code == 0x13 && r.failure.status == -4,
                "failure code carries the skill class");
    /* 16 * 9 + rand(0..7) + 8 * 3 * 5 + 9 * 9, shifted by 9 - 5 levels. */
    expect_true(r.skill_exp >= 21 && r.skill_exp <= 22 && r.skill_index == 0x10,
                "failed cast keeps the reduced skill XP");
    expect_true(r.failure_class == 0x10, "skill failure class 0x10");
    expect_true(r.failure.handled, "failure receipt handled");

    /* Every missing level costs one draw; more skill succeeds more often. */
    {
        int wins[2] = {0, 0};
        for (int i = 0; i < 2000; ++i) {
            wins[0] += dm2_v1_spell_cast_player(
                &table, fireball, 6, 40, &g_rng, 0).cast_success;
            wins[1] += dm2_v1_spell_cast_player(
                &table, fireball, 8, 40, &g_rng, 0).cast_success;
        }
        /* (56 / 128)^3 = 8.4 % and 56 / 128 = 43.8 %. */
        expect_true(wins[0] > 100 && wins[0] < 240 &&
                        wins[1] > 760 && wins[1] < 990,
                    "cast chance follows the source draw loop");
    }

    /* Potion without flask */
    r = dm2_v1_spell_cast_player(&table, str_potion, 30, 60, &g_rng, 0);
    expect_true(!r.cast_success, "potion cast fails without flask");
    expect_true(r.failure_class == 0x30, "flask failure class 0x30");
    expect_true(r.failure.flask_pic_drawn, "flask pic drawn receipt");
    expect_true(!r.failure.clears_runes, "class 0x30 keeps runes");

    /* Unknown runes */
    r = dm2_v1_spell_cast_player(&table, (const uint8_t *)"\xFF\xFF", 30, 60, &g_rng, 0);
    expect_true(!r.found, "unknown runes not found");
    expect_true(r.failure_class == 0x20, "unknown failure class 0x20");
}

static void test_resource_spending(void)
{
    DM2_V1_RuntimeSpellTable table;
    DM2_V1_ExtendedSpellsReceipt ext;
    DM2_V1_SpellCastPlayerReceipt r;
    const uint8_t fireball[] = {TEST_POWER_MON, DM2_RUNE_FUL, DM2_RUNE_IR, 0};
    const uint8_t light[] = {TEST_POWER_MON, DM2_RUNE_FUL, 0};

    memset(&ext, 0, sizeof(ext));
    dm2_v1_spell_cast_player_build_table(&ext, &table);

    r = dm2_v1_spell_cast_player(&table, light, 30, 60, &g_rng, 0);
    expect_true(r.cooldown_ticks == 7, "Light uses source w6 power factor");
    expect_true(r.skill_exp >= 201 && r.skill_exp <= 208,
                "Light awards the source skill XP");

    r = dm2_v1_spell_cast_player(&table, fireball, 30, 60, &g_rng, 0);
    expect_true(r.cooldown_ticks == 21, "Fireball cooldown");
}

static void test_extended_cast(void)
{
    DM2_V1_RuntimeSpellTable table;
    DM2_V1_ExtendedSpellsReceipt ext;
    DM2_V1_SpellCastPlayerReceipt r;
    const uint8_t extended_custom[] = {DM2_RUNE_FUL, DM2_RUNE_FUL, DM2_RUNE_BRO, DM2_RUNE_NETA, 0};
    const uint8_t extended_zok[] = {DM2_RUNE_FUL, DM2_RUNE_ZO, DM2_RUNE_KATH, DM2_RUNE_RA, 0};

    build_extended_receipt(&ext);
    dm2_v1_spell_cast_player_build_table(&ext, &table);

    r = dm2_v1_spell_cast_player(&table, extended_custom, 30, 60, &g_rng, 0);
    expect_true(r.found && r.cast_success,
                "extended custom GENERAL cast succeeds");
    expect_true(r.execution_class == DM2_V1_SPELL_EXEC_GENERAL,
                "extended custom spell is GENERAL");
    expect_true(table.records[r.spell_index].source == 1 &&
                    table.records[r.spell_index].index >= DM2_MAX_SPELL_ORIGINAL,
                "extended spell index is beyond fixed table");

    r = dm2_v1_spell_cast_player(&table, extended_zok, 60, 60, &g_rng, 0);
    expect_true(r.found && r.cast_success, "extended ZoKathRa cast succeeds");
    expect_true(r.execution_class == DM2_V1_SPELL_EXEC_SUMMON,
                "extended ZoKathRa is SUMMON");
}

static void init_champion_for_apply(DM2_ChampionRecord *champ)
{
    memset(champ, 0, sizeof(*champ));
    champ->mana = 100u;
    champ->runes_count = 2u;
    champ->spelled_runes[0] = DM2_RUNE_FUL;
    champ->spelled_runes[1] = DM2_RUNE_IR;
    champ->hand_cooldown[0] = 0u;
    champ->hand_cooldown[1] = 0u;
}

static void test_apply_success_light(void)
{
    DM2_V1_RuntimeSpellTable table;
    DM2_V1_ExtendedSpellsReceipt ext;
    DM2_V1_SpellCastPlayerReceipt r;
    DM2_V1_SpellCastApplyReceipt a;
    DM2_ChampionRecord champ;
    DM2_V1_SourceTimerQueue queue;
    DM2_V1_SourceTimer t;
    const uint8_t light[] = {TEST_POWER_MON, DM2_RUNE_FUL, 0};

    memset(&ext, 0, sizeof(ext));
    dm2_v1_spell_cast_player_build_table(&ext, &table);
    init_champion_for_apply(&champ);
    dm2_v1_source_timer_queue_init(&queue);

    r = dm2_v1_spell_cast_player(&table, light, 30, 60, &g_rng, 0);
    a = dm2_v1_spell_cast_player_apply(&r, &champ, 0, NULL, &queue,
                                       100u, 0, 15, 15, 2);

    expect_true(a.valid, "apply receipt valid for Light");
    expect_true(a.applied, "Light apply mutated state");
    expect_true(a.mana_after == 100, "a cast costs no mana beyond its runes");
    expect_true(champ.hand_cooldown[0] == (uint16_t)r.cooldown_ticks,
                "Light sets hand cooldown");
    expect_true(champ.runes_count == 0 && champ.spelled_runes[0] == 0,
                "Light clears rune tail");
    expect_true(a.timer_enqueued && a.timer_ticket != 0u,
                "Light enqueues a source timer");
    expect_true(a.timer_kind == DM2_V1_SPELL_TIMER_LIGHT,
                "Light timer kind recorded");
    expect_true(dm2_v1_source_timer_peek_ticket(&queue, a.timer_ticket, &t),
                "Light timer ticket is live");
    expect_true(t.type == 0x46, "Light timer type is 0x46");
    expect_true(t.value_a == r.timer_value_a,
                "Light timer-A uses source step, not due duration");
    expect_true(t.actor == 2, "Light timer actor is champion index");
    expect_true((t.ticks_and_map & DM2_V1_SOURCE_TIMER_TICK_MASK) ==
                    (uint32_t)(100 + r.timer_duration),
                "Light timer due tick matches duration");

    init_champion_for_apply(&champ);
    a = dm2_v1_spell_cast_player_apply(&r, &champ, 0, NULL, &queue,
                                       100u, 0, 15, 15, 2);
    expect_true(a.applied && queue.count == 2,
                "second Light cast preserves the first timer");
    expect_true(queue.count == 2 &&
                    queue.source_indices[0] != queue.source_indices[1],
                "simultaneous spell timers own distinct source slots");
}

static void test_apply_fireball_remains_atomic_without_db14_owner(void)
{
    DM2_V1_RuntimeSpellTable table;
    DM2_V1_ExtendedSpellsReceipt ext;
    DM2_V1_SpellCastPlayerReceipt r;
    DM2_V1_SpellCastApplyReceipt a;
    DM2_ChampionRecord champ;
    DM2_V1_SourceTimerQueue queue;
    const uint8_t fireball[] = {TEST_POWER_MON, DM2_RUNE_FUL, DM2_RUNE_IR, 0};

    memset(&ext, 0, sizeof(ext));
    dm2_v1_spell_cast_player_build_table(&ext, &table);
    init_champion_for_apply(&champ);
    dm2_v1_source_timer_queue_init(&queue);

    r = dm2_v1_spell_cast_player(&table, fireball, 30, 60, &g_rng, 0);
    a = dm2_v1_spell_cast_player_apply(&r, &champ, 1, NULL, &queue,
                                       200u, 1, 20, 21, 3);

    expect_true(!a.valid && !a.applied && !a.timer_enqueued,
                "Fireball remains closed without a DB14 owner");
    expect_true(a.mana_after == 100 && champ.mana == 100,
                "Fireball rejection does not consume mana");
    expect_true(champ.hand_cooldown[1] == 0u && queue.count == 0u,
                "Fireball rejection leaves cooldown and timer queue unchanged");
}

static void test_apply_aura_speed_remains_atomic_without_savegames1_owner(void)
{
    DM2_V1_RuntimeSpellTable table;
    DM2_V1_ExtendedSpellsReceipt ext;
    DM2_V1_SpellCastPlayerReceipt r;
    DM2_V1_SpellCastApplyReceipt a;
    DM2_ChampionRecord champ;
    DM2_V1_SourceTimerQueue queue;
    const uint8_t aura_speed[] = {
        DM2_RUNE_YA, DM2_RUNE_OH, DM2_RUNE_IR, DM2_RUNE_ROS, 0};

    memset(&ext, 0, sizeof(ext));
    dm2_v1_spell_cast_player_build_table(&ext, &table);
    init_champion_for_apply(&champ);
    dm2_v1_source_timer_queue_init(&queue);

    r = dm2_v1_spell_cast_player(&table, aura_speed, 60, 60, &g_rng, 0);
    a = dm2_v1_spell_cast_player_apply(&r, &champ, 0, NULL, &queue,
                                       250u, 1, 20, 21, 0);

    expect_true(!a.valid && !a.applied && !a.timer_enqueued,
                "Aura of Speed remains closed without savegames1.b_04 owner");
    expect_true(a.mana_after == 100 && champ.mana == 100,
                "Aura of Speed rejection does not consume mana");
    expect_true(champ.hand_cooldown[0] == 0u && queue.count == 0u,
                "Aura of Speed rejection leaves cooldown and timer queue unchanged");
}

static void test_apply_success_summon_payload(void)
{
    DM2_V1_RuntimeSpellTable table;
    DM2_V1_ExtendedSpellsReceipt ext;
    DM2_V1_SpellCastPlayerReceipt r;
    DM2_V1_SpellCastApplyReceipt a;
    DM2_ChampionRecord champ;
    DM2_V1_SourceTimerQueue queue;
    DM2_V1_SourceTimer t;
    const uint8_t attack_minion[] = {
        DM2_RUNE_YA, DM2_RUNE_ZO, DM2_RUNE_EW, DM2_RUNE_KU, 0};

    memset(&ext, 0, sizeof(ext));
    dm2_v1_spell_cast_player_build_table(&ext, &table);
    init_champion_for_apply(&champ);
    dm2_v1_source_timer_queue_init(&queue);

    r = dm2_v1_spell_cast_player(&table, attack_minion, 60, 60, &g_rng, 0);
    a = dm2_v1_spell_cast_player_apply(&r, &champ, 0, NULL, &queue,
                                       300u, 2, 0x1e, 0x1f, 0);

    expect_true(a.valid && a.timer_enqueued,
                "summon apply enqueues a source 0x5e timer");
    expect_true(dm2_v1_source_timer_peek_ticket(&queue, a.timer_ticket, &t),
                "summon timer ticket is live");
    expect_true(t.type == DM2_V1_TIMER_ALLOC_NEW_CREATURE &&
                    (uint16_t)t.value_a == (uint16_t)(0x1e | (0x1fu << 8)) &&
                    t.value_b == DM2_OBJECT_EFFECT_SUMMON_ATTACK_MINION &&
                    t.reserved == 0,
                "summon timer uses packed cell and source creature type");
}

static void test_apply_summon_queue_failure_is_atomic(void)
{
    DM2_V1_RuntimeSpellTable table;
    DM2_V1_ExtendedSpellsReceipt ext;
    DM2_V1_SpellCastPlayerReceipt r;
    DM2_V1_SpellCastApplyReceipt a;
    DM2_ChampionRecord champ;
    DM2_ChampionRecord before;
    DM2_V1_SourceTimerQueue queue;
    DM2_V1_SourceTimer filler;
    const uint8_t attack_minion[] = {
        DM2_RUNE_YA, DM2_RUNE_ZO, DM2_RUNE_EW, DM2_RUNE_KU, 0};
    size_t i;

    memset(&ext, 0, sizeof(ext));
    dm2_v1_spell_cast_player_build_table(&ext, &table);
    init_champion_for_apply(&champ);
    champ.mana = 200u;
    champ.hand_cooldown[0] = 3u;
    champ.runes_count = 4u;
    memcpy(champ.spelled_runes, attack_minion, 4u);
    before = champ;
    dm2_v1_source_timer_queue_init(&queue);
    memset(&filler, 0, sizeof(filler));
    filler.type = DM2_V1_TIMER_LIGHT;
    filler.ticks_and_map = 0x01000000u;
    for (i = 0u; i < DM2_V1_SOURCE_TIMER_MAX; ++i) {
        if (dm2_v1_source_timer_enqueue(&queue, &filler, (uint16_t)i) !=
            DM2_V1_SOURCE_TIMER_OK) {
            expect_true(0, "fixture fills the source timer queue");
            return;
        }
    }

    r = dm2_v1_spell_cast_player(&table, attack_minion, 60, 60, &g_rng, 0);
    a = dm2_v1_spell_cast_player_apply(&r, &champ, 0, NULL, &queue,
                                       300u, 2, 0x1e, 0x1f, 0);

    expect_true(!a.valid && !a.applied && !a.timer_enqueued,
                "full source timer queue rejects summon admission");
    expect_true(memcmp(&champ, &before, sizeof(champ)) == 0,
                "failed summon admission restores champion resources and runes");
    expect_true(queue.count == DM2_V1_SOURCE_TIMER_MAX,
                "failed summon admission leaves the full timer queue intact");
}

static void test_apply_success_potion(void)
{
    DM2_V1_RuntimeSpellTable table;
    DM2_V1_ExtendedSpellsReceipt ext;
    DM2_V1_SpellCastPlayerReceipt r;
    DM2_V1_SpellCastApplyReceipt a;
    DM2_ChampionRecord champ;
    DM2_LeaderPossession flask;
    DM2_V1_SourceTimerQueue queue;
    const uint8_t str_potion[] = {TEST_POWER_MON, DM2_RUNE_FUL, DM2_RUNE_BRO, DM2_RUNE_KU, 0};

    memset(&ext, 0, sizeof(ext));
    dm2_v1_spell_cast_player_build_table(&ext, &table);
    init_champion_for_apply(&champ);
    dm2_v1_source_timer_queue_init(&queue);
    flask.object = 0x1234u;

    r = dm2_v1_spell_cast_player(&table, str_potion, 30, 60, &g_rng, 1);
    a = dm2_v1_spell_cast_player_apply(&r, &champ, 0, &flask, &queue,
                                       100u, 0, 15, 15, 0);

    expect_true(a.valid && a.applied, "Potion apply valid");
    expect_true(a.flask_consumed && flask.object == 0u,
                "Potion consumes the empty flask object");
    expect_true(!a.timer_enqueued, "Potion does not enqueue a timer");
    expect_true(champ.hand_cooldown[0] > 0, "Potion sets cooldown");
    expect_true(champ.runes_count == 0, "Potion clears runes");
}

static void test_apply_failure_skill(void)
{
    DM2_V1_RuntimeSpellTable table;
    DM2_V1_ExtendedSpellsReceipt ext;
    DM2_V1_SpellCastPlayerReceipt r;
    DM2_V1_SpellCastApplyReceipt a;
    DM2_ChampionRecord champ;
    DM2_V1_SourceTimerQueue queue;
    const uint8_t fireball[] = {TEST_POWER_MON, DM2_RUNE_FUL, DM2_RUNE_IR, 0};

    memset(&ext, 0, sizeof(ext));
    dm2_v1_spell_cast_player_build_table(&ext, &table);
    init_champion_for_apply(&champ);
    dm2_v1_source_timer_queue_init(&queue);

    r = dm2_v1_spell_cast_player(&table, fireball, 0, -15, &g_rng, 0);
    a = dm2_v1_spell_cast_player_apply(&r, &champ, 0, NULL, &queue,
                                       100u, 0, 15, 15, 0);

    expect_true(!r.cast_success && r.failure_class == 0x10,
                "skill failure produces class 0x10");
    expect_true(a.valid && a.failure_feedback, "apply reports failure feedback");
    expect_true(a.mana_after == 100, "failure does not consume mana");
    expect_true(champ.hand_cooldown[0] == 0, "failure does not set cooldown");
    expect_true(a.runes_cleared && champ.runes_count == 0,
                "class 0x10 failure clears runes");
    expect_true(!a.timer_enqueued && queue.count == 0,
                "failure does not enqueue timer");
}

static void test_apply_failure_flask(void)
{
    DM2_V1_RuntimeSpellTable table;
    DM2_V1_ExtendedSpellsReceipt ext;
    DM2_V1_SpellCastPlayerReceipt r;
    DM2_V1_SpellCastApplyReceipt a;
    DM2_ChampionRecord champ;
    const uint8_t str_potion[] = {TEST_POWER_MON, DM2_RUNE_FUL, DM2_RUNE_BRO, DM2_RUNE_KU, 0};

    memset(&ext, 0, sizeof(ext));
    dm2_v1_spell_cast_player_build_table(&ext, &table);
    init_champion_for_apply(&champ);

    r = dm2_v1_spell_cast_player(&table, str_potion, 30, 60, &g_rng, 0);
    a = dm2_v1_spell_cast_player_apply(&r, &champ, 0, NULL, NULL,
                                       100u, 0, 15, 15, 0);

    expect_true(!r.cast_success && r.failure_class == 0x30,
                "no-flask failure produces class 0x30");
    expect_true(a.valid && a.failure_feedback, "apply reports flask feedback");
    expect_true(!a.runes_cleared && champ.runes_count == 2u,
                "class 0x30 failure keeps runes");
    expect_true(a.mana_after == 100 && champ.hand_cooldown[0] == 0,
                "flask failure consumes nothing");
}

static void test_apply_no_queue(void)
{
    DM2_V1_RuntimeSpellTable table;
    DM2_V1_ExtendedSpellsReceipt ext;
    DM2_V1_SpellCastPlayerReceipt r;
    DM2_V1_SpellCastApplyReceipt a;
    DM2_ChampionRecord champ;
    const uint8_t light[] = {TEST_POWER_MON, DM2_RUNE_FUL, 0};

    memset(&ext, 0, sizeof(ext));
    dm2_v1_spell_cast_player_build_table(&ext, &table);
    init_champion_for_apply(&champ);

    r = dm2_v1_spell_cast_player(&table, light, 30, 60, &g_rng, 0);
    a = dm2_v1_spell_cast_player_apply(&r, &champ, 0, NULL, NULL,
                                       100u, 0, 15, 15, 0);

    expect_true(a.valid && a.applied, "Light apply without queue is valid");
    expect_true(champ.runes_count == 0, "Light clears runes without queue");
    expect_true(!a.timer_enqueued && a.timer_ticket == 0u,
                "NULL queue means no timer enqueued");
}

/* Helper to build a source timer for the spell handler tests. */
static DM2_V1_SourceTimer make_spell_timer(uint32_t tick, int map,
                                           uint8_t type, uint8_t actor,
                                           int16_t value_a)
{
    DM2_V1_SourceTimer t;
    memset(&t, 0, sizeof(t));
    t.ticks_and_map = ((uint32_t)(map & 0xff) << 24) |
                      (tick & DM2_V1_SOURCE_TIMER_TICK_MASK);
    t.type = type;
    t.actor = actor;
    t.value_a = value_a;
    return t;
}

static DM2_V1_SourceTimer make_spell_timer_ex(uint32_t tick, int map,
                                              uint8_t type, uint8_t actor,
                                              int16_t value_a,
                                              int16_t value_b,
                                              int16_t reserved)
{
    DM2_V1_SourceTimer t;
    memset(&t, 0, sizeof(t));
    t.ticks_and_map = ((uint32_t)(map & 0xff) << 24) |
                      (tick & DM2_V1_SOURCE_TIMER_TICK_MASK);
    t.type = type;
    t.actor = actor;
    t.value_a = value_a;
    t.value_b = value_b;
    t.reserved = reserved;
    return t;
}

static void test_spell_timer_light_requeue(void)
{
    DM2_V1_SourceTimerQueue queue;
    DM2_V1_TimerDispatcher dispatcher;
    DM2_V1_SpellTimerHandlerContext ctx;
    DM2_V1_ProceedTimersReceipt receipt;
    DM2_V1_SourceTimer t;
    DM2_V1_SourceTimer peek;
    uint32_t requeue_ticket;

    dm2_v1_source_timer_queue_init(&queue);
    dm2_v1_spell_timer_handler_context_init(&ctx, NULL, 0, &queue, 100u, 0);
    memset(&dispatcher, 0, sizeof(dispatcher));
    dispatcher.context = &ctx;
    dm2_v1_spell_timer_handlers_install(&dispatcher, &ctx);

    t = make_spell_timer(100u, 0, DM2_V1_TIMER_LIGHT, 0, 3);
    dm2_v1_source_timer_enqueue(&queue, &t, 0);

    expect_true(dm2_v1_proceed_timers(&queue, 100u, &dispatcher, &receipt),
                "light handler dispatch ran");
    expect_true(receipt.dispatched_count == 1, "light timer consumed");
    expect_true(ctx.receipt.light_dispatched == 1, "light receipt flagged");
    expect_true(ctx.light_level == 24,
                "light uses SKProject table1d6702 delta for A=3");
    expect_true(ctx.light_remaining == 2, "light duration decremented to 2");
    expect_true(queue.count == 1, "light requeued one step");
    requeue_ticket = queue.tickets[0];
    expect_true(requeue_ticket != 0u, "requeued ticket is non-zero");
    expect_true(dm2_v1_source_timer_peek_ticket(&queue, requeue_ticket, &peek),
                "requeued light ticket is live");
    expect_true(peek.type == DM2_V1_TIMER_LIGHT, "requeued timer is light");
    expect_true(peek.value_a == 2, "requeued light carries remaining duration");
    expect_true((peek.ticks_and_map & DM2_V1_SOURCE_TIMER_TICK_MASK) ==
                    100u + DM2_V1_SPELL_TIMER_LIGHT_REQUEUE_DELAY,
                "requeued light due in 8 ticks");

    /* Keep an unrelated slot zero live across the light requeue. */
    dm2_v1_source_timer_queue_init(&queue);
    t = make_spell_timer(200u, 0, DM2_V1_TIMER_PROCESS_0C, 0, 0);
    expect_true(dm2_v1_source_timer_enqueue(&queue, &t, 0) ==
                    DM2_V1_SOURCE_TIMER_OK, "seed live damage timer");
    t = make_spell_timer(100u, 0, DM2_V1_TIMER_LIGHT, 0, 3);
    expect_true(dm2_v1_source_timer_enqueue(&queue, &t, 1) ==
                    DM2_V1_SOURCE_TIMER_OK, "seed light timer");
    expect_true(dm2_v1_proceed_timers(&queue, 100u, &dispatcher, &receipt),
                "light requeue with live damage timer");
    expect_true(queue.count == 2 &&
                    queue.source_indices[0] != queue.source_indices[1],
                "light continuation owns a distinct source slot");
}

static void test_spell_timer_hero_ench_flag(void)
{
    DM2_V1_SourceTimerQueue queue;
    DM2_V1_TimerDispatcher dispatcher;
    DM2_V1_SpellTimerHandlerContext ctx;
    DM2_V1_ProceedTimersReceipt receipt;
    DM2_ChampionRecord champs[4];
    DM2_V1_SourceTimer t;

    memset(champs, 0, sizeof(champs));
    dm2_v1_source_timer_queue_init(&queue);
    dm2_v1_spell_timer_handler_context_init(&ctx, champs, 4, &queue, 0u, 0);
    /* A bounded champion record is not SKProject's 263-byte c_hero.  The
     * timer must remain ordered but may not truncate c_hero::heroflag 0x4000
     * into its byte-sized surrogate. */
    ctx.hero_ench_countdown = 1;
    ctx.hero_ench_target_index = 2;
    memset(&dispatcher, 0, sizeof(dispatcher));
    dispatcher.context = &ctx;
    dm2_v1_spell_timer_handlers_install(&dispatcher, &ctx);

    t = make_spell_timer(1u, 0, DM2_V1_TIMER_HERO_ENCH_FLAG, 2, 0);
    dm2_v1_source_timer_enqueue(&queue, &t, 0);

    dm2_v1_proceed_timers(&queue, 1u, &dispatcher, &receipt);

    expect_true(ctx.receipt.hero_ench_dispatched == 1,
                "hero enchantment timer remains ordered");
    expect_true(ctx.receipt.hero_state_owner_missing == 1,
                "hero enchantment rejects the surrogate owner");
    expect_true(champs[2].hero_flag == 0,
                "target champion surrogate is unchanged");
    expect_true(ctx.hero_ench_countdown == 1,
                "detached aura counter is unchanged");
}

static void test_spell_timer_ench_power_decay(void)
{
    DM2_V1_SourceTimerQueue queue;
    DM2_V1_TimerDispatcher dispatcher;
    DM2_V1_SpellTimerHandlerContext ctx;
    DM2_V1_ProceedTimersReceipt receipt;
    DM2_ChampionRecord champs[4];
    DM2_V1_SourceTimer t;

    memset(champs, 0, sizeof(champs));
    dm2_v1_source_timer_queue_init(&queue);
    dm2_v1_spell_timer_handler_context_init(&ctx, champs, 4, &queue, 0u, 0);
    ctx.ench_power[1] = 50;
    memset(&dispatcher, 0, sizeof(dispatcher));
    dispatcher.context = &ctx;
    dm2_v1_spell_timer_handlers_install(&dispatcher, &ctx);

    t = make_spell_timer(1u, 0, DM2_V1_TIMER_ENCH_POWER, 1 << 1, 7);
    dm2_v1_source_timer_enqueue(&queue, &t, 0);

    dm2_v1_proceed_timers(&queue, 1u, &dispatcher, &receipt);

    expect_true(ctx.receipt.ench_power_dispatched == 1,
                "ench power handler dispatched");
    expect_true(ctx.ench_power[1] == 50,
                "detached enchantment counter is unchanged");
    expect_true(ctx.receipt.hero_state_owner_missing == 1,
                "ench power rejects the surrogate owner");
    expect_true(champs[1].body_flag == 0,
                "ench power is not written to body_flag");
}

static void test_spell_timer_poison_decay(void)
{
    DM2_V1_SourceTimerQueue queue;
    DM2_V1_TimerDispatcher dispatcher;
    DM2_V1_SpellTimerHandlerContext ctx;
    DM2_V1_ProceedTimersReceipt receipt;
    DM2_ChampionRecord champs[4];
    DM2_V1_SourceTimer t;

    memset(champs, 0, sizeof(champs));
    champs[0].poison_value = 5;
    ctx.poison_strength[0] = 10;
    dm2_v1_source_timer_queue_init(&queue);
    dm2_v1_spell_timer_handler_context_init(&ctx, champs, 4, &queue, 0u, 0);
    ctx.poison_strength[0] = 10;
    memset(&dispatcher, 0, sizeof(dispatcher));
    dispatcher.context = &ctx;
    dm2_v1_spell_timer_handlers_install(&dispatcher, &ctx);

    t = make_spell_timer(1u, 0, DM2_V1_TIMER_POISON, 0, 2);
    dm2_v1_source_timer_enqueue(&queue, &t, 0);

    dm2_v1_proceed_timers(&queue, 1u, &dispatcher, &receipt);

    expect_true(ctx.receipt.poison_dispatched == 1, "poison handler dispatched");
    expect_true(champs[0].poison_value == 5,
                "surrogate poison_value is unchanged");
    expect_true(ctx.poison_strength[0] == 10,
                "detached poison counter is unchanged");
    expect_true(ctx.receipt.hero_state_owner_missing == 1,
                "poison rejects the surrogate owner");
}

static void test_spell_timer_cloud_fail_closed(void)
{
    DM2_V1_SourceTimerQueue queue;
    DM2_V1_TimerDispatcher dispatcher;
    DM2_V1_SpellTimerHandlerContext ctx;
    DM2_V1_ProceedTimersReceipt receipt;
    DM2_V1_SourceTimer t;

    dm2_v1_source_timer_queue_init(&queue);
    dm2_v1_spell_timer_handler_context_init(&ctx, NULL, 0, &queue, 1u, 0);
    memset(&dispatcher, 0, sizeof(dispatcher));
    dispatcher.context = &ctx;
    dm2_v1_spell_timer_handlers_install(&dispatcher, &ctx);

    t = make_spell_timer_ex(1u, 0, DM2_V1_TIMER_PROCESS_CLOUD, 0,
                            (int16_t)((7 & 0xff) | ((9 & 0xff) << 8)),
                            0x3c12, 0);
    dm2_v1_source_timer_enqueue(&queue, &t, 0);

    dm2_v1_proceed_timers(&queue, 1u, &dispatcher, &receipt);

    expect_true(ctx.receipt.cloud_dispatched == 1,
                "cloud handler dispatched");
    expect_true(ctx.receipt.cloud_origin_x == 7,
                "cloud origin x recorded");
    expect_true(ctx.receipt.cloud_origin_y == 9,
                "cloud origin y recorded");
    expect_true(ctx.receipt.cloud_record_handle == (int16_t)0x3c12,
                "cloud timer B records DB15 handle");
    expect_true(ctx.receipt.cloud_object_effect == -1,
                "cloud object effect remains record-owned");
    expect_true(ctx.receipt.cloud_record_creation_failed == 1,
                "cloud fails closed without DB14 owner");
    expect_true(receipt.dispatched_count == 1,
                "cloud timer consumed");
}

static void test_spell_timer_projectile_fireball(void)
{
    DM2_V1_SourceTimerQueue queue;
    DM2_V1_TimerDispatcher dispatcher;
    DM2_V1_SpellTimerHandlerContext ctx;
    DM2_V1_ProceedTimersReceipt receipt;
    DM2_V1_SourceTimer t;

    dm2_v1_source_timer_queue_init(&queue);
    dm2_v1_spell_timer_handler_context_init(&ctx, NULL, 0, &queue, 1u, 0);
    memset(&dispatcher, 0, sizeof(dispatcher));
    dispatcher.context = &ctx;
    dm2_v1_spell_timer_handlers_install(&dispatcher, &ctx);

    t = make_spell_timer_ex(1u, 0, DM2_V1_TIMER_STEP_MISSILE, 0,
                            (int16_t)0x3815,
                            (int16_t)((12 & 0x1f) | ((14 & 0x1f) << 5) |
                                      (3u << 12)), 0);
    dm2_v1_source_timer_enqueue(&queue, &t, 0);

    dm2_v1_proceed_timers(&queue, 1u, &dispatcher, &receipt);

    expect_true(ctx.receipt.missile_dispatched == 1,
                "missile handler dispatched");
    expect_true(ctx.receipt.missile_origin_x == 12,
                "missile origin x recorded");
    expect_true(ctx.receipt.missile_origin_y == 14,
                "missile origin y recorded");
    expect_true(ctx.receipt.missile_record_handle == (int16_t)0x3815,
                "missile timer A records DB14 handle");
    expect_true(ctx.receipt.missile_object_effect == -1,
                "missile object identity remains record-owned");
    expect_true(ctx.receipt.missile_projectile_accepted == 0 &&
                ctx.receipt.missile_projectile_slot < 0,
                "fireball rejects cache projectile without source owner state");
    expect_true(receipt.dispatched_count == 1,
                "missile timer consumed");
}

static void test_spell_timer_projectile_alt_code(void)
{
    DM2_V1_SpellTimerHandlerContext ctx;
    DM2_V1_TimerDispatcher dispatcher;
    DM2_V1_SourceTimerQueue queue;
    DM2_V1_SourceTimer t;
    DM2_V1_ProceedTimersReceipt receipt;

    dm2_v1_source_timer_queue_init(&queue);
    dm2_v1_spell_timer_handler_context_init(&ctx, NULL, 0, &queue, 1u, 0);
    memset(&dispatcher, 0, sizeof(dispatcher));
    dm2_v1_spell_timer_handlers_install(&dispatcher, &ctx);
    t = make_spell_timer_ex(1u, 0, DM2_V1_TIMER_STEP_MISSILE_ALT, 0,
                            0x27, 0x1234, DM2_OBJECT_EFFECT_FIREBALL);
    memset(&receipt, 0, sizeof(receipt));
    expect_true(dispatcher.handlers[DM2_V1_TIMER_STEP_MISSILE_ALT] != NULL,
                "spell adapter wires alternate STEP_MISSILE code");
    expect_true(dm2_v1_spell_timer_dispatch(&ctx, &t, 0u, &receipt) == 1,
                "alternate STEP_MISSILE reaches same spell handler");
}

static void test_spell_timer_projectile_reject_unknown(void)
{
    DM2_V1_SourceTimerQueue queue;
    DM2_V1_TimerDispatcher dispatcher;
    DM2_V1_SpellTimerHandlerContext ctx;
    DM2_V1_ProceedTimersReceipt receipt;
    DM2_V1_SourceTimer t;

    dm2_v1_source_timer_queue_init(&queue);
    dm2_v1_spell_timer_handler_context_init(&ctx, NULL, 0, &queue, 1u, 0);
    memset(&dispatcher, 0, sizeof(dispatcher));
    dispatcher.context = &ctx;
    dm2_v1_spell_timer_handlers_install(&dispatcher, &ctx);

    t = make_spell_timer_ex(1u, 0, DM2_V1_TIMER_STEP_MISSILE, 0,
                            5, 6, DM2_OBJECT_EFFECT_PUSH_SPELL);
    dm2_v1_source_timer_enqueue(&queue, &t, 0);

    dm2_v1_proceed_timers(&queue, 1u, &dispatcher, &receipt);

    expect_true(ctx.receipt.missile_dispatched == 1,
                "missile handler dispatched for unknown effect");
    expect_true(ctx.receipt.missile_projectile_accepted == 0,
                "unknown object effect rejects projectile creation");
    expect_true(receipt.dispatched_count == 1,
                "unknown-effect missile timer still consumed");
}

static void test_spell_timer_summon_fail_closed(void)
{
    DM2_V1_SourceTimerQueue queue;
    DM2_V1_TimerDispatcher dispatcher;
    DM2_V1_SpellTimerHandlerContext ctx;
    DM2_V1_ProceedTimersReceipt receipt;
    DM2_V1_SourceTimer t;

    dm2_v1_source_timer_queue_init(&queue);
    dm2_v1_spell_timer_handler_context_init(&ctx, NULL, 0, &queue, 1u, 0);
    memset(&dispatcher, 0, sizeof(dispatcher));
    dispatcher.context = &ctx;
    dm2_v1_spell_timer_handlers_install(&dispatcher, &ctx);

    t = make_spell_timer_ex(1u, 0, DM2_V1_TIMER_ALLOC_NEW_CREATURE, 0,
                            (int16_t)((3 & 0xff) | ((4 & 0xff) << 8)),
                            DM2_OBJECT_EFFECT_SUMMON_ATTACK_MINION, 0);
    dm2_v1_source_timer_enqueue(&queue, &t, 0);

    dm2_v1_proceed_timers(&queue, 1u, &dispatcher, &receipt);

    expect_true(ctx.receipt.summon_dispatched == 1,
                "summon handler dispatched");
    expect_true(ctx.receipt.summon_origin_x == 3,
                "summon origin x recorded");
    expect_true(ctx.receipt.summon_origin_y == 4,
                "summon origin y recorded");
    expect_true(ctx.receipt.summon_object_effect ==
                    DM2_OBJECT_EFFECT_SUMMON_ATTACK_MINION,
                "summon value B preserves source creature type");
    expect_true(ctx.receipt.summon_failed_no_data == 1,
                "summon fails closed without real DB4/CAII data");
    expect_true(receipt.dispatched_count == 1,
                "summon timer consumed");
}

static void test_spell_timer_source_evidence(void)
{
    const char *ev = dm2_v1_spell_timer_handlers_source_evidence();
    expect_true(strstr(ev, "DM2_PROCESS_TIMER_LIGHT") != NULL,
                "source evidence cites light handler");
    expect_true(strstr(ev, "c_tim_proc.cpp") != NULL,
                "source evidence cites c_tim_proc.cpp");
    expect_true(strstr(ev, "DM2_PROCESS_TIMER_19") != NULL,
                "source evidence cites cloud handler");
    expect_true(strstr(ev, "DM2_STEP_MISSILE") != NULL,
                "source evidence cites missile handler");
    expect_true(strstr(ev, "DM2_ALLOC_NEW_CREATURE") != NULL,
                "source evidence cites summon handler");
}

/* ── Synthetic real-data fixtures for the cycle-13 handler tests ───────── */

static void init_test_record_pool(DM2_V1_RecordPoolSet *set)
{
    static const int pools_to_fill[] = { 4, 10, 14 };
    size_t i;

    memset(set, 0, sizeof(*set));
    for (i = 0; i < sizeof(pools_to_fill) / sizeof(pools_to_fill[0]); ++i) {
        int db = pools_to_fill[i];
        DM2_V1_RecordPool *p = &set->pools[db];
        int size = dm2_v1_record_pool_record_size(db);
        int count = 4;
        size_t bytes;

        p->record_size = size;
        p->record_count = count;
        bytes = (size_t)count * (size_t)size;
        p->bytes = (uint8_t *)malloc(bytes);
        memset(p->bytes, 0xff, bytes);
    }
    set->valid = 1;
}

static void free_test_record_pool(DM2_V1_RecordPoolSet *set)
{
    int i;

    if (set == NULL) return;
    for (i = 0; i < DM2_V1_RECORD_POOL_COUNT; ++i) {
        free(set->pools[i].bytes);
        set->pools[i].bytes = NULL;
        set->pools[i].record_count = 0;
        set->pools[i].record_size = 0;
    }
    set->valid = 0;
}

static void init_test_dungeon(DM2_V1_DungeonData *d)
{
    /* 1x1 byte-square map at (0,0) with the object flag set.
     * Layout: byte 0 = tile, bytes 1-2 = column index, bytes 3-4 = first thing. */
    memset(d, 0, sizeof(*d));
    d->raw_data = (uint8_t *)malloc(8);
    d->raw_size = 8;
    d->raw_data[0] = 0x11u;                 /* floor + object flag */
    d->raw_data[1] = 0x00u;                 /* column index (low) */
    d->raw_data[2] = 0x00u;                 /* column index (high) */
    d->raw_data[3] = 0xfeu;                 /* first thing = END marker */
    d->raw_data[4] = 0xffu;
    d->level_count = 1;
    d->level_widths[0] = 1;
    d->level_heights[0] = 1;
    d->level_offsets[0] = 0;
    d->square_bytes = 1;
    d->raw_map_data_base = 0;
    d->column_index_base = 1;
    d->square_first_thing_base = 3;
    d->square_first_thing_count = 1;
}

static void free_test_dungeon(DM2_V1_DungeonData *d)
{
    if (d == NULL) return;
    free(d->raw_data);
    d->raw_data = NULL;
}

static void test_spell_timer_cloud_real_data(void)
{
    DM2_V1_SourceTimerQueue queue;
    DM2_V1_TimerDispatcher dispatcher;
    DM2_V1_SpellTimerHandlerContext ctx;
    DM2_V1_ProceedTimersReceipt receipt;
    DM2_V1_SourceTimer t;
    DM2_V1_RecordPoolSet pool_set;
    DM2_V1_DungeonData dungeon;

    dm2_v1_source_timer_queue_init(&queue);
    init_test_record_pool(&pool_set);
    init_test_dungeon(&dungeon);
    dm2_v1_spell_timer_handler_context_init_ex(
        &ctx, NULL, 0, &queue, 10u, 0, &pool_set, &dungeon, NULL);
    memset(&dispatcher, 0, sizeof(dispatcher));
    dispatcher.context = &ctx;
    dm2_v1_spell_timer_handlers_install(&dispatcher, &ctx);

    t = make_spell_timer_ex(10u, 0, DM2_V1_TIMER_PROCESS_CLOUD, 0,
                            0, 0, DM2_OBJECT_EFFECT_POISON_CLOUD);
    dm2_v1_source_timer_enqueue(&queue, &t, 0);

    dm2_v1_proceed_timers(&queue, 10u, &dispatcher, &receipt);

    expect_true(ctx.receipt.cloud_dispatched == 1,
                "cloud real-data handler dispatched");
    expect_true(ctx.receipt.cloud_record_created == 0 &&
                    ctx.receipt.cloud_record_creation_failed == 1,
                "cloud rejects an incomplete timer instead of inventing DB14 bytes");
    expect_true(queue.count == 0,
                "cloud does not synthesize a follow-up timer");

    /* Step the requeued timer until the cloud expires. */
    while (queue.count > 0) {
        DM2_V1_SourceTimer peek;
        uint32_t tick;

        expect_true(dm2_v1_source_timer_peek_ticket(
                        &queue, queue.tickets[0], &peek),
                    "cloud requeued ticket live");
        tick = peek.ticks_and_map & DM2_V1_SOURCE_TIMER_TICK_MASK;
        dm2_v1_proceed_timers(&queue, tick, &dispatcher, &receipt);
    }
    expect_true(ctx.receipt.cloud_duration_remaining == 0,
                "cloud leaves no synthetic duration state");

    free_test_record_pool(&pool_set);
    free_test_dungeon(&dungeon);
}

static void test_spell_timer_projectile_real_data(void)
{
    DM2_V1_SourceTimerQueue queue;
    DM2_V1_TimerDispatcher dispatcher;
    DM2_V1_SpellTimerHandlerContext ctx;
    DM2_V1_ProceedTimersReceipt receipt;
    DM2_V1_SourceTimer t;
    DM2_V1_RecordPoolSet pool_set;
    DM2_V1_DungeonData dungeon;

    dm2_v1_source_timer_queue_init(&queue);
    init_test_record_pool(&pool_set);
    init_test_dungeon(&dungeon);
    dm2_v1_spell_timer_handler_context_init_ex(
        &ctx, NULL, 0, &queue, 1u, 0, &pool_set, &dungeon, NULL);
    memset(&dispatcher, 0, sizeof(dispatcher));
    dispatcher.context = &ctx;
    dm2_v1_spell_timer_handlers_install(&dispatcher, &ctx);

    t = make_spell_timer_ex(1u, 0, DM2_V1_TIMER_STEP_MISSILE, 0,
                            0, 0, DM2_OBJECT_EFFECT_FIREBALL);
    dm2_v1_source_timer_enqueue(&queue, &t, 0);

    dm2_v1_proceed_timers(&queue, 1u, &dispatcher, &receipt);

    expect_true(ctx.receipt.missile_dispatched == 1,
                "missile real-data handler dispatched");
    expect_true(ctx.receipt.missile_record_created == 0 &&
                ctx.receipt.missile_projectile_accepted == 0 &&
                ctx.receipt.missile_projectile_slot < 0,
                "missile rejects a timer that lacks its source DB14 owner");

    free_test_record_pool(&pool_set);
    free_test_dungeon(&dungeon);
}

static void test_spell_timer_summon_real_data(void)
{
    DM2_V1_SourceTimerQueue queue;
    DM2_V1_TimerDispatcher dispatcher;
    DM2_V1_SpellTimerHandlerContext ctx;
    DM2_V1_ProceedTimersReceipt receipt;
    DM2_V1_SourceTimer t;
    DM2_V1_RecordPoolSet pool_set;
    DM2_V1_DungeonData dungeon;
    DM2_V1_CaiiArray caii;

    dm2_v1_source_timer_queue_init(&queue);
    init_test_record_pool(&pool_set);
    init_test_dungeon(&dungeon);
    dm2_v1_caii_array_init(&caii, 4);

    dm2_v1_spell_timer_handler_context_init_ex(
        &ctx, NULL, 0, &queue, 1u, 0, &pool_set, &dungeon, &caii);
    memset(&dispatcher, 0, sizeof(dispatcher));
    dispatcher.context = &ctx;
    dm2_v1_spell_timer_handlers_install(&dispatcher, &ctx);

    t = make_spell_timer_ex(1u, 0, DM2_V1_TIMER_ALLOC_NEW_CREATURE, 0,
                            0, DM2_OBJECT_EFFECT_SUMMON_ATTACK_MINION, 0);
    dm2_v1_source_timer_enqueue(&queue, &t, 0);

    dm2_v1_proceed_timers(&queue, 1u, &dispatcher, &receipt);

    expect_true(ctx.receipt.summon_dispatched == 1,
                "summon real-data handler dispatched");
    expect_true(ctx.receipt.summon_record_created == 0 &&
                ctx.receipt.summon_failed_no_data == 1,
                "summon rejects a timer that lacks a source allocation context");
    expect_true(queue.count == 0,
                "summon does not synthesize a creature think timer");

    dm2_v1_caii_array_free(&caii);
    free_test_record_pool(&pool_set);
    free_test_dungeon(&dungeon);
}

int main(void)
{
    printf("DM2 V1 Spell Cast Player — DM2-007 source-lock tests\n");
    printf("Source: skproject/SKULLWIN/c_events.cpp:2211-2786\n"
           "        skproject/SKWIN/SkWinCore.cpp:17521-17670 (CAST_SPELL_PLAYER)\n");

    test_build_table();
    test_lookup_fixed_and_extended();
    test_cast_success_branches();
    test_cast_failure_paths();
    test_resource_spending();
    test_extended_cast();
    test_apply_success_light();
    test_apply_fireball_remains_atomic_without_db14_owner();
    test_apply_aura_speed_remains_atomic_without_savegames1_owner();
    test_apply_success_summon_payload();
    test_apply_summon_queue_failure_is_atomic();
    test_apply_success_potion();
    test_apply_failure_skill();
    test_apply_failure_flask();
    test_apply_no_queue();

    test_spell_timer_light_requeue();
    test_spell_timer_hero_ench_flag();
    test_spell_timer_ench_power_decay();
    test_spell_timer_poison_decay();
    test_spell_timer_cloud_fail_closed();
    test_spell_timer_cloud_real_data();
    test_spell_timer_projectile_fireball();
    test_spell_timer_projectile_alt_code();
    test_spell_timer_projectile_reject_unknown();
    test_spell_timer_projectile_real_data();
    test_spell_timer_summon_fail_closed();
    test_spell_timer_summon_real_data();
    test_spell_timer_source_evidence();

    printf("DM2 V1 Spell Cast Player: %d/%d checks passed\n",
           g_checks - g_failures, g_checks);
    return g_failures ? 1 : 0;
}
