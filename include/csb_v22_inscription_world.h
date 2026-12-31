#ifndef FIRESTAFF_CSB_V22_INSCRIPTION_WORLD_H
#define FIRESTAFF_CSB_V22_INSCRIPTION_WORLD_H

#include "csb_v1_boot.h"
#include "csb_v1_inscription_presentation.h"
#include "csb_v22_wall_ornament_world.h"
#include "csb_v22_wide_cells.h"

enum { CSB_V22_INSCRIPTION_WIDTH=224, CSB_V22_INSCRIPTION_HEIGHT=136,
       CSB_V22_INSCRIPTION_CLEAR=255 };

typedef struct CSB_V22_InscriptionWorld {
    /* Native viewport-local indexed raster. CLEAR is transparent; 0..15
     * are source palette indices. UVs address this complete raster. */
    uint8_t pixels[CSB_V22_INSCRIPTION_WIDTH * CSB_V22_INSCRIPTION_HEIGHT];
    int left, top, right, bottom; /* pixel edges, right/bottom exclusive */
    uint16_t text_thing;
    float position[4][3], uv[4][2], q[4]; /* TL, TR, BR, BL */
} CSB_V22_InscriptionWorld;

/* F31 DUNVIEW.C F0107 draws readable text only on D1C's front wall.
 * For lateral cells, translate that source plane by whole squares. The
 * caller must establish front-face visibility and occlusion and clip to the
 * wall face. This does not draw the separate unreadable M615 plaque.
 *
 * EN font is decoded GRAPHICS.DAT M648 (258), indexed width x 8, stride
 * font_width. JA font is raw M653 (item 695), 768 bytes, and the caller
 * supplies the native EGB glyph provider and M615 front plaque width.
 * Layout is the selected F31 C696. No localization is applied. Return zero
 * for absent, unsupported or invalid content, leaving output unchanged. */
int csb_v22_inscription_world_build(
    const CSB_V1_BootProfile *profile, const CSB_V22_WideCell *cell,
    const uint8_t *font, size_t font_size, int font_width, int plaque_width,
    CSB_V1_F31JGlyphProvider glyph_provider, void *glyph_context,
    CSB_V22_InscriptionWorld *output);

/* The same text on any visible wall face one to three squares away. F0107
 * shows the unreadable plaque there. Modern's carved stone shows the text as
 * the party would see it from the square in front of the face. The edges get
 * a margin of two pixels for a smooth outline, and q is one. */
int csb_v22_inscription_face_build(
    const CSB_V1_BootProfile *profile, const CSB_V22_WideCell *cell,
    CSB_V22_WallOrnamentFace face,
    const uint8_t *font, size_t font_size, int font_width, int plaque_width,
    CSB_V1_F31JGlyphProvider glyph_provider, void *glyph_context,
    CSB_V22_InscriptionWorld *output);

#endif
