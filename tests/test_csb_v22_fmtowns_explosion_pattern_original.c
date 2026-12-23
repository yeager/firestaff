#include "csb_v1_fmtowns_graphics_dat.h"
#include "csb_v22_fmtowns_mummy_material.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int check(const char *path)
{
    static const uint32_t hashes[9] = {
        0xc4838fa1u, 0xeca07803u, 0x17da29cfu,
        0xa1b34410u, 0xaad65905u, 0x1a2997aau,
        0xd5eae4cdu, 0xed0afc89u, 0xd303820du
    };
    static const int attacks[3] = {0, 32, 128};
    uint8_t palette[256][3] = {{0}};
    uint8_t indexed[CSB_V22_F31_MUMMY_MAX_RGBA_BYTES / 4];
    uint8_t rgba[CSB_V22_F31_MUMMY_MAX_RGBA_BYTES];
    CSB_V1_FmtownsItemDecodeReceipt receipt;
    FILE *file = fopen(path, "rb");
    uint8_t *graphics = NULL;
    long length;
    int i, width, height, result = 0;
    size_t pixel;
    if (!file) return 0;
    if (fseek(file, 0, SEEK_END) || (length = ftell(file)) <= 0 ||
        length > 16 * 1024 * 1024 || fseek(file, 0, SEEK_SET) ||
        !(graphics = malloc((size_t)length)) ||
        fread(graphics, 1, (size_t)length, file) != (size_t)length)
        goto done;
    for (i = 0; i < 16; ++i)
        palette[i][0] = palette[i][1] = palette[i][2] = (uint8_t)i;
    for (i = 0; i < 9; ++i) {
        if (!csb_v1_fmtowns_graphics_decode_item(
                graphics, (size_t)length, (uint16_t)(489 + i),
                indexed, sizeof(indexed), &receipt) ||
            receipt.width != 48 || receipt.height != (i == 4 ? 30 : 31) ||
            receipt.pixel_fnv1a != hashes[i] ||
            !csb_v22_fmtowns_explosion_pattern_build(
                graphics, (size_t)length, palette, i / 3,
                attacks[i % 3], rgba, sizeof(rgba), &width, &height) ||
            width != receipt.width || height != receipt.height)
            goto done;
        for (pixel = 0; pixel < receipt.pixel_count; ++pixel)
            if (rgba[pixel * 4u + 3u] !=
                (indexed[pixel] == 10u ? 0u : 255u)) goto done;
    }
    if (!csb_v1_fmtowns_graphics_decode_item(
            graphics, (size_t)length, 497u, indexed,
            sizeof(indexed), &receipt)) goto done;
    if (!csb_v22_fmtowns_explosion_pattern_build(
            graphics, (size_t)length, palette, 3, 128,
            rgba, sizeof(rgba), &width, &height) ||
        width != 48 || height != 31 ||
        csb_v22_fmtowns_explosion_pattern_build(
            graphics, (size_t)length, palette, 4, 0,
            rgba, sizeof(rgba), &width, &height) ||
        csb_v22_fmtowns_explosion_pattern_build(
            graphics, (size_t)length, palette, 0, 256,
            rgba, sizeof(rgba), &width, &height)) goto done;
    for (pixel = 0; pixel < receipt.pixel_count; ++pixel)
        if ((indexed[pixel] == 6u || indexed[pixel] == 7u) &&
            rgba[pixel * 4u] !=
                (uint8_t)(((indexed[pixel] == 6u ? 12 : 1) * 255 + 31) / 63))
            goto done;
    result = 1;
done:
    free(graphics);
    fclose(file);
    return result;
}

int main(int argc, char **argv)
{
    if (argc != 3 || !check(argv[1]) || !check(argv[2])) {
        fputs("FAIL: F31 D0C pattern material\n", stderr);
        return 1;
    }
    puts("F31 D0C nine source patterns: EN/JP dimensions, hashes, masks and selection match");
    return 0;
}
