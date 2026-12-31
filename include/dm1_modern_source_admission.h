#ifndef DM1_MODERN_SOURCE_ADMISSION_H
#define DM1_MODERN_SOURCE_ADMISSION_H
#include "dm1_v1_pc34_program_identity.h"

/* The source-bound Modern renderer supports the PC 3.4 graphics.
 * The launch scanner authenticates this hash before passing it here. */
static inline int dm1_modern_source_admitted_pc34(const char *graphicsMd5)
{
    return dm1_v1_pc34_program(graphicsMd5);
}
#endif
