#include "nexus_v1_champions.h"
#include "nexus_v1_dungeon.h"
#include "nexus_v1_inventory.h"
#include "nexus_v1_res.h"
#include "nexus_v1_rlowfix_text.h"
#include "nexus_v1_startup_menu.h"
#include "firestaff_x68k_media_receipt.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(void) {
    static const uint8_t retail_portrait_types[
        NEXUS_NEXUS_PLRD_CHAMPION_COUNT] = {
        0, 1, 1, 2, 0, 0, 0, 0, 2, 0,
        1, 0, 0, 1, 1, 1, 1, 2, 1, 0
    };
    static const uint16_t english_name_glyphs[5] = {
        0x00c1, 0x00cc, 0x00c5, 0x00d8, 0x0005
    };
    const char *root = getenv("FIRESTAFF_NEXUS_DATA_DIR");
    char path[1024];
    char item_path[1024];
    FILE *f;
    long size;
    uint8_t *bytes;
    Nexus_V1_ChampionPool pool;
    Nexus_V1_ItemIbsBank bank;
    Nexus_V1_RlowfixText text;
    Nexus_V1_RlowfixText menu_text;
    Nexus_V1_RlowfixTabl tabl;
    Nexus_V1_ResDecodeResult resources;
    const Nexus_V1_ResEntry *text0_entry;
    const Nexus_V1_ResEntry *text4_entry;
    const Nexus_V1_ResEntry *tabl0_entry;
    char rlowfix_sha256[65];
    uint16_t expected_text0_count;
    uint16_t expected_name_index0;
    uint16_t expected_name_code0;
    uint16_t expected_name_glyph0;
    uint16_t expected_name_glyph4;
    uint16_t expected_name_glyph_count;
    int english_source;
    int glyph;
    {
        static const uint8_t truncated_text[9] = {
            'T', 'E', 'X', 'T', 0, 0, 0, 0, 0
        };
        if (nexus_v1_rlowfix_text_parse(truncated_text,
                                        sizeof(truncated_text), 0, &text)) {
            return 1;
        }
    }
    if (!root || !root[0]) root = ".firestaff/data/nexus";
    if (snprintf(path, sizeof(path), "%s/RLOWFIX.BIN", root) >=
            (int)sizeof(path) ||
        snprintf(item_path, sizeof(item_path), "%s/ITEM.IBS", root) >=
            (int)sizeof(item_path)) {
        return 77;
    }
    f = fopen(path, "rb");
    if (!f) { puts("SKIP: local Nexus RLOWFIX.BIN not present"); return 0; }
    if (fseek(f, 0, SEEK_END) != 0) return 1;
    size = ftell(f);
    if (size <= 0 || fseek(f, 0, SEEK_SET) != 0) return 1;
    bytes = (uint8_t *)malloc((size_t)size);
    if (!bytes || fread(bytes, 1, (size_t)size, f) != (size_t)size) return 1;
    fclose(f);
    if (firestaff_x68k_media_receipt_sha256_hex(
            bytes, (size_t)size, rlowfix_sha256, sizeof(rlowfix_sha256)) != 0) {
        free(bytes);
        return 1;
    }
    if (strcmp(rlowfix_sha256,
               "f2686bf3d6b971c5eaa613b2619b7e1bb7958a8045876296a83509f137be18b0") == 0) {
        english_source = 0;
        expected_text0_count = 449;
        expected_name_index0 = 0x91;
        expected_name_code0 = 0x0064;
        expected_name_glyph0 = 0x0064;
        expected_name_glyph4 = 0x007b;
        expected_name_glyph_count = 5;
    } else if (strcmp(rlowfix_sha256,
                      "e5cce2db884320541f91c22c1ec1ffac6efea30b2b7c3c206a442980f241a833") == 0) {
        english_source = 1;
        expected_text0_count = 450;
        expected_name_index0 = 0x21;
        expected_name_code0 = english_name_glyphs[0];
        expected_name_glyph0 = english_name_glyphs[0];
        expected_name_glyph4 = english_name_glyphs[3];
        expected_name_glyph_count = 4;
    } else {
        fprintf(stderr, "unrecognized retail RLOWFIX.BIN SHA-256: %s\n",
                rlowfix_sha256);
        free(bytes);
        return 1;
    }
    if (!nexus_v1_res_decode(bytes, (int)size, &resources) ||
        !resources.valid || resources.entry_count != 14) return 1;
    text0_entry = nexus_v1_res_find(&resources, "TEXT", 0);
    text4_entry = nexus_v1_res_find(&resources, "TEXT", 4);
    tabl0_entry = nexus_v1_res_find(&resources, "TABL", 0);
    if (!text0_entry || !text4_entry || !tabl0_entry) return 1;
    {
        const Nexus_V1_ResEntry *plrd = nexus_v1_res_find(&resources, "PLRD", 0);
        Nexus_V1_ChampionPool untouched;
        uint8_t *bad = malloc((size_t)size);
        if (!plrd || !bad) return 1;
        memcpy(bad, bytes, (size_t)size);
        /* Fail in the last row after earlier rows have been decoded. */
        bad[plrd->offset + 8U + (NEXUS_NEXUS_PLRD_CHAMPION_COUNT - 1U) * 64U] = 255U;
        memset(&pool, 0x5a, sizeof(pool));
        untouched = pool;
        if (nexus_v1_champions_init_from_rlowfix(&pool, bad, (size_t)size) ||
            memcmp(&pool, &untouched, sizeof(pool))) return 1;
        /* A payload tag alone cannot substitute for a directory entry. */
        memcpy(bad, bytes, (size_t)size);
        bad[12U + (size_t)(plrd - resources.entries) * 12U] = 'X';
        if (nexus_v1_champions_init_from_rlowfix(&pool, bad, (size_t)size) ||
            memcmp(&pool, &untouched, sizeof(pool))) return 1;
        free(bad);
    }
    if (!nexus_v1_champions_init_from_rlowfix(&pool, bytes, (size_t)size)) return 1;
    {
        Nexus_V1_ChampionPool restored = {0};
        size_t saved_size = nexus_v1_champion_pool_serialize_size(&pool);
        uint8_t *saved = malloc(saved_size);
        int row;
        if (!saved || nexus_v1_champion_pool_serialize(&pool, saved, saved_size) != saved_size ||
            nexus_v1_champion_pool_deserialize(&restored, saved, saved_size) != 0) {
            free(saved);
            return 1;
        }
        for (row = 0; row < pool.champion_count; ++row) {
            const Nexus_V1_Champion *a = &pool.champions[row];
            const Nexus_V1_Champion *b = &restored.champions[row];
            if (memcmp(a->name_tabl_index, b->name_tabl_index, sizeof(a->name_tabl_index)) ||
                memcmp(a->name_tabl_code, b->name_tabl_code, sizeof(a->name_tabl_code)) ||
                a->luck != b->luck || a->portrait_type != b->portrait_type ||
                a->roster_row_available != b->roster_row_available ||
                a->direction != b->direction) {
                free(saved);
                return 1;
            }
        }
        /* Version 2 reserved slot zero for no equipment. */
        saved[7] = 2;
        if (nexus_v1_champion_pool_deserialize(&restored, saved, saved_size) != 0 ||
            restored.champions[0].slots[NEXUS_SLOT_OFFHAND] != -1) {
            free(saved);
            return 1;
        }
        /* Remove the v2 extension from each record to exercise old CHPN
         * compatibility with the same retail-derived champion data. */
        {
            const size_t base = 32 + 64 + 26 * 4 + 30 + 11 * 4;
            const size_t extension = 6 + 6 * 2 + 4 * 4;
            size_t read_pos = 24, write_pos = 24;
            for (row = 0; row < pool.champion_count; ++row) {
                memmove(saved + write_pos, saved + read_pos, base);
                write_pos += base;
                read_pos += base + extension;
            }
            memmove(saved + write_pos, saved + read_pos, NEXUS_MAX_PARTY * 4);
            saved[7] = 1;
            if (nexus_v1_champion_pool_deserialize(&restored, saved,
                    write_pos + NEXUS_MAX_PARTY * 4) != 0 ||
                restored.champions[0].roster_row_available != 0 ||
                restored.champions[0].portrait_type != -1) {
                free(saved);
                return 1;
            }
        }
        free(saved);
    }
    if (pool.champions[0].alive != 0 ||
        pool.champions[0].roster_row_available != 1 ||
        pool.champions[0].portrait_index != 0) return 1;
    if (nexus_v1_champion_recruit(&pool, 0) != 0 ||
        nexus_v1_champion_recruit(&pool, 1) != 1) return 1;
    {
        Nexus_V1_ChampionPool selected = pool;
        Nexus_V1_ChampionPool invalid = pool;
        int row;
        if (!nexus_v1_champion_activate_new_game_party(&selected)) return 1;
        for (row = 0; row < selected.champion_count; ++row) {
            int expected = row < 2 && pool.champions[row].health != 0;
            if (selected.champions[row].alive != expected ||
                selected.champions[row].health != pool.champions[row].health)
                return 1;
        }
        invalid.party[1] = invalid.party[0];
        if (nexus_v1_champion_activate_new_game_party(&invalid) ||
            invalid.champions[0].alive != 0) return 1;
        invalid = pool;
        invalid.champions[1].max_health++;
        if (nexus_v1_champion_activate_new_game_party(&invalid) ||
            invalid.champions[0].alive != 0) return 1;
    }
    if (pool.leader_index != 0 ||
        !nexus_v1_champion_party_renderable(&pool) ||
        nexus_v1_champion_unrecruit_last(&pool) != 1 ||
        nexus_v1_champion_unrecruit_last(&pool) != 0 ||
        pool.leader_index != -1) return 1;
    {
        int row;
        for (row = 0; row < NEXUS_NEXUS_PLRD_CHAMPION_COUNT; ++row) {
            if (pool.champions[row].portrait_type !=
                    retail_portrait_types[row] ||
                pool.champions[row].portrait_index != row) return 1;
        }
    }
    if (!english_source) {
        size_t plrd = 0U;
        int row;
        /* The pinned Japanese PLRD has 20 64-byte records ending exactly at
         * CRET. Do not let the following resource tag become an equipment
         * value, or invent backpack offsets beyond the 40-byte row tail.
         * Compare every retained word to its own authentic row so the
         * regression catches both cross-row reads and accidental decoding
         * changes, while deliberately making no slot-semantics claim. */
        for (size_t offset = 0; offset + 8U +
                 NEXUS_NEXUS_PLRD_CHAMPION_COUNT * 64U + 4U <=
                 (size_t)size; ++offset) {
            if (memcmp(bytes + offset, "PLRD", 4U) == 0 &&
                memcmp(bytes + offset + 8U +
                       NEXUS_NEXUS_PLRD_CHAMPION_COUNT * 64U,
                       "CRET", 4U) == 0) {
                plrd = offset + 8U;
                break;
            }
        }
        if (!plrd) return 1;
        for (row = 0; row < NEXUS_NEXUS_PLRD_CHAMPION_COUNT; ++row) {
            const uint8_t *source_row = bytes + plrd + (size_t)row * 64U;
            const Nexus_V1_Champion *champion = &pool.champions[row];
            int slot;
            int inventory_slot;
            static const int slots[7] = { NEXUS_SLOT_WEAPON, NEXUS_SLOT_OFFHAND,
                NEXUS_SLOT_TORSO, NEXUS_SLOT_FEET, NEXUS_SLOT_HANDS,
                NEXUS_SLOT_SHIELD, NEXUS_SLOT_LEGS };
            int expected_slots[NEXUS_SLOT_COUNT];
            uint8_t expected_inventory[30];
            for (slot = 0; slot < NEXUS_SLOT_COUNT; ++slot) expected_slots[slot] = -1;
            memset(expected_inventory, 0xff, sizeof(expected_inventory));
            for (unsigned j = 0; j < 10; ++j) {
                uint16_t item = (uint16_t)(((uint16_t)source_row[24U + 4U*j] << 8) |
                                           source_row[25U + 4U*j]);
                if (j < 7) expected_slots[slots[j]] = item == 0xffffU ? -1 : (int)item;
                else if (item <= 0xfeU) expected_inventory[j - 7] = (uint8_t)item;
            }
            for (slot = 0; slot < NEXUS_SLOT_COUNT; ++slot)
                if (champion->slots[slot] != expected_slots[slot]) return 1;
            for (inventory_slot = 0; inventory_slot < 30; ++inventory_slot)
                if (champion->inventory[inventory_slot] != expected_inventory[inventory_slot]) return 1;
        }
    }
    if (!nexus_v1_rlowfix_text_parse(bytes, (size_t)size,
                                     text0_entry->offset, &text) ||
        text.resource_index != 0 ||
        text.string_count != expected_text0_count) return 1;
    if (!nexus_v1_rlowfix_text_parse(bytes, (size_t)size,
                                     text4_entry->offset,
                                     &menu_text) ||
        menu_text.resource_index != 4 || menu_text.string_count != 15) return 1;
    {
        uint16_t menu_index;
        for (menu_index = 0; menu_index < menu_text.string_count;
             ++menu_index) {
            const uint8_t *menu_bytes;
            size_t menu_size;
            if (!nexus_v1_rlowfix_text_span(bytes, (size_t)size,
                                            &menu_text, menu_index,
                                            &menu_bytes, &menu_size) ||
                !menu_bytes || menu_size == 0) return 1;
        }
    }
    if (tabl0_entry->size != 440 ||
        !nexus_v1_rlowfix_tabl_parse(bytes, (size_t)size,
                                     tabl0_entry->offset, &tabl) ||
        tabl.entry_count != 216 || tabl.code[0] != 0x05 ||
        tabl.code[1] != 0xe16e) return 1;
    {
        const uint8_t *span;
        size_t span_size;
        if (!nexus_v1_rlowfix_text_span(bytes, (size_t)size, &text, 0,
                                        &span, &span_size) || !span ||
            span_size == 0) { fprintf(stderr, "span\n"); return 1; }
    }
    {
        uint8_t *tampered = (uint8_t *)malloc((size_t)size);
        if (!tampered) return 1;
        memcpy(tampered, bytes, (size_t)size);
        /* TEXT#0 string 1 offset is relative to the eight-byte header. */
        tampered[text0_entry->offset + 10U + 2U] = 0U;
        tampered[text0_entry->offset + 10U + 3U] = 0U;
        if (nexus_v1_rlowfix_text_parse(tampered, (size_t)size,
                                        text0_entry->offset, &text)) {
            free(tampered);
            return 1;
        }
        free(tampered);
    }
    if (pool.champion_count != NEXUS_NEXUS_PLRD_CHAMPION_COUNT) return 1;
    if (pool.champions[0].name_jp[0] != '\0' ||
        pool.champions[0].name_ascii[0] != '\0' ||
        pool.champions[0].health != 50 || pool.champions[0].stamina != 57 ||
        pool.champions[0].mana != 13 || pool.champions[19].health != 125 ||
        pool.champions[19].wizard_level != 2 ||
        pool.champions[0].anti_magic != 35 ||
        pool.champions[0].anti_fire != 40 ||
        pool.champions[19].anti_magic != 34 ||
        pool.champions[19].anti_fire != 50 ||
        pool.champions[0].food != 0 || pool.champions[0].water != 0 ||
        pool.champions[0].name_tabl_index[0] != expected_name_index0 ||
        pool.champions[0].name_tabl_code[0] != expected_name_code0) return 1;
    if (english_source) {
        for (glyph = 0; glyph < 5; ++glyph) {
            if (pool.champions[0].name_tabl_code[glyph] !=
                    english_name_glyphs[glyph]) return 1;
        }
    }
    {
        Nexus_V1_StartupChampionRenderRow row;
        Nexus_V1_StartupChampionRenderRow rows[2];
        Nexus_V1_StartupChampionFooterRender footer;
        Nexus_V1_StartupChampionSnapshot snapshot;
        Nexus_V1_StartupDrawCommand commands[32];
        int command_count;
        int command_index;
        int source_token_found = 0;
        memset(&row, 0, sizeof(row));
        memset(&footer, 0, sizeof(footer));
        command_count = nexus_v1_startup_menu_build_champion_render_rows(
                &pool, 0, &row, 1, &footer);
        if (command_count != 1 ||
            !row.source_name_glyphs_valid ||
            row.source_name_glyph_count != expected_name_glyph_count ||
            row.source_name_glyphs[0] != expected_name_glyph0 ||
            row.source_name_glyphs[expected_name_glyph_count - 1] !=
                expected_name_glyph4 ||
            row.highlight_visible != 0 ||
            row.text_color != 0 ||
            row.portrait_border_color != 0 ||
            row.party_marker_color != 0 ||
            row.label[0] != '\0' ||
            footer.label[0] != '\0') return 1;
        /* A stale host name must not reopen the ASCII compatibility lane for
         * an authenticated PLRD row that already owns TABL glyph codes. */
        snprintf(pool.champions[0].name_ascii,
                 sizeof(pool.champions[0].name_ascii), "STALE-HOST-NAME");
        memset(&row, 0, sizeof(row));
        memset(&footer, 0, sizeof(footer));
        if (nexus_v1_startup_menu_build_champion_render_rows(
                &pool, 0, &row, 1, &footer) != 1 ||
            row.label[0] != '\0' || footer.label[0] != '\0') return 1;

        /* A stale host label on one authenticated PLRD row must not reopen
         * fixture colours or blink timing on another retail row. */
        pool.champions[0].name_tabl_code[0] = 0U;
        memset(rows, 0, sizeof(rows));
        memset(&footer, 0, sizeof(footer));
        if (nexus_v1_startup_menu_build_champion_render_rows_for_frame(
                &pool, 1, 0, rows, 2, &footer) != 2 ||
            rows[0].row != 0 || rows[1].row != 1 ||
            rows[0].highlight_visible != 0 || rows[0].text_color != 0 ||
            rows[0].portrait_border_color != 0 ||
            rows[1].highlight_visible != 0 || rows[1].text_color != 0 ||
            rows[1].portrait_border_color != 0 || footer.label[0] != '\0') {
            return 1;
        }
        pool.champions[0].name_tabl_code[0] = expected_name_code0;

        memset(&snapshot, 0, sizeof(snapshot));
        memset(commands, 0, sizeof(commands));
        snapshot.cursor = 0;
        snapshot.frame = 0;
        command_count = nexus_v1_startup_presentation_build_champion(
            &pool, &snapshot, commands,
            (int)(sizeof(commands) / sizeof(commands[0])));
        for (command_index = 0; command_index < command_count;
             ++command_index) {
            const Nexus_V1_StartupDrawCommand *command =
                &commands[command_index];
            if (command->kind == NEXUS_V1_STARTUP_DRAW_NONE &&
                command->source_text_glyphs_valid &&
                command->source_text_glyph_count == expected_name_glyph_count &&
                command->source_text_glyphs[0] == expected_name_glyph0 &&
                command->source_text_glyphs[expected_name_glyph_count - 1] ==
                    expected_name_glyph4) {
                if (command->source_row != 0 || command->source_slot != -1 ||
                    command->source_rect.x != row.rect.x ||
                    command->source_rect.y != row.rect.y ||
                    command->source_rect.w != row.rect.w ||
                    command->source_rect.h != row.rect.h ||
                    command->source_text_x != row.text_x ||
                    command->source_text_y != row.text_y) return 1;
                source_token_found = 1;
                break;
            }
        }
        if (!source_token_found) return 1;
    }
    {
        FILE *item_file = fopen(item_path, "rb");
        long item_size;
        uint8_t *item_bytes;
        if (!item_file || fseek(item_file, 0, SEEK_END) != 0) return 1;
        item_size = ftell(item_file);
        if (item_size <= 0 || fseek(item_file, 0, SEEK_SET) != 0) return 1;
        item_bytes = (uint8_t *)malloc((size_t)item_size);
        if (!item_bytes || fread(item_bytes, 1, (size_t)item_size, item_file) !=
                (size_t)item_size) return 1;
        fclose(item_file);
        if (nexus_v1_item_ibs_parse_verified(item_bytes, (int)item_size, 1,
                                             &bank) != 0) return 1;
        nexus_itemdef_bind_ibs_declarations(bank.item_category,
                                             bank.item_weight,
                                             bank.item_name_string,
                                             bank.item_desc_string,
                                             bank.item_action1_string,
                                             bank.item_action2_string,
                                             bank.item_action3_string,
                                             NEXUS_V1_ITEM_IBS_DECLARATION_COUNT);
        if (nexus_itemdef_count() != NEXUS_V1_ITEM_IBS_DECLARATION_COUNT ||
            !nexus_itemdef_get(0) ||
            nexus_itemdef_get(0)->weight != bank.item_weight[0] ||
            nexus_itemdef_get(0)->name != NULL) return 1;
        {
            Nexus_V1_ChampionPool loaded = pool, untouched;
            for (int row = 0; row < loaded.champion_count; ++row) {
                loaded.champions[row].load = -1;
            }
            untouched = loaded;
            loaded.champions[loaded.champion_count - 1].slots[0] =
                NEXUS_V1_ITEM_IBS_DECLARATION_COUNT;
            {
                Nexus_V1_ChampionPool invalid = loaded;
                if (nexus_v1_champion_pool_recalc_load(&loaded) ||
                    memcmp(&loaded, &invalid, sizeof(loaded))) return 1;
            }
            loaded = untouched;
            if (!nexus_v1_champion_pool_recalc_load(&loaded)) return 1;
            for (int row = 0; row < loaded.champion_count; ++row) {
                const Nexus_V1_Champion *c = &loaded.champions[row];
                int weight = 0;
                for (int j = 0; j < NEXUS_SLOT_COUNT; ++j)
                    if (c->slots[j] >= 0) weight += bank.item_weight[c->slots[j]];
                for (int j = 0; j < NEXUS_INVENTORY_SLOTS; ++j)
                    if (c->inventory[j] != 0xffU) weight += bank.item_weight[c->inventory[j]];
                if (c->load != weight) return 1;
            }
        }
        nexus_itemdef_clear_ibs_declarations();
        if (nexus_itemdef_count() != 0 || nexus_itemdef_get(0) != NULL)
            return 1;
        free(item_bytes);
    }
    free(bytes);
    puts("test_nexus_v1_champion_plrd: PASS");
    return 0;
}
