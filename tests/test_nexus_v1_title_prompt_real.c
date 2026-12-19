#include "nexus_v1_retail_title_menu_renderer.h"
#include "nexus_v1_title_nbg0_source.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(int argc, char **argv)
{
    int english = argc == 2 && strcmp(argv[1], "--english") == 0;
    int french = argc == 2 && strcmp(argv[1], "--french") == 0;
    const char *path = getenv(french ? "FIRESTAFF_NEXUS_FRENCH_TITLE_BIN" :
        english ? "FIRESTAFF_NEXUS_ENGLISH_TITLE_BIN" : "FIRESTAFF_NEXUS_JAPANESE_TITLE_BIN");
    const char *cg_path = getenv("FIRESTAFF_NEXUS_JAPANESE_TITLE_CG");
    const char *reference_path = french ? NULL : getenv("FIRESTAFF_NEXUS_YMIR_COMMAND171_EXPECTED_RGB");
    Nexus_TitleScreen title = {0};
    Nexus_Framebuffer *frame = NULL;
    uint8_t *reference = NULL;
    uint8_t *cg = NULL, *rgba = NULL, *overlay = NULL;
    FILE *file = NULL;
    size_t i, opaque = 0;
    int ok = 0;
    if (!path) {
        puts("SKIP: regional retail TITLE.BIN not supplied");
        return 77;
    }
    file = fopen(path, "rb");
    title.retail_menu_source_size = 112216U;
    title.retail_menu_source_region = french ? NEXUS_V1_TITLE_MENU_SOURCE_FRENCH :
        english ? NEXUS_V1_TITLE_MENU_SOURCE_ENGLISH : NEXUS_V1_TITLE_MENU_SOURCE_JAPANESE;
    title.retail_menu_source_bytes = malloc(title.retail_menu_source_size);
    title.retail_menu_nbg0_bitmap = malloc(NEXUS_V1_TITLE_NBG0_BITMAP_BYTES);
    frame = malloc(sizeof(*frame));
    if (!file || !title.retail_menu_source_bytes || !title.retail_menu_nbg0_bitmap ||
        !frame || fread(title.retail_menu_source_bytes, 1, title.retail_menu_source_size, file)
            != title.retail_menu_source_size || fgetc(file) != EOF ||
        !nexus_v1_title_nbg0_build_bitmap(title.retail_menu_source_bytes,
            title.retail_menu_source_size, title.retail_menu_nbg0_bitmap,
            NEXUS_V1_TITLE_NBG0_BITMAP_BYTES)) goto done;
    /* All three retail files place DGT2/PP record 21 at this offset. */
    if (memcmp(title.retail_menu_source_bytes + 0x1ef8U, "DGT2\0\0\0\x15pp\0\xa8\0\x0c", 14U))
        goto done;
    nexus_fb_init(frame);
    if (!nexus_v1_retail_title_prompt_render(&title, frame)) {
        fputs("FAIL: source-bound prompt cannot be represented in indexed output\n", stderr);
        goto done;
    }
    if (reference_path) {
        uint64_t hash = UINT64_C(1469598103934665603);
        size_t n;
        FILE *capture = fopen(reference_path, "rb");
        reference = malloc((size_t)NEXUS_FB_W * NEXUS_FB_H * 3U);
        if (!capture || !reference || fread(reference, 1, (size_t)NEXUS_FB_W *
            NEXUS_FB_H * 3U, capture) != (size_t)NEXUS_FB_W * NEXUS_FB_H * 3U ||
            fgetc(capture) != EOF) {
            if (capture) fclose(capture);
            goto done;
        }
        fclose(capture);
        for (n = 0; n < (size_t)NEXUS_FB_W * NEXUS_FB_H * 3U; ++n) {
            hash ^= reference[n];
            hash *= UINT64_C(1099511628211);
        }
        if (hash != UINT64_C(0x8bb488038be0d09b)) goto done;
    }
    for (i = 0; i < 168U * 12U; ++i) {
        const uint8_t *source = title.retail_menu_source_bytes;
        unsigned packed = source[0x1f26U + i / 2U];
        unsigned index = i & 1U ? packed & 15U : packed >> 4U;
        unsigned word;
        uint32_t expected, raw;
        size_t pixel;
        if (!index) continue;
        ++opaque;
        word = ((unsigned)source[0x1f06U + index * 2U] << 8U) |
               source[0x1f07U + index * 2U];
        raw = UINT32_C(0xff000000) | ((word & 31U) << 19U) |
            (((word >> 5U) & 31U) << 11U) | (((word >> 10U) & 31U) << 3U);
        expected = UINT32_C(0xff000000) | ((((raw >> 16U) & 255U) * 31U / 32U) << 16U) |
            ((((raw >> 8U) & 255U) * 31U / 32U) << 8U) | ((raw & 255U) * 31U / 32U);
        pixel = (164U + i / 168U) * NEXUS_FB_W + 79U + i % 168U;
        if (frame->palette[frame->color_buffer[pixel]] != expected) {
            fprintf(stderr, "FAIL: Start pixel %zu expected %08x got %08x\n",
                i, (unsigned)expected, (unsigned)frame->palette[frame->color_buffer[pixel]]);
            goto done;
        }
        if (reference && (reference[pixel * 3U] != (uint8_t)(raw >> 16U) ||
            reference[pixel * 3U + 1U] != (uint8_t)(raw >> 8U) ||
            reference[pixel * 3U + 2U] != (uint8_t)raw)) goto done;
    }
    if (opaque != (french ? 926U : 963U)) goto done;
    overlay = malloc((size_t)NEXUS_FB_W * NEXUS_FB_H * 4U);
    if (!overlay) goto done;
    memset(overlay, 0x5a, (size_t)NEXUS_FB_W * NEXUS_FB_H * 4U);
    if (nexus_v1_retail_title_prompt_overlay_rgba(&title, overlay, 1U) || overlay[0] != 0x5a)
        goto done;
    for (i = 0; i < (size_t)NEXUS_FB_W * NEXUS_FB_H; ++i) {
        overlay[i * 4U] = overlay[i * 4U + 1U] = overlay[i * 4U + 2U] = 0;
        overlay[i * 4U + 3U] = 255U;
    }
    if (!nexus_v1_retail_title_prompt_overlay_rgba(&title, overlay,
            (size_t)NEXUS_FB_W * NEXUS_FB_H * 4U)) goto done;
    for (i = 0; i < (size_t)NEXUS_FB_W * NEXUS_FB_H; ++i) {
        uint32_t color = frame->palette[frame->color_buffer[i]];
        if (overlay[i * 4U] != (uint8_t)(color >> 16U) ||
            overlay[i * 4U + 1U] != (uint8_t)(color >> 8U) ||
            overlay[i * 4U + 2U] != (uint8_t)color || overlay[i * 4U + 3U] != 255U)
            goto done;
    }
    /* A source-derived underlay checks that transparent pixels survive. */
    for (i = 0; i < (size_t)NEXUS_FB_W * NEXUS_FB_H; ++i) {
        const uint8_t *source = title.retail_menu_source_bytes + (i % 1024U) * 3U;
        memcpy(overlay + i * 4U, source, 3U);
        overlay[i * 4U + 3U] = 255U;
    }
    if (!nexus_v1_retail_title_prompt_overlay_rgba(&title, overlay,
            (size_t)NEXUS_FB_W * NEXUS_FB_H * 4U)) goto done;
    for (i = 0; i < (size_t)NEXUS_FB_W * NEXUS_FB_H; ++i) {
        size_t x = i % NEXUS_FB_W, y = i / NEXUS_FB_W;
        int prompt = 0;
        if (x >= 79U && x < 247U && y >= 164U && y < 176U) {
            size_t dot = (y - 164U) * 168U + x - 79U;
            unsigned packed = title.retail_menu_source_bytes[0x1f26U + dot / 2U];
            prompt = (dot & 1U) ? (packed & 15U) != 0 : (packed >> 4U) != 0;
        }
        if (!prompt && !title.retail_menu_nbg0_bitmap[y * 512U + x] &&
            memcmp(overlay + i * 4U, title.retail_menu_source_bytes + (i % 1024U) * 3U, 3U))
            goto done;
    }
    if (cg_path) {
        FILE *cg_file = fopen(cg_path, "rb");
        size_t pixel;
        cg = malloc(167968U);
        rgba = malloc((size_t)NEXUS_FB_W * NEXUS_FB_H * 4U);
        if (!cg_file || !cg || !rgba || fread(cg, 1, 167968U, cg_file) != 167968U ||
            fgetc(cg_file) != EOF) {
            if (cg_file) fclose(cg_file);
            goto done;
        }
        fclose(cg_file);
        if (!nexus_v1_title_decode_mapd(title.retail_menu_source_bytes + 0xe278U,
                title.retail_menu_source_size - 0xe278U, cg, 167968U, &title) ||
            !nexus_v1_title_render_boot_rgba(&title, nexus_title_boot_start_ready_frames(),
                rgba, (size_t)NEXUS_FB_W * NEXUS_FB_H * 4U)) goto done;
        for (pixel = 0; pixel < (size_t)NEXUS_FB_W * NEXUS_FB_H; ++pixel) {
            uint32_t color = frame->palette[frame->color_buffer[pixel]];
            if (rgba[pixel * 4U] != (uint8_t)(color >> 16U) ||
                rgba[pixel * 4U + 1U] != (uint8_t)(color >> 8U) ||
                rgba[pixel * 4U + 2U] != (uint8_t)color || rgba[pixel * 4U + 3U] != 255U)
                goto done;
        }
    }
    title.retail_menu_source_bytes[0] ^= 1U;
    if (nexus_v1_retail_title_prompt_render(&title, frame)) goto done;
    title.retail_menu_source_bytes[0] ^= 1U;
    title.retail_menu_source_region = french ? NEXUS_V1_TITLE_MENU_SOURCE_ENGLISH :
                                               NEXUS_V1_TITLE_MENU_SOURCE_FRENCH;
    if (nexus_v1_retail_title_prompt_render(&title, frame)) goto done;
    ok = 1;
    puts("PASS: retail Start sprite, regional opaque pixels and source rejection");
done:
    if (file) fclose(file);
    free(title.retail_menu_source_bytes);
    free(title.retail_menu_nbg0_bitmap);
    for (i = 0; i < NEXUS_V1_TITLE_MAP_COUNT; ++i) free(title.decoded_map_pixels[i]);
    free(cg);
    free(rgba);
    free(overlay);
    free(reference);
    free(frame);
    return ok ? 0 : 1;
}
