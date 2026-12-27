#ifndef DM1_MODERN_SOURCE_ADMISSION_H
#define DM1_MODERN_SOURCE_ADMISSION_H
#include <string.h>

/* The source-bound Modern renderer currently supports I34E graphics.
 * The launch scanner authenticates this hash before passing it here. */
static inline int dm1_modern_source_admitted_pc34(const char *graphicsMd5)
{
    return graphicsMd5 && strcmp(graphicsMd5,
        "fa6b1aa29e191418713bf2cda93d962e") == 0;
}
#endif
