#ifndef NEXUS_V1_MAGIC_SURFACE_H
#define NEXUS_V1_MAGIC_SURFACE_H

#include <stddef.h>
#include <stdint.h>

#define NEXUS_V1_MAGIC_SURFACE_WIDTH 16U
#define NEXUS_V1_MAGIC_SURFACE_HEIGHT 14U
#define NEXUS_V1_MAGIC_SURFACE_BYTES 224U

/* Decode the selected indexed sprite identified by the six paired Japanese
 * retail Ymir captures. Selection is the composer value 0..5. This supplies
 * source indices only. VDP1 color calculation, CLUT, placement and ordering
 * remain owned by the caller. Failure leaves the output unchanged. */
int nexus_v1_magic_surface_decode(const uint8_t *menu, size_t menu_size,
    unsigned selection, uint8_t *pixels, size_t capacity);

#endif
