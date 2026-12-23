#include "csb_v1_fmtowns_graphics_dat.h"
#include "csb_v22_fmtowns_mummy_material.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static uint8_t *read_bounded(const char *path, size_t *size)
{
    FILE *file;
    long length;
    uint8_t *bytes;
    if (!path || !size || !(file = fopen(path, "rb"))) return NULL;
    if (fseek(file, 0, SEEK_END) != 0 ||
        (length = ftell(file)) <= 0 || length > 16 * 1024 * 1024 ||
        fseek(file, 0, SEEK_SET) != 0 ||
        !(bytes = (uint8_t *)malloc((size_t)length))) {
        fclose(file);
        return NULL;
    }
    if (fread(bytes, 1, (size_t)length, file) != (size_t)length) {
        free(bytes); fclose(file);
        return NULL;
    }
    fclose(file);
    *size = (size_t)length;
    return bytes;
}

static int check_edition(const char *path)
{
    static const int widths[3] = {14, 16, 14};
    static const int heights[3] = {28, 19, 28};
    static const uint32_t hashes[3] = {
        0xe1adb79bu, 0xbc0dc08au, 0x841e8fc5u
    };
    uint8_t palette[256][3] = {{0}};
    uint8_t indexed[CSB_V22_F31_MUMMY_MAX_RGBA_BYTES / 4];
    uint8_t rgba[CSB_V22_F31_MUMMY_MAX_RGBA_BYTES];
    uint8_t poison[CSB_V22_F31_MUMMY_MAX_RGBA_BYTES];
    CSB_V1_FmtownsItemDecodeReceipt receipt;
    uint8_t *graphics;
    size_t graphics_size, pixel;
    int aspect, width, height, remapped = 0, ok = 0;
    graphics = read_bounded(path, &graphics_size);
    if (!graphics) return 0;
    for (aspect = 0; aspect < 64; ++aspect)
        palette[aspect][0] = palette[aspect][1] =
            palette[aspect][2] = (uint8_t)aspect;
    for (aspect = 0; aspect < 3; ++aspect) {
        if (!csb_v1_fmtowns_graphics_decode_item(
                graphics, graphics_size, (uint16_t)(348 + aspect),
                indexed, sizeof(indexed), &receipt) ||
            receipt.width != widths[aspect] ||
            receipt.height != heights[aspect] ||
            receipt.pixel_fnv1a != hashes[aspect] ||
            !csb_v22_fmtowns_explosion_aspect_build(
                graphics, graphics_size, palette, aspect,
                rgba, sizeof(rgba), &width, &height) ||
            width != widths[aspect] || height != heights[aspect])
            goto cleanup;
        for (pixel = 0; pixel < receipt.pixel_count; ++pixel)
            if (rgba[pixel * 4u + 3u] !=
                (indexed[pixel] == 10u ? 0u : 255u))
                goto cleanup;
        if (aspect == 2) memcpy(poison, rgba, sizeof(poison));
    }
    if (!csb_v22_fmtowns_explosion_aspect_build(
            graphics, graphics_size, palette, 3,
            rgba, sizeof(rgba), &width, &height) ||
        width != 14 || height != 28)
        goto cleanup;
    for (pixel = 0; pixel < receipt.pixel_count; ++pixel) {
        uint8_t source_index = indexed[pixel];
        if (rgba[pixel * 4u + 3u] != poison[pixel * 4u + 3u])
            goto cleanup;
        if (source_index == 6u || source_index == 7u) {
            int target = source_index == 6u ? 12 : 1;
            int expected = (target * 255 + 31) / 63;
            int actual = rgba[pixel * 4u];
            if (actual < expected - 1 || actual > expected + 1)
                goto cleanup;
            ++remapped;
        } else if (memcmp(rgba + pixel * 4u,
                          poison + pixel * 4u, 4u) != 0)
            goto cleanup;
    }
    /* F31 item 350 contains no source index 6 or 7 in either edition,
     * so G0212's smoke remap is byte-identical to poison in this image. */
    if (remapped != 0) goto cleanup;
    memset(rgba, 0x5au, sizeof(rgba));
    width = 17; height = 19;
    if (csb_v22_fmtowns_explosion_aspect_build(
            graphics, graphics_size, palette, 4,
            rgba, sizeof(rgba), &width, &height) ||
        width != 17 || height != 19 || rgba[0] != 0x5au)
        goto cleanup;
    ok = 1;
cleanup:
    free(graphics);
    return ok;
}

int main(int argc, char **argv)
{
    if (argc != 3 || !check_edition(argv[1]) ||
        !check_edition(argv[2])) {
        fputs("FAIL: CSB V2.2 F31 source explosion materials\n", stderr);
        return 1;
    }
    puts("CSB V2.2 F31 explosion materials: three original masked images and smoke remap match EN/JP");
    return 0;
}
