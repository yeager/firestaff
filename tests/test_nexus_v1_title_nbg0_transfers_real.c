#include "nexus_v1_title_nbg0_source.h"
#include "firestaff_x68k_media_receipt.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int read_exact(const char *path, uint8_t *bytes, size_t size)
{
    FILE *f = fopen(path, "rb");
    int ok;
    if (!f) return 0;
    ok = fread(bytes, 1, size, f) == size && fgetc(f) == EOF;
    fclose(f);
    return ok;
}

static int hash_matches(const uint8_t *bytes, size_t size, const char *expected)
{
    char actual[65];
    return firestaff_x68k_media_receipt_sha256_hex(bytes, size, actual,
                                                  sizeof(actual)) == 0 &&
           strcmp(actual, expected) == 0;
}

int main(void)
{
    const char *title_path = getenv("FIRESTAFF_NEXUS_JAPANESE_TITLE_BIN");
    const char *root = getenv("FIRESTAFF_NEXUS_YMIR_FRAME8037_CAPTURE_DIR");
    uint8_t *title = NULL, *vram = NULL, *bitmap = NULL;
    uint8_t cram[0x1000U], palette[NEXUS_V1_TITLE_NBG0_PALETTE_BYTES];
    char path[4096];
    int result = 1, n;
    if (!title_path || !root) return 77;
    n = snprintf(path, sizeof(path), "%s/vdp2-vram.bin", root);
    if (n < 0 || (size_t)n >= sizeof(path)) return 1;
    title = malloc(112216U);
    vram = malloc(0x80000U);
    bitmap = malloc(NEXUS_V1_TITLE_NBG0_BITMAP_BYTES);
    if (!title || !vram || !bitmap ||
        !read_exact(title_path, title, 112216U) ||
        !read_exact(path, vram, 0x80000U) ||
        !hash_matches(title, 112216U, "51f1f18b68acf5993b00ffcb458ef2a7372b21595656f3ed5b95520c9a305fc3") ||
        !hash_matches(vram, 0x80000U, "de1a77427dc62457eb4b59fa0424fd25e9768ce229505445311929d3bdae405c")) {
        fprintf(stderr, "retail title or Ymir VRAM identity mismatch\n");
        goto done;
    }
    n = snprintf(path, sizeof(path), "%s/vdp2-cram.bin", root);
    if (n < 0 || (size_t)n >= sizeof(path) ||
        !read_exact(path, cram, sizeof(cram)) ||
        !hash_matches(cram, sizeof(cram), "db282593790dec4a2bf8f76293c0458a1a140adc3351650bd56a417f0359e0de") ||
        !nexus_v1_title_nbg0_build_palette(title, 112216U, palette, sizeof(palette)) ||
        memcmp(palette, cram, sizeof(palette)) != 0) {
        fprintf(stderr, "title NBG0 palette differs from Ymir frame 8037\n");
        goto done;
    }
    memset(bitmap, 0x5a, NEXUS_V1_TITLE_NBG0_BITMAP_BYTES);
    if (nexus_v1_title_nbg0_build_bitmap(title, 112216U, bitmap,
            NEXUS_V1_TITLE_NBG0_BITMAP_BYTES - 1U) ||
        bitmap[0] != 0x5a || bitmap[NEXUS_V1_TITLE_NBG0_BITMAP_BYTES - 1U] != 0x5a)
        goto done;
    title[0] ^= 1U;
    if (nexus_v1_title_nbg0_build_bitmap(title, 112216U, bitmap,
            NEXUS_V1_TITLE_NBG0_BITMAP_BYTES) || bitmap[0] != 0x5a)
        goto done;
    title[0] ^= 1U;
    if (!nexus_v1_title_nbg0_build_bitmap(title, 112216U, bitmap,
            NEXUS_V1_TITLE_NBG0_BITMAP_BYTES) ||
        memcmp(bitmap, vram, NEXUS_V1_TITLE_NBG0_BITMAP_BYTES) != 0) {
        fprintf(stderr, "title NBG0 bitmap differs from Ymir frame 8037\n");
        goto done;
    }
    printf("PASS: all %u Japanese title NBG0 bytes match Ymir frame 8037\n",
           (unsigned)NEXUS_V1_TITLE_NBG0_BITMAP_BYTES);
    result = 0;
done:
    free(bitmap); free(vram); free(title);
    return result;
}
