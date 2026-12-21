#include "nexus_v1_bkr_continue_projection.h"
#include "nexus_v1_launcher.h"
#include "nexus_v1_game.h"
#include "nexus_v1_flat_grid_geometry.h"
#include "nexus_v1_movement.h"
#include "firestaff_x68k_media_receipt.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    const char *name, *sha;
    unsigned count, leader;
    int stamina;
} Corpus;

static const Corpus corpus[] = {
    {"nexus-two-champion-retail-written-20260926.bkr",
     "3d60856119df55ffa4937d13b5dc7487157c7c6b131a999a2e61683316679634", 2, 0, 66},
    {"nexus-three-champion-retail-written-20260926.bkr",
     "d9c86de3b0c668f9961a16529b1d5fd72f3e095823f8f0021cf8db8bfba48e9b", 3, 0, 66},
    {"nexus-four-champion-retail-written-20260926.bkr",
     "87d041baecca76a629b18b34e13b47adca1d5995a69bcac769aaca54c8f34035", 4, 0, 66},
    {"nexus-four-champion-leader-3-retail-written-20260926.bkr",
     "319ed84080a90eaeafb1bfa85ca4405a0153f4c85fda76ee7c557b34ac276867", 4, 3, 67}
};

static unsigned be16(const unsigned char *p)
{
    return ((unsigned)p[0] << 8) | p[1];
}

static int check_party_pose(const Nexus_V1_SaturnBkrEntry *entry, const uint8_t *bytes,
    const Nexus_V1_SaturnBkrNexusPayloadReceipt *receipt, const Nexus_V1_Level *level)
{
    Nexus_V1_ChampionPool pool = {0}, original, expected;
    Nexus_V1_BkrContinuePose pose = {-1,-1,-1,-1,-1}, sentinel = pose;
    uint8_t damaged[20480];
    pool.champion_count = pool.party_count = (int)receipt->champion_count;
    for (unsigned i = 0; i < receipt->champion_count; ++i) {
        pool.party[i] = (int)(receipt->champion_count - 1U - i);
        memset(pool.champions[pool.party[i]].inventory, 0xff,
               sizeof(pool.champions[pool.party[i]].inventory));
    }
    original = expected = pool;
    {
        Nexus_V1_ChampionPool projected = pool, wanted;
        Nexus_V1_Champion *ch;
        unsigned checksum = 0;
        if (!nexus_v1_bkr_continue_apply_statistics(entry, bytes, entry->payload_bytes,
                &projected)) return 0;
        wanted = projected;
        ch = &wanted.champions[wanted.party[0]];
        memcpy(damaged, bytes, sizeof(damaged));
        /* Distinguish current values from maximum and minimum in the
         * authenticated record layout. Repair the checksum for this probe. */
        for (unsigned j = 0; j < 7; ++j) {
            damaged[receipt->champion_records_offset + 0x0dU + j * 3U] = (uint8_t)(70U + j);
            damaged[receipt->champion_records_offset + 0x0cU + j * 3U] = (uint8_t)(90U + j);
        }
        for (unsigned j = 4; j < be16(damaged + 0x0a); ++j) checksum += damaged[j];
        damaged[2] = (uint8_t)(checksum >> 8);
        damaged[3] = (uint8_t)checksum;
        ch->luck = 70; ch->strength = 71; ch->dexterity = 72;
        ch->wisdom = 73; ch->vitality = 74; ch->anti_magic = 75; ch->anti_fire = 76;
        if (!nexus_v1_bkr_continue_apply_statistics(entry, damaged, sizeof(damaged), &projected) ||
            memcmp(&projected, &wanted, sizeof(wanted))) return 0;
        projected = pool;
        projected.party[1] = projected.party[0];
        wanted = projected;
        if (nexus_v1_bkr_continue_apply_statistics(entry, damaged, sizeof(damaged), &projected) ||
            memcmp(&projected, &wanted, sizeof(wanted))) return 0;
        memcpy(damaged, bytes, sizeof(damaged));
        damaged[receipt->champion_records_offset +
            (receipt->champion_count - 1U) * receipt->champion_record_stride + 0x22U] = 1;
        checksum = 0;
        for (unsigned j = 4; j < be16(damaged + 0x0a); ++j) checksum += damaged[j];
        damaged[2] = (uint8_t)(checksum >> 8);
        damaged[3] = (uint8_t)checksum;
        projected = pool;
        wanted = projected;
        if (nexus_v1_bkr_continue_apply_items(entry, damaged, sizeof(damaged), &projected) ||
            memcmp(&projected, &wanted, sizeof(wanted))) return 0;
        /* A loaded zero-health member must stop being live in the host. */
        memcpy(damaged, bytes, sizeof(damaged));
        damaged[receipt->champion_records_offset + 0x38U] = 0;
        damaged[receipt->champion_records_offset + 0x39U] = 0;
        checksum = 0;
        for (unsigned j = 4; j < be16(damaged + 0x0a); ++j) checksum += damaged[j];
        damaged[2] = (uint8_t)(checksum >> 8);
        damaged[3] = (uint8_t)checksum;
        projected = pool;
        projected.champions[projected.party[0]].alive = 1;
        {
            Nexus_V1_BkrContinuePose loaded_pose;
            if (!nexus_v1_bkr_continue_apply_party_pose(entry, damaged, sizeof(damaged),
                    level, 1, &projected, &loaded_pose) ||
                projected.champions[projected.party[0]].health != 0 ||
                projected.champions[projected.party[0]].alive != 0 ||
                !projected.champions[projected.party[1]].alive) return 0;
        }
    }
    if (nexus_v1_bkr_continue_apply_party_pose(entry, bytes, entry->payload_bytes,
            level, 2, &pool, &pose) || memcmp(&pool, &original, sizeof(pool)) ||
        memcmp(&pose, &sentinel, sizeof(pose))) return 0;
    memcpy(damaged, bytes, sizeof(damaged));
    damaged[2] ^= 1U;
    if (nexus_v1_bkr_continue_apply_party_pose(entry, damaged, sizeof(damaged),
            level, 1, &pool, &pose) || memcmp(&pool, &original, sizeof(pool)) ||
        memcmp(&pose, &sentinel, sizeof(pose))) return 0;
    pool.party[1] = pool.party[0];
    original = pool;
    if (nexus_v1_bkr_continue_apply_party_pose(entry, bytes, entry->payload_bytes,
            level, 1, &pool, &pose) || memcmp(&pool, &original, sizeof(pool)) ||
        memcmp(&pose, &sentinel, sizeof(pose))) return 0;
    pool = expected;
    expected.leader_index = (int)receipt->party_leader_index;
    for (unsigned i = 0; i < receipt->champion_count; ++i) {
        Nexus_V1_Champion *ch = &expected.champions[expected.party[i]];
        const uint8_t *r = bytes + receipt->champion_records_offset + i * receipt->champion_record_stride;
        ch->luck = r[0x0d];
        ch->strength = r[0x10];
        ch->dexterity = r[0x13];
        ch->wisdom = r[0x16];
        ch->vitality = r[0x19];
        ch->anti_magic = r[0x1c];
        ch->anti_fire = r[0x1f];
        static const int slots[7] = { NEXUS_SLOT_WEAPON, NEXUS_SLOT_OFFHAND,
            NEXUS_SLOT_TORSO, NEXUS_SLOT_FEET, NEXUS_SLOT_HANDS,
            NEXUS_SLOT_SHIELD, NEXUS_SLOT_LEGS };
        for (unsigned j = 0; j < NEXUS_SLOT_COUNT; ++j) ch->slots[j] = -1;
        for (unsigned j = 0; j < 7U; ++j)
            ch->slots[slots[j]] = r[0x21U + j * 2U] == 0xffU ?
                -1 : r[0x21U + j * 2U];
        nexus_champion_recalc_load(ch);
        ch->portrait_index = r[6];
        ch->health = receipt->champion_health_current[i];
        ch->alive = ch->health != 0;
        ch->max_health = receipt->champion_max_health[i];
        ch->stamina = receipt->champion_stamina_current[i];
        ch->max_stamina = receipt->champion_stamina_max[i];
        ch->mana = receipt->champion_mana_current[i];
        ch->max_mana = receipt->champion_max_mana[i];
    }
    return nexus_v1_bkr_continue_apply_party_pose(entry, bytes, entry->payload_bytes,
            level, 1, &pool, &pose) && !memcmp(&pool, &expected, sizeof(pool)) &&
        (!nexus_itemdef_count() || pool.champions[pool.party[0]].load == 15) &&
        pose.level == 1 && pose.x == be16(bytes + 0x14) && pose.y == be16(bytes + 0x16) &&
        pose.direction == (be16(bytes + 0x12) == 0x8000 ? NEXUS_DIR_NORTH : NEXUS_DIR_EAST);
}

static int check_moved_cards(const Nexus_V1_Level *level)
{
    static const struct {
        const char *env, *image_sha, *payload_sha;
        unsigned leader, x;
    } cases[] = {
        {"FIRESTAFF_NEXUS_EXTRA_BKR",
         "fb86b8b24579d395685d90c0f936b66327e332a383a538f3ce0ebf194354eadd",
         "251bab8f934b862f45b6c107d15dc2b5dcde18b99a0dcbe4a0198a18389036b7", 1, 20},
        {"FIRESTAFF_NEXUS_MOVED_BKR",
         "6ec96e4b6e7f3f8cca3bfb92be07d6c595f31076af908282f7aa13f0841fde3a",
         "362573934cb7468811323a4311fdf649184b71c7c5d0a49963f6a878c1df6ca4", 0, 21},
        {"FIRESTAFF_NEXUS_RELOADED_BKR",
         "72c56e0f6ceb9de714c62f5e74a2b0a9dfcdd0062dd6fa6d426fce136c8eceaf",
         "2547ab822f37308381024fad425fa8e447825cd19fa5e3a3409c597de7d65dd7", 0, 21}
    };
    static uint8_t image[32768], storage[32768];
    for (unsigned i = 0; i < sizeof(cases) / sizeof(cases[0]); ++i) {
        const char *path = getenv(cases[i].env);
        Nexus_V1_SaturnBkrEntry entries[NEXUS_V1_SATURN_BKR_MAX_ENTRIES];
        Nexus_V1_SaturnBkrReceipt card;
        Nexus_V1_SaturnBkrNexusPayloadReceipt receipt;
        const uint8_t *bytes;
        char digest[65];
        FILE *f;
        size_t n;
        int extra;
        if (!path || !*path) continue;
        if (!(f = fopen(path, "rb"))) return 0;
        n = fread(image, 1, sizeof(image), f);
        extra = fgetc(f);
        fclose(f);
        if (n != sizeof(image) || extra != EOF ||
            firestaff_x68k_media_receipt_sha256_hex(image, sizeof(image), digest, sizeof(digest)) ||
            strcmp(digest, cases[i].image_sha) ||
            !nexus_v1_saturn_bkr_parse(image, sizeof(image), entries,
                NEXUS_V1_SATURN_BKR_MAX_ENTRIES, storage, sizeof(storage), &card) ||
            card.entry_count != 1 || entries[0].payload_offset > sizeof(storage) ||
            entries[0].payload_bytes > sizeof(storage) - entries[0].payload_offset) return 0;
        bytes = storage + entries[0].payload_offset;
        if (firestaff_x68k_media_receipt_sha256_hex(bytes, entries[0].payload_bytes,
                digest, sizeof(digest)) || strcmp(digest, cases[i].payload_sha) ||
            !nexus_v1_saturn_bkr_nexus_payload_probe(&entries[0], bytes,
                entries[0].payload_bytes, &receipt) ||
            receipt.champion_count != 2 || receipt.party_leader_index != cases[i].leader ||
            receipt.loader_tuple.x != cases[i].x || receipt.level_sections[0].bytes != 0x148 ||
            firestaff_x68k_media_receipt_sha256_hex(bytes + receipt.level_sections[0].offset,
                0x148, digest, sizeof(digest)) ||
            strcmp(digest, "026a8b626edd7004cd4f83462a912e3ae587406eac9aea30aca3e11cdddf620d") ||
            !check_party_pose(&entries[0], bytes, &receipt, level)) return 0;
    }
    return 1;
}

static int check_level_tables(const uint8_t *initial, size_t initial_size, size_t initial_count,
    const uint8_t *section, size_t size, size_t count,
    const uint8_t *states, size_t state_size, size_t state_count,
    const uint8_t *level_states, size_t level_size, size_t level_count)
{
    const char *path = getenv("FIRESTAFF_NEXUS_BKR_OBJECT_WRAM");
    static uint8_t wram[0x100000], table[512U * NEXUS_V1_BKR_ENTITY_SLOT_BYTES];
    static uint8_t expected[sizeof(table)];
    char digest[65];
    FILE *f;
    if (!path || !*path) return 1;
    if (!(f = fopen(path, "rb"))) return 0;
    size_t n = fread(wram, 1, sizeof(wram), f);
    int extra = fgetc(f);
    fclose(f);
    if (n != sizeof(wram) || extra != EOF ||
        firestaff_x68k_media_receipt_sha256_hex(wram, sizeof(wram), digest, sizeof(digest)) ||
        strcmp(digest, "89ce9442beda56324e70c380902c737f0b7f9447ec4ab03dda6663cfb19ab25a") ||
        count != 1 || size < 2) return 0;
    if (initial_count != 8 || initial_size < initial_count * 4U) return 0;
    for (size_t i = 0; i < initial_count; ++i) {
        uint8_t scratch[16], before[16];
        const uint8_t *r = initial + i * 4U;
        memcpy(scratch, wram + 0x675d4U, sizeof(scratch));
        memcpy(before, scratch, sizeof(before));
        if (nexus_v1_bkr_continue_project_level_scratch(r, 3, i, scratch, sizeof(scratch)) ||
            memcmp(scratch, before, sizeof(scratch)) ||
            !nexus_v1_bkr_continue_project_level_scratch(r, 4, i, scratch, sizeof(scratch)) ||
            scratch[0] != 0x10 || scratch[1] != (r[1] & 7U) ||
            memcmp(scratch + 2, before + 2, 4) || scratch[6] != r[2] ||
            scratch[7] != (uint8_t)(i << 4) || scratch[8] != ((r[1] & 8U) != 0) ||
            scratch[14] != 0 || scratch[15] != r[3]) return 0;
        for (unsigned j = 9; j < 14; ++j) if (scratch[j]) return 0;
    }
    /* The captured context points to the 512-entry table at 0x06064dd4.
     * The first blank after this gameplay capture is slot 32. */
    memcpy(table, wram + 0x64dd4U, sizeof(table));
    memcpy(expected, table, sizeof(table));
    for (unsigned i = 0; i < 32; ++i)
        if (table[i * NEXUS_V1_BKR_ENTITY_SLOT_BYTES] == 0x20U) return 0;
    if (table[32U * NEXUS_V1_BKR_ENTITY_SLOT_BYTES] != 0x20U) return 0;
    if (nexus_v1_bkr_continue_project_entity_pairs(section, 1, count, table, sizeof(table)) ||
        nexus_v1_bkr_continue_project_entity_pairs(section, size, count, table,
            32U * NEXUS_V1_BKR_ENTITY_SLOT_BYTES) ||
        memcmp(table, expected, sizeof(table))) return 0;
    expected[32U * NEXUS_V1_BKR_ENTITY_SLOT_BYTES + 4U] = section[0];
    expected[32U * NEXUS_V1_BKR_ENTITY_SLOT_BYTES + 6U] = 0;
    expected[32U * NEXUS_V1_BKR_ENTITY_SLOT_BYTES + 7U] = section[1];
    if (!nexus_v1_bkr_continue_project_entity_pairs(section, size, count, table, sizeof(table)) ||
        memcmp(table, expected, sizeof(table))) return 0;
    memcpy(table, wram + 0x64dd4U, sizeof(table));
    memcpy(expected, table, sizeof(table));
    if (state_count != 46 ||
        nexus_v1_bkr_continue_project_entity_states(states, state_count - 1U,
            state_count, table, sizeof(table)) ||
        nexus_v1_bkr_continue_project_entity_states(states, state_size,
            state_count, table, 20U * NEXUS_V1_BKR_ENTITY_SLOT_BYTES) ||
        memcmp(table, expected, sizeof(table))) return 0;
    /* All 46 saved states already agree with the captured live slots. */
    if (!nexus_v1_bkr_continue_project_entity_states(states, state_size,
            state_count, table, sizeof(table)) || memcmp(table, expected, sizeof(table))) return 0;
    {
        uint8_t entries[9U * NEXUS_V1_BKR_LEVEL_ENTRY_BYTES], before[sizeof(entries)];
        if (level_count != 8) return 0;
        /* Context +0x30 points to 0x060d1b44 in the captured WorkRAM. */
        memcpy(entries, wram + 0xd1b44U, sizeof(entries));
        memcpy(before, entries, sizeof(entries));
        if (nexus_v1_bkr_continue_project_level_states(level_states, level_count - 1U,
                level_count, entries, sizeof(entries)) ||
            nexus_v1_bkr_continue_project_level_states(level_states, level_size,
                level_count, entries, sizeof(entries) - NEXUS_V1_BKR_LEVEL_ENTRY_BYTES) ||
            memcmp(entries, before, sizeof(entries))) return 0;
        return nexus_v1_bkr_continue_project_level_states(level_states, level_size,
            level_count, entries, sizeof(entries)) && !memcmp(entries, before, sizeof(entries));
    }
}

static int check_level_projection(const Nexus_V1_BkrContinueWorld *world)
{
    const uint8_t *section;
    size_t size;
    if (!nexus_v1_bkr_continue_world_level(world, 0, &section, &size)) return 0;
    const char *path = getenv("FIRESTAFF_NEXUS_BKR_TABLE_SEED_WRAM");
    static uint8_t ram[0x100000], entities[512U * NEXUS_V1_BKR_ENTITY_SLOT_BYTES];
    static uint8_t expected_entities[sizeof(entities)];
    uint8_t levels[9U * 16U], slots[20U * 16U];
    uint8_t expected_levels[sizeof(levels)], expected_slots[sizeof(slots)];
    Nexus_V1_BkrLevelProjection result, before;
    Nexus_V1_BkrLevelLayout layout;
    char digest[65];
    FILE *f;
    size_t n;
    int extra;
    if (!path || !*path) return 1;
    f = fopen(path, "rb");
    if (!f) return 0;
    n = fread(ram, 1, sizeof(ram), f);
    extra = fgetc(f);
    fclose(f);
    if (n != sizeof(ram) || extra != EOF ||
        firestaff_x68k_media_receipt_sha256_hex(ram, sizeof(ram), digest, sizeof(digest)) ||
        strcmp(digest, "fc76c0a7fdfb6ea1f31b768c5e80a9378f06fc345ec98ed772fb6530cd22cdea") ||
        !nexus_v1_bkr_continue_level_layout(section, size, &layout)) return 0;
    memcpy(entities, ram + 0x64dd4U, sizeof(entities));
    memcpy(levels, ram + 0xd1b44U, sizeof(levels));
    memcpy(slots, ram + 0x747a8U, sizeof(slots));
    memcpy(expected_entities, entities, sizeof(entities));
    memcpy(expected_levels, levels, sizeof(levels));
    memcpy(expected_slots, slots, sizeof(slots));
    memset(&result, 0x5a, sizeof(result));
    before = result;
    if (nexus_v1_bkr_continue_world_project_level(world, 1,
            entities, sizeof(entities), levels, sizeof(levels),
            slots, sizeof(slots), &result) ||
        nexus_v1_bkr_continue_project_level_tables(section, size,
            entities, sizeof(entities), levels, sizeof(levels) - 16U,
            slots, sizeof(slots), &result) ||
        nexus_v1_bkr_continue_project_level_tables(section, size,
            entities, sizeof(entities), levels, sizeof(levels),
            levels, sizeof(slots), &result) ||
        memcmp(&result, &before, sizeof(result)) ||
        memcmp(entities, expected_entities, sizeof(entities)) ||
        memcmp(levels, expected_levels, sizeof(levels)) ||
        memcmp(slots, expected_slots, sizeof(slots))) return 0;
    {
        const Nexus_V1_BkrLevelPart *p = layout.parts;
        if (!nexus_v1_bkr_continue_project_entity_pairs(section + p[1].offset,
                p[1].span, p[1].count, expected_entities, sizeof(expected_entities)) ||
            !nexus_v1_bkr_continue_project_entity_states(section + p[2].offset,
                p[2].span, p[2].count, expected_entities, sizeof(expected_entities)) ||
            !nexus_v1_bkr_continue_project_level_states(section + p[3].offset,
                p[3].span, p[3].count, expected_levels, sizeof(expected_levels)) ||
            !nexus_v1_bkr_continue_project_slot_bytes(section + p[7].offset,
                p[7].span, p[7].count, expected_slots, sizeof(expected_slots)) ||
            !nexus_v1_bkr_continue_world_project_level(world, 0,
                entities, sizeof(entities), levels, sizeof(levels), slots, sizeof(slots), &result) ||
            memcmp(entities, expected_entities, sizeof(entities)) ||
            memcmp(levels, expected_levels, sizeof(levels)) ||
            memcmp(slots, expected_slots, sizeof(slots)) ||
            !(result.pending_parts & 1U) || !(result.pending_parts & (1U << 8)) ||
            result.layout.section_bytes != size) return 0;
        for (size_t i = 0; i < p[3].count; ++i)
            if (levels[i * 16U + 2U] != ram[0xd1b44U + i * 16U + 2U]) return 0;
        for (size_t i = 0; i < p[7].count; ++i)
            if (slots[i * 16U + 2U] != ram[0x747a8U + i * 16U + 2U]) return 0;
    }
    return 1;
}

static int check_object_headers(const uint8_t *part, size_t span,
    const Nexus_V1_BkrLevelObjects *objects, int compare_capture)
{
    const char *path = getenv("FIRESTAFF_NEXUS_BKR_OBJECT_WRAM");
    static uint8_t wram[0x100000];
    char digest[65];
    int captured = compare_capture && path && *path;
    if (captured) {
        FILE *f = fopen(path, "rb");
        if (!f) return 0;
        size_t n = fread(wram, 1, sizeof(wram), f);
        int extra = fgetc(f);
        fclose(f);
        if (n != sizeof(wram) || extra != EOF ||
            firestaff_x68k_media_receipt_sha256_hex(wram, sizeof(wram), digest, sizeof(digest)) ||
            strcmp(digest, "89ce9442beda56324e70c380902c737f0b7f9447ec4ab03dda6663cfb19ab25a")) return 0;
    }
    for (unsigned i = 0; i < objects->object_count; ++i) {
        const uint8_t *record = part + objects->objects_offset + i * 0x28U;
        uint8_t row[0x74], before[sizeof(row)];
        if ((size_t)(record - part) > span || 0x28U > span - (size_t)(record - part)) return 0;
        memset(row, 0x5a, sizeof(row));
        if (captured) memcpy(row, wram + 0x80ce0U + i * sizeof(row), sizeof(row));
        memcpy(before, row, sizeof(row));
        if (nexus_v1_bkr_continue_project_object_header(record, 0x27, row, sizeof(row)) ||
            memcmp(row, before, sizeof(row)) ||
            !nexus_v1_bkr_continue_project_object_header(record, 0x28, row, sizeof(row))) return 0;
        memcpy(before, row, sizeof(before));
        if (nexus_v1_bkr_continue_project_object_pairs(record, 0x27, row, sizeof(row)) ||
            nexus_v1_bkr_continue_project_object_pairs(record, 0x28, row, 0x6b) ||
            memcmp(row, before, sizeof(row))) return 0;
        for (unsigned j = 0; j < 4; ++j) {
            if (record[8 + 2 * j] != 0xffU) {
                before[0x5c + 4 * j] = 0;
                before[0x5d + 4 * j] = record[8 + 2 * j];
                before[0x5e + 4 * j] = 0;
                before[0x5f + 4 * j] = record[9 + 2 * j];
            }
        }
        if (!nexus_v1_bkr_continue_project_object_pairs(record, 0x28, row, sizeof(row)) ||
            memcmp(row, before, sizeof(row))) return 0;
        memcpy(before, row, sizeof(row));
        if (nexus_v1_bkr_continue_project_object_flag(record, 0x27, row, sizeof(row)) != -1 ||
            nexus_v1_bkr_continue_project_object_flag(record, 0x28, row, 0x0d) != -1 ||
            nexus_v1_bkr_continue_project_object_flag(record, 0x28, row, sizeof(row)) != 0 ||
            memcmp(row, before, sizeof(row))) return 0;
        if (captured && memcmp(row, before, sizeof(row))) return 0;
        {
            uint8_t combined[sizeof(row)], word[2] = {0x5a, 0x5a};
            uint8_t flags[4] = {0x12, 0x34, 0x56, 0x78};
            int event = -1;
            memset(combined, 0x5a, sizeof(combined));
            if (captured) memcpy(combined, wram + 0x80ce0U + i * sizeof(row), sizeof(row));
            memcpy(before, combined, sizeof(before));
            if (nexus_v1_bkr_continue_project_object_record(record, 0x27, combined, sizeof(combined),
                    word, sizeof(word), flags, sizeof(flags), &event) ||
                memcmp(combined, before, sizeof(before)) || word[0] != 0x5a ||
                flags[2] != 0x56 || event != -1) return 0;
            if (!nexus_v1_bkr_continue_project_object_record(record, 0x28, combined, sizeof(combined),
                    word, sizeof(word), flags, sizeof(flags), &event) || event != 0 ||
                memcmp(combined, row, sizeof(row)) || memcmp(word, record + 0x10, 2) ||
                flags[2] != 0x56) return 0;
        }
        if (row[6] != record[2] || row[8] != record[5] || memcmp(row + 0xe, record + 6, 2)) return 0;
    }
    return 1;
}

static int check_global_section(const uint8_t *section, size_t size, int compare_capture)
{
    const char *path = getenv("FIRESTAFF_NEXUS_BKR_OBJECT_WRAM");
    static uint8_t wram[0x100000];
    Nexus_V1_BkrGlobalState state, before;
    char digest[65];
    memset(&state, 0x5a, sizeof(state));
    before = state;
    if (nexus_v1_bkr_continue_project_global(section, size - 1U, &state) ||
        memcmp(&state, &before, sizeof(state)) ||
        !nexus_v1_bkr_continue_project_global(section, size, &state) ||
        memcmp(state.bytes, section + 4, sizeof(state.bytes))) return 0;
    if (compare_capture && path && *path) {
        FILE *f = fopen(path, "rb");
        if (!f) return 0;
        size_t n = fread(wram, 1, sizeof(wram), f);
        int extra = fgetc(f);
        fclose(f);
        if (n != sizeof(wram) || extra != EOF ||
            firestaff_x68k_media_receipt_sha256_hex(wram, sizeof(wram), digest, sizeof(digest)) ||
            strcmp(digest, "89ce9442beda56324e70c380902c737f0b7f9447ec4ab03dda6663cfb19ab25a") ||
            memcmp(state.bytes, wram + 0x82cfc, sizeof(state.bytes))) return 0;
        for (unsigned i = 0; i < 2; ++i) {
            uint32_t value = (uint32_t)state.values[i];
            for (unsigned j = 0; j < 4; ++j)
                if (wram[0x49b48U + i * 4U + j] != (uint8_t)(value >> (24U - j * 8U)))
                    return 0;
        }
    }
    return 1;
}

static int check_slot_bytes(const uint8_t *section, size_t size, size_t count, int compare_capture)
{
    const char *path = getenv("FIRESTAFF_NEXUS_BKR_OBJECT_WRAM");
    static uint8_t wram[0x100000];
    uint8_t table[20U * 16U], before[sizeof(table)];
    char digest[65];
    if (count != 20U || size != count) return 0;
    memset(table, 0x5a, sizeof(table));
    memcpy(before, table, sizeof(table));
    if (nexus_v1_bkr_continue_project_slot_bytes(section, size - 1U, count, table, sizeof(table)) ||
        nexus_v1_bkr_continue_project_slot_bytes(section, size, count, table, sizeof(table) - 1U) ||
        memcmp(table, before, sizeof(table)) ||
        !nexus_v1_bkr_continue_project_slot_bytes(section, size, count, table, sizeof(table))) return 0;
    for (size_t i = 0; i < sizeof(table); ++i)
        if (table[i] != (i % 16U == 2U ? section[i / 16U] : before[i])) return 0;
    if (compare_capture && path && *path) {
        FILE *f = fopen(path, "rb");
        if (!f) return 0;
        size_t n = fread(wram, 1, sizeof(wram), f);
        int extra = fgetc(f);
        fclose(f);
        if (n != sizeof(wram) || extra != EOF ||
            firestaff_x68k_media_receipt_sha256_hex(wram, sizeof(wram), digest, sizeof(digest)) ||
            strcmp(digest, "89ce9442beda56324e70c380902c737f0b7f9447ec4ab03dda6663cfb19ab25a")) return 0;
        for (size_t i = 0; i < count; ++i)
            if (table[i * 16U + 2U] != wram[0x747a8U + i * 16U + 2U]) return 0;
    }
    return 1;
}

static int check_packed_context(const Nexus_V1_SaturnBkrEntry *entry,
    const uint8_t *payload)
{
    const char *path = getenv("FIRESTAFF_NEXUS_DM_BIN");
    static uint8_t dm[555144], changed[20480];
    uint8_t context[NEXUS_V1_BKR_CONTINUE_CONTEXT_BYTES];
    uint8_t before[sizeof(context)];
    FILE *f;
    if (!path || !*path) return 1;
    if (!(f = fopen(path, "rb"))) return 0;
    size_t n = fread(dm, 1, sizeof(dm), f);
    int extra = fgetc(f);
    fclose(f);
    if (n != sizeof(dm) || extra != EOF) return 0;
    memset(context, 0x5a, sizeof(context));
    memcpy(before, context, sizeof(context));
    /* All authenticated cards have an empty packed table. */
    if (be16(payload + 0x118) != 0 ||
        !nexus_v1_bkr_continue_project_packed_context(entry, payload,
            entry->payload_bytes, dm, sizeof(dm), context, sizeof(context)) ||
        memcmp(context, before, sizeof(context))) return 0;
    dm[0] ^= 1U;
    if (nexus_v1_bkr_continue_project_packed_context(entry, payload,
            entry->payload_bytes, dm, sizeof(dm), context, sizeof(context)) ||
        memcmp(context, before, sizeof(context))) return 0;
    dm[0] ^= 1U;
    /* Damage the authentic stream and repair its checksum to exercise
     * truncation rejection after the retail checksum gate. */
    memcpy(changed, payload, sizeof(changed));
    changed[0x118] = 0xffU;
    changed[0x119] = 0xffU;
    uint32_t sum = 0;
    for (unsigned i = 4; i < be16(changed + 0x0a); ++i) sum += changed[i];
    changed[2] = (uint8_t)(sum >> 8);
    changed[3] = (uint8_t)sum;
    if (nexus_v1_bkr_continue_project_packed_context(entry, changed,
            sizeof(changed), dm, sizeof(dm), context, sizeof(context)) ||
        memcmp(context, before, sizeof(context))) return 0;
    return 1;
}

static int check_card(const char *root, const Corpus *c)
{
    static unsigned char image[32768], storage[32768];
    Nexus_V1_SaturnBkrEntry entries[NEXUS_V1_SATURN_BKR_MAX_ENTRIES];
    Nexus_V1_SaturnBkrReceipt card;
    Nexus_V1_SaturnBkrNexusPayloadReceipt payload, invalid;
    Nexus_V1_ChampionPool pool, expected, before;
    Nexus_V1_BkrContinuePose pose, unchanged;
    const unsigned char *bytes;
    char path[2048], digest[65];
    FILE *f;
    unsigned i;
    int n = snprintf(path, sizeof(path), "%s/%s", root, c->name);
    if (n < 0 || (size_t)n >= sizeof(path) || !(f = fopen(path, "rb"))) return 0;
    n = (int)fread(image, 1, sizeof(image), f);
    if (fgetc(f) != EOF) { fclose(f); return 0; }
    fclose(f);
    if (n != (int)sizeof(image) ||
        firestaff_x68k_media_receipt_sha256_hex(image, sizeof(image), digest, sizeof(digest)) ||
        strcmp(digest, c->sha) ||
        !nexus_v1_saturn_bkr_parse(image, sizeof(image), entries,
            NEXUS_V1_SATURN_BKR_MAX_ENTRIES, storage, sizeof(storage), &card) ||
        card.entry_count != 1 || entries[0].payload_offset > sizeof(storage) ||
        entries[0].payload_bytes > sizeof(storage) - entries[0].payload_offset)
        return 0;
    bytes = storage + entries[0].payload_offset;
    if (!nexus_v1_saturn_bkr_nexus_payload_probe(&entries[0], bytes,
            entries[0].payload_bytes, &payload) ||
        payload.champion_count != c->count || payload.party_leader_index != c->leader)
        return 0;
    {
        uint8_t record[NEXUS_V1_BKR_CHAMPION_RECORD_BYTES];
        uint8_t previous[sizeof(record)];
        const uint8_t *saved = bytes + payload.champion_records_offset;
        memset(record, 0x5a, sizeof(record));
        memcpy(previous, record, sizeof(record));
        if (nexus_v1_bkr_continue_project_champion_words(saved, 0x55, record, sizeof(record)) ||
            memcmp(record, previous, sizeof(record)) ||
            nexus_v1_bkr_continue_project_champion_words(saved, 0xe0, record, sizeof(record) - 1) ||
            memcmp(record, previous, sizeof(record)) ||
            !nexus_v1_bkr_continue_project_champion_words(saved, 0xe0, record, sizeof(record)))
            return 0;
        for (unsigned j = 0; j < 6; ++j) {
            uint16_t word = be16(saved + 0x38U + j * 2U);
            if (record[j * 4U] != ((word & 0x8000U) ? 0xffU : 0U) ||
                record[j * 4U + 1U] != record[j * 4U] ||
                be16(record + j * 4U + 2U) != word) return 0;
        }
        if (memcmp(record + 0x18, saved + 0x44, 4) ||
            memcmp(record + 0x28, saved + 0x4c, 4) ||
            memcmp(record + 0x44, saved + 0x50, 2) ||
            memcmp(record + 0x48, saved + 0x52, 4) ||
            memcmp(record + 0x1c, previous + 0x1c, 4) ||
            memcmp(record + 0x2c, previous + 0x2c, 0x18)) return 0;
    }
    {
        Nexus_V1_BkrContinueWorld world, previous;
        uint8_t damaged[NEXUS_V1_SATURN_BKR_NEXUS_PAYLOAD_BYTES];
        uint32_t checksum = 0;
        unsigned offset = payload.level_sections[0].offset;
        if (!nexus_v1_bkr_continue_describe_world(&entries[0], bytes,
                entries[0].payload_bytes, &world) ||
            world.level_mask != 1U || world.timeline_count != 0U ||
            world.levels[0].section_bytes != payload.level_sections[0].bytes ||
            world.objects[0].object_count != 4U) return 0;
        if (c == &corpus[0] && !check_level_projection(&world)) return 0;
        {
            const uint8_t *section = NULL, *sentinel;
            size_t section_size = 0;
            if (memcmp(world.source, bytes, sizeof(world.source)) ||
                !nexus_v1_bkr_continue_world_level(&world, 0, &section, &section_size) ||
                section != world.source + offset || section_size != payload.level_sections[0].bytes ||
                memcmp(section, bytes + offset, section_size)) return 0;
            sentinel = section;
            if (nexus_v1_bkr_continue_world_level(&world, 1, &section, &section_size) ||
                nexus_v1_bkr_continue_world_level(&world, 8, &section, &section_size) ||
                section != sentinel || section_size != payload.level_sections[0].bytes) return 0;
        }
        previous = world;
        memcpy(damaged, bytes, sizeof(damaged));
        damaged[offset] ^= 0x80U;
        for (unsigned j = 4; j < be16(damaged + 0x0a); ++j) checksum += damaged[j];
        damaged[2] = (uint8_t)(checksum >> 8);
        damaged[3] = (uint8_t)checksum;
        if (!nexus_v1_saturn_bkr_nexus_payload_probe(&entries[0], damaged,
                sizeof(damaged), &invalid) ||
            nexus_v1_bkr_continue_describe_world(&entries[0], damaged,
                sizeof(damaged), &world) || memcmp(&world, &previous, sizeof(world)))
            return 0;
    }
    {
        const char *level_dir = getenv("FIRESTAFF_NEXUS_BKR_LEVEL_DIR");
        if (level_dir && *level_dir) {
            Nexus_V1_Engine *engine = calloc(1, sizeof(*engine));
            Nexus_V1_BkrContinuePose selected, before_pose;
            int ok = 0;
            if (!engine || strlen(level_dir) >= sizeof(engine->data_dir)) {
                free(engine);
                return 0;
            }
            engine->source = NEXUS_SRC_EXTRACTED;
            strcpy(engine->data_dir, level_dir);
            {
                Nexus_V1_PlatformBootstrap *boot =
                    nexus_v1_launcher_platform_bootstrap(engine, 0x0020c000U);
                if (!boot || nexus_v1_platform_bootstrap_advance(boot) != 2 ||
                    engine->level_loaded) {
                    nexus_v1_platform_bootstrap_destroy(boot);
                    goto preflight_done;
                }
                nexus_v1_platform_bootstrap_destroy(boot);
            }
            if (!nexus_v1_launcher_bkr_preflight(engine, &payload, &selected) ||
                selected.level != payload.loader_tuple.level ||
                selected.x != payload.loader_tuple.x || selected.y != payload.loader_tuple.y ||
                engine->level_loaded) goto preflight_done;
            {
                Nexus_V1_LauncherBkrPrepared *prepared = calloc(1, sizeof(*prepared));
                Nexus_V1_LauncherBkrPrepared *before = calloc(1, sizeof(*before));
                if (!prepared || !before) { free(prepared); free(before); goto preflight_done; }
                memset(prepared, 0x5a, sizeof(*prepared));
                *before = *prepared;
                if (nexus_v1_launcher_bkr_prepare(engine, &entries[0], bytes, 1, prepared) ||
                    memcmp(prepared, before, sizeof(*prepared)) ||
                    !nexus_v1_launcher_bkr_prepare(engine, &entries[0], bytes,
                        entries[0].payload_bytes, prepared) ||
                    prepared->party.record_count != payload.champion_count ||
                    prepared->party.pose.level != selected.level ||
                    prepared->world.level_mask != 1U || engine->level_loaded) {
                    free(prepared); free(before); goto preflight_done;
                }
                *before = *prepared;
                strcpy(engine->data_dir, "/nonexistent-nexus-level-directory");
                if (nexus_v1_launcher_bkr_prepare(engine, &entries[0], bytes,
                        entries[0].payload_bytes, prepared) ||
                    memcmp(prepared, before, sizeof(*prepared)) || engine->level_loaded) {
                    free(prepared); free(before); goto preflight_done;
                }
                strcpy(engine->data_dir, level_dir);
                free(prepared);
                free(before);
            }
            before_pose = selected;
            invalid = payload;
            invalid.loader_tuple.x = 0xffffU;
            if (nexus_v1_launcher_bkr_preflight(engine, &invalid, &selected) ||
                memcmp(&selected, &before_pose, sizeof(selected))) goto preflight_done;
            strcpy(engine->data_dir, "/nonexistent-nexus-level-directory");
            if (nexus_v1_launcher_bkr_preflight(engine, &payload, &selected) ||
                memcmp(&selected, &before_pose, sizeof(selected)) || engine->level_loaded)
                goto preflight_done;
            ok = 1;
preflight_done:
            free(engine);
            if (!ok) return 0;
        }
    }
    if (payload.global_section.offset > payload.declared_payload_span ||
        payload.global_section.bytes > payload.declared_payload_span - payload.global_section.offset ||
        !check_global_section(bytes + payload.global_section.offset, payload.global_section.bytes,
                              c == &corpus[0])) return 0;
    {
        const Nexus_V1_SaturnBkrSection *level = &payload.level_sections[0];
        static const uint16_t offsets[9] = {0x28,0x48,0x4c,0x7c,0x84,0x90,0x90,0x90,0xa4};
        static const uint16_t counts[9] = {8,1,46,8,3,0,0,20,164};
        Nexus_V1_BkrLevelLayout layout, before;
        uint8_t damaged[0x148];
        if (level->bytes != sizeof(damaged) ||
            level->offset > payload.declared_payload_span ||
            level->bytes > payload.declared_payload_span - level->offset ||
            !nexus_v1_bkr_continue_level_layout(bytes + level->offset, level->bytes, &layout) ||
            layout.header_word != 8U) return 0;
        for (unsigned j = 0; j < 9U; ++j)
            if (layout.parts[j].offset != offsets[j] || layout.parts[j].count != counts[j])
                return 0;
        if (c == &corpus[0] && !check_level_tables(
                bytes + level->offset + layout.parts[0].offset,
                layout.parts[0].span, layout.parts[0].count,
                bytes + level->offset + layout.parts[1].offset,
                layout.parts[1].span, layout.parts[1].count,
                bytes + level->offset + layout.parts[2].offset,
                layout.parts[2].span, layout.parts[2].count,
                bytes + level->offset + layout.parts[3].offset,
                layout.parts[3].span, layout.parts[3].count)) return 0;
        if (!check_slot_bytes(bytes + level->offset + layout.parts[7].offset,
                layout.parts[7].span, layout.parts[7].count, c == &corpus[0])) return 0;
        {
            const uint8_t *part = bytes + level->offset + layout.parts[8].offset;
            size_t span = layout.parts[8].span;
            Nexus_V1_BkrLevelObjects objects, before_objects;
            static const uint8_t first_bytes[4][4] = {
                {1,15,1,9}, {1,15,1,7}, {1,15,1,0x26}, {1,15,1,0x24}
            };
            memset(&objects, 0x5a, sizeof(objects));
            before_objects = objects;
            if (nexus_v1_bkr_continue_level_objects(part, span - 1U, &objects) ||
                memcmp(&objects, &before_objects, sizeof(objects)) ||
                !nexus_v1_bkr_continue_level_objects(part, span, &objects) ||
                objects.object_count != 4U || objects.auxiliary_count != 0U ||
                objects.auxiliary_offset != 4U || objects.objects_offset != 4U ||
                objects.consumed_bytes != span ||
                !check_object_headers(part, span, &objects, c == &corpus[0])) return 0;
            for (unsigned j = 0; j < 4U; ++j)
                if (memcmp(part + objects.objects_offset + j * 0x28U, first_bytes[j], 4))
                    return 0;
        }
        memcpy(damaged, bytes + level->offset, sizeof(damaged));
        before = layout;
        damaged[6] = 0xffU;
        damaged[7] = 0xffU;
        if (nexus_v1_bkr_continue_level_layout(damaged, sizeof(damaged), &layout) ||
            memcmp(&layout, &before, sizeof(layout))) return 0;
    }
    if (!check_packed_context(&entries[0], bytes)) return 0;
    {
        static uint8_t context[NEXUS_V1_BKR_CONTINUE_CONTEXT_BYTES];
        static uint8_t expected[NEXUS_V1_BKR_CONTINUE_CONTEXT_BYTES];
        const unsigned char *h = bytes + 0x60;
        const char *capture = getenv("FIRESTAFF_NEXUS_BKR_CONTEXT_WRAM");
        {
            uint8_t timeline[NEXUS_V1_BKR_CONTINUE_TIMELINE_BYTES];
            unsigned count = 999;
            memset(timeline, 0x5a, sizeof(timeline));
            if (nexus_v1_bkr_continue_project_timeline(&entries[0], bytes,
                    entries[0].payload_bytes, timeline, sizeof(timeline) - 1, &count) ||
                count != 999) return 0;
            for (size_t j = 0; j < sizeof(timeline); ++j) if (timeline[j] != 0x5a) return 0;
            if (!nexus_v1_bkr_continue_project_timeline(&entries[0], bytes,
                    entries[0].payload_bytes, timeline, sizeof(timeline), &count) ||
                count != 0) return 0;
            for (size_t j = 0; j < sizeof(timeline); ++j) if (timeline[j]) return 0;
        }
        memset(context, 0x5a, sizeof(context));
        memset(expected, 0x5a, sizeof(expected));
        if (nexus_v1_bkr_continue_project_context(&entries[0], bytes,
                entries[0].payload_bytes, context, sizeof(context) - 1) ||
            memcmp(context, expected, sizeof(context))) return 0;
        if (!nexus_v1_bkr_continue_project_context(&entries[0], bytes,
                entries[0].payload_bytes, context, sizeof(context))) return 0;
        memcpy(expected + 0x34, h + 8, 6);
        memcpy(expected + 0x48, h + 0x0e, 10);
        memcpy(expected + 0x52, h + 0x18, 15);
        memcpy(expected + 0x1c, h + 0x28, 2);
        expected[0x1e] = h[0x2b]; expected[0x1f] = h[0];
        expected[0x10] = h[3]; memcpy(expected + 0x41, h + 4, 3);
        memcpy(expected + 0x12, h + 0x30, 10);
        memcpy(expected + 0x32, h + 0x3a, 2);
        memcpy(expected + 0x62, h + 0x50, 2);
        expected[0x864] = h[0x56]; memcpy(expected + 0x866, h + 0x58, 0x60);
        expected[0] = (h[2] & 0x80) ? 0xff : 0; expected[1] = h[2];
        for (unsigned j = 0; j < 2; ++j) {
            unsigned off = 4 + j * 4, src = 0x2c + j * 2;
            expected[off] = expected[off + 1] = (h[src] & 0x80) ? 0xff : 0;
            memcpy(expected + off + 2, h + src, 2);
        }
        expected[0x0c] = expected[0x0d] = expected[0x0e] =
            (h[1] & 0x80) ? 0xff : 0;
        expected[0x0f] = h[1];
        if (memcmp(context, expected, sizeof(context))) return 0;
        if (capture && *capture && c == &corpus[0]) {
            static uint8_t wram[0x100000];
            static const unsigned spans[][2] = {
                {0x34,6}, {0x48,10}, {0x52,15}, {0x1c,4}, {0x62,2}
            };
            FILE *dump = fopen(capture, "rb");
            if (!dump) return 0;
            size_t nread = fread(wram, 1, sizeof(wram), dump);
            int extra = fgetc(dump);
            fclose(dump);
            if (nread != sizeof(wram) || extra != EOF ||
                firestaff_x68k_media_receipt_sha256_hex(wram, sizeof(wram),
                    digest, sizeof(digest)) ||
                strcmp(digest, "1782568a03e5afa7ff999116b51bef7e435bffdb65f95466c57d51e6255eccda"))
                return 0;
            {
                const uint8_t *control = wram + 0x64544U;
                const uint8_t *slot = wram + 0x746c0U + 40U;
                uint8_t argument[20], original_argument[20];
                memcpy(argument, slot, 16);
                memset(argument + 16, 0x5a, 4);
                memcpy(original_argument, argument, sizeof(argument));
                if (memcmp(control, bytes + 0x10U, 20) ||
                    nexus_v1_bkr_continue_position_argument(&entries[0], bytes,
                        entries[0].payload_bytes, argument, 19) ||
                    memcmp(argument, original_argument, sizeof(argument)) ||
                    !nexus_v1_bkr_continue_position_argument(&entries[0], bytes,
                        entries[0].payload_bytes, argument, sizeof(argument)) ||
                    memcmp(argument, bytes + 0x14, 4) || argument[4] != control[8] ||
                    memcmp(argument + 5, original_argument + 5, 3) ||
                    memcmp(argument + 8, control + 12, 8) ||
                    memcmp(argument + 16, "\x00\x00\xe6\x66", 4)) return 0;
                {
                    const char *level_dir = getenv("FIRESTAFF_NEXUS_BKR_LEVEL_DIR");
                    if (level_dir && *level_dir) {
                        Nexus_V1_GameState game, before_game;
                        int32_t terrain;
                        Nexus_V1_Level *level = calloc(1, sizeof(*level));
                        uint8_t *dgn;
                        size_t dgn_size;
                        long length;
                        FILE *level_file;
                        if (!level || snprintf(path, sizeof(path), "%s/LEV01.DGN", level_dir) >=
                            (int)sizeof(path) || !(level_file = fopen(path, "rb"))) return 0;
                        if (fseek(level_file, 0, SEEK_END) || (length = ftell(level_file)) <= 0 ||
                            fseek(level_file, 0, SEEK_SET)) return 0;
                        dgn_size = (size_t)length;
                        dgn = malloc(dgn_size);
                        if (!dgn || fread(dgn, 1, dgn_size, level_file) != dgn_size) return 0;
                        fclose(level_file);
                        if (firestaff_x68k_media_receipt_sha256_hex(dgn, dgn_size, digest, sizeof(digest)) ||
                            strcmp(digest, "b359a89ffa344439b6d0d15de223f3211caa7725b13dfdb4461b579c48f06723") ||
                            nexus_v1_level_load(level, dgn, (int)dgn_size, 1)) return 0;
                        memset(&game, 0, sizeof(game));
                        game.current_level = 1;
                        game.party_x = payload.loader_tuple.x;
                        game.party_y = payload.loader_tuple.y;
                        game.party_dir = NEXUS_DIR_EAST;
                        before_game = game;
                        if (nexus_v1_bkr_continue_bind_game_pose(&game, &entries[0], bytes,
                                entries[0].payload_bytes, original_argument, 20,
                                level, 2, dgn, dgn_size) || memcmp(&game, &before_game, sizeof(game)) ||
                            !nexus_v1_bkr_continue_bind_game_pose(&game, &entries[0], bytes,
                                entries[0].payload_bytes, original_argument, 20,
                                level, 1, dgn, dgn_size) ||
                            !game.saturn_live_pose_bound || game.saturn_live_heading != 0x4000 ||
                            memcmp(game.saturn_live_placement, slot, 16) ||
                            !nexus_v1_grid_placement_height(dgn, dgn_size, slot, 16, &terrain) ||
                            game.saturn_live_height != terrain + 0xe666) return 0;
                        {
                            before_game = game;
                            if (nexus_v1_bkr_continue_bind_game_pose(&game, &entries[0], bytes,
                                    entries[0].payload_bytes, original_argument, 19,
                                    level, 1, dgn, dgn_size) ||
                                memcmp(&game, &before_game, sizeof(game))) return 0;
                        }
                        free(dgn);
                        free(level);
                    }
                }
            }
            for (unsigned j = 0; j < payload.champion_count; ++j)
                if (wram[0x7fba0U + j * 0x13cU + 0x32U] !=
                    payload.champion_face_index[j]) return 0;
            {
                uint8_t timeline[NEXUS_V1_BKR_CONTINUE_TIMELINE_BYTES];
                unsigned count;
                if (!nexus_v1_bkr_continue_project_timeline(&entries[0], bytes,
                        entries[0].payload_bytes, timeline, sizeof(timeline), &count) ||
                    memcmp(timeline, wram + 0x79b50, sizeof(timeline))) return 0;
            }
            for (unsigned j = 0; j < sizeof(spans)/sizeof(spans[0]); ++j)
                if (memcmp(context + spans[j][0], wram + 0x80090 + spans[j][0],
                        spans[j][1])) return 0;
        }
    }
    for (i = 0; i < payload.champion_count; ++i) {
        uint8_t row[0x13c], before[0x13c];
        const uint8_t *source = bytes + payload.champion_records_offset + i * 0xe0U;
        memset(row, 0x5a, sizeof(row));
        memcpy(before, row, sizeof(row));
        if (nexus_v1_bkr_continue_project_row(&entries[0], bytes, entries[0].payload_bytes,
                payload.champion_count, row, sizeof(row)) ||
            nexus_v1_bkr_continue_project_row(&entries[0], bytes, entries[0].payload_bytes,
                i, row, sizeof(row) - 1) || memcmp(row, before, sizeof(row)) ||
            !nexus_v1_bkr_continue_project_row(&entries[0], bytes, entries[0].payload_bytes,
                i, row, sizeof(row)) ||
            memcmp(row + 0x3c, source + 0x30, 8) ||
            memcmp(row + 0x5a, source + 0x0c, 0x15) ||
            memcmp(row + 0x12c, source + 0xd1, 6) ||
            memcmp(row + 0x2c, source, 6) || row[0x1e] != before[0x1e] ||
            row[0x1f] != before[0x1f] ||
            row[0] != ((source[0x38] & 0x80U) ? 0xffU : 0U) ||
            row[1] != row[0] || memcmp(row + 2, source + 0x38, 2))
            return 0;
        for (unsigned j = 0; j < 10; ++j)
            if (memcmp(row + 0x70 + j * 0x10, source + 0x58 + j * 4, 2) ||
                memcmp(row + 0x74 + j * 0x10, source + 0x80 + j * 8, 4) ||
                memcmp(row + 0x78 + j * 0x10, source + 0x5a + j * 4, 2) ||
                memcmp(row + 0x7c + j * 0x10, source + 0x84 + j * 8, 4))
                return 0;
    }
    {
        const char *level_dir = getenv("FIRESTAFF_NEXUS_BKR_LEVEL_DIR");
        if (level_dir && *level_dir) {
            static Nexus_V1_Level level;
            unsigned char *dgn = NULL;
            Nexus_V1_BkrContinuePose resolved, sentinel = {-1, -1, -1, -1, -1};
            long size;
            if (payload.loader_tuple.level != 1U) return 0;
            n = snprintf(path, sizeof(path), "%s/LEV01.DGN", level_dir);
            if (n < 0 || (size_t)n >= sizeof(path) || !(f = fopen(path, "rb")))
                return 0;
            if (fseek(f, 0, SEEK_END) || (size = ftell(f)) != 280576L ||
                fseek(f, 0, SEEK_SET)) { fclose(f); return 0; }
            dgn = malloc((size_t)size);
            if (!dgn || fread(dgn, 1, (size_t)size, f) != (size_t)size) {
                free(dgn); fclose(f); return 0;
            }
            fclose(f);
            if (firestaff_x68k_media_receipt_sha256_hex(dgn, (size_t)size,
                    digest, sizeof(digest)) ||
                strcmp(digest, "b359a89ffa344439b6d0d15de223f3211caa7725b13dfdb4461b579c48f06723") ||
                nexus_v1_level_load(&level, dgn, (int)size, 1)) {
                free(dgn); return 0;
            }
            free(dgn);
    {
        const char *root = getenv("FIRESTAFF_NEXUS_BKR_LEVEL_DIR");
        if (root && *root) {
            uint8_t *rlowfix;
            Nexus_V1_ChampionPool names, before_names;
            long length;
            FILE *source;
            char source_path[2048];
            const uint8_t invalid_name[6] = {0xff, 0, 0, 0, 0, 0};
            if (snprintf(source_path, sizeof(source_path), "%s/RLOWFIX.BIN", root) >=
                    (int)sizeof(source_path) || !(source = fopen(source_path, "rb"))) return 0;
            if (fseek(source, 0, SEEK_END) || (length = ftell(source)) <= 0 ||
                fseek(source, 0, SEEK_SET)) return 0;
            rlowfix = malloc((size_t)length);
            if (!rlowfix || fread(rlowfix, 1, (size_t)length, source) != (size_t)length) return 0;
            fclose(source);
            if (firestaff_x68k_media_receipt_sha256_hex(rlowfix, (size_t)length,
                    digest, sizeof(digest)) ||
                strcmp(digest, "f2686bf3d6b971c5eaa613b2619b7e1bb7958a8045876296a83509f137be18b0"))
                return 0;
            memset(&names, 0, sizeof(names));
            names.champion_count = names.party_count = (int)payload.champion_count;
            for (unsigned j = 0; j < payload.champion_count; ++j)
                names.party[j] = (int)(payload.champion_count - 1U - j);
            before_names = names;
            if (nexus_v1_champion_set_saturn_name(&names.champions[0], invalid_name,
                    rlowfix, (size_t)length) || memcmp(&names, &before_names, sizeof(names)) ||
                nexus_v1_bkr_continue_apply_names(&entries[0], bytes, entries[0].payload_bytes,
                    rlowfix, 8, &names) || memcmp(&names, &before_names, sizeof(names)) ||
                !nexus_v1_bkr_continue_apply_names(&entries[0], bytes, entries[0].payload_bytes,
                    rlowfix, (size_t)length, &names)) return 0;
            for (unsigned j = 0; j < payload.champion_count; ++j) {
                const Nexus_V1_Champion *cname = &names.champions[names.party[j]];
                const uint8_t *saved = bytes + payload.champion_records_offset +
                    j * payload.champion_record_stride;
                if (memcmp(cname->name_tabl_index, saved, 6) ||
                    cname->name_tabl_code[0] != 0x88 || cname->name_tabl_code[1] != 0x65 ||
                    cname->name_tabl_code[2] != 0x6d || cname->name_tabl_code[3] != 5 ||
                    cname->name_tabl_code[4] != 5 || cname->name_tabl_code[5] != 5)
                    return 0;
            }
            {
                Nexus_V1_ChampionPool combined = before_names;
                Nexus_V1_BkrContinuePose pose = {-1,-1,-1,-1,-1}, original_pose = pose;
                if (nexus_v1_bkr_continue_apply_party(&entries[0], bytes,
                        entries[0].payload_bytes, rlowfix, 8, &level, 1, &combined, &pose) ||
                    memcmp(&combined, &before_names, sizeof(combined)) ||
                    memcmp(&pose, &original_pose, sizeof(pose)) ||
                    !nexus_v1_bkr_continue_apply_party(&entries[0], bytes,
                        entries[0].payload_bytes, rlowfix, (size_t)length, &level, 1,
                        &combined, &pose) || pose.level != 1) return 0;
                for (unsigned j = 0; j < payload.champion_count; ++j) {
                    unsigned slot = (unsigned)combined.party[j];
                    if (memcmp(combined.champions[slot].name_tabl_code,
                               names.champions[slot].name_tabl_code,
                               sizeof(names.champions[slot].name_tabl_code))) return 0;
                }
            }
            {
                Nexus_V1_BkrContinueParty loaded, before_loaded;
                Nexus_V1_ChampionPool roster;
                memset(&loaded, 0x5a, sizeof(loaded));
                before_loaded = loaded;
                if (!nexus_v1_champions_init_from_rlowfix(&roster, rlowfix, (size_t)length) ||
                    nexus_v1_bkr_continue_load_party(&entries[0], bytes,
                        entries[0].payload_bytes, rlowfix, 8, &level, 1, &loaded) ||
                    memcmp(&loaded, &before_loaded, sizeof(loaded)) ||
                    !nexus_v1_bkr_continue_load_party(&entries[0], bytes,
                        entries[0].payload_bytes, rlowfix, (size_t)length, &level, 1, &loaded) ||
                    loaded.record_count != payload.champion_count ||
                    loaded.pool.party_count != (int)payload.champion_count ||
                    loaded.pool.champion_count != roster.champion_count + (int)payload.champion_count ||
                    memcmp(loaded.pool.champions, roster.champions,
                           (size_t)roster.champion_count * sizeof(roster.champions[0]))) return 0;
                for (unsigned j = 0; j < loaded.record_count; ++j) {
                    const uint8_t *saved = bytes + payload.champion_records_offset +
                        j * payload.champion_record_stride;
                    int slot = loaded.pool.party[j];
                    if (slot != roster.champion_count + (int)j ||
                        loaded.pool.champions[slot].roster_row_available ||
                        memcmp(loaded.records[j], saved, NEXUS_V1_BKR_CHAMPION_SAVE_BYTES) ||
                        memcmp(loaded.pool.champions[slot].name_tabl_index, saved, 6) ||
                        loaded.pool.champions[slot].portrait_index != saved[6]) return 0;
                }
            }
            free(rlowfix);
        }
    }
            if (!check_party_pose(&entries[0], bytes, &payload, &level) ||
                (c == &corpus[0] && !check_moved_cards(&level))) return 0;
            resolved = sentinel;
            if (nexus_v1_bkr_continue_resolve_pose(&payload, &level, 2, &resolved) ||
                memcmp(&resolved, &sentinel, sizeof(resolved)) ||
                !nexus_v1_bkr_continue_resolve_pose(&payload, &level, 1, &resolved) ||
                resolved.x != payload.loader_tuple.x || resolved.y != payload.loader_tuple.y ||
                resolved.level != 1) return 0;
            invalid = payload;
            invalid.loader_tuple.x = (unsigned short)level.width;
            resolved = sentinel;
            if (nexus_v1_bkr_continue_resolve_pose(&invalid, &level, 1, &resolved) ||
                memcmp(&resolved, &sentinel, sizeof(resolved))) return 0;
            {
                int x, y, found = 0;
                for (y = 0; y < level.height && !found; ++y)
                    for (x = 0; x < level.width; ++x)
                        if (!nexus_v1_level_move_allowed(&level, x, y, x, y)) {
                            invalid = payload;
                            invalid.loader_tuple.x = (uint16_t)x;
                            invalid.loader_tuple.y = (uint16_t)y;
                            if (nexus_v1_bkr_continue_resolve_pose(&invalid, &level, 1, &resolved) ||
                                memcmp(&resolved, &sentinel, sizeof(resolved))) return 0;
                            found = 1;
                            break;
                        }
                if (!found) return 0;
            }
        }
    }
    if (!nexus_v1_bkr_continue_pose(&payload, &pose) ||
        pose.level != (int)be16(bytes + 0x10) ||
        pose.x != (int)be16(bytes + 0x14) || pose.y != (int)be16(bytes + 0x16) ||
        (be16(bytes + 0x12) == 0x8000 ? pose.direction != 0 :
         be16(bytes + 0x12) == 0x4000 ? pose.direction != 1 : 1)) return 0;
    memset(&pool, 0, sizeof(pool));
    pool.champion_count = (int)c->count;
    pool.party_count = (int)c->count;
    pool.leader_index = -1;
    for (i = 0; i < c->count; ++i) {
        pool.party[i] = (int)(c->count - 1 - i);
        pool.champions[i].health = 100 + (int)i;
        pool.champions[i].mana = 200 + (int)i;
    }
    {
        Nexus_V1_ChampionPool portraits = pool, wanted = pool;
        Nexus_V1_SaturnBkrNexusPayloadReceipt bad = payload;
        for (i = 0; i < c->count; ++i) {
            unsigned index = bytes[0x11cU + i * 0xe0U + 6U];
            if (payload.champion_face_index[i] != index || index >= 20U) return 0;
            wanted.champions[wanted.party[i]].portrait_index = (int)index;
        }
        if (!nexus_v1_bkr_continue_apply_portraits(&payload, &portraits) ||
            memcmp(&portraits, &wanted, sizeof(portraits))) return 0;
        portraits = pool;
        bad.champion_face_index[c->count - 1U] = 255U;
        if (nexus_v1_bkr_continue_apply_portraits(&bad, &portraits) ||
            memcmp(&portraits, &pool, sizeof(pool))) return 0;
    }
    expected = pool;
    for (i = 0; i < c->count; ++i) {
        Nexus_V1_Champion *ch = &expected.champions[expected.party[i]];
        ch->health = 47;
        ch->max_health = 47;
        ch->mana = 18;
        ch->max_mana = 20;
        ch->stamina = c->stamina;
        ch->max_stamina = 67;
        if (be16(bytes + 0x11c + i * 0xe0 + 0x38) != 47U ||
            be16(bytes + 0x11c + i * 0xe0 + 0x3a) != 47U ||
            be16(bytes + 0x11c + i * 0xe0 + 0x40) != 18U ||
            be16(bytes + 0x11c + i * 0xe0 + 0x42) != 20U ||
            be16(bytes + 0x11c + i * 0xe0 + 0x3c) != (unsigned)c->stamina ||
            be16(bytes + 0x11c + i * 0xe0 + 0x3e) != 67U) return 0;
    }
    expected.leader_index = (int)c->leader;
    if (!nexus_v1_bkr_continue_apply_vitals(&payload, &pool) ||
        memcmp(&pool, &expected, sizeof(pool))) return 0;
    /* The imported vitals drive the same leader selection as the retail
     * runtime records, including when party slots use a different order. */
    before = pool;
    for (i = 0; i < c->count; ++i) pool.champions[pool.party[i]].roster_row_available = 1;
    if (nexus_v1_champion_cycle_leader(&pool) != (int)((c->leader + 1U) % c->count) ||
        nexus_v1_champion_cycle_leader_previous(&pool) != (int)c->leader) return 0;
    pool = before;
    pool.party[1] = pool.party[0];
    expected = pool;
    if (nexus_v1_bkr_continue_apply_vitals(&payload, &pool) ||
        memcmp(&pool, &expected, sizeof(pool))) return 0;
    pool = before;
    invalid = payload;
    invalid.party_leader_index = invalid.champion_count;
    if (nexus_v1_bkr_continue_apply_vitals(&invalid, &pool) ||
        memcmp(&pool, &before, sizeof(pool))) return 0;
    invalid = payload;
    invalid.loader_tuple.heading = 0x1234;
    unchanged = pose;
    if (!nexus_v1_bkr_continue_pose(&invalid, &pose) ||
        pose.heading != 0x1234 || pose.direction != NEXUS_DIR_SOUTH) return 0;
    {
        static const unsigned headings[] = {0x0000U, 0x4000U, 0x8000U, 0xc000U};
        static const int directions[] = {NEXUS_DIR_SOUTH, NEXUS_DIR_EAST,
                                         NEXUS_DIR_NORTH, NEXUS_DIR_WEST};
        for (i = 0; i < 4; ++i) {
            invalid = payload;
            invalid.loader_tuple.heading = headings[i];
            if (!nexus_v1_bkr_continue_pose(&invalid, &pose) ||
                pose.direction != directions[i] || pose.heading != (int)headings[i]) return 0;
        }
        /* The live pose binding rounds at half-quadrant boundaries. */
        for (i = 0; i < 65536U; ++i) {
            invalid = payload;
            invalid.loader_tuple.heading = (uint16_t)i;
            if (!nexus_v1_bkr_continue_pose(&invalid, &pose) || pose.heading != (int)i ||
                pose.direction != (int)(((uint16_t)(0x8000U - i + 0x2000U)) >> 14)) return 0;
        }
        pose = unchanged;
    }
    invalid = payload;
    invalid.loader_tuple.x = 64;
    if (nexus_v1_bkr_continue_pose(&invalid, &pose) ||
        memcmp(&pose, &unchanged, sizeof(pose))) return 0;
    return 1;
}

static int check_object_probe(const char *variable, int flag)
{
    const char *path = getenv(variable);
    Nexus_V1_SaturnBkrNexusFileReceipt receipt;
    Nexus_V1_BkrLevelObjects objects;
    uint8_t payload[20480], row[0x74], expected[sizeof(row)];
    const uint8_t *section, *record;
    unsigned offset, size, part;
    if (!path || !*path) return 1;
    if (!nexus_v1_saturn_bkr_read_nexus_file(path, payload, sizeof(payload), &receipt)) return 0;
    offset = receipt.nexus_payload.level_sections[0].offset;
    size = receipt.nexus_payload.level_sections[0].bytes;
    if (offset > sizeof(payload) || size > sizeof(payload) - offset) return 0;
    section = payload + offset;
    if (size < 0x28U) return 0;
    part = be16(section + 0x24);
    if (part > size || !nexus_v1_bkr_continue_level_objects(section + part,
            size - part, &objects) || objects.object_count != 4U) return 0;
    record = section + part + objects.objects_offset;
    if (flag) {
        uint8_t timeline[NEXUS_V1_BKR_CONTINUE_TIMELINE_BYTES], saved[sizeof(timeline)];
        unsigned count;
        if (!(record[0] & 0x80U)) return 0;
        memset(row, 0x5a, sizeof(row));
        row[0x0c] = 0;
        row[0x0d] = 3;
        memcpy(expected, row, sizeof(row));
        expected[0x0c] = 2;
        if (nexus_v1_bkr_continue_project_object_flag(record, 0x28, row, sizeof(row)) != 1 ||
            memcmp(row, expected, sizeof(row)) ||
            !nexus_v1_bkr_continue_project_timeline(&receipt.entry, payload, sizeof(payload),
                timeline, sizeof(timeline), &count) || count != 0) return 0;
        {
            uint8_t combined[sizeof(row)], word[2] = {0, 0};
            uint8_t flags[4] = {0x00, 0x00, 0x00, 0x21};
            int event = -1;
            memset(combined, 0x5a, sizeof(combined));
            combined[0x0c] = 0;
            combined[0x0d] = 3;
            memcpy(expected, combined, sizeof(expected));
            if (nexus_v1_bkr_continue_project_object_record(record, 0x28, combined,
                    sizeof(combined), word, sizeof(word), flags, 3, &event) ||
                memcmp(combined, expected, sizeof(combined)) || word[0] ||
                flags[2] || event != -1) return 0;
            if (!nexus_v1_bkr_continue_project_object_header(record, 0x28, expected, sizeof(expected)) ||
                !nexus_v1_bkr_continue_project_object_pairs(record, 0x28, expected, sizeof(expected)) ||
                nexus_v1_bkr_continue_project_object_flag(record, 0x28, expected, sizeof(expected)) != 1 ||
                !nexus_v1_bkr_continue_project_object_record(record, 0x28, combined,
                    sizeof(combined), word, sizeof(word), flags, sizeof(flags), &event) ||
                event != 1 || memcmp(combined, expected, sizeof(combined)) ||
                memcmp(word, record + 0x10, 2) ||
                memcmp(flags, "\x00\x00\x02\x21", 4)) return 0;
        }
        memcpy(saved, timeline, sizeof(saved));
        if (nexus_v1_bkr_continue_append_object_event(timeline, sizeof(timeline) - 1U,
                0x0607a584U) != -1 || memcmp(timeline, saved, sizeof(saved))) return 0;
        /* Pointer and eight bytes are observed in the diagnostic Ymir trace. */
        memcpy(saved, "\x80\x00\x00\x01\x06\x07\xa5\x84", 8);
        return nexus_v1_bkr_continue_append_object_event(timeline, sizeof(timeline),
            0x0607a584U) == 1 && !memcmp(timeline, saved, sizeof(saved));
    }
    /* The diagnostic card was made solely to capture the non-skipped
     * retail branch. Ymir wrote its first pair to object +0x5c/+0x5e. */
    if (record[8] != 0 || record[9] != 0 || record[10] != 0xffU) return 0;
    memset(row, 0x5a, sizeof(row));
    memcpy(expected, row, sizeof(row));
    expected[0x5c] = expected[0x5d] = expected[0x5e] = expected[0x5f] = 0;
    return nexus_v1_bkr_continue_project_object_pairs(record, 0x28, row, sizeof(row)) &&
        !memcmp(row, expected, sizeof(row));
}

int main(void)
{
    const char *root = getenv("FIRESTAFF_NEXUS_DATA_DIR");
    const char *items = getenv("FIRESTAFF_NEXUS_BKR_ITEM_IBS");
    size_t i;
    if (!root || !*root) return 77;
    if (items && *items) {
        static uint8_t data[100352];
        char digest[65];
        FILE *f = fopen(items, "rb");
        size_t n;
        int extra;
        if (!f) return 1;
        n = fread(data, 1, sizeof(data), f);
        extra = fgetc(f);
        fclose(f);
        if (n != sizeof(data) || extra != EOF || be16(data + 2) != 243U ||
            firestaff_x68k_media_receipt_sha256_hex(data, n, digest, sizeof(digest)) ||
            strcmp(digest, "fc32ca5875906e6e0dc69e0b5edfa5d00cb1f4401b7d497397c699be7c4530c1"))
            return 1;
        nexus_itemdef_bind_ibs_raw(data + 2048U, 243);
    }
    for (i = 0; i < sizeof(corpus) / sizeof(corpus[0]); ++i) {
        if (!check_card(root, &corpus[i])) {
            fprintf(stderr, "FAIL: BKR Continue projection %s\n", corpus[i].name);
            return 1;
        }
    }
    if (!check_object_probe("FIRESTAFF_NEXUS_BKR_OBJECT_PAIR_PROBE", 0) ||
        !check_object_probe("FIRESTAFF_NEXUS_BKR_OBJECT_FLAG_PROBE", 1)) {
        fputs("FAIL: diagnostic object projection\n", stderr);
        return 1;
    }
    puts("PASS: four authentic BKR Continue projections");
    return 0;
}
