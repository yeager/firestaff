/* F31 CEDT013.C F7152 asks F7316 for up to 200 file names. */
#include "csb_v1_fmtowns_utility_render.h"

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
    free(catalog);
    if (!ok) fputs("F31 picker cannot select the last source-supported entry\n", stderr);
    return ok ? 0 : 1;
}
