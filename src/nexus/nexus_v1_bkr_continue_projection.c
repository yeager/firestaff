#include "nexus_v1_bkr_continue_projection.h"
#include "nexus_v1_game.h"
#include "nexus_v1_movement.h"
#include "nexus_v1_world.h"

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
    if (tuple->heading == 0x8000U) result.direction = NEXUS_DIR_NORTH;
    else if (tuple->heading == 0x4000U) result.direction = NEXUS_DIR_EAST;
    else if (tuple->heading == 0x0000U) result.direction = NEXUS_DIR_SOUTH;
    else if (tuple->heading == 0xc000U) result.direction = NEXUS_DIR_WEST;
    else return 0;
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
