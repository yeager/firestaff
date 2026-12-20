#include "nexus_v1_bkr_continue_projection.h"
#include "nexus_v1_game.h"
#include "nexus_v1_saturn_position.h"
#include "nexus_v1_world.h"

#include "nexus_v1_saturn_leader.h"
#include <string.h>

static void project_word(uint8_t *out, uint16_t value)
{
    out[0] = (uint8_t)(value >> 8);
    out[1] = (uint8_t)value;
}

int nexus_v1_bkr_continue_project_row(const Nexus_V1_SaturnBkrEntry *entry,
    const uint8_t *payload, size_t payload_size, unsigned champion,
    uint8_t *row, size_t row_size)
{
    static const struct { unsigned source, target, size; } copies[] = {
        {0x00,0x2c,6}, {0x06,0x32,1}, {0x07,0x1c,1}, {0x08,0x1d,1},
        {0x09,0x35,1}, {0x32,0x3e,6}, {0x2f,0x4c,1}, {0x30,0x3c,2},
        {0xd0,0x34,1}, {0xd1,0x12c,6}
    };
    static const unsigned signed_words[][2] = {
        {0x38,0x00}, {0x3a,0x04}, {0x3c,0x08}, {0x3e,0x0c},
        {0x40,0x10}, {0x42,0x14}, {0x48,0x20}, {0x4a,0x24}
    };
    static const unsigned unsigned_words[][2] = {
        {0x44,0x18}, {0x46,0x1a}, {0x4c,0x28}, {0x4e,0x2a},
        {0x50,0x44}, {0x52,0x48}, {0x54,0x4a}, {0x56,0x58}, {0xd8,0x46}
    };
    Nexus_V1_SaturnBkrNexusPayloadReceipt receipt;
    uint8_t source[0xe0], next[NEXUS_SATURN_CHAMPION_STRIDE];
    size_t i;
    if (!row || row_size < sizeof(next) ||
        !nexus_v1_saturn_bkr_nexus_payload_probe(entry, payload, payload_size, &receipt) ||
        champion >= receipt.champion_count || receipt.champion_record_stride != sizeof(source))
        return 0;
    memcpy(source, payload + receipt.champion_records_offset + champion * sizeof(source),
           sizeof(source));
    memcpy(next, row, sizeof(next));
    for (i = 0; i < sizeof(copies) / sizeof(copies[0]); ++i)
        memcpy(next + copies[i].target, source + copies[i].source, copies[i].size);
    for (i = 0; i < 2; ++i)
        project_word(next + 0x36 + i * 2, source[0x0a + i]);
    for (i = 0; i < 14; ++i) {
        unsigned value = source[0x21 + i];
        if (!(i & 1U) && value == 0xffU) value = 0xffffU;
        project_word(next + 0x110 + i * 2, (uint16_t)value);
    }
    for (i = 0; i < 10; ++i) {
        memcpy(next + 0x70 + i * 0x10, source + 0x58 + i * 4, 2);
        memcpy(next + 0x78 + i * 0x10, source + 0x5a + i * 4, 2);
        memcpy(next + 0x74 + i * 0x10, source + 0x80 + i * 8, 4);
        memcpy(next + 0x7c + i * 0x10, source + 0x84 + i * 8, 4);
    }
    for (i = 0; i < sizeof(signed_words) / sizeof(signed_words[0]); ++i) {
        const uint8_t *p = source + signed_words[i][0];
        uint8_t *q = next + signed_words[i][1];
        q[0] = q[1] = (p[0] & 0x80U) ? 0xffU : 0U;
        q[2] = p[0];
        q[3] = p[1];
    }
    for (i = 0; i < sizeof(unsigned_words) / sizeof(unsigned_words[0]); ++i)
        memcpy(next + unsigned_words[i][1], source + unsigned_words[i][0], 2);
    memcpy(row, next, sizeof(next));
    return 1;
}

int nexus_v1_bkr_continue_pose(
    const Nexus_V1_SaturnBkrNexusPayloadReceipt *payload,
    Nexus_V1_BkrContinuePose *pose)
{
    Nexus_V1_BkrContinuePose result;
    const Nexus_V1_SaturnBkrLoaderTupleReceipt *tuple;
    if (!payload || !payload->valid || !pose) return 0;
    tuple = &payload->loader_tuple;
    if (!tuple->valid || tuple->level < NEXUS_V1_FIRST_PLAYABLE_LEVEL ||
        tuple->level >= NEXUS_MAX_LEVELS || tuple->x >= NEXUS_MAX_MAP_SIZE ||
        tuple->y >= NEXUS_MAX_MAP_SIZE) return 0;
    result.level = tuple->level;
    result.x = tuple->x;
    result.y = tuple->y;
    if (!nexus_v1_saturn_heading_direction(tuple->heading, &result.direction)) return 0;
    *pose = result;
    return 1;
}

int nexus_v1_bkr_continue_resolve_pose(
    const Nexus_V1_SaturnBkrNexusPayloadReceipt *payload,
    const Nexus_V1_Level *loaded_level, int loaded_level_index,
    Nexus_V1_BkrContinuePose *pose)
{
    Nexus_V1_BkrContinuePose candidate;
    if (!pose || !loaded_level ||
        !nexus_v1_bkr_continue_pose(payload, &candidate) ||
        candidate.level != loaded_level_index ||
        !nexus_v1_level_move_allowed(loaded_level, candidate.x, candidate.y,
                                     candidate.x, candidate.y)) return 0;
    *pose = candidate;
    return 1;
}

int nexus_v1_bkr_continue_apply_vitals(
    const Nexus_V1_SaturnBkrNexusPayloadReceipt *payload,
    Nexus_V1_ChampionPool *pool)
{
    uint32_t i, j;
    if (!payload || !payload->valid || !pool || payload->champion_count == 0 ||
        payload->champion_count > NEXUS_V1_SATURN_BKR_MAX_PARTY ||
        payload->party_leader_index >= payload->champion_count ||
        pool->party_count != (int)payload->champion_count ||
        pool->champion_count < pool->party_count ||
        pool->champion_count > NEXUS_MAX_CHAMPIONS) return 0;
    for (i = 0; i < payload->champion_count; ++i) {
        int index = pool->party[i];
        if (index < 0 || index >= pool->champion_count) return 0;
        for (j = 0; j < i; ++j)
            if (pool->party[j] == index) return 0;
    }
    for (i = 0; i < payload->champion_count; ++i) {
        Nexus_V1_Champion *champion = &pool->champions[pool->party[i]];
        champion->health = payload->champion_health_current[i];
        champion->max_health = payload->champion_max_health[i];
        champion->mana = payload->champion_mana_current[i];
        champion->max_mana = payload->champion_max_mana[i];
        champion->stamina = payload->champion_stamina_current[i];
        champion->max_stamina = payload->champion_stamina_max[i];
    }
    pool->leader_index = (int)payload->party_leader_index;
    return 1;
}
