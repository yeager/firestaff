#include "csb_v22_fmtowns_material.h"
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
        free(bytes); fclose(file); return NULL;
    }
    fclose(file);
    *size = (size_t)length;
    return bytes;
}

static int build_edition(const char *graphics_path, const char *executable_path,
                         uint8_t output[CSB_V22_F31_MUMMY_FRONT_RGBA_BYTES])
{
    uint8_t *graphics = NULL, *executable = NULL;
    uint8_t palette[256][3];
    uint8_t before[CSB_V22_F31_MUMMY_FRONT_RGBA_BYTES];
    size_t graphics_size = 0, executable_size = 0;
    size_t i, opaque = 0, shades = 0;
    uint8_t seen[256] = {0};
    int ok = 0;
    graphics = read_bounded(graphics_path, &graphics_size);
    executable = read_bounded(executable_path, &executable_size);
    if (!graphics || !executable ||
        !csb_v22_fmtowns_base_palette_rgb6(
            executable, executable_size, 0, palette) ||
        !csb_v22_fmtowns_mummy_front_build(
            graphics, graphics_size, palette, output,
            CSB_V22_F31_MUMMY_FRONT_RGBA_BYTES)) goto cleanup;
    for (i = 0; i < CSB_V22_F31_MUMMY_FRONT_RGBA_BYTES; i += 4) {
        opaque += output[i + 3u] == 255u;
        if (output[i + 3u] == 255u)
            seen[output[i]] = 1u;
    }
    for (i = 0; i < sizeof(seen); ++i) shades += seen[i] != 0u;
    if (opaque != 1880u || shades < 3u) goto cleanup;
    memcpy(before, output, sizeof(before));
    palette[4][0] = 64;
    if (csb_v22_fmtowns_mummy_front_build(
            graphics, graphics_size, palette, output,
            CSB_V22_F31_MUMMY_FRONT_RGBA_BYTES) ||
        memcmp(before, output, sizeof(before)) != 0) goto cleanup;
    ok = 1;
cleanup:
    free(graphics); free(executable);
    return ok;
}

int main(int argc, char **argv)
{
    uint8_t english[CSB_V22_F31_MUMMY_FRONT_RGBA_BYTES];
    uint8_t japanese[CSB_V22_F31_MUMMY_FRONT_RGBA_BYTES];
    if (argc != 5 || !build_edition(argv[1], argv[2], english) ||
        !build_edition(argv[3], argv[4], japanese) ||
        memcmp(english, japanese, sizeof(english)) != 0) {
        fputs("FAIL: CSB V2.2 original F31 mummy front material\n", stderr);
        return 1;
    }
    puts("CSB V2.2 original F31 mummy: item=613 size=49x81 opaque=1880 English/Japanese identical");
    return 0;
}
