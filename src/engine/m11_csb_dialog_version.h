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

/* DIALOG.C F0427, MEDIA718: C469 (one choice) and C471
 * (multiple choices) are centered 188-pixel zones in Amiga C696.
 * Handle the one-line case only. Longer or non-ASCII text keeps the
 * existing path until the native wrapping rules are implemented. */
static inline int m11_csb_draw_dialog_amiga_message(
    const M11_FontState *font, unsigned char *pixels, int width, int height,
    int viewport_x, int viewport_y, CSB_V1_VariantId variant,
    int choices, const char *text)
{
    size_t n = 0;
    int x, y;
    if (variant != CSB_V1_VARIANT_AMIGA31_EN &&
        variant != CSB_V1_VARIANT_AMIGA31_MULTI &&
        variant != CSB_V1_VARIANT_AMIGA35_EN &&
        variant != CSB_V1_VARIANT_AMIGA35_MULTI) return 0;
    if (!M11_Font_IsLoaded(font) || !pixels || !text || choices < 1 || choices > 4)
        return 0;
    while (text[n]) {
        unsigned char ch = (unsigned char)text[n];
        if (n >= 27 || ch < 32 || ch >= 128) return 0;
        ++n;
    }
    if (!n) return 0;
    /* F0645 width is 6*n-1. F0427 allows 188-(188>>3).
     * Its baseline is zone top + ((height-5)>>1) + 5;
     * F0644 starts the glyph at baseline-4. */
    x = viewport_x + ((224 - (int)(6 * n - 1)) >> 1);
    y = viewport_y + (choices == 1 ? 12 + ((73 - 5) >> 1) + 1
                                   : 14 + ((36 - 5) >> 1) + 1);
    for (size_t i = 0; i < n; ++i)
        m11_csb_amiga_draw_text_char(font, pixels, width, height,
            x + (int)i * 6, y, (unsigned char)text[i], 11u, 5, 1);
    return 1;
}

/* F0649 uses C463/C462/C464..C467, centered within the
 * C457/C456/C458..C461 button zones. The supplied center and top
 * are the resolved viewport coordinates of that native text zone.
 * Keyboard focus is a host affordance; retain its existing yellow. */
static inline int m11_csb_draw_dialog_amiga_choice(
    const M11_FontState *font, unsigned char *pixels, int width, int height,
    int center_x, int top_y, int button_width, CSB_V1_VariantId variant,
    const char *text, int focused)
{
    size_t n = 0;
    if (variant != CSB_V1_VARIANT_AMIGA31_EN &&
        variant != CSB_V1_VARIANT_AMIGA31_MULTI &&
        variant != CSB_V1_VARIANT_AMIGA35_EN &&
        variant != CSB_V1_VARIANT_AMIGA35_MULTI) return 0;
    if (!M11_Font_IsLoaded(font) || !pixels || !text || button_width < 1)
        return 0;
    while (text[n]) {
        unsigned char ch = (unsigned char)text[n];
        if (ch < 32 || ch >= 128 || n >= (size_t)button_width / 6u)
            return 0;
        ++n;
    }
    if (!n) return 0;
    for (size_t i = 0; i < n; ++i)
        m11_csb_amiga_draw_text_char(font, pixels, width, height,
            center_x - (int)n * 3 + (int)i * 6, top_y,
            (unsigned char)text[i], focused ? 11u : 9u, 5, 1);
    return 1;
}

#endif
