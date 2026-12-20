#ifndef CSB_V1_AMIGA_TITL_DAT_H
#define CSB_V1_AMIGA_TITL_DAT_H

#include <stddef.h>
#include <stdint.h>
#include "csb_v1_amiga_grf1.h"


#ifdef __cplusplus
extern "C" {
#endif

/* CSB Amiga TITL.DAT title-animation schedule.
 *
 * TITL.DAT is an ANIM stream, not a GRAPHICS.DAT item.  The verified Amiga
 * 3.1 EN/FR/GE catalogue has one 320x200 4-bit encoded image followed by
 * 31 delta layers.  Their display durations are vertical blanks and must be
 * retained exactly; a renderer may not replace this with a generic timer.
 *
 * Source references:
 *   Greatstone, CSB Amiga 3.1 EN/FR/GE TITL.DAT catalogue:
 *   http://greatstone.free.fr/dm/db_data/csb_amiga_31_enfrge_originala/titl.dat/titl.dat.html
 *   ReDMCSB APPA.C:51-53 loads SWSH then passes FTL_TITL to ANIM.
 */

#define CSB_V1_AMIGA_TITL_WIDTH                 CSB_V1_AMIGA_GRF1_WIDTH
#define CSB_V1_AMIGA_TITL_HEIGHT                CSB_V1_AMIGA_GRF1_HEIGHT
#define CSB_V1_AMIGA_TITL_BIT_DEPTH               4u
#define CSB_V1_AMIGA_TITL_DELTA_COUNT            31u
#define CSB_V1_AMIGA_TITL_FRAME_COUNT            32u

/* APPB.FTL embeds A31M's language-selection screen.  These offsets are
 * source addresses in the authenticated executable: SWITCHDA.C:619-718. */
#define CSB_V1_AMIGA_APPB_SELECTION_PALETTE_OFFSET 0x09au
#define CSB_V1_AMIGA_APPB_SELECTION_BITMAP_OFFSET  0x0d8u
#define CSB_V1_AMIGA_APPB_SELECTION_END_OFFSET     0x0db2u

typedef struct {
    uint16_t width;
    uint16_t height;
    uint16_t bit_depth;
    uint16_t initial_duration_vbl;
    uint16_t delta_durations_vbl[CSB_V1_AMIGA_TITL_DELTA_COUNT];
    uint16_t delta_count;
    uint32_t total_duration_vbl;
} CSB_V1_AmigaTitlSchedule;

/* ReDMCSB ANIM.C F1181 PL_DATA: one 16-bit colour count followed by indexed
 * 8-bit RGB components. Values are the original four-bit Amiga components. */
typedef struct {
    uint8_t rgb4[16][3];
    uint16_t color_count;
} CSB_V1_AmigaTitlPalette;

typedef CSB_V1_AmigaGrf1FrameReceipt CSB_V1_AmigaTitlFrameReceipt;
typedef CSB_V1_AmigaGrf1DeltaReceipt CSB_V1_AmigaTitlDeltaReceipt;

typedef struct {
    uint8_t rgb4[16][3];
    uint16_t width;
    uint16_t height;
    size_t source_bytes_consumed;
} CSB_V1_AmigaAppbSelectionReceipt;

/* Decode the strict AN/PL/EN/DL.../DO record envelope and its real VBL
 * schedule.  Image and delta payloads stay opaque here; their decompression
 * belongs to the renderer once the IMGA delta operation is source-locked. */
int csb_v1_amiga_titl_dat_decode(const uint8_t *data, size_t size,
                                 CSB_V1_AmigaTitlSchedule *out);

/* Decode TITL.DAT's real PL step. The caller receives only the encoded
 * source components; applying them to a display remains the renderer's job. */
int csb_v1_amiga_titl_dat_decode_palette(const uint8_t *data, size_t size,
                                         CSB_V1_AmigaTitlPalette *out);

/* Decode the first EN frame through the Amiga GRF1 command stream. ReDMCSB
 * ANIM.C F1204 calls GRF1_05 directly after the attribute word. */
int csb_v1_amiga_titl_dat_decode_initial_frame(
    const uint8_t *data, size_t size, uint8_t *indexed_pixels,
    size_t indexed_pixel_capacity, CSB_V1_AmigaTitlFrameReceipt *out);

/* Apply one real DL layer to the preceding indexed frame. ANIM.C F1205
 * blits the displayed image to the draw buffer before GRF1_05 expands a DL,
 * which is equivalent to this in-place update for the final indexed image. */
int csb_v1_amiga_titl_dat_apply_delta(
    const uint8_t *data, size_t size, uint16_t delta_index,
    uint8_t *indexed_pixels, size_t indexed_pixel_capacity,
    CSB_V1_AmigaTitlDeltaReceipt *out);

/* APPB is cleared before GRF1_05 draws its selection art. Its long-form
 * transparent command is owned by EXPAND.C F0466 @Tloc_10E56, unlike the
 * shorter TITL EN stream. The function does not choose a language. */
int csb_v1_amiga_appb_decode_language_selection(
    const uint8_t *data, size_t size, uint8_t *indexed_pixels,
    size_t indexed_pixel_capacity, CSB_V1_AmigaAppbSelectionReceipt *out);

/* Amiga 3.5 multilingual APPB is a separate C08_LANG executable.  Its
 * G3300 palette and G3301 320x200 graphic are embedded at their original
 * program offsets; EXPAND.C F0466 decodes the latter. */
int csb_v1_amiga_a35m_appb_decode_language_selection(
    const uint8_t *data, size_t size, uint8_t *indexed_pixels,
    size_t indexed_pixel_capacity, CSB_V1_AmigaAppbSelectionReceipt *out);

/* Apply the selected native APPB option bitmap to the existing selection
 * page. The caller must authenticate the corresponding APPB.FTL first. */
int csb_v1_amiga_appb_blit_language_choice(
    const uint8_t *data, size_t size, int a35m, unsigned int language_index,
    uint8_t *pixels, size_t capacity);

#ifdef __cplusplus
}
#endif

#endif /* CSB_V1_AMIGA_TITL_DAT_H */
