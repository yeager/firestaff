#include "csb_v22_fmtowns_atlas.h"
#include "csb_v1_fmtowns_graphics_dat.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

static uint8_t encode_srgb8(float linear)
{
    float srgb;
    if (linear < 0.0f) linear = 0.0f;
    if (linear > 1.0f) linear = 1.0f;
    srgb = linear <= 0.0031308f
        ? 12.92f * linear
        : 1.055f * powf(linear, 1.0f / 2.4f) - 0.055f;
    return (uint8_t)(srgb * 255.0f + 0.5f);
}

static float decode_srgb8(uint8_t value)
{
    float srgb = (float)value / 255.0f;
    return srgb <= 0.04045f
        ? srgb / 12.92f
        : powf((srgb + 0.055f) / 1.055f, 2.4f);
}

static float source_luma(const uint8_t *rgba, int x, int y,
                         const float linear_lut[256])
{
    const uint8_t *pixel = rgba +
        ((size_t)y * CSB_V22_F31_ATLAS_WIDTH + (size_t)x) * 4u;
    return 0.2126f * linear_lut[pixel[0]] +
           0.7152f * linear_lut[pixel[1]] +
           0.0722f * linear_lut[pixel[2]];
}

static float visible_source_luma_or_center(const uint8_t *rgba,
                                           int x, int y, float center,
                                           const float linear_lut[256])
{
    const uint8_t *pixel = rgba +
        ((size_t)y * CSB_V22_F31_ATLAS_WIDTH + (size_t)x) * 4u;
    /* Masked source color must not invent a surface slope at the edge. */
    return pixel[3] ? source_luma(rgba, x, y, linear_lut) : center;
}

/* ReDMCSB DUNVIEW.C F0128:8318-8431 copies floor/ceiling source bitmaps;
 * F0111 call at 7905-7908 supplies the D1C door image. Neither provides
 * physical normal or roughness data, so these gradients are V2.2 estimates. */
int csb_v22_fmtowns_estimate_detail_atlas(
    const uint8_t *albedo_rgba, size_t albedo_size,
    const CSB_V22_AtlasRect rects[CSB_V22_F31_SURFACE_COUNT],
    uint8_t *output_rgba, size_t output_size)
{
    uint8_t *next;
    float linear_lut[256];
    int surface;
    if (!albedo_rgba || !rects || !output_rgba ||
        albedo_size < CSB_V22_F31_ATLAS_RGBA_BYTES ||
        output_size < CSB_V22_F31_ATLAS_RGBA_BYTES ||
        albedo_rgba == output_rgba) return 0;
    next = (uint8_t *)calloc(CSB_V22_F31_ATLAS_RGBA_BYTES, 1u);
    if (!next) return 0;
    /* Reuse the exact sRGB decode for every 8-bit source channel. */
    for (surface = 0; surface < 256; ++surface)
        linear_lut[surface] = decode_srgb8((uint8_t)surface);
    for (surface = 0; surface < CSB_V22_F31_SURFACE_COUNT; ++surface) {
        int x0 = (int)lroundf(rects[surface].u0 *
                             CSB_V22_F31_ATLAS_WIDTH - 0.5f);
        int y0 = (int)lroundf(rects[surface].v0 *
                             CSB_V22_F31_ATLAS_HEIGHT - 0.5f);
        int width = rects[surface].width;
        int height = rects[surface].height;
        int x, y;
        if (width <= 0 || height <= 0 || x0 < 0 || y0 < 0 ||
            x0 + width > CSB_V22_F31_ATLAS_WIDTH ||
            y0 + height > CSB_V22_F31_ATLAS_HEIGHT) {
            free(next);
            return 0;
        }
        for (y = y0; y < y0 + height; ++y) {
            for (x = x0; x < x0 + width; ++x) {
                int left = x > x0 ? x - 1 : x;
                int right = x + 1 < x0 + width ? x + 1 : x;
                int below = y > y0 ? y - 1 : y;
                int above = y + 1 < y0 + height ? y + 1 : y;
                float center, dx, dy;
                float nx, ny;
                float nz = 1.0f;
                float inv_length, variation;
                size_t index = ((size_t)y * CSB_V22_F31_ATLAS_WIDTH +
                                (size_t)x) * 4u;
                if (!albedo_rgba[index + 3u]) continue;
                center = source_luma(albedo_rgba, x, y, linear_lut);
                dx = visible_source_luma_or_center(albedo_rgba,
                                                   right, y, center,
                                                   linear_lut) -
                     visible_source_luma_or_center(albedo_rgba,
                                                   left, y, center,
                                                   linear_lut);
                dy = visible_source_luma_or_center(albedo_rgba,
                                                   x, above, center,
                                                   linear_lut) -
                     visible_source_luma_or_center(albedo_rgba,
                                                   x, below, center,
                                                   linear_lut);
                nx = -2.0f * dx;
                ny = -2.0f * dy;
                inv_length = 1.0f / sqrtf(nx * nx + ny * ny + nz * nz);
                variation = fminf(1.0f, sqrtf(dx * dx + dy * dy));
                next[index] = (uint8_t)(127.5f * (nx * inv_length + 1.0f) + 0.5f);
                next[index + 1u] = (uint8_t)(127.5f * (ny * inv_length + 1.0f) + 0.5f);
                next[index + 2u] = (uint8_t)(127.5f * (nz * inv_length + 1.0f) + 0.5f);
                next[index + 3u] = (uint8_t)((0.9f - 0.4f * variation) * 255.0f + 0.5f);
            }
        }
    }
    memcpy(output_rgba, next, CSB_V22_F31_ATLAS_RGBA_BYTES);
    free(next);
    return 1;
}

int csb_v22_fmtowns_build_albedo_atlas(
    const uint8_t *graphics, size_t graphics_size,
    const uint8_t palette_rgb6[256][3],
    uint8_t *output_rgba, size_t output_size,
    CSB_V22_AtlasRect output_rects[CSB_V22_F31_SURFACE_COUNT])
{
    static const int x[CSB_V22_F31_SURFACE_COUNT] =
        {CSB_V22_F31_FLOOR_X, CSB_V22_F31_CEILING_X, 1, CSB_V22_F31_GRATE_X,
         261, 261, 410, CSB_V22_F31_DAMAGED_GRATE_X,
         CSB_V22_F31_TIMBER_X, CSB_V22_F31_RIVETED_X,
         CSB_V22_F31_RA_X, CSB_V22_F31_TIMBER_X, CSB_V22_F31_RIVETED_X, CSB_V22_F31_RA_X};
    static const int y[CSB_V22_F31_SURFACE_COUNT] =
        {CSB_V22_F31_HORIZONTAL_Y, CSB_V22_F31_HORIZONTAL_Y, 100, CSB_V22_F31_GRATE_Y,
         100, 127, 100, CSB_V22_F31_DAMAGED_GRATE_Y,
         CSB_V22_F31_TIMBER_Y, CSB_V22_F31_RIVETED_Y,
         CSB_V22_F31_RA_Y, CSB_V22_F31_DAMAGED_Y, CSB_V22_F31_DAMAGED_Y, CSB_V22_F31_DAMAGED_Y};
    uint8_t field_indexed[32u * 32u];
    uint8_t door_indexed[4][96u * 88u];
    uint8_t destroyed_mask[96u * 88u];
    CSB_V1_FmtownsItemDecodeReceipt field_receipt;
    CSB_V1_FmtownsItemDecodeReceipt door_receipt;
    CSB_V1_FmtownsItemDecodeReceipt mask_receipt;
    uint8_t *next;
    CSB_V22_MaterialPixel *pixels;
    CSB_V22_AtlasRect rects[CSB_V22_F31_SURFACE_COUNT];
    int surface;
    if (!graphics || !palette_rgb6 || !output_rgba || !output_rects ||
        output_size < CSB_V22_F31_ATLAS_RGBA_BYTES) return 0;
    next = (uint8_t *)calloc(CSB_V22_F31_ATLAS_RGBA_BYTES, 1u);
    pixels = (CSB_V22_MaterialPixel *)malloc(
        224u * 136u * sizeof(CSB_V22_MaterialPixel));
    if (!next || !pixels) {
        free(next); free(pixels);
        return 0;
    }
    /* ReDMCSB DUNVIEW.C F0113:4455-4461 selects F31 item 76 and blits
     * with source color 10 transparent. Preserve that mask in atlas alpha. */
    if (!csb_v1_fmtowns_graphics_decode_item(
            graphics, graphics_size, 76u, field_indexed,
            sizeof(field_indexed), &field_receipt) ||
        field_receipt.width != 32 || field_receipt.height != 32 ||
        !csb_v1_fmtowns_graphics_decode_item(
            graphics, graphics_size, 439u, destroyed_mask,
            sizeof(destroyed_mask), &mask_receipt) ||
        mask_receipt.width != 96 || mask_receipt.height != 88) {
        free(next); free(pixels);
        return 0;
    }
    for (surface = 0; surface < 4; ++surface) {
        /* F0096 loads M633 + DoorSet * C003; F0111 selects D1 at +2. */
        if (!csb_v1_fmtowns_graphics_decode_item(
                graphics, graphics_size, 248u + 3u * (unsigned)surface,
                door_indexed[surface], sizeof(door_indexed[surface]),
                &door_receipt) || door_receipt.width != 96 ||
            door_receipt.height != 88) {
            free(next); free(pixels);
            return 0;
        }
    }
    for (surface = 0; surface < CSB_V22_F31_SURFACE_COUNT; ++surface) {
        int width, height, row, column;
        int door_set = surface == CSB_V22_F31_DOOR_D1C_SET0 ||
                       surface == CSB_V22_F31_DOOR_DESTROYED_D1C_SET0 ? 0 :
                       surface >= CSB_V22_F31_DOOR_DESTROYED_D1C_SET1 ?
                       surface - CSB_V22_F31_DOOR_DESTROYED_D1C_SET1 + 1 :
                       surface >= CSB_V22_F31_DOOR_D1C_SET1 ?
                       surface - CSB_V22_F31_DOOR_D1C_SET1 + 1 : -1;
        int destroyed = surface == CSB_V22_F31_DOOR_DESTROYED_D1C_SET0 ||
                        surface >= CSB_V22_F31_DOOR_DESTROYED_D1C_SET1;
        if (!csb_v22_fmtowns_material_from_graphics(
                graphics, graphics_size, (CSB_V22_F31Surface)surface,
                palette_rgb6, pixels, 224u * 136u, &width, &height) ||
            (surface == CSB_V22_F31_FLOOR_SET0 &&
             (width != CSB_V22_F31_HORIZONTAL_WIDTH || height != CSB_V22_F31_FLOOR_HEIGHT)) ||
            (surface == CSB_V22_F31_CEILING_SET0 &&
             (width != CSB_V22_F31_HORIZONTAL_WIDTH || height != CSB_V22_F31_CEILING_HEIGHT)) ||
            x[surface] + width >= CSB_V22_F31_ATLAS_WIDTH ||
            y[surface] + height >= CSB_V22_F31_ATLAS_HEIGHT) {
            free(next); free(pixels);
            return 0;
        }
        for (row = 0; row < height; ++row) {
            for (column = 0; column < width; ++column) {
                const CSB_V22_MaterialPixel *pixel =
                    &pixels[(size_t)(height - 1 - row) * width + column];
                size_t destination =
                    ((size_t)(y[surface] + row) * CSB_V22_F31_ATLAS_WIDTH +
                     (size_t)(x[surface] + column)) * 4u;
                int channel;
                for (channel = 0; channel < 3; ++channel) {
                    next[destination + (size_t)channel] =
                        encode_srgb8(pixel->albedo_linear[channel]);
                }
                {
                    size_t source = (size_t)(height - 1 - row) * width +
                                    (size_t)column;
                    /* ReDMCSB DUNVIEW.C F0111:4301-4302 draws the C15
                     * destroyed mask with color 9 transparent into the
                     * door image. F0791 then blits color 10 transparently.
                     * F31 DEFS.H MEDIA720 assigns this mask item 439. */
                    int transparent =
                        (surface == CSB_V22_F31_TELEPORTER_FIELD &&
                         field_indexed[source] == 10u) ||
                        (door_set >= 0 && door_indexed[door_set][source] == 10u) ||
                        (destroyed && destroyed_mask[source] == 10u);
                    next[destination + 3u] = transparent ? 0u : 255u;
                }
            }
        }
        rects[surface].u0 = (float)(x[surface] + 0.5f) /
                             CSB_V22_F31_ATLAS_WIDTH;
        rects[surface].v0 = (float)(y[surface] + 0.5f) /
                             CSB_V22_F31_ATLAS_HEIGHT;
        rects[surface].u1 = (float)(x[surface] + width - 0.5f) /
                             CSB_V22_F31_ATLAS_WIDTH;
        rects[surface].v1 = (float)(y[surface] + height - 0.5f) /
                             CSB_V22_F31_ATLAS_HEIGHT;
        rects[surface].width = width;
        rects[surface].height = height;
    }
    memcpy(output_rgba, next, CSB_V22_F31_ATLAS_RGBA_BYTES);
    memcpy(output_rects, rects, sizeof(rects));
    free(next); free(pixels);
    return 1;
}
