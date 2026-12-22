#include "csb_v22_fmtowns_mummy_material.h"

#include "csb_v1_fmtowns_graphics_dat.h"
#include "csb_v22_material.h"

#include <math.h>
#include <string.h>

static uint8_t encode_srgb8(float linear)
{
    float srgb = linear <= 0.0031308f
        ? 12.92f * linear
        : 1.055f * powf(linear, 1.0f / 2.4f) - 0.055f;
    if (srgb < 0.0f) srgb = 0.0f;
    if (srgb > 1.0f) srgb = 1.0f;
    return (uint8_t)(srgb * 255.0f + 0.5f);
}

int csb_v22_fmtowns_mummy_front_build(
    const uint8_t *graphics, size_t graphics_size,
    const uint8_t palette_rgb6[256][3],
    uint8_t *output_rgba, size_t output_size)
{
    uint8_t indexed[CSB_V22_F31_MUMMY_FRONT_WIDTH *
                    CSB_V22_F31_MUMMY_FRONT_HEIGHT];
    uint8_t candidate[CSB_V22_F31_MUMMY_FRONT_RGBA_BYTES];
    CSB_V22_MaterialPixel pixels[CSB_V22_F31_MUMMY_FRONT_WIDTH *
                                 CSB_V22_F31_MUMMY_FRONT_HEIGHT];
    CSB_V1_FmtownsItemDecodeReceipt receipt;
    size_t i;
    if (!graphics || !palette_rgb6 || !output_rgba ||
        output_size < sizeof(candidate)) return 0;
    for (i = 0; i < 256u; ++i)
        if (palette_rgb6[i][0] > 63u || palette_rgb6[i][1] > 63u ||
            palette_rgb6[i][2] > 63u) return 0;
    /* ReDMCSB DEFS.H MEDIA720 M618:2392 gives first creature item 584;
     * DUNVIEW.C G0219:1665 gives mummy front offset 29 and transparent
     * color 4. F0115:5319-5394 chooses the front aspect. */
    if (!csb_v1_fmtowns_graphics_decode_item(
            graphics, graphics_size, 584u + 29u,
            indexed, sizeof(indexed), &receipt) ||
        receipt.width != CSB_V22_F31_MUMMY_FRONT_WIDTH ||
        receipt.height != CSB_V22_F31_MUMMY_FRONT_HEIGHT ||
        !csb_v22_material_from_indexed(
            indexed, receipt.width, receipt.height, palette_rgb6,
            pixels, sizeof(pixels) / sizeof(pixels[0]))) return 0;
    for (i = 0; i < receipt.pixel_count; ++i) {
        candidate[i * 4u] = encode_srgb8(pixels[i].albedo_linear[0]);
        candidate[i * 4u + 1u] = encode_srgb8(pixels[i].albedo_linear[1]);
        candidate[i * 4u + 2u] = encode_srgb8(pixels[i].albedo_linear[2]);
        candidate[i * 4u + 3u] = indexed[i] == 4u ? 0u : 255u;
    }
    memcpy(output_rgba, candidate, sizeof(candidate));
    return 1;
}
