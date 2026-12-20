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

static int dm2_v1_test_hand_pointer_rect(
    const DM2_V1_BootProfile *profile, int position, int hand,
    DM2_V1_InterfaceRect *out_rect, uint16_t *out_rect_id)
{
    int amiga = profile && profile->platform == DM2_PLATFORM_AMIGA_EN;
    uint16_t rect_id = (uint16_t)((amiga
        ? (hand == 1 ? 0x46u : 0x4au)
        : (hand == 1 ? 0x70u : 0x74u)) + (unsigned)position);
    DM2_V1_BootExpandedRectReceipt expanded;
    if (!profile || !out_rect || !out_rect_id || position < 0 ||
        position > 3 || hand < 0 || hand > 1 ||
        !dm2_v1_boot_query_expanded_rect_receipt(profile, rect_id,
            &expanded) || !expanded.valid || expanded.rect.w <= 0 ||
        expanded.rect.h <= 0) return 0;
    *out_rect_id = rect_id;
    *out_rect = expanded.rect;
    return !amiga || dm2_v1_boot_query_blit_rect_for_dimensions(profile,
        rect_id, expanded.rect.w, expanded.rect.h, out_rect);
}

/* Exercise the same edition-owned RAW4 hand rectangles used by the active M11
 * pointer path. Candidate actions and expected champions come from the live
 * original-media party; no test hero, item, or rectangle is synthesized. */
/* The v4 source event table binds hand-rune quit and command slots 1..3 to
 * RAW4 rectangles 0x3b, 0x3f, 0x40 and 0x41. This real-media check verifies
 * those locations in the original Mac/Amiga GRAPHICS.DAT and sends the quit
 * event through the same M11 pointer entry point used by the game. */
static int dm2_v1_test_spx_v4_command_pointer_real_media(
    M11_GameViewState *view, const char *platform_name)
{
    const DM2_V1_BootProfile *profile;
    DM2_V1_BootExpandedRectReceipt rect;
    M11_GameInputResult result;
    static const uint16_t slot_rects[] = {0x003fu, 0x0040u, 0x0041u};

    if (!view || !view->dm2BootProfile || !platform_name ||
        dm2_v1_runtime_get_active_champion_index() < 0) return 0;
    profile = (const DM2_V1_BootProfile *)view->dm2BootProfile;
    if (!dm2_v1_boot_query_expanded_rect_receipt(profile, 0x003bu, &rect) ||
        !rect.valid || rect.rect.w <= 0 || rect.rect.h <= 0) {
        fprintf(stderr, "FAIL: %s authentic SPX v4 quit rectangle is unavailable\n",
                platform_name);
        return 0;
    }
    for (size_t i = 0u; i < sizeof(slot_rects) / sizeof(slot_rects[0]); ++i) {
        if (!dm2_v1_boot_query_expanded_rect_receipt(
                profile, slot_rects[i], &rect) || !rect.valid ||
            rect.rect.w <= 0 || rect.rect.h <= 0) {
            fprintf(stderr,
                    "FAIL: %s authentic SPX v4 command rectangle 0x%04x is unavailable\n",
                    platform_name, (unsigned int)slot_rects[i]);
            return 0;
        }
    }
    if (!dm2_v1_boot_query_expanded_rect_receipt(profile, 0x003bu, &rect))
        return 0;
    result = M11_GameView_HandlePointerButton(
        view, rect.rect.x + rect.rect.w / 2,
        rect.rect.y + rect.rect.h / 2, DM1_V1_MOUSE_MASK_LEFT_PC34);
    if (result != M11_GAME_INPUT_REDRAW) {
        fprintf(stderr,
                "FAIL: %s SPX v4 hand-rune quit rectangle did not dispatch (result=%d)\n",
                platform_name, result);
        return 0;
    }
    printf("PASS: %s authentic SPX v4 command/quit RAW4 pointer route\n",
           platform_name);
    return 1;
}

static int dm2_v1_test_action_hand_pointer_real_media(
    M11_GameViewState *view, const char *platform_name)
{
    DM2_V1_ActionHandPointerCandidate candidates[8];
    const DM2_V1_BootProfile *profile;
    int candidate_count = 0;
    int hand_mask = 0;
    int party_dir;

    if (!view || !view->dm2BootProfile || !platform_name) return 0;
    profile = (const DM2_V1_BootProfile *)view->dm2BootProfile;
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
            uint16_t rect_id = 0u;
            DM2_V1_InterfaceRect rect;
            if (!dm2_v1_test_hand_pointer_rect(profile, position, hand,
                    &rect, &rect_id)) {
                fprintf(stderr,
                        "FAIL: %s authentic RAW4 action rectangle 0x%02x is unavailable\n",
                        platform_name, (unsigned int)rect_id);
                return 0;
            }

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
        DM2_V1_InterfaceRect rect;
        uint16_t rect_id = 0u;
        int baseline_found = 0;
        int click_result;
        if (!dm2_v1_test_hand_pointer_rect(profile, target.position,
                target.hand, &rect, &rect_id))
            return 0;
        for (int j = 0; j < candidate_count; ++j) {
            const DM2_V1_ActionHandPointerCandidate baseline = candidates[j];
            if (baseline.hero == target.hero && baseline.hand == target.hand)
                continue;
            if (dm2_v1_runtime_activate_action_hand_at_position(
                    baseline.position, baseline.hand) &&
                dm2_v1_runtime_get_active_champion_index() == baseline.hero &&
                dm2_v1_runtime_get_active_hand() == baseline.hand) {
                baseline_found = 1;
                break;
            }
        }
        if (!baseline_found) {
            fprintf(stderr,
                    "FAIL: %s could not establish an alternate source action before pointer dispatch\n",
                    platform_name);
            return 0;
        }

        click_result = M11_GameView_HandlePointerButton(
            view, rect.x + rect.w / 2,
            rect.y + rect.h / 2, DM1_V1_MOUSE_MASK_LEFT_PC34);
        if (click_result != M11_GAME_INPUT_REDRAW ||
            dm2_v1_runtime_get_active_champion_index() != target.hero ||
            dm2_v1_runtime_get_active_hand() != target.hand) {
            fprintf(stderr,
                    "FAIL: %s click on RAW4 0x%02x did not select source champion %d hand %d (result=%d active=%d/%d)\n",
                    platform_name,
                    (unsigned int)rect_id,
                    target.hero, target.hand, click_result,
                    dm2_v1_runtime_get_active_champion_index(),
                    dm2_v1_runtime_get_active_hand());
            return 0;
        }
    }

    printf("PASS: %s authentic RAW4 hand zones route every actionable champion hand through M11\n",
           platform_name);
    return 1;
}

#endif
