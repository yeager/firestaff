#ifndef CSB_V1_NATIVE_ACTIVE_GROUPS_PC34_COMPAT_H
#define CSB_V1_NATIVE_ACTIVE_GROUPS_PC34_COMPAT_H

#include "csb_v1_atari_save_decode_pc34_compat.h"
#include "csb_v1_runtime_pc34_compat.h"

#include "csb_v1_native_group_types_pc34_compat.h"

#if CSB_V1_NATIVE_GROUP_CAP != CSB_V1_RUNTIME_ACTIVE_GROUP_CAP
#error Native and runtime active group capacities must agree
#endif

/* All routines reject invalid input without modifying their output. */
int csb_v1_native_groups_decode_pc34(
    const uint8_t *bytes, size_t size, CSB_V1_NativeGroupTable *out);

/* Resolve each ITEM16's DB4 index on the party map. Restore DB4's packed
 * cells from ITEM16 and populate the runtime's active-group mirrors.
 * The caller must pass a newly decoded dungeon, before publishing it. */
int csb_v1_native_groups_restore_pc34(
    const CSB_V1_NativeGroupTable *table, CSB_V1_DungeonData *dungeon,
    int party_map, CSB_V1_RuntimeActiveGroupState *out, size_t out_capacity);

/* Capture live active states into the original slot space, retaining
 * source-only status bits for surviving groups. New groups take free slots.
 * The caller supplies the complete runtime state array, including holes. */
int csb_v1_native_groups_capture_pc34(
    const CSB_V1_NativeGroupTable *original,
    const CSB_V1_RuntimeActiveGroupState *states, size_t state_count,
    int party_map, CSB_V1_NativeGroupTable *out);

/* Replace C04 cells with ITEM16 slot indices on a disposable dungeon clone.
 * Never call this on the live dungeon. */
int csb_v1_native_groups_mark_slots_pc34(
    const CSB_V1_NativeGroupTable *table, CSB_V1_DungeonData *clone,
    int party_map);

/* Rewrite the authenticated ITEM16 and GAMEBLOCK sections in a separate
 * output buffer. The caller owns serialization of DB4 active slot indices. */
int csb_v1_native_groups_patch_pc34(
    const uint8_t *bytes, size_t size, const CSB_V1_NativeGroupTable *table,
    uint8_t *out, size_t out_size);
#endif
