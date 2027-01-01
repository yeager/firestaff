#ifndef FIRESTAFF_CSB_V22_GL_SCAN_H
#define FIRESTAFF_CSB_V22_GL_SCAN_H

#include <stddef.h>
#include <stdint.h>

/* Floor objects that Dungeon Master and Chaos Strikes Back share. DM1 Modern
 * colours its scanned models per vertex. This scene samples textures, so each
 * triangle gets its own patch in one small page. Items with fine surface
 * maps (dm1_modern_creature_skin.h) use the layout of those maps instead. */
#define CSB_V22_SCAN_TEXTURE_SIZE 512
/* Two triangles in each 9-texel cell, 14 cells in a quarter of the page. */
#define CSB_V22_SCAN_MAX_VERTICES (56 * 56 * 2 * 3)
/* The light of this scene on the colours of DM1 Modern's wall fittings. */
#define CSB_V22_FITTING_GAIN 0.7f
#define CSB_V22_SCAN_TEXTURE_BYTES \
    (CSB_V22_SCAN_TEXTURE_SIZE * CSB_V22_SCAN_TEXTURE_SIZE * 4)

typedef struct CSB_V22_Scan {
    /* The page formats of CSB_V22_Sculpt: sRGB with the glow in alpha, and
     * two slopes, occlusion and roughness. */
    uint8_t *color, *detail;
    float *vertices;     /* Position, uv and normal, resting on y = 0. */
    int vertex_count;
    int clear_from;      /* Clear glass from this vertex on, or 0. */
    float height, half_width; /* The width of wall fittings only. */
    int width;           /* The size of a page, or twice that. */
    unsigned metallic_bands; /* Quarters of the page that hold metal. */
    const void *source;  /* DM1's model, once this scan has been tried. */
    uint64_t texture_id; /* For the caller. */
} CSB_V22_Scan;

/* Armour of black steel and mithril shares graphics with plain steel. */
#define CSB_V22_SCAN_TONES 3

/* Loads once. Returns 0 when DM1 has no scanned model of the graphic. */
int csb_v22_scan_load(CSB_V22_Scan *scan, int type, int subtype, int native_graphic);
/* The same for one graphic's set of tones. Returns NULL when there is none. */
CSB_V22_Scan *csb_v22_scan_tone(CSB_V22_Scan scans[CSB_V22_SCAN_TONES], int type,
                                int subtype, int native_graphic);
/* The modelled wall fitting of a kind from dm1_modern_fittings.h. It is as
 * high as its graphic (1.0) around the middle, with the wall at z = 0. */
int csb_v22_scan_load_fitting(CSB_V22_Scan *scan, unsigned kind);
void csb_v22_scan_free(CSB_V22_Scan *scan);
/* Mirrors a placed or unplaced copy about x and keeps the face order. */
void csb_v22_scan_mirror(float *vertices, int vertex_count);

#endif
