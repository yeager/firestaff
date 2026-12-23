#include "csb_v1_fmtowns_graphics_dat.h"
#include "csb_v22_fmtowns_mummy_material.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

static int check_edition(const char *path)
{
    uint8_t palette[256][3] = {{0}};
    uint8_t indexed[CSB_V22_F31_MUMMY_MAX_RGBA_BYTES / 4];
    uint8_t rgba[CSB_V22_F31_MUMMY_MAX_RGBA_BYTES];
    CSB_V1_FmtownsItemDecodeReceipt receipt;
    FILE *file;
    uint8_t *graphics = NULL;
    long length;
    size_t pixel;
    int width, height, ok = 0;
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
    if (!csb_v1_fmtowns_graphics_decode_item(
            graphics, (size_t)length, 344u, indexed, sizeof(indexed),
            &receipt) ||
        receipt.width != 90 || receipt.height != 12 ||
        receipt.pixel_count != 1080u ||
        receipt.pixel_fnv1a != 0x6992168cu ||
        !csb_v22_fmtowns_fireball_projectile_build(
            graphics, (size_t)length, palette, rgba, sizeof(rgba),
            &width, &height) || width != 90 || height != 12)
        goto cleanup;
    for (pixel = 0; pixel < receipt.pixel_count; ++pixel)
        if (rgba[pixel * 4u + 3u] !=
            (indexed[pixel] == 10u ? 0u : 255u))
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
    puts("CSB V2.2 F31 fireball projectile: original EN/JP image and mask match");
    return 0;
}
