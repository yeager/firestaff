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

static inline int m11_draw_dialog_version_text(
    const M11_FontState *font, unsigned char *pixels, int width, int height,
    int viewport_x, int viewport_y, CSB_V1_VariantId variant,
    const char *version)
{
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

static inline int m11_csb_draw_dialog_version(
    const M11_FontState *font, unsigned char *pixels, int width, int height,
    int viewport_x, int viewport_y, CSB_V1_VariantId variant)
{
    return m11_draw_dialog_version_text(font, pixels, width, height,
        viewport_x, viewport_y, variant, m11_csb_dialog_version(variant));
}

static inline int m11_csb_dialog_amiga(CSB_V1_VariantId variant)
{
    return variant == CSB_V1_VARIANT_AMIGA31_EN ||
        variant == CSB_V1_VARIANT_AMIGA31_MULTI ||
        variant == CSB_V1_VARIANT_AMIGA35_EN ||
        variant == CSB_V1_VARIANT_AMIGA35_MULTI;
}

static inline int m11_csb_dialog_atari(CSB_V1_VariantId variant)
{
    return variant == CSB_V1_VARIANT_ST20_EN ||
        variant == CSB_V1_VARIANT_ST21_EN;
}

static inline int m11_csb_dialog_native(CSB_V1_VariantId variant)
{
    return m11_csb_dialog_amiga(variant) || m11_csb_dialog_atari(variant) ||
        variant == CSB_V1_VARIANT_FMTOWNS_EN ||
        variant == CSB_V1_VARIANT_FMTOWNS_JA ||
        variant == CSB_V1_VARIANT_REFERENCE_I34_EN ||
        variant == CSB_V1_VARIANT_REFERENCE_I34_MULTI;
}

/* Choices and the second message are white on PC 3.4 and gold elsewhere. */
static inline unsigned char m11_csb_dialog_color(CSB_V1_VariantId variant)
{
    return variant == CSB_V1_VARIANT_REFERENCE_I34_EN ||
        variant == CSB_V1_VARIANT_REFERENCE_I34_MULTI ? 15u : 9u;
}

static inline void m11_csb_dialog_print(
    const M11_FontState *font, unsigned char *pixels, int width, int height,
    int x, int y, CSB_V1_VariantId variant, const char *text, size_t n,
    unsigned char color)
{
    for (size_t i = 0; i < n; ++i, x += 6) {
        if (m11_csb_dialog_amiga(variant))
            m11_csb_amiga_draw_text_char(font, pixels, width, height, x, y,
                (unsigned char)text[i], color, 5, 1);
        else
            M11_Font_DrawChar(font, pixels, width, height, x, y,
                (unsigned char)text[i], color, 5, 1);
    }
}

/* Length of plain ASCII text, or 0 when the native font lacks a glyph. */
static inline size_t m11_csb_dialog_length(const char *text)
{
    size_t n = 0;
    if (!text) return 0;
    for (; text[n]; ++n)
        if ((unsigned char)text[n] < 32 || (unsigned char)text[n] >= 128)
            return 0;
    return n;
}

/* One dialog message on one or two lines. F0427 takes two: the first is
 * yellow, the second (disk and quit prompts) has the color of the choices.
 * Atari ST (S20E/S21E): F0426 splits above 30 characters, at the first space
 * from the middle on. F0427 centers around x 113, baseline 29 or 21 and 29.
 * MEDIA720: C469 (one choice) and C471 (multiple choices) are centered
 * 188-pixel zones. A line may use 188-(188>>3) pixels; F0646 then splits at
 * the last space within the text width less an eighth. F0644 starts the
 * glyph at baseline-4. Text that does not fit in two lines is refused. */
static inline int m11_csb_draw_dialog_message(
    const M11_FontState *font, unsigned char *pixels, int width, int height,
    int viewport_x, int viewport_y, CSB_V1_VariantId variant,
    int choices, const char *text, int second)
{
    size_t n = m11_csb_dialog_length(text), split = 0;
    int text_width = 6 * (int)n - 1, x, y;
    const unsigned char color = second ? m11_csb_dialog_color(variant) : 11u;
    if (!m11_csb_dialog_native(variant) || !M11_Font_IsLoaded(font) ||
        !pixels || !n || choices < 1 || choices > 4) return 0;
    if (m11_csb_dialog_atari(variant)) {
        y = viewport_y + 29 - 4;
        if (n > 30) {
            for (split = n >> 1; split < n && text[split] != ' ';) ++split;
            if (split == n || split * 6 > 224) return 0;
            y -= 8;
        }
    } else {
        int zone_y = choices == 1 ? 12 : 14, zone_height = choices == 1 ? 73 : 36;
        if (text_width > 165) {
            int limit = text_width - (text_width >> 3);
            if (limit > 188) limit = 188;
            for (size_t i = 0; i < n && ((int)i + 1) * 6 < limit; ++i)
                if (text[i] == ' ') split = i;
            if (!split) return 0;
        }
        /* F0427 counts five glyph rows and two spacing rows per line. */
        y = viewport_y + zone_y +
            ((zone_height - (split ? 12 : 5)) >> 1) + 1;
    }
    if (split) {
        x = m11_csb_dialog_atari(variant) ? 113 - (int)split * 3
                                          : (224 - (6 * (int)split - 1)) >> 1;
        m11_csb_dialog_print(font, pixels, width, height, viewport_x + x, y,
                             variant, text, split, color);
        text += split + 1;
        n -= split + 1;
        y += 8;
        /* F0427 subtracts the first line and one pixel, not the space. */
        text_width -= 6 * (int)split - 1 + 2;
    }
    if (n * 6 > 224) return 0;
    x = m11_csb_dialog_atari(variant) ? 113 - (int)n * 3
                                      : (224 - text_width) >> 1;
    m11_csb_dialog_print(font, pixels, width, height, viewport_x + x, y,
                         variant, text, n, color);
    return 1;
}

/* F0425 (Atari ST) and F0649 (MEDIA720) center the label in its button, at
 * the same place. The supplied center and top are the resolved viewport
 * coordinates of that text zone. Keyboard focus is a host affordance; it
 * keeps its existing yellow. */
static inline int m11_csb_draw_dialog_choice(
    const M11_FontState *font, unsigned char *pixels, int width, int height,
    int center_x, int top_y, int button_width, CSB_V1_VariantId variant,
    const char *text, int focused)
{
    size_t n = m11_csb_dialog_length(text);
    if (!m11_csb_dialog_native(variant) || !M11_Font_IsLoaded(font) ||
        !pixels || !n || button_width < 1 || n > (size_t)button_width / 6u)
        return 0;
    m11_csb_dialog_print(font, pixels, width, height, center_x - (int)n * 3,
                         top_y, variant, text, n,
                         focused ? 11u : m11_csb_dialog_color(variant));
    return 1;
}

#endif
