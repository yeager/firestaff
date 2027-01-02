#ifndef FIRESTAFF_CSB_V22_SCENE_THINGS_PC34_H
#define FIRESTAFF_CSB_V22_SCENE_THINGS_PC34_H

#include "csb_v1_dungeon_loader_pc34_compat.h"
#include "csb_v1_runtime_pc34_compat.h"
#include "csb_v22_scene_snapshot.h"
#include "csb_v22_wide_cells.h"

#include <stdint.h>

#define CSB_V22_SCENE_MAX_THINGS 128
#define CSB_V22_WIDE_MAX_THINGS 512
#define CSB_V22_NO_SOURCE_VIEW_SQUARE 0xff

typedef struct CSB_V22_SceneThing {
    uint16_t handle;
    uint8_t type;
    uint8_t cell;
    uint8_t object_subtype; /* F0141 C05..C10 subtype; 0xff otherwise */
    uint16_t projectile_slot; /* C14 Slot THING, including pseudo-explosion handles */
    uint16_t projectile_event_index;
    uint8_t projectile_kinetic_energy;
    uint8_t projectile_attack;
    uint8_t live_direction; /* 1 + direction of a projectile without a C14, or 0 */
    uint8_t explosion_type; /* C15 F31 Type; 0xff otherwise */
    uint8_t explosion_centered;
    uint8_t explosion_attack;
    uint8_t creature_type; /* GROUP.Type for type 4; 0xff otherwise */
    uint8_t creature_count; /* GROUP.Count + 1 for inactive groups */
    uint8_t group_cells; /* four packed two-bit source cells */
    uint8_t group_direction; /* GROUP.Direction, 0..3 */
    uint8_t active_group_resolved;
    uint8_t active_cells;
    uint16_t active_directions;
    uint8_t active_aspects[4];
    uint8_t view_square;
    int map_x, map_y;
    int depth, lateral;
} CSB_V22_SceneThing;

typedef struct CSB_V22_SceneThings {
    int count;
    CSB_V22_SceneThing items[CSB_V22_SCENE_MAX_THINGS];
} CSB_V22_SceneThings;

/* Collect source Thing-chain members in the nineteen sampled view squares.
 * These are candidates, before F0115's occlusion/cell-order draw rules.
 * Reject malformed or overflowing chains without changing output. */
int csb_v22_scene_things_collect_pc34(
    const CSB_V1_DungeonData *dungeon,
    const CSB_V22_SceneSnapshot *snapshot,
    CSB_V22_SceneThings *output);

/* Standalone Modern candidates. Each cell_indices entry identifies the
 * corresponding WideCells entry. Source view IDs remain 0..18 where they
 * exist, and are NO_SOURCE_VIEW_SQUARE for additional cells. Central
 * candidates retain source order. This does not resolve visibility or draw. */
typedef struct CSB_V22_WideThings {
    int count;
    CSB_V22_SceneThing items[CSB_V22_WIDE_MAX_THINGS];
    int cell_indices[CSB_V22_WIDE_MAX_THINGS];
} CSB_V22_WideThings;

/* Uses the snapshot's level and party origin. Reject malformed, duplicate
 * or excessive chains without modifying output. */
int csb_v22_wide_things_collect_pc34(
    const CSB_V1_DungeonData *dungeon, const CSB_V22_WideCells *cells,
    const CSB_V22_SceneSnapshot *snapshot, CSB_V22_WideThings *output);

/* What is thrown, shot or cast while playing, and what then explodes, lives
 * in the lists of the runtime and has no C14 or C15 on its square. F0115 finds
 * both in the square's list. Append those that the list does not hold. */
void csb_v22_wide_things_add_live(
    const CSB_V1_RuntimeProfile *runtime, const CSB_V22_WideCells *cells,
    CSB_V22_WideThings *things);

/* F0115 never draws C04 groups during its wall alcove object pass. Filter
 * those candidates before checking the remaining frame's admission. */
int csb_v22_scene_things_filter_wall_groups_pc34(
    const CSB_V22_SceneSnapshot *snapshot,
    const CSB_V22_SceneThings *input,
    CSB_V22_SceneThings *output);

/* A Thing on a wall needs the source alcove ornament decision before a
 * complete 3D frame can be drawn. Reject that frame until it is available. */
int csb_v22_scene_things_frame_supported_pc34(
    const CSB_V22_SceneSnapshot *snapshot,
    const CSB_V22_SceneThings *things);

/* F0115 reads the current map's ActiveGroup rather than the raw GROUP.Cells
 * byte. Resolve each C04 candidate against the live runtime owner. */
int csb_v22_scene_things_resolve_active_groups_pc34(
    const CSB_V1_RuntimeProfile *runtime,
    const CSB_V22_SceneThings *input,
    CSB_V22_SceneThings *output);

/* A group Thing always has type 4, so member zero already has a nonzero
 * key. Use both low bits for members 0..3 and discard the mutable cell. */
static inline uint32_t csb_v22_scene_creature_key(uint16_t handle, int member)
{
    return (((uint32_t)handle & 0x3fffu) << 2) | (uint32_t)member;
}

/* Place one live creature within its source square in view-local world units. */
int csb_v22_scene_creature_position_pc34(
    const CSB_V22_SceneThing *group, int party_direction,
    int creature_index, float *out_x, float *out_z);

/* Fit a newly built C15 position/UV/normal stream to its occupied half. */
int csb_v22_scene_fit_worm_template(float *vertices, int count, int delta);

/* F31 DUNGEON.C G0243:668,680,682,685,686,710,722 gives C02, C03, C06, C07,
 * C16 and C22 quarter-square size.
 * DUNVIEW.C F0115:5225,5244 treats the centered sentinel separately. */
static inline int csb_v22_scene_needs_quarter_fit(const CSB_V22_SceneThing *group)
{
    return group->active_cells != 0xffu &&
           (group->creature_type == 2 || group->creature_type == 3 ||
            group->creature_type == 6 || group->creature_type == 7 ||
            group->creature_type == 16 || group->creature_type == 22);
}

/* Fit only the local copy, before translating to the source cell pivot. */
int csb_v22_scene_fit_quarter_copy(float *vertices, int count);

/* F31 G2028 source-visible explosion cells and centered C15 placement. */
int csb_v22_scene_explosion_position_pc34(
    const CSB_V22_SceneThing *explosion, int party_direction,
    int *out_visible, float *out_x, float *out_z);

/* F31 F0115/F0114 quantized C15 bitmap scale, in units of 1/32.
 * Returns zero for an invalid source square or Thing. */
int csb_v22_scene_explosion_scale_pc34(const CSB_V22_SceneThing *explosion);

/* F31 F0115 source-visible C14 cells and quarter-square placement. */
int csb_v22_scene_projectile_position_pc34(
    const CSB_V22_SceneThing *projectile, int party_direction,
    int *out_visible, float *out_x, float *out_z);

/* Resolve F31 C14 direction from its exact active C48/C49 event owner. */
int csb_v22_scene_projectile_direction_pc34(
    const CSB_V22_SceneThing *projectile,
    const CSB_V1_RuntimeProfile *runtime, int *out_direction);

/* Resolve a live C14 object aspect. Weapons that select M613 require
 * a separate direction-dependent route and are rejected here. */
int csb_v22_scene_projectile_object_pc34(
    const CSB_V22_SceneThing *projectile,
    const CSB_V1_RuntimeProfile *runtime,
    CSB_V1_RuntimeObjectOverlayInfo *out_object);

/* Resolve a weapon's M613 native image and F0115 flip flags using its
 * live C48/C49 direction. Returns zero for missing or invalid owners. */
int csb_v22_scene_weapon_projectile_image_pc34(
    const CSB_V22_SceneThing *projectile,
    const CSB_V1_RuntimeProfile *runtime, int party_direction,
    int *out_graphic, int *out_flip_flags);

/* Same F0115 selection with an explicit view lane for wide views.
 * The lane is the source-equivalent left/center/right lane, bounded to ±2. */
int csb_v22_scene_weapon_projectile_image_lane_pc34(
    const CSB_V22_SceneThing *projectile,
    const CSB_V1_RuntimeProfile *runtime, int party_direction,
    int view_lane, int *out_graphic, int *out_flip_flags);

/* F31 aspect-3 lightning native image delta and horizontal source flip. */
int csb_v22_scene_lightning_image_pc34(
    const CSB_V22_SceneThing *projectile,
    const CSB_V1_RuntimeProfile *runtime, int party_direction,
    int *out_image_delta, int *out_flip_horizontal);

/* F0115 source cell admission and quarter-square placement for a scroll. */
int csb_v22_scene_scroll_position_pc34(
    const CSB_V22_SceneThing *scroll, int party_direction,
    int *out_visible, float *out_x, float *out_z);

/* F0115 source cell admission for a floor potion. */
int csb_v22_scene_potion_position_pc34(
    const CSB_V22_SceneThing *potion, int party_direction,
    int *out_visible, float *out_x, float *out_z);

/* F0115 source cell admission and right-side image mirror for a floor chest. */
int csb_v22_scene_chest_position_pc34(
    const CSB_V22_SceneThing *chest, int party_direction,
    int *out_visible, int *out_mirror, float *out_x, float *out_z);

/* F31 F0115 C05..C10 floor object zone, cell and native-image mirror. */
int csb_v22_scene_floor_object_position_pc34(
    const CSB_V22_SceneThing *object, int party_direction,
    int native_graphic, int *out_visible, int *out_mirror,
    float *out_x, float *out_z);

/* F31 F0115 pile shift in native source pixels for one floor-cell ordinal. */
int csb_v22_scene_floor_pile_shift_pc34(
    int view_square, int absolute_cell, int party_direction,
    int pile_ordinal, int *out_shift_x, int *out_shift_y);

/* Apply the source F0115 cell orders for D0, D1 sides and D4. Other view
 * squares currently retain their candidates for separate occlusion review. */
int csb_v22_scene_creature_in_f0115_order_pc34(
    const CSB_V22_SceneThing *group, int party_direction,
    int creature_index, int *out_visible);

#endif
