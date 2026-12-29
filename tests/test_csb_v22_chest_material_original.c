/* G498 supplies the CSB chest's brown panels and gold fittings. */
#include "csb_v22_shared_chest.h"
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

int main(int argc, char **argv)
{
    size_t gs = 0, es = 0;
    uint8_t *graphics, *exe, palette[256][3], pixels[47*27];
    uint8_t color[CSB_V22_CHEST_TEXTURE_BYTES], detail[CSB_V22_CHEST_TEXTURE_BYTES];
    CSB_V1_FmtownsItemDecodeReceipt receipt;
    float *vertices = malloc(10000u*8u*sizeof(float));
    int count = 0, wood = 0, gold = 0, ok = 0;
    unsigned seen = 0;
    if (argc != 3) { free(vertices); return 2; }
    graphics = read_media(argv[1], &gs);
    exe = read_media(argv[2], &es);
    if (!graphics || !exe) { free(vertices); free(graphics); free(exe); return 77; }
    if (!vertices || !csb_v22_fmtowns_base_palette_rgb6(exe, es, 0, palette) ||
        !csb_v1_fmtowns_graphics_decode_item(graphics, gs, 498, pixels,
                                            sizeof(pixels), &receipt) ||
        receipt.width != 47 || receipt.height != 27 ||
        !csb_v22_shared_chest_textures((const uint8_t (*)[3])palette, color, detail,
                                      sizeof(color)) ||
        !csb_v22_shared_chest_build(0, vertices, 10000u*8u, &count)) goto done;
    for (size_t i = 0; i < sizeof(pixels); ++i) {
        if (pixels[i] > 15) goto done;
        seen |= 1u << pixels[i];
    }
    if (!(seen & (1u<<3)) || !(seen & (1u<<5)) || !(seen & (1u<<11)) ||
        !(seen & (1u<<10))) goto done;
    for (int i = 0; i < count; ++i) {
        const float *v = vertices + 8*i;
        if (!(v[3] > 0 && v[3] < 1 && v[4] > 0 && v[4] < 1)) goto done;
        wood += v[3] < 0.5f && v[4] > 0.65f;
        gold += v[3] > 0.65f && v[4] < 0.45f;
    }
    if (wood < 100 || gold < 100) goto done;
    /* The sampled gold ramp must be brighter and yellower than the wood. */
    size_t w = (46u*128u+45u)*4u, g = (25u*128u+96u)*4u;
    if (color[w] <= color[w+1] || color[g+1] <= color[w+1] ||
        detail[w+3] <= detail[g+3]) goto done;
    printf("G498 inks=%04x wood=%d gold=%d\n", seen, wood, gold);
    ok = 1;
done:
    free(vertices);
    free(graphics);
    free(exe);
    return !ok;
}
