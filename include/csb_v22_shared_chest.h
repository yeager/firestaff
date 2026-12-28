#ifndef CSB_V22_SHARED_CHEST_H
#define CSB_V22_SHARED_CHEST_H

#include <stddef.h>
#include <stdint.h>

#define CSB_V22_CHEST_TEXTURE_WIDTH 128
#define CSB_V22_CHEST_TEXTURE_HEIGHT 64
#define CSB_V22_CHEST_TEXTURE_BYTES (128 * 64 * 4)

/* Convert the reviewed shared chest to the CSB scene vertex layout.
 * The mirror flag follows the F31 floor aspect. */
int csb_v22_shared_chest_build(int mirror, float *vertices, size_t capacity,
                               int *vertex_count);
int csb_v22_distant_chest_build(int mirror, float *vertices, size_t capacity,
                                int *vertex_count);
int csb_v22_shared_chest_textures(const uint8_t palette[16][3],
                                  uint8_t *color, uint8_t *detail,
                                  size_t capacity);
#endif
