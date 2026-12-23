#include "csb_v1_fmtowns_graphics_dat.h"
#include "csb_v22_fmtowns_mummy_material.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int check_edition(const char *path)
{
    uint8_t palette[256][3] = {{0}};
    uint8_t indexed[CSB_V22_F31_MUMMY_MAX_RGBA_BYTES / 4];
    uint8_t rgba[CSB_V22_F31_MUMMY_MAX_RGBA_BYTES];
    uint8_t fireball_rgba[CSB_V22_F31_MUMMY_MAX_RGBA_BYTES];
    CSB_V1_FmtownsItemDecodeReceipt receipt;
    FILE *file;
    uint8_t *graphics = NULL;
    long length;
    size_t pixel;
    int item, width, height, ok = 0;
    static const int widths[4] = {90, 16, 48, 16};
    static const int heights[4] = {12, 35, 43, 19};
    static const uint32_t hashes[4] = {
        0x6992168cu, 0xaed62872u, 0x85850df3u, 0xb3316185u
    };
    static const uint16_t slots[4] = {
        0xff80u, 0xff83u, 0xff81u, 0xff86u
    };
    if (!path || !(file = fopen(path, "rb"))) return 0;
    if (fseek(file, 0, SEEK_END) != 0 ||
        (length = ftell(file)) <= 0 || length > 16 * 1024 * 1024 ||
        fseek(file, 0, SEEK_SET) != 0 ||
        !(graphics = (uint8_t *)malloc((size_t)length)) ||
        fread(graphics, 1, (size_t)length, file) != (size_t)length)
        goto cleanup;
    for (pixel = 0; pixel < 16; ++pixel)
        palette[pixel][0] = palette[pixel][1] =
            palette[pixel][2] = (uint8_t)pixel;
    for (item = 0; item < 4; ++item) {
        if (!csb_v1_fmtowns_graphics_decode_item(
                graphics, (size_t)length, (uint16_t)(344 + item),
                indexed, sizeof(indexed), &receipt) ||
            receipt.width != widths[item] ||
            receipt.height != heights[item] ||
            receipt.pixel_fnv1a != hashes[item] ||
            !csb_v22_fmtowns_pseudo_projectile_build(
                graphics, (size_t)length, palette, slots[item],
                rgba, sizeof(rgba), &width, &height) ||
            width != widths[item] || height != heights[item])
            goto cleanup;
        for (pixel = 0; pixel < receipt.pixel_count; ++pixel)
            if (rgba[pixel * 4u + 3u] !=
                (indexed[pixel] == 10u ? 0u : 255u))
                goto cleanup;
        if (item == 0 &&
            (!csb_v22_fmtowns_fireball_projectile_build(
                graphics, (size_t)length, palette,
                fireball_rgba, sizeof(fireball_rgba), &width, &height) ||
             width != 90 || height != 12 ||
             memcmp(fireball_rgba, rgba, receipt.pixel_count * 4u) != 0))
            goto cleanup;
    }
    if (!csb_v22_fmtowns_pseudo_projectile_build(
            graphics, (size_t)length, palette, 0xff84u,
            rgba, sizeof(rgba), &width, &height) ||
        width != 16 || height != 35 ||
        !csb_v22_fmtowns_pseudo_projectile_build(
            graphics, (size_t)length, palette, 0xff87u,
            rgba, sizeof(rgba), &width, &height) ||
        width != 16 || height != 19)
        goto cleanup;
    for (item = 0; item < 2; ++item) {
        static const int lightning_widths[2] = {16, 22};
        static const int lightning_heights[2] = {10, 16};
        static const uint32_t lightning_hashes[2] = {
            0xf370bd35u, 0x2178cfebu
        };
        if (!csb_v1_fmtowns_graphics_decode_item(
                graphics, (size_t)length, (uint16_t)(325 + item),
                indexed, sizeof(indexed), &receipt) ||
            receipt.width != lightning_widths[item] ||
            receipt.height != lightning_heights[item] ||
            receipt.pixel_fnv1a != lightning_hashes[item] ||
            !csb_v22_fmtowns_lightning_projectile_build(
                graphics, (size_t)length, palette, item,
                rgba, sizeof(rgba), &width, &height) ||
            width != lightning_widths[item] ||
            height != lightning_heights[item])
            goto cleanup;
        for (pixel = 0; pixel < receipt.pixel_count; ++pixel)
            if (rgba[pixel * 4u + 3u] !=
                (indexed[pixel] == 10u ? 0u : 255u))
                goto cleanup;
    }
    memset(rgba, 0x5a, sizeof(rgba));
    width = 17; height = 19;
    if (csb_v22_fmtowns_pseudo_projectile_build(
            graphics, (size_t)length, palette, 0xff82u,
            rgba, sizeof(rgba), &width, &height) ||
        width != 17 || height != 19 || rgba[0] != 0x5a)
        goto cleanup;
    if (csb_v22_fmtowns_lightning_projectile_build(
            graphics, (size_t)length, palette, 2,
            rgba, sizeof(rgba), &width, &height) ||
        width != 17 || height != 19 || rgba[0] != 0x5a)
        goto cleanup;
    ok = 1;
cleanup:
    free(graphics);
    fclose(file);
    return ok;
}

int main(int argc, char **argv)
{
    if (argc != 3 || !check_edition(argv[1]) ||
        !check_edition(argv[2])) {
        fputs("FAIL: CSB V2.2 F31 fireball projectile material\n", stderr);
        return 1;
    }
    puts("CSB V2.2 F31 projectiles: six original EN/JP images and masks match");
    return 0;
}
