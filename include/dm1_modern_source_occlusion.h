#ifndef DM1_MODERN_SOURCE_OCCLUSION_H
#define DM1_MODERN_SOURCE_OCCLUSION_H
#include <stdint.h>
#include <stddef.h>
/* Later F0115 opaque writers mask the earlier source-owned mesh. */
static inline void dm1_modern_source_occlude(uint8_t *mask, unsigned sequence,
    unsigned otherSequence, int x, int y, int w, int h, const uint8_t *rgba)
{
    if (!mask || !rgba || otherSequence <= sequence) return;
    for (int row = 0; row < h; ++row)
        for (int col = 0; col < w; ++col)
            if (rgba[((size_t)row * w + col) * 4u + 3u]) {
                int px = x + col, py = y - 33 + row;
                if (px >= 0 && px < 224 && py >= 0 && py < 136)
                    mask[((size_t)py * 224u + (unsigned)px) * 4u + 3u] = 0;
            }
}

#endif
