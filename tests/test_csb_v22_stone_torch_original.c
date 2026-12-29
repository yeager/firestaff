/* G575 and G534 use ink 10 as transparency. Compare their visible inks
 * with the Modern material families using the actual F31 executable palette. */
#include "csb_v22_boulder.h"
#include "csb_v22_torch.h"
#include "csb_v22_fmtowns_material.h"
#include "csb_v1_fmtowns_graphics_dat.h"

#include <stdio.h>
#include <stdlib.h>

static uint8_t *read_media(const char *path, size_t *size)
{
    FILE *f = fopen(path, "rb");
    if (!f) return NULL;
    if (fseek(f, 0, SEEK_END)) { fclose(f); return NULL; }
    long n = ftell(f);
    if (n <= 0 || n > 16*1024*1024 || fseek(f, 0, SEEK_SET)) {
        fclose(f); return NULL;
    }
    uint8_t *data = malloc((size_t)n);
    if (!data || fread(data, 1, (size_t)n, f) != (size_t)n) {
        free(data); fclose(f); return NULL;
    }
    fclose(f);
    *size = (size_t)n;
    return data;
}

static int check_sprite(const uint8_t *data, size_t size, int item,
                        int width, int height, unsigned visible)
{
    uint8_t pixels[1024];
    CSB_V1_FmtownsItemDecodeReceipt receipt;
    unsigned seen = 0;
    if (!csb_v1_fmtowns_graphics_decode_item(data, size, item, pixels,
            sizeof(pixels), &receipt) || receipt.width != width ||
            receipt.height != height) return 0;
    for (int i = 0; i < width*height; ++i) {
        if (pixels[i] > 15) return 0;
        seen |= 1u << pixels[i];
    }
    printf("G%d %dx%d ink mask=%04x\n", item, width, height, seen);
    return seen == (visible | (1u << 10));
}

int main(int argc, char **argv)
{
    size_t gs = 0, es = 0;
    uint8_t *graphics, *exe, palette[256][3];
    uint8_t color[CSB_V22_CHEST_TEXTURE_BYTES], detail[CSB_V22_CHEST_TEXTURE_BYTES];
    int ok = 0;
    if (argc != 3) return 2;
    graphics = read_media(argv[1], &gs);
    exe = read_media(argv[2], &es);
    if (!graphics || !exe) { free(graphics); free(exe); return 77; }
    if (!csb_v22_fmtowns_base_palette_rgb6(exe, es, 0, palette) ||
        !check_sprite(graphics, gs, 575, 23, 14,
                      (1u<<0)|(1u<<1)|(1u<<2)|(1u<<13)) ||
        !check_sprite(graphics, gs, 534, 61, 7,
                      (1u<<0)|(1u<<1)|(1u<<3)|(1u<<5)|(1u<<12)) ||
        !csb_v22_boulder_textures((const uint8_t (*)[3])palette, color, detail,
                                 sizeof(color))) goto done;
    for (size_t i = 0; i < sizeof(color); i += 4) {
        if (color[i] != color[i+1] || color[i] != color[i+2] ||
            color[i] < 100 || color[i] > 185 || color[i+3] != 255 ||
            detail[i+2] < 240 || detail[i+3] < 180) goto done;
    }
    if (!csb_v22_torch_textures((const uint8_t (*)[3])palette, color, detail,
                               sizeof(color))) goto done;
    for (int y = 0; y < 64; ++y) for (int x = 0; x < 96; ++x) {
        size_t i = ((size_t)y*128u+x)*4u;
        if (color[i+3] != 255 || detail[i+2] < 240) goto done;
        if (x < 32 && !(color[i] > color[i+1] && color[i+1] > color[i+2]))
            goto done;
        if (x >= 32 && x < 64 &&
            (color[i] != color[i+1] || color[i] != color[i+2])) goto done;
        if (x >= 64 && !(color[i] > color[i+1] && color[i+2] < color[i+1]))
            goto done;
    }
    ok = 1;
done:
    free(graphics);
    free(exe);
    return !ok;
}
