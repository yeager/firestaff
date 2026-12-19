#include "nexus_v1_title_cg.h"

#include <stdio.h>
#include <limits.h>
#include <stdlib.h>
#include <string.h>

static int read_exact(const char *path, uint8_t *data, size_t size)
{
    FILE *f = fopen(path, "rb");
    int ok;
    if (!f) return 0;
    ok = fread(data, 1, size, f) == size && fgetc(f) == EOF;
    fclose(f);
    return ok;
}

int main(int argc, char **argv)
{
    static uint8_t vram[0x80000], capture[0x80000];
    uint8_t *source;
    const char *path = getenv("FIRESTAFF_NEXUS_JAPANESE_TITLE_CG");
    const char *capture_path = getenv("FIRESTAFF_NEXUS_TITLE_VDP2_VRAM");
    (void)argv;
    memset(vram, 0x5a, sizeof(vram));
    if (nexus_v1_title_cg_upload(NULL, NEXUS_TITLE_CG_MEMBER_BYTES, vram, sizeof(vram))) return 1;
    if (argc < 2) return 0;
    if (!path || !capture_path) return 77;
    source = malloc(NEXUS_TITLE_CG_MEMBER_BYTES);
    if (!source) return 1;
    if (!read_exact(path, source, NEXUS_TITLE_CG_MEMBER_BYTES) ||
        !read_exact(capture_path, capture, sizeof(capture))) goto fail;
    {
        uint32_t palette[16], pixels[64];
        size_t i;
        for (i = 0; i < 16; ++i) palette[i] = (uint32_t)i;
        if (nexus_v1_title_cg_render_tile(source, -1, 0, palette, pixels) ||
            nexus_v1_title_cg_render_tile(source, NEXUS_TITLE_CG_MEMBER_BYTES,
                                         INT_MAX, palette, pixels) ||
            nexus_v1_title_cg_render_tile(source, NEXUS_TITLE_CG_MEMBER_BYTES,
                                         NEXUS_TITLE_CG_TILE_COUNT, palette, pixels) ||
            !nexus_v1_title_cg_render_tile(source, NEXUS_TITLE_CG_MEMBER_BYTES,
                                          NEXUS_TITLE_CG_TILE_COUNT - 1, palette, pixels)) goto fail;
        for (i = 0; i < 64; ++i) {
            unsigned byte = source[(NEXUS_TITLE_CG_TILE_COUNT - 1) * 32 + i / 2];
            unsigned nibble = (i & 1U) ? byte & 15U : byte >> 4U;
            if (pixels[i] != palette[nibble]) goto fail;
        }
    }
    if (nexus_v1_title_cg_upload(source, NEXUS_TITLE_CG_MEMBER_BYTES, vram, sizeof(vram) - 1) ||
        vram[NEXUS_TITLE_CG_VDP2_OFFSET] != 0x5a) goto fail;
    if (!nexus_v1_title_cg_upload(source, NEXUS_TITLE_CG_MEMBER_BYTES, vram, sizeof(vram)) ||
        memcmp(vram + NEXUS_TITLE_CG_VDP2_OFFSET, source, NEXUS_TITLE_CG_MEMBER_BYTES) ||
        memcmp(vram + NEXUS_TITLE_CG_VDP2_OFFSET, capture + NEXUS_TITLE_CG_VDP2_OFFSET,
               NEXUS_TITLE_CG_MEMBER_BYTES) ||
        vram[NEXUS_TITLE_CG_VDP2_OFFSET - 1] != 0x5a ||
        vram[NEXUS_TITLE_CG_VDP2_OFFSET + NEXUS_TITLE_CG_MEMBER_BYTES] != 0x5a) goto fail;
    source[0] ^= 1;
    if (nexus_v1_title_cg_upload(source, NEXUS_TITLE_CG_MEMBER_BYTES, vram, sizeof(vram))) goto fail;
    free(source);
    puts("PASS: TITLE.CG upload matches the complete Ymir VRAM span");
    return 0;
fail:
    free(source);
    return 1;
}
