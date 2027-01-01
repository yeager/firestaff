#include "m11_game_view.h"
#include "csb_v1_boot.h"
#include "dm1_v1_mouse_routes_pc34_compat.h"
#include <stdio.h>
#include <stdlib.h>

static void put_be16(unsigned char *p, unsigned value)
{
    p[0] = (unsigned char)(value >> 8);
    p[1] = (unsigned char)value;
}

/* C145 enters rest through C564 in the native Amiga inventory.
 * COMMAND.C:2336-2346 calls F0355(C04) before F0379; PANEL.C:2315-2322
 * closes the container. This fixture checks the host's ownership transition
 * with synthetic C696 records, without requiring original media. */
static int check_rest(int variant)
{
    M11_GameViewState *view = calloc(1, sizeof(*view));
    CSB_V1_BootProfile *profile = calloc(1, sizeof(*profile));
    unsigned char layout[56] = {0};
    int ok = 0;
    if (!view || !profile) goto done;
    put_be16(layout, 0xfc0d);
    put_be16(layout + 2, 1);
    put_be16(layout + 4, 561);
    put_be16(layout + 6, 566);
    /* Three parent rectangles and their save/rest/close children. */
    for (int i = 0; i < 6; ++i) {
        unsigned char *record = layout + 8 + i * 8;
        put_be16(record, i % 2 ? 1 : 9);
        put_be16(record + 2, i % 2 ? 560 + i : 4);
        put_be16(record + 4, i % 2 ? 160 + i * 10 : 9);
        put_be16(record + 6, i % 2 ? 3 : 9);
    }
    profile->variant_id = variant;
    profile->runtime.variant_id = variant;
    profile->runtime.party_state_valid = 1;
    profile->runtime.party_state.ChampionCount = 1;
    profile->runtime.party_state.Champions[0].CurrentHealth = 100;
    profile->runtime.party_state.Champions[0].MaximumHealth = 100;
    profile->runtime.party_state.LeaderHandThing = THING_NONE;
    view->active = 1;
    view->sourceKind = M11_GAME_SOURCE_CSB_BOOT;
    view->csbBootProfile = profile;
    view->csbAmigaLayout696 = layout;
    view->csbAmigaLayout696Size = sizeof(layout);
    view->inventoryPanelActive = 1;
    view->dm1InventoryChampionOrdinal = 1;
    /* No dungeon record is supplied. This checks clearing the owner, not
     * the contents of a real container. */
    view->v1OpenChestThing = (THING_TYPE_CONTAINER << 10);
    view->v1OpenChestSlotsOwner = view->v1OpenChestThing;
    M11_GameInputResult result = M11_GameView_HandlePointerButton(
        view, 194, 39, DM1_V1_MOUSE_MASK_LEFT_PC34);
    ok = result == M11_GAME_INPUT_REDRAW && view->resting &&
         !view->inventoryPanelActive && view->v1OpenChestThing == THING_NONE;
    if (ok) {
        /* G0460 replaces the normal keyboard list while resting.
         * Ctrl-S cannot open C140; Return still wakes the party. */
        ok = M11_GameView_HandleInput(view, M12_MENU_INPUT_DISK_MENU) ==
                 M11_GAME_INPUT_IGNORED &&
             view->resting && !view->csbDiskMenuActive;
        if (ok) {
            (void)M11_GameView_HandleInput(view, M12_MENU_INPUT_ACCEPT);
            ok = !view->resting && !view->csbDiskMenuActive;
        }
    }
done:
    if (!ok) fprintf(stderr, "CSB Amiga rest transition failed for variant %d\n", variant);
    free(profile);
    free(view);
    return ok;
}

/* COMMAND.C G0447/G0448/G0449: Amiga CSB has no movement-page
 * C083 right-click. Status boxes still toggle C017, and G0449's
 * screen-wide C011 closes it. */
static int check_right_click(int variant)
{
    M11_GameViewState *view = calloc(1, sizeof(*view));
    CSB_V1_BootProfile *profile = calloc(1, sizeof(*profile));
    int ok = 0;
    if (!view || !profile) goto done;
    profile->variant_id = variant;
    profile->runtime.variant_id = variant;
    profile->runtime.party_state_valid = 1;
    profile->runtime.party_state.ChampionCount = 1;
    profile->runtime.party_state.Champions[0].CurrentHealth = 100;
    profile->runtime.party_state.Champions[0].MaximumHealth = 100;
    profile->runtime.party_state.LeaderHandThing = THING_NONE;
    profile->runtime.leader_index = 0;
    view->active = 1;
    view->sourceKind = M11_GAME_SOURCE_CSB_BOOT;
    view->csbBootProfile = profile;
    if (M11_GameView_HandlePointerButton(view, 100, 90, DM1_V1_MOUSE_MASK_RIGHT_PC34)
            != M11_GAME_INPUT_IGNORED || view->inventoryPanelActive) goto done;
    if (M11_GameView_HandlePointerButton(view, 280, 10, DM1_V1_MOUSE_MASK_RIGHT_PC34)
            != M11_GAME_INPUT_IGNORED || view->inventoryPanelActive) goto done;
    if (M11_GameView_HandlePointerButton(view, 10, 2, DM1_V1_MOUSE_MASK_RIGHT_PC34)
            != M11_GAME_INPUT_REDRAW || !view->inventoryPanelActive) goto done;
    (void)M11_GameView_HandlePointerButton(view, 100, 90, DM1_V1_MOUSE_MASK_RIGHT_PC34);
    ok = !view->inventoryPanelActive;
done:
    if (!ok) fprintf(stderr, "CSB Amiga right click failed for variant %d\n", variant);
    free(profile);
    free(view);
    return ok;
}

/* COMMAND.C F0380:2177-2183 rejects the G0458 inventory keys while
 * G0299 owns the candidate panel. The existing panel must remain intact. */
static int check_candidate_inventory_keys(int variant)
{
    M11_GameViewState *view = calloc(1, sizeof(*view));
    CSB_V1_BootProfile *profile = calloc(1, sizeof(*profile));
    int ok = 0;
    if (!view || !profile) goto done;
    profile->variant_id = variant;
    profile->runtime.variant_id = variant;
    profile->runtime.party_state_valid = 1;
    profile->runtime.party_state.ChampionCount = 1;
    profile->runtime.party_state.Champions[0].CurrentHealth = 100;
    profile->runtime.party_state.Champions[0].MaximumHealth = 100;
    profile->runtime.party_state.LeaderHandThing = THING_NONE;
    profile->runtime.leader_index = 0;
    profile->runtime.candidate_champion_ordinal = 1;
    view->active = 1;
    view->sourceKind = M11_GAME_SOURCE_CSB_BOOT;
    view->csbBootProfile = profile;
    view->candidateMirrorPanelActive = 1;
    view->inventoryPanelActive = 1;
    view->dm1InventoryChampionOrdinal = 1;
    for (int i = 0; i < 4; ++i) {
        if (M11_GameView_HandleInput(view, M12_MENU_INPUT_CHAMPION_1_INVENTORY + i)
                != M11_GAME_INPUT_IGNORED ||
            !view->candidateMirrorPanelActive || !view->inventoryPanelActive ||
            view->dm1InventoryChampionOrdinal != 1) goto done;
    }
    ok = 1;
done:
    if (!ok) fprintf(stderr, "CSB candidate inventory keys failed for variant %d\n", variant);
    free(profile);
    free(view);
    return ok;
}

/* PANEL.C F0352 waits eight VBlanks before showing C203. F0353
 * restores the action-hand panel on release. F0349/F0350 similarly
 * own an empty-hand mouth hold when the normal page is a scroll. */
static int check_eye_mouth(int variant, int with_eye)
{
    M11_GameViewState *view = calloc(1, sizeof(*view));
    CSB_V1_BootProfile *profile = calloc(1, sizeof(*profile));
    unsigned char layout[36] = {0}, towns_layout[36];
    int ok = 0;
    if (!view || !profile) goto done;
    put_be16(layout, 0xfc0d);
    put_be16(layout + 2, 2);
    put_be16(layout + 4, 105);
    put_be16(layout + 6, 105);
    put_be16(layout + 8, 545);
    put_be16(layout + 10, 546);
    put_be16(layout + 12, 9);
    put_be16(layout + 14, 4);
    put_be16(layout + 16, 16);
    put_be16(layout + 18, 16);
    for (int i = 0; i < 2; ++i) {
        unsigned char *rec = layout + 20 + i * 8;
        put_be16(rec, 1);
        put_be16(rec + 2, 105);
        put_be16(rec + 4, i ? 12 : 56);
        put_be16(rec + 6, 13);
    }
    /* FM Towns stores the same records with the low byte first. */
    for (int i = 0; i < 36; ++i) towns_layout[i] = layout[i ^ 1];
    M11_GameView_Init(view);
    profile->variant_id = variant;
    profile->runtime.variant_id = variant;
    profile->runtime.party_state_valid = 1;
    profile->runtime.party_state.ChampionCount = 1;
    profile->runtime.party_state.Champions[0].CurrentHealth = 100;
    profile->runtime.party_state.Champions[0].Slots[CSB_V1_SLOT_ACTION_HAND] =
        (THING_TYPE_SCROLL << 10);
    view->active = 1;
    view->sourceKind = M11_GAME_SOURCE_CSB_BOOT;
    view->csbBootProfile = profile;
    profile->fmtowns_layout696_bytes = towns_layout;
    profile->fmtowns_layout696_size = sizeof(towns_layout);
    view->csbAmigaLayout696 = layout;
    view->csbAmigaLayout696Size = sizeof(layout);
    view->inventoryPanelActive = 1;
    view->dm1InventoryChampionOrdinal = 1;
    view->world.party.championCount = 1;
    view->world.party.champions[0].present = 1;
    view->world.party.champions[0].hp.current = 100;
    view->world.party.champions[0].inventory[CHAMPION_SLOT_ACTION_HAND] =
        (THING_TYPE_SCROLL << 10);
    if (with_eye) {
        if (M11_GameView_HandlePointerButton(view, 16, 50, DM1_V1_MOUSE_MASK_LEFT_PC34)
                != M11_GAME_INPUT_REDRAW || !view->dm1EyeDelayPending) goto done;
        M11_GameView_AdvanceCsbNativeGameplayVBlankMs(view, 140);
        if (view->v1EyePressActive) goto done;
        M11_GameView_AdvanceCsbNativeGameplayVBlankMs(view, 20);
        if (!view->v1EyePressActive || view->dm1EyeLookingIcon != 1) goto done;
        if (M11_GameView_HandlePointerButtonRelease(view, 16, 50, DM1_V1_MOUSE_MASK_LEFT_PC34)
                != M11_GAME_INPUT_REDRAW || view->v1EyePressActive ||
            view->dm1EyeLookingIcon != 2 || view->dm1SourcePointerHidden) goto done;
    }
    if (M11_GameView_HandlePointerButton(view, 60, 50, DM1_V1_MOUSE_MASK_LEFT_PC34)
            != M11_GAME_INPUT_REDRAW || !view->dm1PressingMouth ||
        !view->v1FoodWaterPanelActive || !view->dm1SourcePointerHidden) goto done;
    if (M11_GameView_HandlePointerButtonRelease(view, 60, 50, DM1_V1_MOUSE_MASK_LEFT_PC34)
            != M11_GAME_INPUT_REDRAW || view->dm1PressingMouth ||
        view->v1FoodWaterPanelActive || view->dm1SourcePointerHidden) goto done;
    ok = 1;
done:
    if (!ok) fprintf(stderr, "CSB eye/mouth transition failed for variant %d\n", variant);
    free(profile);
    free(view);
    return ok;
}

int main(void)
{
    const int variants[] = {CSB_V1_VARIANT_AMIGA31_EN, CSB_V1_VARIANT_AMIGA31_MULTI,
                            CSB_V1_VARIANT_AMIGA35_EN, CSB_V1_VARIANT_AMIGA35_MULTI};
    int ok = 1;
    for (size_t i = 0; i < sizeof(variants) / sizeof(variants[0]); ++i)
        if (!check_candidate_inventory_keys(variants[i]) || !check_rest(variants[i]) ||
            !check_right_click(variants[i]) || !check_eye_mouth(variants[i], 1)) ok = 0;
    {
        const int other_variants[] = {CSB_V1_VARIANT_ST20_EN, CSB_V1_VARIANT_ST21_EN,
                                      CSB_V1_VARIANT_FMTOWNS_EN, CSB_V1_VARIANT_FMTOWNS_JA};
        for (size_t i = 0; i < sizeof(other_variants) / sizeof(other_variants[0]); ++i)
            if (!check_candidate_inventory_keys(other_variants[i]) ||
                !check_eye_mouth(other_variants[i], 0)) ok = 0;
    }
    return ok ? 0 : 1;
}
