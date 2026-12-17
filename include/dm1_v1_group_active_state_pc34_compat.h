#ifndef DM1_V1_GROUP_ACTIVE_STATE_PC34_COMPAT_H
#define DM1_V1_GROUP_ACTIVE_STATE_PC34_COMPAT_H

#include <stdint.h>

#include "dm1_v1_creature_ai_behavior_pc34_compat.h"
#include "dm1_v1_sound_pc34_compat.h"
#include "memory_dungeon_dat_pc34_compat.h"
#include "memory_timeline_pc34_compat.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct DM1_V1_F0183_AddActiveGroupReceipt_PC34 {
    int valid;
    int active_index;
    int group_index;
    int map_x;
    int map_y;
    int cells;
    int directions;
    int last_move_time;
    int source_line_start;
    int source_line_end;
    const char *source_symbol;
} DM1_V1_F0183_AddActiveGroupReceipt_PC34;

typedef struct DM1_V1_F0184_RemoveActiveGroupReceipt_PC34 {
    int valid;
    int group_index;
    int restored_cells;
    int restored_direction;
    int reset_behavior_to_wander;
    int retired_active_slot;
    int source_line_start;
    int source_line_end;
    const char *source_symbol;
} DM1_V1_F0184_RemoveActiveGroupReceipt_PC34;

typedef struct DM1_V1_F0180_StartWanderingReceipt_PC34 {
    int valid;
    int group_index;
    int creature_type;
    int map_index;
    int map_x;
    int map_y;
    uint32_t fire_at_tick;
    int event_kind;
    int event_type;
    int source_line_start;
    int source_line_end;
    const char *source_symbol;
} DM1_V1_F0180_StartWanderingReceipt_PC34;

typedef struct DM1_V1_F0179_CreatureAspectUpdateReceipt_PC34 {
    int valid;
    int group_index;
    int creature_index;
    int processed_first_index;
    int processed_last_index;
    int processed_count;
    int creature_type;
    int graphic_info;
    int animation_ticks;
    int attacking;
    /* GROUP.C:235-243 and 267-281 can request a prioritized sound while
     * changing an aspect. The pure wrapper records these ids; the optional
     * source sink publishes them at that exact call before Aspect/deadline.
     * A sink caller must not replay the returned indices. Same receipt ABI. */
    int emitted_sound_count;
    int emitted_sound_indices[4];
    uint32_t next_update_time;
    int source_line_start;
    int source_line_end;
    const char *source_symbol;
} DM1_V1_F0179_CreatureAspectUpdateReceipt_PC34;

/* Optional source F0064 owner: called at the original request position,
 * BEFORE Aspect write/final deadline RANDOM2. Return0 stops immediately;
 * prior accepted requests/earlier lane writes remain. Do not consume RNG.
 * NULL keeps the existing pure-wrapper/receipt contract. No struct growth. */
typedef int (*DM1_V1_F0179_SourceSoundSink_PC34)(void *owner, int sound_index);
int F0179_DM1_GROUP_GetCreatureAspectUpdateTimeWithSoundSink_Compat(
    struct DM1ActiveGroup_Compat *active_group,
    const struct DungeonGroup_Compat *group,
    const struct DM1CreatureInfo_Compat *creature_info,
    int creature_index, int is_attacking, uint32_t game_time,
    struct RngState_Compat *rng,
    DM1_V1_F0179_CreatureAspectUpdateReceipt_PC34 *out_receipt,
    DM1_V1_F0179_SourceSoundSink_PC34 sink, void *sound_owner);

/* S20E/S21E omit the Couatl-specific idle toggle in GROUP.C:266-298. */
typedef enum DM1_V1_F0179_IdleFlipMode_PC34 {
    DM1_F0179_IDLE_COUATL_TOGGLE = 0,
    DM1_F0179_IDLE_GENERIC = 1
} DM1_V1_F0179_IdleFlipMode_PC34;

int F0179_DM1_GROUP_GetCreatureAspectUpdateTimeWithIdleFlipMode_Compat(
    struct DM1ActiveGroup_Compat *active_group,
    const struct DungeonGroup_Compat *group,
    const struct DM1CreatureInfo_Compat *creature_info,
    int creature_index, int is_attacking, uint32_t game_time,
    struct RngState_Compat *rng,
    DM1_V1_F0179_CreatureAspectUpdateReceipt_PC34 *out_receipt,
    DM1_V1_F0179_IdleFlipMode_PC34 idle_flip_mode);

int F0179_DM1_GROUP_GetCreatureAspectUpdateTime_Compat(
    struct DM1ActiveGroup_Compat *active_group,
    const struct DungeonGroup_Compat *group,
    const struct DM1CreatureInfo_Compat *creature_info,
    int creature_index,
    int is_attacking,
    uint32_t game_time,
    struct RngState_Compat *rng,
    DM1_V1_F0179_CreatureAspectUpdateReceipt_PC34 *out_receipt);

int F0180_DM1_GROUP_StartWandering_Compat(
    int group_index,
    int creature_type,
    int map_index,
    int map_x,
    int map_y,
    uint32_t game_time,
    int movement_ticks,
    struct TimelineEvent_Compat *out_event,
    DM1_V1_F0180_StartWanderingReceipt_PC34 *out_receipt);

int F0183_DM1_GROUP_AddActiveGroup_Compat(
    struct DM1ActiveGroup_Compat *active_groups,
    int active_group_capacity,
    int *current_active_group_count,
    const struct DungeonGroup_Compat *group,
    int group_index,
    int map_x,
    int map_y,
    uint32_t game_time,
    DM1_V1_F0183_AddActiveGroupReceipt_PC34 *out_receipt);

int F0184_DM1_GROUP_RemoveActiveGroup_Compat(
    struct DM1ActiveGroup_Compat *active_group,
    struct DungeonGroup_Compat *groups,
    int group_count,
    DM1_V1_F0184_RemoveActiveGroupReceipt_PC34 *out_receipt);

#ifdef __cplusplus
}
#endif

#endif
