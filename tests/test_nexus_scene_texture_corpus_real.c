#include "nexus_v1_scene_texture_upload.h"
#include "nexus_v1_dgn_texture_decode.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static unsigned word(const uint8_t *p)
{
    return ((unsigned)p[0] << 8) | p[1];
}

static int verify_level(const char *path, unsigned level, size_t *total,
                        size_t *indexed, size_t *reused)
{
    static uint8_t dgn[1024 * 1024], vram[0x80000], pixels[504 * 255 * 2];
    uint16_t palette[16];
    size_t size, count = 0;
    FILE *f = fopen(path, "rb");
    if (!f) return 0;
    size = fread(dgn, 1, sizeof(dgn), f);
    if (ferror(f) || fgetc(f) != EOF) { fclose(f); return 0; }
    fclose(f);
    if (size < 32) return 0;
    size_t section = (size_t)word(dgn + 20) * 2048u;
    if (section >= size) return 0;
    for (size_t pos = section; pos <= size - 20u; pos += 20u) {
        Nexus_V1_DgnTextureDecodeReceipt decoded;
        uint8_t descriptor[10];
        const uint8_t *source = dgn + pos;
        unsigned id = word(source), encoding = word(source + 2);
        size_t bytes, clut;
        if (id == 0xffffu) break;
        if (id != count || count > 65535u ||
            nexus_v1_dgn_texture_decode(dgn, (int)size, (int)id, pixels,
                sizeof(pixels), palette, 16, &decoded) != NEXUS_V1_DGN_TEXTURE_DECODE_OK ||
            !nexus_v1_scene_texture_upload(dgn, size, 1, (uint16_t)id, 0x10000u,
                0x70000u, 0, vram, sizeof(vram), descriptor)) goto fail;
        if (word(descriptor) * 8u != 0x10000u ||
            word(descriptor + 2) != decoded.width * 32u + decoded.height ||
            word(descriptor + 4) != encoding ||
            word(descriptor + 8) != (decoded.image_bytes + 31u) / 32u) goto fail;
        bytes = decoded.image_bytes;
        if (encoding == 8u) {
            size_t pixels_count = (size_t)decoded.width * decoded.height;
            if ((decoded.width & 1u) || bytes != pixels_count / 2u ||
                word(descriptor + 6) != word(source + 4)) goto fail;
            for (size_t i = 0; i < pixels_count; i += 2u)
                if (vram[0x10000u + i / 2u] !=
                    (uint8_t)((pixels[i] << 4u) | pixels[i + 1u])) goto fail;
            clut = 0x70000u + (size_t)word(descriptor + 6) * 32u;
            if (clut > sizeof(vram) - 32u) goto fail;
            for (size_t i = 0; i < 16u; ++i)
                if (word(vram + clut + i * 2u) != palette[i]) goto fail;
            ++*indexed;
            if (!source[16] && !source[17] && !source[18] && !source[19])
                ++*reused;
        } else if (encoding == 40u) {
            if (memcmp(vram + 0x10000u, pixels, bytes)) goto fail;
        } else goto fail;
        ++count;
        ++*total;
    }
    return count > 0;
fail:
    fprintf(stderr, "FAIL: level %u descriptor %zu\n", level, count);
    return 0;
}

int main(int argc, char **argv)
{
    size_t total = 0, indexed = 0, reused = 0;
    if (argc != 2) return 77;
    for (unsigned level = 0; level < 16; ++level) {
        char path[4096];
        int n = snprintf(path, sizeof(path), "%s/LEV%02u.DGN", argv[1], level);
        if (n < 0 || (size_t)n >= sizeof(path) ||
            !verify_level(path, level, &total, &indexed, &reused)) return 1;
    }
    printf("PASS: %zu source uploads, %zu indexed, %zu reused palettes\n",
           total, indexed, reused);
    return total == 1678u && indexed == 1553u && reused == 287u ? 0 : 1;
}
