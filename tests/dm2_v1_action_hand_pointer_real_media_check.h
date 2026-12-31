#ifndef DM2_V1_ACTION_HAND_POINTER_REAL_MEDIA_CHECK_H
#define DM2_V1_ACTION_HAND_POINTER_REAL_MEDIA_CHECK_H

#include "dm2_v1_boot.h"
#include "dm2_v1_runtime.h"
#include "m11_game_view.h"

#include <stdio.h>

typedef struct {
    int position;
    int hand;
    int hero;
} DM2_V1_ActionHandPointerCandidate;

/* Every edition carries the same mouse tables (SKWINSPX/src/v4
 * kskval1.h::_4976_0d9e), in 320x200 screen coordinates. */
static int dm2_v1_test_hand_pointer_point(int position, int hand, int *x)
{
    static const int columns[2][2] = {{229, 251}, {277, 299}};
    if (position < 0 || position > 1 || hand < 0 || hand > 1 || !x) return 0;
    *x = columns[position][hand];
    return 1;
}

/* The bar above the open command list closes it. */
static int dm2_v1_test_spx_v4_command_pointer_real_media(
    M11_GameViewState *view, const char *platform_name)
{
    M11_GameInputResult result;
    if (!view || dm2_v1_runtime_get_active_champion_index() < 0) return 0;
    result = M11_GameView_HandlePointerButton(
        view, 311, 44, DM1_V1_MOUSE_MASK_LEFT_PC34);
    if (result != M11_GAME_INPUT_REDRAW ||
        dm2_v1_runtime_get_active_champion_index() >= 0) {
        fprintf(stderr, "FAIL: %s command list did not close (result=%d)\n",
                platform_name, result);
        return 0;
    }
    printf("PASS: %s command list closes with a click\n", platform_name);
    return 1;
}

/* Exercise the hand icons through the active M11 pointer path. Candidate
 * actions and expected champions come from the live original-media party. */
static int dm2_v1_test_action_hand_pointer_real_media(
    M11_GameViewState *view, const char *platform_name)
{
    DM2_V1_ActionHandPointerCandidate candidates[8];
    int candidate_count = 0;
    int hand_mask = 0;
    int party_dir;

    if (!view || !view->dm2BootProfile || !platform_name) return 0;
    party_dir = dm2_v1_runtime_get_party_dir();
    if (party_dir < 0 || party_dir > 3) {
        fprintf(stderr, "FAIL: %s live party direction is invalid\n",
                platform_name);
        return 0;
    }

    for (int position = 0; position < 4; ++position) {
        const int party_position = (party_dir + position) & 3;
        int hero_index = -1;
        for (int hero = 0; hero < 4; ++hero) {
            DM2_V1_RuntimeSourceHeroStateReceipt source_hero;
            if (dm2_v1_runtime_get_source_hero_state(
                    (uint8_t)hero, &source_hero) && source_hero.cur_hp > 0 &&
                source_hero.party_position == party_position) {
                hero_index = hero;
                break;
            }
        }
        if (hero_index < 0) continue;

        for (int hand = 0; hand < 2; ++hand) {
            int x;
            if (!dm2_v1_test_hand_pointer_point(position, hand, &x)) continue;

            /* Probe eligibility through the source runtime, then restore a
             * different live action before clicking the corresponding M11
             * rectangle. This proves the pointer route changes the owner. */
            if (!dm2_v1_runtime_activate_action_hand_at_position(
                    position, hand))
                continue;
            if (dm2_v1_runtime_get_active_champion_index() != hero_index ||
                dm2_v1_runtime_get_active_hand() != hand) {
                fprintf(stderr,
                        "FAIL: %s source hand preflight mapped slot %d hand %d to the wrong champion\n",
                        platform_name, position, hand);
                return 0;
            }
            candidates[candidate_count++] = (DM2_V1_ActionHandPointerCandidate){
                position, hand, hero_index
            };
            hand_mask |= 1 << hand;
        }
    }

    if (candidate_count == 0 || hand_mask != 3) {
        fprintf(stderr,
                "FAIL: %s authentic party does not expose actionable items in both hands (mask=%d candidates=%d)\n",
                platform_name, hand_mask, candidate_count);
        return 0;
    }

    for (int i = 0; i < candidate_count; ++i) {
        const DM2_V1_ActionHandPointerCandidate target = candidates[i];
        int x;
        int click_result;
        if (!dm2_v1_test_hand_pointer_point(target.position, target.hand, &x))
            return 0;
        /* The open command list covers the hands, so it closes first. */
        if (dm2_v1_runtime_get_active_champion_index() >= 0 &&
            !dm2_v1_test_spx_v4_command_pointer_real_media(view,
                                                           platform_name))
            return 0;
        click_result = M11_GameView_HandlePointerButton(
            view, x, 40, DM1_V1_MOUSE_MASK_LEFT_PC34);
        if (click_result != M11_GAME_INPUT_REDRAW ||
            dm2_v1_runtime_get_active_champion_index() != target.hero ||
            dm2_v1_runtime_get_active_hand() != target.hand) {
            fprintf(stderr,
                    "FAIL: %s click at %d,40 did not select source champion %d hand %d (result=%d active=%d/%d)\n",
                    platform_name,
                    x,
                    target.hero, target.hand, click_result,
                    dm2_v1_runtime_get_active_champion_index(),
                    dm2_v1_runtime_get_active_hand());
            return 0;
        }
    }

    printf("PASS: %s hand icons route every actionable champion hand through M11\n",
           platform_name);
    return 1;
}

#endif
