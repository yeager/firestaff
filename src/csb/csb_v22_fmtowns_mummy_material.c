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

int csb_v22_fmtowns_mummy_aspect_build(
    const uint8_t *graphics, size_t graphics_size,
    const uint8_t palette_rgb6[256][3],
    CSB_V22_F31_MummyAspect aspect,
    uint8_t *output_rgba, size_t output_size,
    int *out_width, int *out_height)
{
    uint8_t indexed[CSB_V22_F31_MUMMY_MAX_RGBA_BYTES / 4];
    uint8_t candidate[CSB_V22_F31_MUMMY_MAX_RGBA_BYTES];
    CSB_V22_MaterialPixel pixels[CSB_V22_F31_MUMMY_MAX_RGBA_BYTES / 4];
    CSB_V1_FmtownsItemDecodeReceipt receipt;
    size_t i, required;
    if (!graphics || !palette_rgb6 || !output_rgba || !out_width ||
        !out_height || aspect < CSB_V22_F31_MUMMY_FRONT ||
        aspect > CSB_V22_F31_MUMMY_ATTACK) return 0;
    for (i = 0; i < 256u; ++i)
        if (palette_rgb6[i][0] > 63u || palette_rgb6[i][1] > 63u ||
            palette_rgb6[i][2] > 63u) return 0;
    /* ReDMCSB DEFS.H MEDIA720 M618:2392 gives first creature item 584;
     * DUNVIEW.C G0219:1665 gives mummy offset 29, side/back/attack order
     * and transparent color 4. F0115:5319-5394 selects the aspect. */
    if (!csb_v1_fmtowns_graphics_decode_item(
            graphics, graphics_size, (uint16_t)(584u + 29u + (unsigned)aspect),
            indexed, sizeof(indexed), &receipt) ||
        receipt.width == 0 || receipt.height == 0 ||
        receipt.width > 64 || receipt.height > 96 ||
        (required = receipt.pixel_count * 4u) > output_size ||
        !csb_v22_material_from_indexed(
            indexed, receipt.width, receipt.height, palette_rgb6,
            pixels, sizeof(pixels) / sizeof(pixels[0]))) return 0;
    for (i = 0; i < receipt.pixel_count; ++i) {
        candidate[i * 4u] = encode_srgb8(pixels[i].albedo_linear[0]);
        candidate[i * 4u + 1u] = encode_srgb8(pixels[i].albedo_linear[1]);
        candidate[i * 4u + 2u] = encode_srgb8(pixels[i].albedo_linear[2]);
        candidate[i * 4u + 3u] = indexed[i] == 4u ? 0u : 255u;
    }
    memcpy(output_rgba, candidate, required);
    *out_width = receipt.width;
    *out_height = receipt.height;
    return 1;
}

int csb_v22_fmtowns_mummy_front_build(
    const uint8_t *graphics, size_t graphics_size,
    const uint8_t palette_rgb6[256][3],
    uint8_t *output_rgba, size_t output_size)
{
    uint8_t candidate[CSB_V22_F31_MUMMY_FRONT_RGBA_BYTES];
    int width, height;
    if (!output_rgba || output_size < sizeof(candidate) ||
        !csb_v22_fmtowns_mummy_aspect_build(
            graphics, graphics_size, palette_rgb6,
            CSB_V22_F31_MUMMY_FRONT, candidate, sizeof(candidate),
            &width, &height) ||
        width != CSB_V22_F31_MUMMY_FRONT_WIDTH ||
        height != CSB_V22_F31_MUMMY_FRONT_HEIGHT) return 0;
    memcpy(output_rgba, candidate, sizeof(candidate));
    return 1;
}
