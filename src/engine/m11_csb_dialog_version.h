#ifndef M11_CSB_DIALOG_VERSION_H
#define M11_CSB_DIALOG_VERSION_H

#include <stddef.h>
#include "csb_v1_runtime_pc34_compat.h"

/* ReDMCSB DIALOG.C:F0427 selects the label at compile time. The
 * supported CSB media profiles select the corresponding engine build. */
static inline const char *m11_csb_dialog_version(CSB_V1_VariantId variant)
{
    switch (variant) {
    case CSB_V1_VARIANT_ST20_EN: return "V2.0";
    case CSB_V1_VARIANT_ST21_EN: return "V2.1";
    case CSB_V1_VARIANT_AMIGA31_EN:
    case CSB_V1_VARIANT_AMIGA31_MULTI:
    case CSB_V1_VARIANT_FMTOWNS_EN:
    case CSB_V1_VARIANT_FMTOWNS_JA: return "V3.1";
    case CSB_V1_VARIANT_AMIGA35_EN:
    case CSB_V1_VARIANT_AMIGA35_MULTI: return "V3.5";
    case CSB_V1_VARIANT_REFERENCE_I34_EN:
    case CSB_V1_VARIANT_REFERENCE_I34_MULTI: return "V3.4";
    default: return NULL;
    }
}

#endif
