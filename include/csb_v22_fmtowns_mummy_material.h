#ifndef FIRESTAFF_CSB_V22_FMTOWNS_MUMMY_MATERIAL_H
#define FIRESTAFF_CSB_V22_FMTOWNS_MUMMY_MATERIAL_H

#include <stddef.h>
#include <stdint.h>

#define CSB_V22_F31_MUMMY_FRONT_WIDTH 49
#define CSB_V22_F31_MUMMY_FRONT_HEIGHT 81
#define CSB_V22_F31_MUMMY_FRONT_RGBA_BYTES \
    (CSB_V22_F31_MUMMY_FRONT_WIDTH * CSB_V22_F31_MUMMY_FRONT_HEIGHT * 4)

/* Decode original F31 front-facing mummy pixels to sRGB8/alpha. The caller
 * provides the active RGB6 palette and owns the destination. No media is
 * extracted or cached. Failure leaves the destination unchanged. */
int csb_v22_fmtowns_mummy_front_build(
    const uint8_t *graphics, size_t graphics_size,
    const uint8_t palette_rgb6[256][3],
    uint8_t *output_rgba, size_t output_size);

#endif
