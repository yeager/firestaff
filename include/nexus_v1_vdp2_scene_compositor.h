#ifndef NEXUS_V1_VDP2_SCENE_COMPOSITOR_H
#define NEXUS_V1_VDP2_SCENE_COMPOSITOR_H

#include <stddef.h>
#include "nexus_v1_scene_vdp1_raster.h"

typedef struct {
    uint32_t rgba[NEXUS_FB_W * NEXUS_FB_H];
} Nexus_V1_Vdp2SceneFrame;

typedef struct {
    const Nexus_V1_SceneVdp1WordSurface *display;
    const uint8_t *vram, *cram, *registers;
    size_t vram_size, cram_size, registers_size;
    /* All spans describe the same display state. Saturn bus byte order. */
    int display_state_verified;
} Nexus_V1_Vdp2SceneInput;

typedef struct {
    int valid;
    unsigned int direct_pixels, palette_pixels, nbg0_pixels;
} Nexus_V1_Vdp2SceneReceipt;

/* Compose the bounded 320x224 title profile with NBG0 bitmap and type-6
 * sprites. Reject unsupported registers and palette/overlay combinations.
 * The caller supplies live display state and establishes source ownership.
 * Output is unchanged on failure. No presentation permission is implied. */
int nexus_v1_vdp2_scene_compose_title(
    Nexus_V1_Vdp2SceneFrame *output, const Nexus_V1_Vdp2SceneInput *input,
    Nexus_V1_Vdp2SceneReceipt *receipt);
/* Convert the composed frame to SDL RGBA32 byte order for the host renderer.
 * The output buffer must not overlap the frame. */
int nexus_v1_vdp2_scene_rgba_bytes(const Nexus_V1_Vdp2SceneFrame *frame,
                                  uint8_t *rgba, size_t capacity);
#endif
