#include "csb_v1_magic_rune_cost_pc34_compat.h"

#include <stdio.h>
#include <string.h>

static int failures;

static void check_int(const char *name, int actual, int expected)
{
    if (actual != expected) {
        fprintf(stderr, "FAIL %s: got %d expected %d\n", name, actual, expected);
        ++failures;
    }
}

int main(void)
{
    uint8_t graphic[CSB_V1_MAGIC_RUNE_TABLE_DECODED_SIZE_PC34];
    CSB_V1_MagicRuneCostTablePc34 table;
    CSB_V1_MagicSpellTablePc34 spell_table;
    const CSB_V1_MagicSpellPc34 *spell;
    const uint8_t fireball_oh_power[4] = { 0x68u, 0x69u, 0x6fu, 0u };
    const uint8_t fireball_zo_power[4] = { 0x6bu, 0x69u, 0x6fu, 0u };
    const uint8_t exact_power_spell[4] = { 0x65u, 0x68u, 0x6du, 0x77u };
    const uint8_t wrong_power_spell[4] = { 0x64u, 0x68u, 0x6du, 0x77u };
    int cost = -1;

    memset(graphic, 0, sizeof(graphic));
    graphic[CSB_V1_MAGIC_RUNE_POWER_MULTIPLIER_OFFSET_PC34 + 0] = 8;
    graphic[CSB_V1_MAGIC_RUNE_POWER_MULTIPLIER_OFFSET_PC34 + 1] = 12;
    graphic[CSB_V1_MAGIC_RUNE_POWER_MULTIPLIER_OFFSET_PC34 + 2] = 16;
    graphic[CSB_V1_MAGIC_RUNE_POWER_MULTIPLIER_OFFSET_PC34 + 3] = 20;
    graphic[CSB_V1_MAGIC_RUNE_POWER_MULTIPLIER_OFFSET_PC34 + 4] = 24;
    graphic[CSB_V1_MAGIC_RUNE_POWER_MULTIPLIER_OFFSET_PC34 + 5] = 28;
    graphic[CSB_V1_MAGIC_RUNE_BASE_COST_OFFSET_PC34 + 0] = 1;
    graphic[CSB_V1_MAGIC_RUNE_BASE_COST_OFFSET_PC34 + 6 + 2] = 7;
    /* CSBWin Data.h spell [08]: 4-4, Fireball, class 2. */
    graphic[CSB_V1_MAGIC_SPELL_TABLE_OFFSET_PC34 + 8u * 8u + 1u] = 0x69u;
    graphic[CSB_V1_MAGIC_SPELL_TABLE_OFFSET_PC34 + 8u * 8u + 2u] = 0x6fu;
    graphic[CSB_V1_MAGIC_SPELL_TABLE_OFFSET_PC34 + 8u * 8u + 4u] = 3u;
    graphic[CSB_V1_MAGIC_SPELL_TABLE_OFFSET_PC34 + 8u * 8u + 5u] = 4u;
    graphic[CSB_V1_MAGIC_SPELL_TABLE_OFFSET_PC34 + 8u * 8u + 7u] = 2u;
    /* Minimal valid source records for the remaining table slots. */
    for (unsigned int i = 0u; i < CSB_V1_MAGIC_SPELL_COUNT_PC34; ++i) {
        unsigned int offset = CSB_V1_MAGIC_SPELL_TABLE_OFFSET_PC34 + i * 8u;
        if (i == 8u) continue;
        graphic[offset + 1u] = 0x60u + (uint8_t)i;
        graphic[offset + 7u] = 3u;
    }
    /* A synthetic table record with a nonzero high byte has the exceptional
     * F0409 exact-power match rule. */
    graphic[CSB_V1_MAGIC_SPELL_TABLE_OFFSET_PC34 + 9u * 8u + 0u] = 0x65u;
    graphic[CSB_V1_MAGIC_SPELL_TABLE_OFFSET_PC34 + 9u * 8u + 1u] = 0x68u;
    graphic[CSB_V1_MAGIC_SPELL_TABLE_OFFSET_PC34 + 9u * 8u + 2u] = 0x6du;
    graphic[CSB_V1_MAGIC_SPELL_TABLE_OFFSET_PC34 + 9u * 8u + 3u] = 0x77u;

    check_int("table.accept", csb_v1_magic_rune_cost_table_from_decoded_graphic_pc34(
        graphic, sizeof(graphic), &table), 1);
    /* CSBCode.cpp loads at Byte20244 + 2. The final base cost
     * occupies the last byte of the 0x4e8-byte graphic. */
    check_int("layout.spells_end", CSB_V1_MAGIC_SPELL_TABLE_OFFSET_PC34 +
        CSB_V1_MAGIC_SPELL_COUNT_PC34 * CSB_V1_MAGIC_SPELL_RECORD_SIZE_PC34,
        CSB_V1_MAGIC_RUNE_POWER_MULTIPLIER_OFFSET_PC34);
    check_int("layout.costs_end", CSB_V1_MAGIC_RUNE_BASE_COST_OFFSET_PC34 +
        CSB_V1_MAGIC_RUNE_ROW_COUNT_PC34 *
            CSB_V1_MAGIC_RUNE_SYMBOLS_PER_ROW_PC34,
        sizeof(graphic));
    graphic[sizeof(graphic) - 1u] = 23u;
    check_int("table.last", csb_v1_magic_rune_cost_table_from_decoded_graphic_pc34(
        graphic, sizeof(graphic), &table), 1);
    check_int("table.last_cost", table.base_cost[3][5], 23);
    check_int("table.row0", csb_v1_magic_rune_cost_compute_pc34(
        &table, 0, 0, -1, &cost), 1);
    check_int("table.row0.cost", cost, 1);
    check_int("table.multiplied", csb_v1_magic_rune_cost_compute_pc34(
        &table, 1, 2, 97, &cost), 1);
    check_int("table.multiplied.cost", cost, 10);
    check_int("table.reject.power", csb_v1_magic_rune_cost_compute_pc34(
        &table, 1, 2, 0, &cost), 0);
    graphic[CSB_V1_MAGIC_RUNE_POWER_MULTIPLIER_OFFSET_PC34 + 4] = 0;
    check_int("table.reject.zero_multiplier",
              csb_v1_magic_rune_cost_table_from_decoded_graphic_pc34(
                  graphic, sizeof(graphic), &table), 0);
    check_int("table.reject.size", csb_v1_magic_rune_cost_table_from_decoded_graphic_pc34(
        graphic, sizeof(graphic) - 1u, &table), 0);

    check_int("spells.accept", csb_v1_magic_spell_table_from_decoded_graphic_pc34(
        graphic, sizeof(graphic), &spell_table), 1);
    spell = csb_v1_magic_spell_lookup_pc34(&spell_table, fireball_oh_power);
    check_int("spells.lookup", spell != NULL, 1);
    check_int("spells.skill", spell ? spell->skill_required : -1, 3);
    check_int("spells.kind", spell ? spell->skill_kind : -1, 4);
    check_int("spells.class", spell ? (spell->descriptor & 0x0f) : -1, 2);
    check_int("spells.power_ignored",
              csb_v1_magic_spell_lookup_pc34(&spell_table, fireball_zo_power)
                  != NULL, 1);
    check_int("spells.exact_power",
              csb_v1_magic_spell_lookup_pc34(&spell_table, exact_power_spell)
                  != NULL, 1);
    check_int("spells.exact_power_reject",
              csb_v1_magic_spell_lookup_pc34(&spell_table, wrong_power_spell)
                  == NULL, 1);

    if (failures) return 1;
    puts("csb_v1_magic_rune_cost_pc34_compat: PASS");
    return 0;
}
