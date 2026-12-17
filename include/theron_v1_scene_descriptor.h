#ifndef THERON_V1_SCENE_DESCRIPTOR_H
#define THERON_V1_SCENE_DESCRIPTOR_H

#include "theron_v1_bitmap_blocks.h"
#include <stddef.h>

typedef struct {
    char track02_md5[33];
    bool jp;
    uint32_t tag;
} TheronV1SceneDescriptorSource;

typedef struct {
    uint8_t a, x, y, mpr3, mpr4;
} TheronV1SceneDescriptorResult;

typedef void (*TheronV1SceneMapMpr)(void *context, unsigned mpr, uint8_t bank);

bool theron_v1_scene_descriptor_source_read(const uint8_t *track, size_t size,
    const char *md5, TheronV1SceneDescriptorSource *out);

/* Execute $C200 with the live X/Y returned by $5981 and $01/$02 pointing
 * at the caller's inline data. Binary arithmetic is required. map_mpr must
 * immediately change the bus mapping for MPR3 and MPR4, in that order.
 * The result gives A/X/Y and selected banks at return to $C3A8. CPU flags,
 * stack, timing and mapping ownership remain with the caller. Invalid
 * arguments leave memory and mappings unchanged. */
bool theron_v1_scene_descriptor_decode(const TheronV1SceneDescriptorSource *source,
    const TheronV1BitmapBlockBus *bus, TheronV1SceneMapMpr map_mpr,
    uint8_t x, uint8_t y, bool decimal_mode, TheronV1SceneDescriptorResult *out);
#endif
