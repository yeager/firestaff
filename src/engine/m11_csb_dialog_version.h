#ifndef M11_CSB_DIALOG_VERSION_H
#define M11_CSB_DIALOG_VERSION_H

#include <stddef.h>
#include "csb_v1_runtime_pc34_compat.h"
#include "font_m11.h"
#include "m11_csb_amiga_text.h"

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

/* DIALOG.C loads C000, while C017 is the inventory. C450 in COORD.C
 * is (192,7) relative to the viewport. TEXT.C/TEXT2.C place the
 * six-row opaque M653 cells at baseline minus four. */
enum { M11_CSB_DIALOG_BOX_GRAPHIC = 0 };

static inline int m11_csb_draw_dialog_version(
    const M11_FontState *font, unsigned char *pixels, int width, int height,
    int viewport_x, int viewport_y, CSB_V1_VariantId variant)
{
    const char *version = m11_csb_dialog_version(variant);
    int x = viewport_x + 192;
    int y = viewport_y + 7 - 4;
    if (!version || !M11_Font_IsLoaded(font) || !pixels) return 0;
    for (; *version; ++version, x += 6) {
        if (variant == CSB_V1_VARIANT_AMIGA31_EN ||
            variant == CSB_V1_VARIANT_AMIGA31_MULTI ||
            variant == CSB_V1_VARIANT_AMIGA35_EN ||
            variant == CSB_V1_VARIANT_AMIGA35_MULTI)
            m11_csb_amiga_draw_text_char(font, pixels, width, height, x, y,
                                         (unsigned char)*version, 2u, 1, 1);
        else
            M11_Font_DrawChar(font, pixels, width, height, x, y,
                              (unsigned char)*version, 2u, 1, 1);
    }
    return 1;
}

#endif
