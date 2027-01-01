#include "csb_v1_dungeon_loader_pc34_compat.h"
#include "csb_v22_scene_snapshot.h"
#include "csb_v22_scene_things_pc34.h"
#include "csb_v22_mummy_aspect_pc34.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int asset_read_virtual_path_alloc(const char *path, uint8_t **bytes,
                                  size_t *size)
{
    (void)path; (void)bytes; (void)size;
    return 0;
}

static int square(void *context, int level, int x, int y)
{
    return csb_v1_dungeon_f0151_get_square_pc34(
        (const CSB_V1_DungeonData *)context, level, x, y);
}

static int check_edition(const char *path)
{
    CSB_V1_DungeonData dungeon = {0};
    CSB_V22_SceneSnapshot snapshot;
    CSB_V22_SceneThings things, before;
    CSB_V22_SceneThings resolved;
    CSB_V1_RuntimeProfile *runtime = NULL;
    CSB_V22_F31_MummyAspect aspect;
    int mirror;
    int visible;
    float actor_x, actor_z;
    uint8_t *record;
    uint8_t saved_next[2];
    int ok = 0;
    if (csb_v1_dungeon_load_from_file(&dungeon, path) != 0 ||
        !csb_v22_scene_snapshot_build(square, &dungeon, 0, 9, 0, 2,
                                       &snapshot) ||
        !csb_v22_scene_things_collect_pc34(&dungeon, &snapshot, &things) ||
        things.count != 0 ||
        !csb_v22_scene_snapshot_build(square, &dungeon, 1, 0, 9, 1,
                                       &snapshot) ||
        !csb_v22_scene_things_collect_pc34(&dungeon, &snapshot, &things) ||
        things.count != 1 || things.items[0].handle != 0x1003u ||
        things.items[0].type != 4 || things.items[0].creature_type != 10 ||
        things.items[0].creature_count != 3 ||
        things.items[0].group_cells != 0x2cu ||
        things.items[0].group_direction != 0 ||
        things.items[0].map_x != 1 || things.items[0].map_y != 10)
        goto cleanup;
    if (!csb_v22_scene_things_frame_supported_pc34(&snapshot, &things))
        goto cleanup;
    {
        CSB_V22_SceneThing scroll = {0};
        int visible_scroll;
        float scroll_x, scroll_z;
        scroll.type = 7;
        scroll.cell = 0;
        scroll.view_square = 3;
        scroll.depth = 1;
        if (!csb_v22_scene_scroll_position_pc34(
                &scroll, 0, &visible_scroll, &scroll_x, &scroll_z) ||
            !visible_scroll || scroll_x != -0.25f ||
            scroll_z != -1.25f) goto cleanup;
        scroll.view_square = 16;
        scroll.cell = 1;
        if (!csb_v22_scene_scroll_position_pc34(
                &scroll, 0, &visible_scroll, &scroll_x, &scroll_z) ||
            visible_scroll) goto cleanup;
        scroll.cell = 0;
        if (!csb_v22_scene_scroll_position_pc34(
                &scroll, 0, &visible_scroll, &scroll_x, &scroll_z) ||
            visible_scroll) goto cleanup;
        scroll.type = 8;
        scroll.object_subtype = 6;
        if (!csb_v22_scene_potion_position_pc34(
                &scroll, 0, &visible_scroll, &scroll_x, &scroll_z) ||
            visible_scroll || scroll_x != -0.25f ||
            scroll_z != -1.25f) goto cleanup;
        scroll.view_square = 3; /* D1, source floor object row 8 */
        if (!csb_v22_scene_potion_position_pc34(
                &scroll, 0, &visible_scroll, &scroll_x, &scroll_z) ||
            !visible_scroll) goto cleanup;
        scroll.view_square = 11; /* D3, only back cells */
        if (!csb_v22_scene_potion_position_pc34(
                &scroll, 0, &visible_scroll, &scroll_x, &scroll_z) ||
            visible_scroll) goto cleanup;
        scroll.cell = 2;
        if (!csb_v22_scene_potion_position_pc34(
                &scroll, 0, &visible_scroll, &scroll_x, &scroll_z) ||
            !visible_scroll) goto cleanup;
        scroll.view_square = 0; /* D0, only front cells */
        if (!csb_v22_scene_potion_position_pc34(
                &scroll, 0, &visible_scroll, &scroll_x, &scroll_z) ||
            visible_scroll) goto cleanup;
        scroll.cell = 0;
        if (!csb_v22_scene_potion_position_pc34(
                &scroll, 0, &visible_scroll, &scroll_x, &scroll_z) ||
            !visible_scroll) goto cleanup;
        scroll.object_subtype = 21;
        if (csb_v22_scene_potion_position_pc34(
                &scroll, 0, &visible_scroll, &scroll_x, &scroll_z))
            goto cleanup;
        {
            int mirrored;
            scroll.type = 9;
            scroll.object_subtype = 0;
            scroll.view_square = 3;
            scroll.cell = 0;
            if (!csb_v22_scene_chest_position_pc34(
                    &scroll, 0, &visible_scroll, &mirrored,
                    &scroll_x, &scroll_z) || !visible_scroll || mirrored)
                goto cleanup;
            scroll.cell = 1;
            if (!csb_v22_scene_chest_position_pc34(
                    &scroll, 0, &visible_scroll, &mirrored,
                    &scroll_x, &scroll_z) || !visible_scroll || !mirrored)
                goto cleanup;
            scroll.view_square = 4; /* left lane never flips */
            if (!csb_v22_scene_chest_position_pc34(
                    &scroll, 0, &visible_scroll, &mirrored,
                    &scroll_x, &scroll_z) || mirrored) goto cleanup;
            scroll.object_subtype = 1;
            if (csb_v22_scene_chest_position_pc34(
                    &scroll, 0, &visible_scroll, &mirrored,
                    &scroll_x, &scroll_z)) goto cleanup;
            scroll.type = 10;
            scroll.object_subtype = 42;
            scroll.view_square = 3;
            scroll.cell = 1;
            if (!csb_v22_scene_floor_object_position_pc34(
                    &scroll, 0, 562, &visible_scroll, &mirrored,
                    &scroll_x, &scroll_z) || !visible_scroll || !mirrored)
                goto cleanup;
            if (!csb_v22_scene_floor_object_position_pc34(
                    &scroll, 0, 563, &visible_scroll, &mirrored,
                    &scroll_x, &scroll_z) || mirrored) goto cleanup;
        }
        {
            int shift_x, shift_y;
            if (!csb_v22_scene_floor_pile_shift_pc34(
                    3, 0, 0, 0, &shift_x, &shift_y) ||
                shift_x != 1 || shift_y != -2 ||
                !csb_v22_scene_floor_pile_shift_pc34(
                    3, 0, 0, 1, &shift_x, &shift_y) ||
                shift_x != 0 || shift_y != -1 ||
                !csb_v22_scene_floor_pile_shift_pc34(
                    3, 1, 0, 0, &shift_x, &shift_y) ||
                shift_x != -2 || shift_y != -2 ||
                !csb_v22_scene_floor_pile_shift_pc34(
                    0, 0, 0, 0, &shift_x, &shift_y) ||
                shift_x != 2 || shift_y != -3 ||
                !csb_v22_scene_floor_pile_shift_pc34(
                    3, 0, 0, 16, &shift_x, &shift_y) ||
                shift_x != 1 || shift_y != -2 ||
                csb_v22_scene_floor_pile_shift_pc34(
                    16, 0, 0, 0, &shift_x, &shift_y)) goto cleanup;
        }
    }
    {
        int view_square = things.items[0].view_square;
        int original_type = snapshot.cells[view_square].square_type;
        snapshot.cells[view_square].square_type = 0;
        if (csb_v22_scene_things_frame_supported_pc34(&snapshot, &things))
            goto cleanup;
        snapshot.cells[view_square].square_type = original_type;
        snapshot.cells[view_square].square_type = 6;
        snapshot.cells[view_square].raw_square = 0xc0;
        if (csb_v22_scene_things_frame_supported_pc34(&snapshot, &things))
            goto cleanup;
        snapshot.cells[view_square].raw_square = 0xc4;
        if (!csb_v22_scene_things_frame_supported_pc34(&snapshot, &things))
            goto cleanup;
        snapshot.cells[view_square].square_type = original_type;
    }
    {
        CSB_V22_SceneThings fake_wall_things;
        int view_square = things.items[0].view_square;
        int original_type = snapshot.cells[view_square].square_type;
        int original_raw = snapshot.cells[view_square].raw_square;
        int original_party_x = snapshot.party_x;
        snapshot.cells[view_square].square_type = 6;
        snapshot.cells[view_square].raw_square = 0xc0;
        /* The original group lies diagonally from the party in this
         * map-1 pose. F0172 hides its Thing list behind a fake wall. */
        if (!csb_v22_scene_things_collect_pc34(
                &dungeon, &snapshot, &fake_wall_things) ||
            fake_wall_things.count != 0)
            goto cleanup;
        snapshot.party_x = things.items[0].map_x;
        if (!csb_v22_scene_things_collect_pc34(
                &dungeon, &snapshot, &fake_wall_things) ||
            fake_wall_things.count != 1 ||
            fake_wall_things.items[0].handle != 0x1003u)
            goto cleanup;
        snapshot.cells[view_square].raw_square = 0xc4;
        snapshot.party_x = original_party_x;
        if (!csb_v22_scene_things_collect_pc34(
                &dungeon, &snapshot, &fake_wall_things) ||
            fake_wall_things.count != 1)
            goto cleanup;
        snapshot.cells[view_square].square_type = original_type;
        snapshot.cells[view_square].raw_square = original_raw;
    }
    {
        CSB_V22_SceneThings filtered;
        int view_square = things.items[0].view_square;
        int original_type = snapshot.cells[view_square].square_type;
        int original_raw = snapshot.cells[view_square].raw_square;
        if (!csb_v22_scene_things_filter_wall_groups_pc34(
                &snapshot, &things, &filtered) || filtered.count != 1)
            goto cleanup;
        snapshot.cells[view_square].square_type = 0;
        snapshot.cells[view_square].raw_square = 0;
        if (!csb_v22_scene_things_filter_wall_groups_pc34(
                &snapshot, &things, &filtered) || filtered.count != 0 ||
            !csb_v22_scene_things_frame_supported_pc34(
                &snapshot, &filtered))
            goto cleanup;
        snapshot.cells[view_square].square_type = 6;
        snapshot.cells[view_square].raw_square = 0xc0;
        if (!csb_v22_scene_things_filter_wall_groups_pc34(
                &snapshot, &things, &filtered) || filtered.count != 0)
            goto cleanup;
        snapshot.cells[view_square].raw_square = 0xc4;
        if (!csb_v22_scene_things_filter_wall_groups_pc34(
                &snapshot, &things, &filtered) || filtered.count != 1)
            goto cleanup;
        snapshot.cells[view_square].square_type = original_type;
        snapshot.cells[view_square].raw_square = original_raw;
    }
    runtime = (CSB_V1_RuntimeProfile *)calloc(1, sizeof(*runtime));
    if (!runtime) goto cleanup;
    runtime->current_level = 1;
    memset(&resolved, 0xa5, sizeof(resolved));
    before = resolved;
    if (csb_v22_scene_things_resolve_active_groups_pc34(
            runtime, &things, &resolved) ||
        memcmp(&resolved, &before, sizeof(resolved)) != 0)
        goto cleanup;
    runtime->active_group_state_count = 1;
    runtime->active_group_state[0].valid = 1;
    runtime->active_group_state[0].group_thing = 0x1003u;
    runtime->active_group_state[0].map_index = 1;
    runtime->active_group_state[0].map_x = 1;
    runtime->active_group_state[0].map_y = 10;
    runtime->active_group_state[0].cells = 0x2cu;
    runtime->active_group_state[0].directions = 0x0123u;
    runtime->active_group_state[0].aspect[0] = 0x40u;
    if (!csb_v22_scene_things_resolve_active_groups_pc34(
            runtime, &things, &resolved) ||
        !resolved.items[0].active_group_resolved ||
        resolved.items[0].active_cells != 0x2cu ||
        resolved.items[0].active_directions != 0x0123u ||
        resolved.items[0].active_aspects[0] != 0x40u)
        goto cleanup;
    /* A group that left freed the places before this one. */
    runtime->active_group_state[5] = runtime->active_group_state[0];
    runtime->active_group_state[0].valid = 0;
    if (!csb_v22_scene_things_resolve_active_groups_pc34(
            runtime, &things, &resolved) ||
        !resolved.items[0].active_group_resolved ||
        resolved.items[0].active_cells != 0x2cu)
        goto cleanup;
    runtime->active_group_state[0] = runtime->active_group_state[5];
    runtime->active_group_state[5].valid = 0;
    if (!csb_v22_scene_creature_position_pc34(
            &resolved.items[0], 1, 0, &actor_x, &actor_z) ||
        actor_x != 0.75f || actor_z != -0.75f ||
        !csb_v22_scene_creature_position_pc34(
            &resolved.items[0], 1, 1, &actor_x, &actor_z) ||
        actor_x != 1.25f || actor_z != -0.75f ||
        !csb_v22_scene_creature_position_pc34(
            &resolved.items[0], 1, 2, &actor_x, &actor_z) ||
        actor_x != 1.25f || actor_z != -1.25f)
        goto cleanup;
    actor_x = 7.0f;
    actor_z = 8.0f;
    if (csb_v22_scene_creature_position_pc34(
            &things.items[0], 1, 0, &actor_x, &actor_z) ||
        actor_x != 7.0f || actor_z != 8.0f)
        goto cleanup;
    resolved.items[0].active_cells = 0xffu;
    resolved.items[0].creature_count = 1;
    if (!csb_v22_scene_creature_position_pc34(
            &resolved.items[0], 1, 0, &actor_x, &actor_z) ||
        actor_x != 1.0f || actor_z != -1.0f)
        goto cleanup;
    resolved.items[0].creature_count = 3;
    actor_x = 7.0f;
    actor_z = 8.0f;
    if (csb_v22_scene_creature_position_pc34(
            &resolved.items[0], 1, 0, &actor_x, &actor_z) ||
        actor_x != 7.0f || actor_z != 8.0f)
        goto cleanup;
    resolved.items[0].active_cells = 0x2cu;
    if (!csb_v22_mummy_aspect_for_group_pc34(
            &resolved.items[0], 2, 0, &aspect, &mirror) ||
        aspect != CSB_V22_F31_MUMMY_SIDE || mirror ||
        !csb_v22_mummy_aspect_for_group_pc34(
            &resolved.items[0], 2, 1, &aspect, &mirror) ||
        aspect != CSB_V22_F31_MUMMY_FRONT || mirror ||
        !csb_v22_mummy_aspect_for_group_pc34(
            &resolved.items[0], 2, 2, &aspect, &mirror) ||
        aspect != CSB_V22_F31_MUMMY_BACK || mirror ||
        !csb_v22_mummy_aspect_for_group_pc34(
            &resolved.items[0], 1, 1, &aspect, &mirror) ||
        aspect != CSB_V22_F31_MUMMY_SIDE || !mirror)
        goto cleanup;
    resolved.items[0].active_aspects[1] = 0x80u;
    if (!csb_v22_mummy_aspect_for_group_pc34(
            &resolved.items[0], 2, 1, &aspect, &mirror) ||
        aspect != CSB_V22_F31_MUMMY_ATTACK || mirror ||
        csb_v22_mummy_aspect_for_group_pc34(
            &things.items[0], 2, 1, &aspect, &mirror))
        goto cleanup;
    record = (uint8_t *)csb_v1_dungeon_get_thing_record(
        &dungeon, 0x1003u, NULL, NULL, NULL);
    if (!record) goto cleanup;
    saved_next[0] = record[0];
    saved_next[1] = record[1];
    record[0] = 0x03;
    record[1] = 0x10;
    memset(&things, 0xa5, sizeof(things));
    before = things;
    if (csb_v22_scene_things_collect_pc34(&dungeon, &snapshot, &things) ||
        memcmp(&things, &before, sizeof(things)) != 0) {
        record[0] = saved_next[0];
        record[1] = saved_next[1];
        goto cleanup;
    }
    record[0] = saved_next[0];
    record[1] = saved_next[1];
    /* A near-edge westward view samples x < 0 at D4. F0162 treats those
     * squares as empty while retaining the two real map-1 candidates. */
    if (!csb_v22_scene_snapshot_build(square, &dungeon, 1, 2, 10, 3,
                                       &snapshot) ||
        !csb_v22_scene_things_collect_pc34(&dungeon, &snapshot, &things))
        goto cleanup;
    if (things.count != 2 || things.items[0].handle != 0x1003u ||
        things.items[1].handle != 0x1006u ||
        things.items[1].creature_type != 10 ||
        things.items[1].creature_count != 2)
        goto cleanup;
    runtime->active_group_state_count = 2;
    runtime->active_group_state[1].valid = 1;
    runtime->active_group_state[1].group_thing = 0x1006u;
    runtime->active_group_state[1].map_index = 1;
    runtime->active_group_state[1].map_x = 1;
    runtime->active_group_state[1].map_y = 11;
    runtime->active_group_state[1].cells = 0x0bu;
    if (!csb_v22_scene_things_resolve_active_groups_pc34(
            runtime, &things, &resolved) ||
        resolved.items[0].view_square != 3 ||
        resolved.items[1].view_square != 4 ||
        !csb_v22_scene_creature_in_f0115_order_pc34(
            &resolved.items[0], 3, 0, &visible) || !visible ||
        !csb_v22_scene_creature_in_f0115_order_pc34(
            &resolved.items[1], 3, 0, &visible) || visible ||
        !csb_v22_scene_creature_in_f0115_order_pc34(
            &resolved.items[1], 3, 1, &visible) || visible)
        goto cleanup;
    resolved.items[1].view_square = 5;
    if (!csb_v22_scene_creature_in_f0115_order_pc34(
            &resolved.items[1], 3, 0, &visible) || !visible ||
        !csb_v22_scene_creature_in_f0115_order_pc34(
            &resolved.items[1], 3, 1, &visible) || !visible)
        goto cleanup;
    /* ReDMCSB DUNVIEW.C F0125:8005, F0126:8115 and F0127:8294
     * select D0's back cells. Reuse the original packed mummy cells in
     * synthetic view slots to check every member of that source group. */
    {
        static const uint8_t expected[3][3] = {
            {1, 1, 0}, /* D0C: order nibbles 1,2 -> cells 0,1 */
            {1, 0, 0}, /* D0L: nibble 2 -> cell 1 */
            {0, 1, 0}  /* D0R: nibble 1 -> cell 0 */
        };
        int square_index, member;
        for (square_index = 0; square_index < 3; ++square_index) {
            resolved.items[0].view_square = (uint8_t)square_index;
            for (member = 0; member < 3; ++member) {
                if (!csb_v22_scene_creature_in_f0115_order_pc34(
                        &resolved.items[0], 3, member, &visible) ||
                    visible != expected[square_index][member])
                    goto cleanup;
            }
        }
    }
    /* F0128 uses the same single back-left order in D4C/L/R. */
    {
        int square_index, member;
        for (square_index = 16; square_index <= 18; ++square_index) {
            resolved.items[0].view_square = (uint8_t)square_index;
            for (member = 0; member < 3; ++member) {
                if (!csb_v22_scene_creature_in_f0115_order_pc34(
                        &resolved.items[0], 3, member, &visible) ||
                    visible != (member == 1))
                    goto cleanup;
            }
        }
    }
    /* At (5,10) facing west, the original group is four squares ahead.
     * Verify the D4C slot comes from the original map, not just a changed
     * slot number in the synthetic checks above. */
    if (!csb_v22_scene_snapshot_build(square, &dungeon, 1, 5, 10, 3,
                                       &snapshot) ||
        !csb_v22_scene_things_collect_pc34(&dungeon, &snapshot, &things))
        goto cleanup;
    {
        int item, found = 0;
        for (item = 0; item < things.count; ++item)
            if (things.items[item].handle == 0x1003u &&
                things.items[item].view_square == 16) {
                CSB_V22_SceneThing group = things.items[item];
                int member;
                group.active_group_resolved = 1;
                group.active_cells = group.group_cells;
                for (member = 0; member < group.creature_count; ++member)
                    if (!csb_v22_scene_creature_in_f0115_order_pc34(
                            &group, 3, member, &visible) ||
                        visible != (member == 1))
                        goto cleanup;
                found = 1;
            }
        if (!found) goto cleanup;
    }
    /* Original map-1 Rockpile group 0x100a sits at D1C from (14,5)
     * facing east. G0243 uses front/attack but no side/back images. */
    if (!csb_v22_scene_snapshot_build(square, &dungeon, 1, 14, 5, 1,
                                       &snapshot) ||
        !csb_v22_scene_things_collect_pc34(&dungeon, &snapshot, &things))
        goto cleanup;
    {
        int item, found = 0;
        for (item = 0; item < things.count; ++item) {
            CSB_V22_SceneThing rock = things.items[item];
            CSB_V22_F31_RockpileAspect rock_aspect;
            CSB_V22_F31_ScreamerAspect screamer_aspect;
            CSB_V22_F31_GhostAspect ghost_aspect;
            CSB_V22_F31_SkeletonAspect skeleton_aspect;
            CSB_V22_F31_StoneGolemAspect golem_aspect;
            CSB_V22_F31_BlackFlameAspect flame_aspect;
            CSB_V22_F31_CouatlAspect couatl_aspect;
            CSB_V22_F31_VexirkAspect vexirk_aspect;
            CSB_V22_F31_MagentaWormAspect worm_aspect;
            CSB_V22_F31_TrolinAspect trolin_aspect;
            CSB_V22_F31_GiantWaspAspect wasp_aspect;
            CSB_V22_F31_AnimatedArmourAspect armour_aspect;
            CSB_V22_F31_WaterElementalAspect water_aspect;
            CSB_V22_F31_OituAspect oitu_aspect;
            CSB_V22_F31_DemonAspect demon_aspect;
            CSB_V22_F31_LordChaosAspect chaos_aspect;
            CSB_V22_F31_RedDragonAspect dragon_aspect;
            CSB_V22_F31_GreyLordAspect grey_aspect;
            CSB_V22_F31_GiantScorpionAspect scorpion_aspect;
            CSB_V22_F31_SwampSlimeAspect slime_aspect;
            CSB_V22_F31_GigglerAspect giggler_aspect;
            CSB_V22_F31_WizardEyeAspect eye_aspect;
            CSB_V22_F31_PainRatAspect rat_aspect;
            int mirrored;
            if (rock.handle != 0x100au) continue;
            if (rock.type != 4 || rock.creature_type != 7 ||
                rock.creature_count != 2 || rock.view_square != 3)
                goto cleanup;
            rock.active_group_resolved = 1;
            rock.active_cells = rock.group_cells;
            rock.active_aspects[0] = 0;
            rock.active_aspects[1] = 0x80u;
            if (!csb_v22_rockpile_aspect_for_group_pc34(
                    &rock, 0, &rock_aspect, &mirrored) || mirrored ||
                rock_aspect != CSB_V22_F31_ROCKPILE_FRONT ||
                !csb_v22_rockpile_aspect_for_group_pc34(
                    &rock, 1, &rock_aspect, &mirrored) || mirrored ||
                rock_aspect != CSB_V22_F31_ROCKPILE_ATTACK ||
                !csb_v22_scene_creature_in_f0115_order_pc34(
                    &rock, 1, 0, &visible) || !visible)
                goto cleanup;
            /* F0115:5466 flips a C07 attack even though the ordinary
             * front never flips. Keep the two members independent. */
            rock.active_aspects[0] = 0x40u;
            rock.active_aspects[1] = 0xc0u;
            if (!csb_v22_rockpile_aspect_for_group_pc34(
                    &rock, 0, &rock_aspect, &mirrored) || mirrored ||
                rock_aspect != CSB_V22_F31_ROCKPILE_FRONT ||
                !csb_v22_rockpile_aspect_for_group_pc34(
                    &rock, 1, &rock_aspect, &mirrored) || !mirrored ||
                rock_aspect != CSB_V22_F31_ROCKPILE_ATTACK)
                goto cleanup;
            rock.active_aspects[0] = 0;
            rock.active_aspects[1] = 0x80u;
            rock.creature_type = 6;
            if (!csb_v22_screamer_aspect_for_group_pc34(
                    &rock, 0, &screamer_aspect, &mirrored) || mirrored ||
                screamer_aspect != CSB_V22_F31_SCREAMER_FRONT ||
                !csb_v22_screamer_aspect_for_group_pc34(
                    &rock, 1, &screamer_aspect, &mirrored) || mirrored ||
                screamer_aspect != CSB_V22_F31_SCREAMER_ATTACK)
                goto cleanup;
            rock.active_aspects[0] = 0x40u;
            rock.active_aspects[1] = 0xc0u;
            if (!csb_v22_screamer_aspect_for_group_pc34(
                    &rock, 0, &screamer_aspect, &mirrored) || mirrored ||
                screamer_aspect != CSB_V22_F31_SCREAMER_FRONT ||
                !csb_v22_screamer_aspect_for_group_pc34(
                    &rock, 1, &screamer_aspect, &mirrored) || !mirrored ||
                screamer_aspect != CSB_V22_F31_SCREAMER_ATTACK)
                goto cleanup;
            rock.creature_type = 8;
            rock.active_aspects[0] = 0;
            rock.active_aspects[1] = 0x80u;
            if (!csb_v22_ghost_aspect_for_group_pc34(
                    &rock, 0, &ghost_aspect, &mirrored) ||
                ghost_aspect != CSB_V22_F31_GHOST_FRONT || mirrored ||
                !csb_v22_ghost_aspect_for_group_pc34(
                    &rock, 1, &ghost_aspect, &mirrored) ||
                ghost_aspect != CSB_V22_F31_GHOST_ATTACK || mirrored)
                goto cleanup;
            rock.active_aspects[0] = 0x40u;
            if (!csb_v22_ghost_aspect_for_group_pc34(
                    &rock, 0, &ghost_aspect, &mirrored) ||
                ghost_aspect != CSB_V22_F31_GHOST_FRONT || !mirrored)
                goto cleanup;
            rock.creature_type = 12;
            rock.active_aspects[0] = 0;
            rock.active_directions = 3u;
            if (!csb_v22_skeleton_aspect_for_group_pc34(
                    &rock, 1, 0, &skeleton_aspect, &mirrored) ||
                skeleton_aspect != CSB_V22_F31_SKELETON_FRONT || mirrored)
                goto cleanup;
            rock.active_directions = 0u;
            if (!csb_v22_skeleton_aspect_for_group_pc34(
                    &rock, 1, 0, &skeleton_aspect, &mirrored) ||
                skeleton_aspect != CSB_V22_F31_SKELETON_SIDE || !mirrored)
                goto cleanup;
            rock.active_directions = 1u;
            if (!csb_v22_skeleton_aspect_for_group_pc34(
                    &rock, 1, 0, &skeleton_aspect, &mirrored) ||
                skeleton_aspect != CSB_V22_F31_SKELETON_BACK || mirrored)
                goto cleanup;
            rock.active_directions = 3u;
            rock.active_aspects[0] = 0x80u;
            if (!csb_v22_skeleton_aspect_for_group_pc34(
                    &rock, 1, 0, &skeleton_aspect, &mirrored) ||
                skeleton_aspect != CSB_V22_F31_SKELETON_ATTACK || mirrored)
                goto cleanup;
            rock.creature_type = 9;
            rock.active_aspects[0] = 0;
            rock.active_directions = 3u;
            if (!csb_v22_stone_golem_aspect_for_group_pc34(
                    &rock, 1, 0, &golem_aspect, &mirrored) ||
                golem_aspect != CSB_V22_F31_STONE_GOLEM_FRONT || mirrored)
                goto cleanup;
            rock.active_directions = 0u;
            if (!csb_v22_stone_golem_aspect_for_group_pc34(
                    &rock, 1, 0, &golem_aspect, &mirrored) ||
                golem_aspect != CSB_V22_F31_STONE_GOLEM_SIDE || !mirrored)
                goto cleanup;
            rock.active_directions = 1u;
            if (!csb_v22_stone_golem_aspect_for_group_pc34(
                    &rock, 1, 0, &golem_aspect, &mirrored) ||
                golem_aspect != CSB_V22_F31_STONE_GOLEM_BACK || mirrored)
                goto cleanup;
            rock.active_directions = 3u;
            rock.active_aspects[0] = 0x80u;
            if (!csb_v22_stone_golem_aspect_for_group_pc34(
                    &rock, 1, 0, &golem_aspect, &mirrored) ||
                golem_aspect != CSB_V22_F31_STONE_GOLEM_ATTACK || mirrored)
                goto cleanup;
            rock.creature_type = 11;
            /* G0243:719 has only G651 and G652. The mirror bit is
             * independent of both direction and attack. */
            for (int direction = 0; direction < 4; ++direction)
                for (int flags = 0; flags < 4; ++flags) {
                    rock.active_directions = direction;
                    rock.active_aspects[0] = flags << 6;
                    CSB_V22_F31_BlackFlameAspect expected = flags & 2
                        ? CSB_V22_F31_BLACK_FLAME_ATTACK
                        : CSB_V22_F31_BLACK_FLAME_FRONT;
                    if (!csb_v22_black_flame_aspect_for_group_pc34(
                            &rock, 0, &flame_aspect, &mirrored) ||
                        flame_aspect != expected || mirrored != (flags & 1))
                        goto cleanup;
                }
            rock.creature_type = 13;
            rock.active_aspects[0] = 0;
            rock.active_directions = 3u;
            if (!csb_v22_couatl_aspect_for_group_pc34(
                    &rock, 1, 0, &couatl_aspect, &mirrored) ||
                couatl_aspect != CSB_V22_F31_COUATL_FRONT) goto cleanup;
            rock.active_directions = 0u;
            if (!csb_v22_couatl_aspect_for_group_pc34(
                    &rock, 1, 0, &couatl_aspect, &mirrored) ||
                couatl_aspect != CSB_V22_F31_COUATL_SIDE) goto cleanup;
            rock.active_directions = 1u;
            if (!csb_v22_couatl_aspect_for_group_pc34(
                    &rock, 1, 0, &couatl_aspect, &mirrored) ||
                couatl_aspect != CSB_V22_F31_COUATL_BACK) goto cleanup;
            rock.active_directions = 3u;
            rock.active_aspects[0] = 0x80u;
            if (!csb_v22_couatl_aspect_for_group_pc34(
                    &rock, 1, 0, &couatl_aspect, &mirrored) ||
                couatl_aspect != CSB_V22_F31_COUATL_ATTACK) goto cleanup;
            rock.creature_type = 14;
            rock.active_aspects[0] = 0;
            rock.active_directions = 3u;
            if (!csb_v22_vexirk_aspect_for_group_pc34(
                    &rock, 1, 0, &vexirk_aspect, &mirrored) ||
                vexirk_aspect != CSB_V22_F31_VEXIRK_FRONT) goto cleanup;
            rock.active_directions = 0u;
            if (!csb_v22_vexirk_aspect_for_group_pc34(
                    &rock, 1, 0, &vexirk_aspect, &mirrored) ||
                vexirk_aspect != CSB_V22_F31_VEXIRK_SIDE) goto cleanup;
            rock.active_directions = 1u;
            if (!csb_v22_vexirk_aspect_for_group_pc34(
                    &rock, 1, 0, &vexirk_aspect, &mirrored) ||
                vexirk_aspect != CSB_V22_F31_VEXIRK_BACK) goto cleanup;
            rock.active_directions = 3u;
            rock.active_aspects[0] = 0x80u;
            if (!csb_v22_vexirk_aspect_for_group_pc34(
                    &rock, 1, 0, &vexirk_aspect, &mirrored) ||
                vexirk_aspect != CSB_V22_F31_VEXIRK_ATTACK) goto cleanup;
            rock.creature_type = 15;
            rock.active_aspects[0] = 0;
            rock.active_directions = 3u;
            if (!csb_v22_magenta_worm_aspect_for_group_pc34(
                    &rock, 1, 0, &worm_aspect, &mirrored) ||
                worm_aspect != CSB_V22_F31_MAGENTA_WORM_FRONT)
                goto cleanup;
            rock.active_directions = 0u;
            if (!csb_v22_magenta_worm_aspect_for_group_pc34(
                    &rock, 1, 0, &worm_aspect, &mirrored) ||
                worm_aspect != CSB_V22_F31_MAGENTA_WORM_SIDE)
                goto cleanup;
            rock.active_directions = 1u;
            if (!csb_v22_magenta_worm_aspect_for_group_pc34(
                    &rock, 1, 0, &worm_aspect, &mirrored) ||
                worm_aspect != CSB_V22_F31_MAGENTA_WORM_BACK)
                goto cleanup;
            rock.active_directions = 3u;
            rock.active_aspects[0] = 0x80u;
            if (!csb_v22_magenta_worm_aspect_for_group_pc34(
                    &rock, 1, 0, &worm_aspect, &mirrored) ||
                worm_aspect != CSB_V22_F31_MAGENTA_WORM_ATTACK)
                goto cleanup;
            rock.creature_type = 16;
            rock.active_aspects[0] = 0;
            rock.active_directions = 3u;
            if (!csb_v22_trolin_aspect_for_group_pc34(
                    &rock, 1, 0, &trolin_aspect, &mirrored) ||
                trolin_aspect != CSB_V22_F31_TROLIN_FRONT)
                goto cleanup;
            rock.active_directions = 0u;
            if (!csb_v22_trolin_aspect_for_group_pc34(
                    &rock, 1, 0, &trolin_aspect, &mirrored) ||
                trolin_aspect != CSB_V22_F31_TROLIN_SIDE)
                goto cleanup;
            rock.active_directions = 1u;
            if (!csb_v22_trolin_aspect_for_group_pc34(
                    &rock, 1, 0, &trolin_aspect, &mirrored) ||
                trolin_aspect != CSB_V22_F31_TROLIN_BACK)
                goto cleanup;
            rock.active_directions = 3u;
            rock.active_aspects[0] = 0x80u;
            if (!csb_v22_trolin_aspect_for_group_pc34(
                    &rock, 1, 0, &trolin_aspect, &mirrored) ||
                trolin_aspect != CSB_V22_F31_TROLIN_ATTACK)
                goto cleanup;
            rock.creature_type = 17;
            rock.active_aspects[0] = 0;
            rock.active_directions = 3u;
            if (!csb_v22_giant_wasp_aspect_for_group_pc34(
                    &rock, 1, 0, &wasp_aspect, &mirrored) ||
                wasp_aspect != CSB_V22_F31_GIANT_WASP_FRONT)
                goto cleanup;
            rock.active_directions = 0u;
            if (!csb_v22_giant_wasp_aspect_for_group_pc34(
                    &rock, 1, 0, &wasp_aspect, &mirrored) ||
                wasp_aspect != CSB_V22_F31_GIANT_WASP_SIDE)
                goto cleanup;
            rock.active_directions = 1u;
            if (!csb_v22_giant_wasp_aspect_for_group_pc34(
                    &rock, 1, 0, &wasp_aspect, &mirrored) ||
                wasp_aspect != CSB_V22_F31_GIANT_WASP_BACK)
                goto cleanup;
            rock.active_directions = 3u;
            rock.active_aspects[0] = 0x80u;
            if (!csb_v22_giant_wasp_aspect_for_group_pc34(
                    &rock, 1, 0, &wasp_aspect, &mirrored) ||
                wasp_aspect != CSB_V22_F31_GIANT_WASP_ATTACK)
                goto cleanup;
            rock.creature_type = 18;
            rock.active_aspects[0] = 0;
            rock.active_directions = 3u;
            if (!csb_v22_animated_armour_aspect_for_group_pc34(
                    &rock, 1, 0, &armour_aspect, &mirrored) ||
                armour_aspect != CSB_V22_F31_ANIMATED_ARMOUR_FRONT)
                goto cleanup;
            rock.active_directions = 0u;
            if (!csb_v22_animated_armour_aspect_for_group_pc34(
                    &rock, 1, 0, &armour_aspect, &mirrored) ||
                armour_aspect != CSB_V22_F31_ANIMATED_ARMOUR_SIDE)
                goto cleanup;
            rock.active_directions = 1u;
            if (!csb_v22_animated_armour_aspect_for_group_pc34(
                    &rock, 1, 0, &armour_aspect, &mirrored) ||
                armour_aspect != CSB_V22_F31_ANIMATED_ARMOUR_BACK)
                goto cleanup;
            rock.active_directions = 3u;
            rock.active_aspects[0] = 0x80u;
            if (!csb_v22_animated_armour_aspect_for_group_pc34(
                    &rock, 1, 0, &armour_aspect, &mirrored) ||
                armour_aspect != CSB_V22_F31_ANIMATED_ARMOUR_ATTACK)
                goto cleanup;
            rock.creature_type = 20;
            /* G0243:719 has only G651 and G652. The mirror bit is
             * independent of both direction and attack. */
            for (int direction = 0; direction < 4; ++direction)
                for (int flags = 0; flags < 4; ++flags) {
                    rock.active_directions = direction;
                    rock.active_aspects[0] = flags << 6;
                    CSB_V22_F31_WaterElementalAspect expected = flags & 2
                        ? CSB_V22_F31_WATER_ELEMENTAL_ATTACK
                        : CSB_V22_F31_WATER_ELEMENTAL_FRONT;
                    if (!csb_v22_water_elemental_aspect_for_group_pc34(
                            &rock, 0, &water_aspect, &mirrored) ||
                        water_aspect != expected || mirrored != (flags & 1))
                        goto cleanup;
                }
            rock.creature_type = 21;
            rock.active_aspects[0] = 0;
            rock.active_directions = 3u;
            if (!csb_v22_oitu_aspect_for_group_pc34(
                    &rock, 1, 0, &oitu_aspect, &mirrored) ||
                oitu_aspect != CSB_V22_F31_OITU_FRONT) goto cleanup;
            rock.active_directions = 0u;
            if (!csb_v22_oitu_aspect_for_group_pc34(
                    &rock, 1, 0, &oitu_aspect, &mirrored) ||
                oitu_aspect != CSB_V22_F31_OITU_SIDE) goto cleanup;
            rock.active_directions = 1u;
            if (!csb_v22_oitu_aspect_for_group_pc34(
                    &rock, 1, 0, &oitu_aspect, &mirrored) ||
                oitu_aspect != CSB_V22_F31_OITU_BACK) goto cleanup;
            rock.active_aspects[0] = 0x80u;
            rock.active_directions = 3u;
            if (!csb_v22_oitu_aspect_for_group_pc34(
                    &rock, 1, 0, &oitu_aspect, &mirrored) ||
                oitu_aspect != CSB_V22_F31_OITU_ATTACK) goto cleanup;
            rock.creature_type = 22;
            rock.active_aspects[0] = 0;
            rock.active_directions = 3u;
            if (!csb_v22_demon_aspect_for_group_pc34(
                    &rock, 1, 0, &demon_aspect, &mirrored) ||
                demon_aspect != CSB_V22_F31_DEMON_FRONT) goto cleanup;
            rock.active_directions = 0u;
            if (!csb_v22_demon_aspect_for_group_pc34(
                    &rock, 1, 0, &demon_aspect, &mirrored) ||
                demon_aspect != CSB_V22_F31_DEMON_SIDE) goto cleanup;
            rock.active_directions = 1u;
            if (!csb_v22_demon_aspect_for_group_pc34(
                    &rock, 1, 0, &demon_aspect, &mirrored) ||
                demon_aspect != CSB_V22_F31_DEMON_BACK) goto cleanup;
            rock.active_aspects[0] = 0x80u;
            rock.active_directions = 3u;
            if (!csb_v22_demon_aspect_for_group_pc34(
                    &rock, 1, 0, &demon_aspect, &mirrored) ||
                demon_aspect != CSB_V22_F31_DEMON_ATTACK) goto cleanup;
            rock.creature_type = 23;
            rock.active_aspects[0] = 0;
            rock.active_directions = 3u;
            if (!csb_v22_lord_chaos_aspect_for_group_pc34(
                    &rock, 1, 0, &chaos_aspect, &mirrored) ||
                chaos_aspect != CSB_V22_F31_LORD_CHAOS_FRONT) goto cleanup;
            rock.active_directions = 0u;
            if (!csb_v22_lord_chaos_aspect_for_group_pc34(
                    &rock, 1, 0, &chaos_aspect, &mirrored) ||
                chaos_aspect != CSB_V22_F31_LORD_CHAOS_SIDE) goto cleanup;
            rock.active_directions = 1u;
            if (!csb_v22_lord_chaos_aspect_for_group_pc34(
                    &rock, 1, 0, &chaos_aspect, &mirrored) ||
                chaos_aspect != CSB_V22_F31_LORD_CHAOS_BACK) goto cleanup;
            rock.active_aspects[0] = 0x80u;
            rock.active_directions = 3u;
            if (!csb_v22_lord_chaos_aspect_for_group_pc34(
                    &rock, 1, 0, &chaos_aspect, &mirrored) ||
                chaos_aspect != CSB_V22_F31_LORD_CHAOS_ATTACK) goto cleanup;
            rock.creature_type = 24;
            rock.active_aspects[0] = 0;
            rock.active_directions = 3u;
            if (!csb_v22_red_dragon_aspect_for_group_pc34(
                    &rock, 1, 0, &dragon_aspect, &mirrored) ||
                dragon_aspect != CSB_V22_F31_RED_DRAGON_FRONT) goto cleanup;
            rock.active_directions = 0u;
            if (!csb_v22_red_dragon_aspect_for_group_pc34(
                    &rock, 1, 0, &dragon_aspect, &mirrored) ||
                dragon_aspect != CSB_V22_F31_RED_DRAGON_SIDE) goto cleanup;
            rock.active_directions = 1u;
            if (!csb_v22_red_dragon_aspect_for_group_pc34(
                    &rock, 1, 0, &dragon_aspect, &mirrored) ||
                dragon_aspect != CSB_V22_F31_RED_DRAGON_BACK) goto cleanup;
            rock.active_aspects[0] = 0x80u;
            rock.active_directions = 3u;
            if (!csb_v22_red_dragon_aspect_for_group_pc34(
                    &rock, 1, 0, &dragon_aspect, &mirrored) ||
                dragon_aspect != CSB_V22_F31_RED_DRAGON_ATTACK) goto cleanup;
            rock.creature_type = 26;
            /* G0243:733 gives no direction, mirror or strike variant. */
            for (int direction = 0; direction < 4; ++direction)
                for (int flags = 0; flags < 4; ++flags) {
                    rock.active_directions = direction;
                    rock.active_aspects[0] = flags << 6;
                    if (!csb_v22_grey_lord_aspect_for_group_pc34(
                            &rock, 0, &grey_aspect, &mirrored) ||
                        grey_aspect != CSB_V22_F31_GREY_LORD_FRONT || mirrored)
                        goto cleanup;
                }
            rock.creature_type = 0;
            rock.active_aspects[0] = 0;
            rock.active_directions = 3u;
            if (!csb_v22_giant_scorpion_aspect_for_group_pc34(
                    &rock, 1, 0, &scorpion_aspect, &mirrored) ||
                scorpion_aspect != CSB_V22_F31_GIANT_SCORPION_FRONT)
                goto cleanup;
            rock.active_directions = 0u;
            if (!csb_v22_giant_scorpion_aspect_for_group_pc34(
                    &rock, 1, 0, &scorpion_aspect, &mirrored) ||
                scorpion_aspect != CSB_V22_F31_GIANT_SCORPION_SIDE)
                goto cleanup;
            rock.active_directions = 1u;
            if (!csb_v22_giant_scorpion_aspect_for_group_pc34(
                    &rock, 1, 0, &scorpion_aspect, &mirrored) ||
                scorpion_aspect != CSB_V22_F31_GIANT_SCORPION_BACK)
                goto cleanup;
            rock.active_aspects[0] = 0x80u;
            rock.active_directions = 3u;
            if (!csb_v22_giant_scorpion_aspect_for_group_pc34(
                    &rock, 1, 0, &scorpion_aspect, &mirrored) ||
                scorpion_aspect != CSB_V22_F31_GIANT_SCORPION_ATTACK)
                goto cleanup;
            rock.creature_type = 1;
            rock.active_aspects[0] = 0;
            if (!csb_v22_swamp_slime_aspect_for_group_pc34(
                    &rock, 0, &slime_aspect, &mirrored) ||
                slime_aspect != CSB_V22_F31_SWAMP_SLIME_FRONT || mirrored)
                goto cleanup;
            rock.active_aspects[0] = 0x80u;
            if (!csb_v22_swamp_slime_aspect_for_group_pc34(
                    &rock, 0, &slime_aspect, &mirrored) ||
                slime_aspect != CSB_V22_F31_SWAMP_SLIME_ATTACK || mirrored)
                goto cleanup;
            rock.active_aspects[0] = 0x40u;
            if (!csb_v22_swamp_slime_aspect_for_group_pc34(
                    &rock, 0, &slime_aspect, &mirrored) ||
                slime_aspect != CSB_V22_F31_SWAMP_SLIME_FRONT || !mirrored)
                goto cleanup;
            rock.creature_type = 2;
            /* G0243:680, F0115:5321-5346 and 5465-5468. G591
             * reflects only at delta 1. No separate attack aspect. */
            for (int flags = 0; flags < 4; ++flags) {
                rock.active_aspects[0] = flags << 6;
                for (int delta = 0; delta < 4; ++delta) {
                    CSB_V22_F31_GigglerAspect expected = (delta & 1)
                        ? CSB_V22_F31_GIGGLER_SIDE : delta == 2
                        ? CSB_V22_F31_GIGGLER_FRONT : CSB_V22_F31_GIGGLER_BACK;
                    rock.active_directions = (5 - delta) & 3;
                    if (!csb_v22_giggler_aspect_for_group_pc34(
                            &rock, 1, 0, &giggler_aspect, &mirrored) ||
                        giggler_aspect != expected || mirrored != (delta == 1)) goto cleanup;
                }
            }
            rock.creature_type = 3;
            rock.active_aspects[0] = 0;
            if (!csb_v22_wizard_eye_aspect_for_group_pc34(
                    &rock, 0, &eye_aspect, &mirrored) ||
                eye_aspect != CSB_V22_F31_WIZARD_EYE_FRONT || mirrored)
                goto cleanup;
            rock.active_aspects[0] = 0x80u;
            if (!csb_v22_wizard_eye_aspect_for_group_pc34(
                    &rock, 0, &eye_aspect, &mirrored) ||
                eye_aspect != CSB_V22_F31_WIZARD_EYE_ATTACK || mirrored)
                goto cleanup;
            rock.active_aspects[0] = 0x40u;
            if (!csb_v22_wizard_eye_aspect_for_group_pc34(
                    &rock, 0, &eye_aspect, &mirrored) ||
                eye_aspect != CSB_V22_F31_WIZARD_EYE_FRONT || !mirrored)
                goto cleanup;
            rock.creature_type = 4;
            rock.active_aspects[0] = 0;
            rock.active_directions = 3u;
            if (!csb_v22_pain_rat_aspect_for_group_pc34(
                    &rock, 1, 0, &rat_aspect, &mirrored) ||
                rat_aspect != CSB_V22_F31_PAIN_RAT_FRONT) goto cleanup;
            rock.active_directions = 0u;
            if (!csb_v22_pain_rat_aspect_for_group_pc34(
                    &rock, 1, 0, &rat_aspect, &mirrored) ||
                rat_aspect != CSB_V22_F31_PAIN_RAT_SIDE) goto cleanup;
            rock.active_directions = 1u;
            if (!csb_v22_pain_rat_aspect_for_group_pc34(
                    &rock, 1, 0, &rat_aspect, &mirrored) ||
                rat_aspect != CSB_V22_F31_PAIN_RAT_BACK) goto cleanup;
            rock.active_aspects[0] = 0x80u;
            rock.active_directions = 3u;
            if (!csb_v22_pain_rat_aspect_for_group_pc34(
                    &rock, 1, 0, &rat_aspect, &mirrored) ||
                rat_aspect != CSB_V22_F31_PAIN_RAT_ATTACK) goto cleanup;
            found = 1;
        }
        if (!found) goto cleanup;
    }
    ok = 1;
cleanup:
    csb_v1_dungeon_free(&dungeon);
    free(runtime);
    return ok;
}

static int check_explosion_scales(void)
{
    CSB_V22_SceneThing effect = {0};
    effect.type = 15;
    effect.view_square = 3;
    if (csb_v22_scene_explosion_scale_pc34(&effect) != 6) return 0;
    effect.explosion_attack = 255;
    if (csb_v22_scene_explosion_scale_pc34(&effect) != 32) return 0;
    effect.view_square = 6;
    if (csb_v22_scene_explosion_scale_pc34(&effect) != 20) return 0;
    effect.view_square = 11;
    if (csb_v22_scene_explosion_scale_pc34(&effect) != 14) return 0;
    effect.explosion_attack = 0;
    if (csb_v22_scene_explosion_scale_pc34(&effect) != 4) return 0;
    effect.view_square = 16;
    effect.explosion_attack = 255;
    if (csb_v22_scene_explosion_scale_pc34(&effect) != 8) return 0;
    effect.view_square = CSB_V22_SCENE_SNAPSHOT_CELLS;
    return !csb_v22_scene_explosion_scale_pc34(&effect) &&
           !csb_v22_scene_explosion_scale_pc34(NULL);
}

int main(int argc, char **argv)
{
    if (!check_explosion_scales()) {
        fputs("FAIL: CSB F31 explosion source scales\n", stderr);
        return 1;
    }
    if (argc == 2 && strcmp(argv[1], "--scale-only") == 0) {
        puts("CSB F31 explosion source scales: passed");
        return 0;
    }
    if (argc != 3 || !check_edition(argv[1]) ||
        !check_edition(argv[2])) {
        fputs("FAIL: CSB V2.2 original source Thing collector\n", stderr);
        return 1;
    }
    puts("CSB V2.2 original Things: entrance=0 mummy-candidate=1 edge-candidates=2 D1L-hidden=2 D0-orders=3 D4-orders=3 rockpile=2 front/attack active-owner=required cycle=reject (English/Japanese)");
    return 0;
}
