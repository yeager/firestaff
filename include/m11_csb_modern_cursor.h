#ifndef FIRESTAFF_M11_CSB_MODERN_CURSOR_H
#define FIRESTAFF_M11_CSB_MODERN_CURSOR_H

#include <stddef.h>
#include <stdint.h>

/* A cursor such as the carried object of ReDMCSB IO.C F0702: 18 x 18 color
 * indices. The caller marks empty pixels as CLEAR. */
#define M11_CSB_CURSOR_SIDE 18
#define M11_CSB_CURSOR_MAX_SCALE 12
#define M11_CSB_CURSOR_CLEAR 0xffu

/* Tell which 16 x 16 icon the pointer carries, as color indices with 12 for
 * empty. A cursor built from it then gets the same lit icon as the inventory.
 * NULL forgets it. */
void M11_CsbModernCursorNoteObject(int number, const uint8_t icon[16 * 16]);

/* Enlarge the icon as DM1 Modern does, to 18*scale pixels in width and
 * height. Returns RGBA with straight alpha, or NULL.
 * The image is borrowed until the next call and kept while nothing changes. */
const uint8_t *M11_CsbModernCursorImage(
    const uint8_t pixels[M11_CSB_CURSOR_SIDE * M11_CSB_CURSOR_SIDE],
    const uint8_t palette_rgb6[256][3], int scale);

/* The same for an object whose number in m11_modern_item_pictures.h is known.
 * Without a picture it enlarges the pixels that `drawn` marks. */
const uint8_t *M11_ModernPointerPicture(int number,
    const uint8_t pixels[M11_CSB_CURSOR_SIDE * M11_CSB_CURSOR_SIDE],
    const uint8_t drawn[M11_CSB_CURSOR_SIDE * M11_CSB_CURSOR_SIDE],
    const uint8_t palette_rgb6[256][3], int scale);

/* Draw the image over a finished picture. Parts outside it are cut. Strides
 * count elements. The HDR forms hold linear light. */
void M11_CsbModernCursorBlend(const uint8_t *image, int side, int left, int top,
    uint8_t *rgba, int width, int height, size_t stride);
void M11_CsbModernCursorBlendHdr(const uint8_t *image, int side, int left, int top,
    float *rgba, int width, int height, size_t stride);
void M11_CsbModernCursorBlendHdrHalf(const uint8_t *image, int side, int left, int top,
    uint16_t *rgba, int width, int height, size_t stride);

#endif
