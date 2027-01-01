#include "m11_csb_modern_cursor.h"
#include "csb_v22_half.h"
#include "dm1_modern_soft_pixels.h"
#include "m11_modern_hud_scaler.h"
#include "m11_modern_icon.h"
#include "m11_modern_item_pictures.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

enum { SIDE = M11_CSB_CURSOR_SIDE };

static uint8_t carried[16 * 16];
static int carried_known, carried_number;

void M11_CsbModernCursorNoteObject(int number, const uint8_t icon[16 * 16])
{
    carried_number = number;
    carried_known = icon != NULL;
    if (icon) memcpy(carried, icon, sizeof(carried));
}

/* Whether this is the pointer that IO.C F0702 builds from the noted icon:
 * the object over its own shadow, two pixels down and to the right. */
static int shows_carried(const uint8_t pixels[SIDE * SIDE])
{
    if (!carried_known || !m11_modern_hud_smooth_enabled()) return 0;
    for (int y = 0; y < 16; ++y) for (int x = 0; x < 16; ++x)
        if (carried[y * 16 + x] != 12 && pixels[y * SIDE + x] != carried[y * 16 + x]) return 0;
    return 1;
}

/* Average the samples of a picture that fall on one pixel. Returns the sum of
 * their opacities, out of n * n * 255. */
static int sample(const uint8_t *picture, int x, int y, int side, int n, int sum[3])
{
    enum { N = M11_MODERN_ICON_SIDE };
    int alpha = 0;
    sum[0] = sum[1] = sum[2] = 0;
    for (int k = 0; k < n * n; ++k) {
        const int sx = (2 * n * x + 2 * (k % n) + 1) * N / (2 * n * side);
        const int sy = (2 * n * y + 2 * (k / n) + 1) * N / (2 * n * side);
        const uint8_t *from = picture + 4 * (sy * N + sx);
        for (int c = 0; c < 3; ++c) sum[c] += from[c] * from[3];
        alpha += from[3];
    }
    return alpha;
}

/* Lay the lit object over its enlarged shadow. A rendered picture throws the
 * shadow of its own outline, with half the light, two icon pixels away. */
static int add_lit_object(uint8_t *image, int number, const uint8_t colors[256][3], int scale)
{
    enum { N = M11_MODERN_ICON_SIDE };
    const int side = 16 * scale, n = scale < 6 ? 12 / (scale < 2 ? 2 : scale) : 2;
    const uint8_t *picture = m11_modern_item_picture(number);
    uint8_t *lit = picture ? NULL : malloc(N * N * 4);
    int sum[3];
    if (picture) {
        memset(image, 0, (size_t)SIDE * SIDE * scale * scale * 4u);
        for (int y = 0; y < side; ++y) for (int x = 0; x < side; ++x)
            image[(((size_t)(y + 2 * scale) * SIDE * scale) + x + 2 * scale) * 4u + 3] =
                (uint8_t)(sample(picture, x, y, side, n, sum) / (2 * n * n));
    } else {
        if (!lit || !m11_modern_icon_draw(carried, 12, colors, lit)) { free(lit); return 0; }
        picture = lit;
    }
    for (int y = 0; y < side; ++y) for (int x = 0; x < side; ++x) {
        uint8_t *to = image + ((size_t)y * SIDE * scale + x) * 4u;
        const int alpha = sample(picture, x, y, side, n, sum);
        /* The shadow is black, so only its opacity counts. */
        const int all = alpha * 255 + (n * n * 255 - alpha) * to[3];
        if (!all) continue;
        for (int c = 0; c < 3; ++c) to[c] = (uint8_t)(sum[c] * 255 / all);
        to[3] = (uint8_t)(all / (n * n * 255));
    }
    free(lit);
    return 1;
}

const uint8_t *M11_CsbModernCursorImage(const uint8_t pixels[SIDE * SIDE],
    const uint8_t palette[256][3], int scale)
{
    static uint8_t *image, last[SIDE * SIDE], colors[256][3];
    static int last_scale, last_number;
    uint8_t rgba[SIDE * SIDE][4];
    if (!pixels || !palette || scale < 1 || scale > M11_CSB_CURSOR_MAX_SCALE) return NULL;
    if (image && last_scale == scale && last_number == carried_number && !memcmp(last, pixels, sizeof(last)) &&
        !memcmp(colors, palette, sizeof(colors))) return image;
    uint8_t *next = realloc(image, (size_t)SIDE * SIDE * scale * scale * 4u);
    if (!next) return NULL;
    image = next;
    last_scale = 0;
    for (int i = 0; i < SIDE * SIDE; ++i) {
        const uint8_t *c = palette[pixels[i]];
        for (int k = 0; k < 3; ++k) rgba[i][k] = (uint8_t)(c[k] << 2 | c[k] >> 4);
        rgba[i][3] = pixels[i] == M11_CSB_CURSOR_CLEAR ? 0 : 255;
    }
    const int lit = shows_carried(pixels);
    if (lit) {
        memset(rgba, 0, sizeof(rgba));
        for (int y = 0; y < 16; ++y) for (int x = 0; x < 16; ++x)
            if (carried[y * 16 + x] != 12) rgba[(y + 2) * SIDE + x + 2][3] = 255;
    }
    if (!dm1_modern_soft_bitmap(rgba[0], SIDE, SIDE, scale, image)) return NULL;
    if (lit) {
        /* Half the light reaches the ground below, as in DM1 Modern. */
        for (size_t i = 3; i < (size_t)SIDE * SIDE * scale * scale * 4u; i += 4) image[i] /= 2;
        uint8_t wide[256][3];
        for (int i = 0; i < 256; ++i) for (int k = 0; k < 3; ++k)
            wide[i][k] = (uint8_t)(palette[i][k] << 2 | palette[i][k] >> 4);
        if (!add_lit_object(image, carried_number, (const uint8_t (*)[3])wide, scale)) return NULL;
    }
    last_scale = scale;
    last_number = carried_number;
    memcpy(last, pixels, sizeof(last));
    memcpy(colors, palette, sizeof(colors));
    return image;
}

const uint8_t *M11_ModernPointerPicture(int number, const uint8_t pixels[SIDE * SIDE],
    const uint8_t drawn[SIDE * SIDE], const uint8_t palette[256][3], int scale)
{
    static uint8_t *image;
    static int last_scale, last_number;
    uint8_t rgba[SIDE * SIDE][4];
    if (!pixels || !drawn || !palette || scale < 1 || scale > M11_CSB_CURSOR_MAX_SCALE) return NULL;
    const int known = m11_modern_item_picture(number) != NULL;
    if (known && image && last_scale == scale && last_number == number) return image;
    uint8_t *next = realloc(image, (size_t)SIDE * SIDE * scale * scale * 4u);
    if (!next) return NULL;
    image = next;
    last_scale = 0;
    if (known) {
        if (!add_lit_object(image, number, NULL, scale)) return NULL;
        last_scale = scale;
        last_number = number;
        return image;
    }
    for (int i = 0; i < SIDE * SIDE; ++i) {
        const uint8_t *c = palette[pixels[i]];
        for (int k = 0; k < 3; ++k) rgba[i][k] = (uint8_t)(c[k] << 2 | c[k] >> 4);
        rgba[i][3] = drawn[i] ? 255 : 0;
    }
    return dm1_modern_soft_bitmap(rgba[0], SIDE, SIDE, scale, image) ? image : NULL;
}

/* Cut the image to the picture. Returns zero when nothing remains. */
static int cut(int side, int left, int top, int width, int height,
               int *x0, int *y0, int *x1, int *y1)
{
    *x0 = left < 0 ? -left : 0;
    *y0 = top < 0 ? -top : 0;
    *x1 = left > width - side ? width - left : side;
    *y1 = top > height - side ? height - top : side;
    return *x1 > *x0 && *y1 > *y0;
}

static float linear(uint8_t value)
{
    const float s = value / 255.0f;
    return s <= 0.04045f ? s / 12.92f : powf((s + 0.055f) / 1.055f, 2.4f);
}

void M11_CsbModernCursorBlend(const uint8_t *image, int side, int left, int top,
    uint8_t *rgba, int width, int height, size_t stride)
{
    int x0, y0, x1, y1;
    if (!image || !rgba || !cut(side, left, top, width, height, &x0, &y0, &x1, &y1)) return;
    for (int y = y0; y < y1; ++y) for (int x = x0; x < x1; ++x) {
        const uint8_t *s = image + ((size_t)y * side + x) * 4u;
        uint8_t *d = rgba + (size_t)(top + y) * stride + (size_t)(left + x) * 4u;
        for (int c = 0; c < 3; ++c)
            d[c] = (uint8_t)((s[c] * s[3] + d[c] * (255 - s[3]) + 127) / 255);
    }
}

void M11_CsbModernCursorBlendHdr(const uint8_t *image, int side, int left, int top,
    float *rgba, int width, int height, size_t stride)
{
    int x0, y0, x1, y1;
    if (!image || !rgba || !cut(side, left, top, width, height, &x0, &y0, &x1, &y1)) return;
    for (int y = y0; y < y1; ++y) for (int x = x0; x < x1; ++x) {
        const uint8_t *s = image + ((size_t)y * side + x) * 4u;
        float *d = rgba + (size_t)(top + y) * stride + (size_t)(left + x) * 4u;
        const float a = s[3] / 255.0f;
        if (s[3]) for (int c = 0; c < 3; ++c) d[c] += (linear(s[c]) - d[c]) * a;
    }
}

void M11_CsbModernCursorBlendHdrHalf(const uint8_t *image, int side, int left, int top,
    uint16_t *rgba, int width, int height, size_t stride)
{
    int x0, y0, x1, y1;
    if (!image || !rgba || !cut(side, left, top, width, height, &x0, &y0, &x1, &y1)) return;
    for (int y = y0; y < y1; ++y) for (int x = x0; x < x1; ++x) {
        const uint8_t *s = image + ((size_t)y * side + x) * 4u;
        uint16_t *d = rgba + (size_t)(top + y) * stride + (size_t)(left + x) * 4u;
        const float a = s[3] / 255.0f;
        if (s[3]) for (int c = 0; c < 3; ++c) {
            const float below = csb_v22_half_to_float(d[c]);
            d[c] = csb_v22_float_to_half(below + (linear(s[c]) - below) * a);
        }
    }
}
