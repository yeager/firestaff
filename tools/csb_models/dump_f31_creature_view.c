/* Export one native F31 raster as PAM for private visual review.
 * The caller supplies the transparent ink from DUNVIEW.C G0219.
 * The base DAC is used unless the caller supplies the active F0093
 * replacement sets and light row for a known map owner. */
#include "csb_v1_fmtowns_graphics_dat.h"
#include "csb_v1_fmtowns_f0093_viewport_palette.h"
#include "csb_v22_fmtowns_material.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static unsigned char *read_file(const char *path, size_t *size)
{
    FILE *f = fopen(path, "rb");
    long length;
    unsigned char *bytes;
    if (!f) return NULL;
    if (fseek(f, 0, SEEK_END) || (length = ftell(f)) <= 0 ||
        fseek(f, 0, SEEK_SET)) { fclose(f); return NULL; }
    bytes = malloc((size_t)length);
    if (!bytes || fread(bytes, 1, (size_t)length, f) != (size_t)length) {
        free(bytes); fclose(f); return NULL;
    }
    fclose(f);
    *size = (size_t)length;
    return bytes;
}

int main(int argc, char **argv)
{
    unsigned char indexed[160 * 112], palette[256][3];
    size_t graphics_size = 0, executable_size = 0;
    CSB_V1_FmtownsItemDecodeReceipt receipt;
    char *end;
    long item, transparent, light = 0, set9 = 0, set10 = 0;
    if (argc != 6 && (argc != 10 || strcmp(argv[6], "--f0093") != 0)) {
        fprintf(stderr, "usage: %s GRAPHICS.DAT CHTW.EXP ITEM TRANSPARENT OUTPUT.pam [--f0093 LIGHT SET9 SET10]\n", argv[0]);
        return 2;
    }
    item = strtol(argv[3], &end, 10);
    if (*end || item < 0 || item >= CSB_FMTOWNS_GRAPHICS_ITEM_COUNT) return 2;
    transparent = strtol(argv[4], &end, 10);
    if (*end || transparent < 0 || transparent > 255) return 2;
    if (argc == 10) {
        light = strtol(argv[7], &end, 10);
        if (end == argv[7] || *end || light < 0 || light >= 6) return 2;
        set9 = strtol(argv[8], &end, 10);
        if (end == argv[8] || *end || set9 < 0 || set9 >= 13) return 2;
        set10 = strtol(argv[9], &end, 10);
        if (end == argv[9] || *end || set10 < 0 || set10 >= 13) return 2;
    }
    unsigned char *graphics = read_file(argv[1], &graphics_size);
    unsigned char *executable = read_file(argv[2], &executable_size);
    int ok = graphics && executable &&
        csb_v22_fmtowns_base_palette_rgb6(executable, executable_size, (int)light, palette) &&
        csb_v1_fmtowns_graphics_decode_item(graphics, graphics_size,
            (uint16_t)item, indexed, sizeof(indexed), &receipt) &&
        receipt.width && receipt.height && receipt.pixel_count <= sizeof(indexed);
    free(graphics); free(executable);
    if (!ok) { fprintf(stderr, "Cannot decode F31 item %ld\n", item); return 1; }
    if (argc == 10)
        csb_v1_fmtowns_f0093_viewport_palette(palette, (int)light, (int)set9, (int)set10);
    FILE *out = fopen(argv[5], "wb");
    if (!out) return 1;
    fprintf(out, "P7\nWIDTH %u\nHEIGHT %u\nDEPTH 4\nMAXVAL 255\nTUPLTYPE RGB_ALPHA\nENDHDR\n",
            receipt.width, receipt.height);
    for (size_t i = 0; i < receipt.pixel_count; ++i) {
        unsigned char pixel[4];
        for (int c = 0; c < 3; ++c)
            pixel[c] = (unsigned char)((palette[indexed[i]][c] * 255u + 31u) / 63u);
        pixel[3] = indexed[i] == transparent ? 0 : 255;
        if (fwrite(pixel, 1, 4, out) != 4) { fclose(out); return 1; }
    }
    return fclose(out) == 0 ? 0 : 1;
}
