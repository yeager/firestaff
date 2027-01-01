#include "csb_v1_atari_save_runtime_handoff_pc34_compat.h"
#include "csb_v1_native_active_groups_pc34_compat.h"
#include "memory_tick_orchestrator_pc34_compat.h"

#include <stdlib.h>
#include <string.h>

const char *csb_v1_atari_save_runtime_handoff_source_evidence_pc34_compat(void)
{
    return
        "DMWeb Saved Game Files: MINI.DAT stores the CSB campaign as a save\n"
        "ReDMCSB LOADSAVE.C F0435: commit dungeon then restore party pose\n"
        "ReDMCSB CEDTINC8.C: Utility/Prison owns champion transfer\n";
}

int csb_v1_atari_save_prepare_runtime_handoff_pc34_compat(
    const uint8_t *bytes, size_t size,
    CSB_V1_AtariSaveHandoffCandidate *out_candidate)
{
    CSB_V1_DungeonData *candidate;
    CSB_V1_AtariSaveInfo info;
    CSB_V1_PartyState party;
    int result;

    if (!bytes || !out_candidate) return CSB_V1_ATARI_RUNTIME_ERR_NULL;
    memset(out_candidate, 0, sizeof(*out_candidate));
    result = csb_v1_atari_save_decode_party_pc34_compat(bytes, size, &party, &info);
    if (result != CSB_V1_ATARI_SAVE_OK) return CSB_V1_ATARI_RUNTIME_ERR_PARTY;
    result = csb_v1_atari_save_decode_timeline_pc34_compat(
        bytes, size, &out_candidate->timeline);
    if (result != CSB_V1_ATARI_SAVE_OK) return CSB_V1_ATARI_RUNTIME_ERR_PARTY;
    candidate = (CSB_V1_DungeonData *)calloc(1u, sizeof(*candidate));
    if (!candidate) return CSB_V1_ATARI_RUNTIME_ERR_DUNGEON;
    result = csb_v1_atari_save_load_dungeon_pc34_compat(bytes, size,
                                                         candidate, &info);
    if (result != CSB_V1_ATARI_SAVE_OK || info.party_map_index < 0 ||
        info.party_map_index >= candidate->level_count || info.party_x < 0 ||
        info.party_y < 0 || info.party_x >= candidate->level_widths[info.party_map_index] ||
        info.party_y >= candidate->level_heights[info.party_map_index]) {
        csb_v1_dungeon_free(candidate);
        free(candidate);
        return result == CSB_V1_ATARI_SAVE_OK ? CSB_V1_ATARI_RUNTIME_ERR_POSE :
                                                 CSB_V1_ATARI_RUNTIME_ERR_DUNGEON;
    }

    /* The native dungeon stores an ITEM16 slot in each active C04's
     * Cells byte. Resolve all slots against the unpublished dungeon before
     * converting those bytes to the runtime's packed cells. */
    if (csb_v1_native_groups_decode_pc34(bytes, size,
                                       &out_candidate->native_groups) != 0 ||
        (out_candidate->active_group_count = csb_v1_native_groups_restore_pc34(
             &out_candidate->native_groups, candidate, info.party_map_index,
             out_candidate->active_groups,
             CSB_V1_RUNTIME_ACTIVE_GROUP_CAP)) < 0) {
        csb_v1_dungeon_free(candidate);
        free(candidate);
        return CSB_V1_ATARI_RUNTIME_ERR_DUNGEON;
    }

    /* ReDMCSB LOADSAVE.C F0435 completes all decode/pose checks before it
     * swaps the loaded dungeon into the live runtime.  Keep that boundary
     * explicit so a BAK slot is not renamed until every fallible operation
     * has passed. */
    out_candidate->dungeon = candidate;
    out_candidate->party = party;
    out_candidate->info = info;
    return CSB_V1_ATARI_RUNTIME_OK;
}

void csb_v1_atari_save_discard_runtime_handoff_candidate_pc34_compat(
    CSB_V1_AtariSaveHandoffCandidate *candidate)
{
    if (!candidate) return;
    if (candidate->dungeon) {
        csb_v1_dungeon_free(candidate->dungeon);
        free(candidate->dungeon);
    }
    memset(candidate, 0, sizeof(*candidate));
}

int csb_v1_atari_save_commit_runtime_handoff_pc34_compat(
    CSB_V1_RuntimeProfile *profile,
    CSB_V1_AtariSaveHandoffCandidate *candidate,
    CSB_V1_AtariSaveInfo *out_info)
{
    CSB_V1_DungeonData *dungeon;
    const CSB_V1_AtariSaveInfo *info;

    if (!profile || !candidate || !candidate->dungeon) {
        return CSB_V1_ATARI_RUNTIME_ERR_NULL;
    }
    dungeon = candidate->dungeon;
    info = &candidate->info;
    /* prepare() already validates ChampionCount, so this cannot fail here. */
    if (csb_v1_runtime_set_party_state(profile, &candidate->party) != 0) {
        return CSB_V1_ATARI_RUNTIME_ERR_PARTY;
    }
    memset(profile->champion_display_damage, 0,
           sizeof(profile->champion_display_damage));
    csb_v1_runtime_restore_native_party_scents(profile, &candidate->party);
    csb_v1_dungeon_unload();
    free(profile->dungeon_handle);
    profile->dungeon_handle = dungeon;
    csb_v1_dungeon_set_current(dungeon);
    profile->current_level = info->party_map_index;
    profile->level_count = dungeon->level_count;
    profile->party_x = info->party_x;
    profile->party_y = info->party_y;
    profile->party_dir = info->party_direction & 3;
    profile->game_time = info->game_time;
    /* F0435 restores PARTY_INFO together with the event queue. */
    profile->csbwin_character_tail_see_thru_walls =
        candidate->party.Event73CountThievesEye;
    profile->csbwin_character_tail_invisible =
        candidate->party.Event71CountInvisibility;
    profile->csbwin_last_monster_attack_time = info->last_monster_attack_time;
    profile->csbwin_last_party_move_time = info->last_party_move_time;
    profile->csbwin_party_move_disable_timer = info->party_move_disable_timer;
    profile->csbwin_word11712 = info->word11712;
    profile->csbwin_word11714 = info->word11714;
    /* F0435 restores both the event pool and its heap before F0651 rebuilds
     * free-slot management; the saved groups depend on these pending events. */
    profile->timeline_queue = candidate->timeline;
    csb_v1_runtime_native_effects_import_pc34(
        profile, info->initial_word_bytes != 0);
    memset(profile->active_group_state, 0, sizeof(profile->active_group_state));
    memcpy(profile->active_group_state, candidate->active_groups,
           (size_t)candidate->active_group_count * sizeof(candidate->active_groups[0]));
    profile->active_group_state_count = (uint16_t)candidate->active_group_count;
    profile->native_groups = candidate->native_groups;
    profile->native_groups_valid = 1;
    profile->half_square_direction_debounce_valid = 0;
    /* ReDMCSB LOADSAVE.C F0435 restores GAMEBLOCK2's random state together
     * with the party pose before play resumes.  The native Atari/Amiga
     * writer uses the common runtime random-state mirror, so retain the
     * authenticated source value here rather than falling back to the
     * dungeon seed during a later F0433 write-back. */
    profile->csbwin_random_seed_valid = 1;
    profile->csbwin_random_seed = info->random_seed;
    csb_v1_dungeon_set_current_level(profile->current_level);
    /* BUG0_63: F0003 runs after a load as well. F0194 and F0195 throw the
     * saved ACTIVE_GROUP data away and start every group of the map anew. */
    if (csb_v1_runtime_f0194_remove_all_active_groups_pc34(profile) >= 0) {
        csb_v1_runtime_native_level_load_event(profile, 1);
        (void)csb_v1_runtime_f0195_group_add_all_active_groups(profile);
    }
    if (out_info) *out_info = *info;
    candidate->dungeon = NULL;
    memset(&candidate->party, 0, sizeof(candidate->party));
    memset(&candidate->info, 0, sizeof(candidate->info));
    return CSB_V1_ATARI_RUNTIME_OK;
}

int csb_v1_atari_save_handoff_runtime_pc34_compat(
    CSB_V1_RuntimeProfile *profile, const uint8_t *bytes, size_t size,
    CSB_V1_AtariSaveInfo *out_info)
{
    CSB_V1_AtariSaveHandoffCandidate candidate;
    int result;

    if (!profile) return CSB_V1_ATARI_RUNTIME_ERR_NULL;
    result = csb_v1_atari_save_prepare_runtime_handoff_pc34_compat(
        bytes, size, &candidate);
    if (result != CSB_V1_ATARI_RUNTIME_OK) return result;
    result = csb_v1_atari_save_commit_runtime_handoff_pc34_compat(
        profile, &candidate, out_info);
    csb_v1_atari_save_discard_runtime_handoff_candidate_pc34_compat(
        &candidate);
    return result;
}

/* LOADSAVE.C F0435/F0433: G0310, G0311 and G0312 belong to the
 * source GAMEBLOCK2. GAMELOOP.C ages the first two in the live world. */
void csb_v1_atari_save_restore_movement_pc34_compat(
    const CSB_V1_RuntimeProfile *profile, struct GameWorld_Compat *world)
{
    if (!profile || !world) return;
    world->disabledMovementTicks =
        (int16_t)profile->csbwin_party_move_disable_timer;
    world->projectileDisabledMovementTicks = (int16_t)profile->csbwin_word11712;
    world->lastProjectileDisabledMovementDirection = profile->csbwin_word11714;
}

void csb_v1_atari_save_capture_movement_pc34_compat(
    CSB_V1_RuntimeProfile *profile, const struct GameWorld_Compat *world)
{
    if (!profile || !world) return;
    profile->csbwin_party_move_disable_timer =
        (uint16_t)world->disabledMovementTicks;
    profile->csbwin_word11712 = (uint16_t)world->projectileDisabledMovementTicks;
    profile->csbwin_word11714 =
        (uint16_t)world->lastProjectileDisabledMovementDirection;
}
