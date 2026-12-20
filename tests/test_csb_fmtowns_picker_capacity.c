/* F31 CEDT013.C F7152 asks F7316 for up to 200 file names. */
#include "csb_v1_fmtowns_utility_render.h"
#include "m11_game_view.h"

#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    CSB_V1_FmtownsUtilityPortraitCatalog *catalog = calloc(1, sizeof(*catalog));
    CSB_V1_FmtownsUtilityFilePicker picker;
    int command = 0, index = -1, ok;
    unsigned int i;
    if (!catalog) return 1;
    catalog->valid = 1;
    for (i = 0; i < 200u && i < CSB_V1_FMTOWNS_UTILITY_PORTRAIT_CATALOG_CAPACITY; ++i) {
        snprintf(catalog->entries[i].filename, sizeof(catalog->entries[i].filename),
                 "P%03u.CMP", i);
        catalog->entries[i].portrait.valid = 1;
        ++catalog->entry_count;
    }
    ok = catalog->entry_count == 200u &&
         csb_v1_fmtowns_utility_file_picker_open(catalog, 0u, &picker);
    for (i = 0; ok && i < 191u; ++i)
        ok = csb_v1_fmtowns_utility_file_picker_input(
                 &picker, 140, 120, &command, &index) &&
             command == CSB_V1_FMTOWNS_FILE_PICKER_DOWN;
    ok = ok && picker.first_index == 191u &&
         csb_v1_fmtowns_utility_file_picker_input(&picker, 140, 120, &command, &index) &&
         picker.first_index == 191u &&
         csb_v1_fmtowns_utility_file_picker_input(&picker, 80, 130, &command, &index) &&
         command == CSB_V1_FMTOWNS_FILE_PICKER_FILE_LIST && index == 199;
    /* F7084 waits for a VBlank while an arrow remains pressed. */
    ok = ok && csb_v1_fmtowns_utility_file_picker_open(catalog, 0u, &picker) &&
         csb_v1_fmtowns_utility_file_picker_input(
             &picker, 140, 115, &command, &index) &&
         command == CSB_V1_FMTOWNS_FILE_PICKER_DOWN && picker.first_index == 1u;
    if (ok) {
        picker.hold_command = command;
        ok = !csb_v1_fmtowns_utility_file_picker_hold_advance(&picker, 16u) &&
             csb_v1_fmtowns_utility_file_picker_hold_advance(&picker, 1u) &&
             picker.first_index == 2u &&
             csb_v1_fmtowns_utility_file_picker_hold_advance(&picker, 5000u) &&
             picker.first_index == 191u &&
             !csb_v1_fmtowns_utility_file_picker_hold_advance(&picker, 1000u);
        picker.hold_command = CSB_V1_FMTOWNS_FILE_PICKER_UP;
        ok = ok && csb_v1_fmtowns_utility_file_picker_hold_advance(&picker, 17u) &&
             picker.first_index == 190u;
        picker.hold_command = 0;
        ok = ok && !csb_v1_fmtowns_utility_file_picker_hold_advance(&picker, 1000u);
    }
    /* Exercise host input ownership without requiring original media. */
    if (ok) {
        M11_GameViewState *view = calloc(1u, sizeof(*view));
        if (!view) ok = 0;
        else {
            view->active = 1;
            view->sourceKind = M11_GAME_SOURCE_CSB_BOOT;
            view->csbFmtownsUtilityBound = 1;
            view->csbFmtownsUtilityFilePickerActive = 1;
            view->csbFmtownsUtilityJapaneseEditorActive = 1;
            view->csbFmtownsUtilityFilePicker.hold_command =
                CSB_V1_FMTOWNS_FILE_PICKER_UP;
            (void)M11_GameView_HandlePointerMove(view, 303, 197);
            ok = view->csbFmtownsUtilityFilePicker.hold_command ==
                CSB_V1_FMTOWNS_FILE_PICKER_UP;
            (void)M11_GameView_HandlePointerMove(view, 304, 197);
            ok = ok && !view->csbFmtownsUtilityFilePicker.hold_command;
            view->csbFmtownsUtilityFilePicker.hold_command =
                CSB_V1_FMTOWNS_FILE_PICKER_DOWN;
            view->csbFmtownsUtilityFilePicker.hold_vblank_phase = 123u;
            M11_GameView_SetPauseReason(view, M11_GAME_PAUSE_REASON_FOCUS, 1);
            ok = ok && !view->csbFmtownsUtilityFilePicker.hold_command &&
                !view->csbFmtownsUtilityFilePicker.hold_vblank_phase;
            M11_GameView_SetPauseReason(view, M11_GAME_PAUSE_REASON_FOCUS, 0);
            free(view);
        }
    }
    free(catalog);
    if (!ok) fputs("F31 picker capacity, hold timing or host input ownership failed\n", stderr);
    return ok ? 0 : 1;
}
