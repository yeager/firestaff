#ifndef FIRESTAFF_CSB_V22_VIEWPORT_COMPOSITE_H
#define FIRESTAFF_CSB_V22_VIEWPORT_COMPOSITE_H

#include "csb_v1_boot.h"

#include <stddef.h>
#include <stdint.h>

/* Replace only the F31 dungeon viewport in an already scaled 320x200 RGBA
 * frame. The source chrome, panel and touch geometry remain in place.
 * Source and destination must not overlap. On failure frame is unchanged. */
int csb_v22_viewport_composite_rgba(
    const CSB_V1_BootProfile *profile,
    const uint8_t *viewport_rgba, size_t viewport_size,
    int viewport_width, int viewport_height, int viewport_stride,
    uint8_t *frame_rgba, size_t frame_size,
    int frame_width, int frame_height, int frame_stride);

#endif
