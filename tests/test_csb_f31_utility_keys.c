#include "m11_game_view.h"
#include "csb_v1_boot.h"
#include <SDL3/SDL.h>
#include "../src/engine/m11_csb_fmtowns_utility_keys.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(void)
{
    M11_GameViewState *view = calloc(1u, sizeof(*view));
    CSB_V1_BootProfile *profile = calloc(1u, sizeof(*profile));
    M11_GameInputResult result = M11_GAME_INPUT_IGNORED;
    unsigned failures = 0u;
    if (m11_csb_fmtowns_utility_function_number(SDLK_F1, 0) != 1 ||
        m11_csb_fmtowns_utility_function_number(SDLK_F4, 0) != 4 ||
        m11_csb_fmtowns_utility_function_number(SDLK_F4, M11_CSB_UTILITY_MOD_CTRL) != 6 ||
        m11_csb_fmtowns_utility_function_number(SDLK_F10, M11_CSB_UTILITY_MOD_OTHER) != 0 ||
        m11_csb_fmtowns_utility_function_number(SDLK_F4, M11_CSB_UTILITY_MOD_CTRL | M11_CSB_UTILITY_MOD_OTHER) != 0 ||
        m11_csb_fmtowns_utility_function_number(SDLK_F10, 0) != 5 ||
        m11_csb_fmtowns_utility_function_number(SDLK_F5, 0) != 0 ||
        m11_csb_fmtowns_utility_function_number(SDLK_F6, 0) != 0 ||
        !m11_csb_fmtowns_utility_reserved_host_key(SDLK_F5, 0) ||
        !m11_csb_fmtowns_utility_reserved_host_key(SDLK_F6, 0) ||
        !m11_csb_fmtowns_utility_reserved_host_key(SDLK_F9, 0) ||
        !m11_csb_fmtowns_utility_reserved_host_key(SDLK_F10, M11_CSB_UTILITY_MOD_OTHER) ||
        m11_csb_fmtowns_utility_reserved_host_key(SDLK_F4, M11_CSB_UTILITY_MOD_CTRL) ||
        m11_csb_fmtowns_utility_reserved_host_key(SDLK_F10, 0)) ++failures;
    if (!view || !profile) { free(view); free(profile); return 2; }
    view->active = 1;
    view->csbBootProfile = profile;
    view->csbFmtownsUtilityBound = 1;
    view->csbFmtownsUtilityJapaneseActive = 1;
    view->csbFmtownsUtilityJapaneseEditorActive = 1;
    view->csbFmtownsUtilityParty.ChampionCount = 2;
    strcpy(view->csbFmtownsUtilityParty.Champions[1].Name, "ABC");
    view->csbFmtownsUtilityPortraitReceipt.source_bytes[1][0] = 0x42;
    view->csbFmtownsUtilityPortraitModified[1] = 1;
    if (!M11_GameView_CsbFmtownsUtilityFunctionKey(view, 2, &result) ||
        view->csbFmtownsUtilitySelectedChampion != 1 ||
        view->csbFmtownsUtilityEditCharacterIndex != 3 ||
        !view->csbFmtownsUtilityUndoAvailable ||
        !view->csbFmtownsUtilityUndoModified ||
        view->csbFmtownsUtilityUndoPortrait[0] != 0x42) ++failures;
    /* F31E uses the same F7040/F7027 cursor transition as F31J. */
    view->csbFmtownsUtilityJapaneseActive = 0;
    view->csbFmtownsUtilityJapaneseEditorActive = 0;
    view->csbFmtownsUtilityEditField = 1;
    view->csbFmtownsUtilityEditCharacterIndex = 0;
    strcpy(view->csbFmtownsUtilityParty.Champions[0].Name, "DEF");
    if (!M11_GameView_CsbFmtownsUtilityFunctionKey(view, 1, &result) ||
        view->csbFmtownsUtilitySelectedChampion != 0 ||
        view->csbFmtownsUtilityEditField != 0 ||
        view->csbFmtownsUtilityEditCharacterIndex != 3 ||
        !view->csbFmtownsUtilityTextCursorVisible) ++failures;
    if (!M11_GameView_CsbFmtownsUtilityFunctionKey(view, 2, &result) ||
        view->csbFmtownsUtilitySelectedChampion != 1 ||
        view->csbFmtownsUtilityEditCharacterIndex != 3) ++failures;
    view->csbFmtownsUtilityJapaneseActive = 1;
    view->csbFmtownsUtilityJapaneseEditorActive = 1;
    if (!M11_GameView_CsbFmtownsUtilityFunctionKey(view, 4, &result) ||
        view->csbFmtownsUtilitySelectedChampion != 1) ++failures;
    /* The synthetic editor has no raster. Undo still exchanges the source
     * portraits before its redraw reports that no raster is available. */
    view->csbFmtownsUtilityPortraitReceipt.source_bytes[1][0] = 0x19;
    if (!M11_GameView_CsbFmtownsUtilityFunctionKey(view, 6, &result) ||
        view->csbFmtownsUtilityPortraitReceipt.source_bytes[1][0] != 0x42 ||
        view->csbFmtownsUtilityUndoPortrait[0] != 0x19) ++failures;
    view->csbFmtownsUtilityGameSourceDialogActive = 1;
    result = M11_GAME_INPUT_REDRAW;
    if (!M11_GameView_CsbFmtownsUtilityFunctionKey(view, 5, &result) ||
        result != M11_GAME_INPUT_IGNORED || !view->csbFmtownsUtilityBound ||
        !view->csbFmtownsUtilityGameSourceDialogActive) ++failures;
    view->csbFmtownsUtilityGameSourceDialogActive = 0;
    view->csbFmtownsUtilityCsbDialogStage = 3;
    if (!M11_GameView_CsbFmtownsUtilityFunctionKey(view, 6, &result) ||
        result != M11_GAME_INPUT_IGNORED ||
        view->csbFmtownsUtilityCsbDialogStage != 3) ++failures;
    view->csbFmtownsUtilityCsbDialogStage = 0;
    if (M11_GameView_CsbFmtownsUtilityFunctionKey(view, 0, &result) ||
        M11_GameView_CsbFmtownsUtilityFunctionKey(view, 7, &result)) ++failures;
    /* No original SWITCHTW is installed in this fixture. Quit must release
     * the editor even when rebinding the source page cannot succeed. */
    if (!M11_GameView_CsbFmtownsUtilityFunctionKey(view, 5, &result) ||
        view->csbFmtownsUtilityBound || view->csbFmtownsUtilityJapaneseEditorActive)
        ++failures;
    free(profile);
    free(view);
    if (failures) fprintf(stderr, "F31 utility key mismatches: %u\n", failures);
    return failures ? 1 : 0;
}
