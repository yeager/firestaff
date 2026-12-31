#ifndef THERON_MODERN_SCALE_H
#define THERON_MODERN_SCALE_H

#include <stddef.h>
#include <stdint.h>
#include <string.h>

/* Scale2x operates on decoded source pixels, including their alpha channel.
 * Every output pixel is copied from the source image. */
static inline int theron_modern_scale2x(const uint8_t *src, size_t width,
    size_t height, uint8_t *dst, size_t capacity)
{
    size_t x, y;
    if (!src || !dst || src == dst || !width || !height ||
        width > SIZE_MAX / 16u / height || capacity < width * height * 16u)
        return 0;
    for (y = 0; y < height; ++y) {
        for (x = 0; x < width; ++x) {
            const uint8_t *e = src + (y * width + x) * 4u;
            const uint8_t *b = y ? e - width * 4u : e;
            const uint8_t *d = x ? e - 4u : e;
            const uint8_t *f = x + 1u < width ? e + 4u : e;
            const uint8_t *h = y + 1u < height ? e + width * 4u : e;
            const uint8_t *q[4] = {e, e, e, e};
            uint8_t *out = dst + (y * 2u * width * 2u + x * 2u) * 4u;
            if (memcmp(b, h, 4) && memcmp(d, f, 4)) {
                if (!memcmp(d, b, 4)) q[0] = d;
                if (!memcmp(b, f, 4)) q[1] = f;
                if (!memcmp(d, h, 4)) q[2] = d;
                if (!memcmp(h, f, 4)) q[3] = f;
            }
            memcpy(out, q[0], 4);
            memcpy(out + 4u, q[1], 4);
            memcpy(out + width * 8u, q[2], 4);
            memcpy(out + width * 8u + 4u, q[3], 4);
        }
    }
    return 1;
}
#endif
