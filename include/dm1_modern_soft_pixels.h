#ifndef FIRESTAFF_DM1_MODERN_SOFT_PIXELS_H
#define FIRESTAFF_DM1_MODERN_SOFT_PIXELS_H

#include <stdint.h>

/* Kinds of original pixels that no model or material replaces. */
enum { DM1_SOFT_NONE=0, DM1_SOFT_SHAPE=1, DM1_SOFT_SPARK=2, DM1_SOFT_GLOW=3, DM1_SOFT_BOLT=4 };

/* Draw the remaining original pixels of a 224 x 136 view over the Modern
 * scene. Shapes such as items, missiles and buttons get smooth outlines.
 * Sparks of a teleporter field (ReDMCSB DUNVIEW.C F0113) become points of
 * light, and the strokes of an energy door become lightning. The canvas must
 * already hold the scene below these pixels. It starts at the first view pixel
 * and has the given bytes per row. Colors holds RGB for each source pixel.
 * Returns the number of shape pixels that were computed again and not taken
 * from the previous call. */
int dm1_modern_soft_pixels_draw(uint8_t *canvas,int stride,int scale,
    const uint8_t *kinds,const uint8_t (*colors)[3]);

/* The same lightning for an energy door in a side band. Prepare takes a page
 * of 224 x 136 pixels, where DM1_SOFT_BOLT marks the strokes, and is cheap
 * when the page repeats. Add puts the light at x, y of that page on one RGB
 * pixel of the scene. */
void dm1_modern_bolts_prepare(const uint8_t *kinds,const uint8_t (*colors)[3]);
void dm1_modern_bolts_add(uint8_t *out,float x,float y);

/* Enlarge one bitmap of at most 224 x 136 the same way, for CSB Modern and
 * anything else that needs a texture. Pixels with alpha below 128 are empty.
 * The output is width*scale by height*scale RGBA8 with a smooth outline in
 * alpha. Returns zero without writing on invalid arguments. */
int dm1_modern_soft_bitmap(const uint8_t *rgba,int width,int height,int scale,uint8_t *output);

#endif
