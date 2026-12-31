#ifndef DM1_V1_PC34_PROGRAM_IDENTITY_H
#define DM1_V1_PC34_PROGRAM_IDENTITY_H
#include <string.h>

/* PC 3.4 English (I34E) and PC 3.4 multilingual (I34M) are one program.
 * ReDMCSB differs only in the texts and the choice of dungeon file, and the
 * first 713 items of the two GRAPHICS.DAT files are the same except 694, 699
 * and 700. Both run the same events, input queue, screens and Modern models. */
static inline int dm1_v1_pc34_program(const char *graphicsMd5)
{
    return graphicsMd5 &&
        (!strcmp(graphicsMd5, "fa6b1aa29e191418713bf2cda93d962e") ||
         !strcmp(graphicsMd5, "f934d97e43e1ba6e5159839acbcd0611"));
}
#endif
