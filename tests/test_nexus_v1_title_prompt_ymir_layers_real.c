#include "nexus_v1_retail_title_menu_renderer.h"
#include "nexus_v1_title_nbg0_source.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static uint32_t le32(const uint8_t *p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8U) |
           ((uint32_t)p[2] << 16U) | ((uint32_t)p[3] << 24U);
}

static uint8_t *read_pinned(const char *path, size_t size, uint64_t expected)
{
    FILE *file = fopen(path, "rb");
    uint8_t *bytes = malloc(size);
    uint64_t hash = UINT64_C(1469598103934665603);
    size_t i;
    if (!file || !bytes || fread(bytes, 1, size, file) != size || fgetc(file) != EOF) {
        if (file) fclose(file);
        free(bytes);
        return NULL;
    }
    fclose(file);
    for (i = 0; i < size; ++i) {
        hash ^= bytes[i];
        hash *= UINT64_C(1099511628211);
    }
    if (hash != expected) { free(bytes); return NULL; }
    return bytes;
}

int main(void)
{
    const char *title_path = getenv("FIRESTAFF_NEXUS_JAPANESE_TITLE_BIN");
    const char *layer_path = getenv("FIRESTAFF_NEXUS_YMIR_TITLE_LAYERS");
    const char *frame_path = getenv("FIRESTAFF_NEXUS_YMIR_TITLE_RENDERED");
    const size_t pixels = (size_t)NEXUS_FB_W * NEXUS_FB_H;
    Nexus_TitleScreen title = {0};
    uint8_t *layers = NULL, *frame = NULL, *rgba = NULL, *priorities = NULL;
    uint8_t seen[NEXUS_FB_H][2] = {{0}};
    size_t offset = 8U, x, y, matches = 0, prompt_matches = 0;
    int ok = 0;
    if (!title_path && !layer_path && !frame_path) return 77;
    if (!title_path || !layer_path || !frame_path) return 1;
    title.retail_menu_source_size = 112216U;
    title.retail_menu_source_region = NEXUS_V1_TITLE_MENU_SOURCE_JAPANESE;
    title.retail_menu_source_bytes = read_pinned(title_path, 112216U, UINT64_C(0x064414f722d0409c));
    title.retail_menu_nbg0_bitmap = malloc(NEXUS_V1_TITLE_NBG0_BITMAP_BYTES);
    layers = read_pinned(layer_path, 3054472U, UINT64_C(0x58bc77c33bc65176));
    frame = read_pinned(frame_path, pixels * 4U, UINT64_C(0x9620590d57052ec7));
    rgba = malloc(pixels * 4U);
    priorities = calloc(pixels * 2U, 1U);
    if (!title.retail_menu_source_bytes || !title.retail_menu_nbg0_bitmap || !layers ||
        !frame || !rgba || !priorities || memcmp(layers, "YMLYR001", 8U) ||
        !nexus_v1_title_nbg0_build_bitmap(title.retail_menu_source_bytes, 112216U,
            title.retail_menu_nbg0_bitmap, NEXUS_V1_TITLE_NBG0_BITMAP_BYTES)) goto done;
    memset(rgba, 0, pixels * 4U);
    while (offset < 3054472U) {
        unsigned row, layer, width;
        const uint8_t *colors, *priority;
        if (3054472U - offset < 28U || le32(layers + offset) != 0U ||
            le32(layers + offset + 8U) != 1U) goto done;
        row = le32(layers + offset + 20U);
        layer = layers[offset + 25U];
        width = (unsigned)layers[offset + 26U] | ((unsigned)layers[offset + 27U] << 8U);
        offset += 28U;
        if (row >= NEXUS_FB_H || width != NEXUS_FB_W || 3054472U - offset < width * 6U)
            goto done;
        colors = layers + offset;
        priority = colors + width * 4U;
        if (layer == 0U || layer == 2U) {
            unsigned index = layer == 0U ? 0U : 1U;
            if (seen[row][index]++) goto done;
            for (x = 0; x < width; ++x) {
                size_t pixel = (size_t)row * width + x;
                priorities[index * pixels + pixel] = priority[x];
                if (!index) {
                    memcpy(rgba + pixel * 4U, colors + x * 4U, 3U);
                    rgba[pixel * 4U + 3U] = 255U;
                }
            }
        }
        offset += width * 6U;
    }
    for (y = 0; y < NEXUS_FB_H; ++y) if (!seen[y][0] || !seen[y][1]) goto done;
    if (!nexus_v1_retail_title_prompt_overlay_rgba(&title, rgba, pixels * 4U)) goto done;
    for (y = 0; y < NEXUS_FB_H; ++y) for (x = 0; x < NEXUS_FB_W; ++x) {
        size_t pixel = y * NEXUS_FB_W + x;
        if (priorities[pixel] != 2U || priorities[pixels + pixel] != 4U ||
            !title.retail_menu_nbg0_bitmap[y * 512U + x] ||
            (x >= 79U && x < 247U && y >= 164U && y < 176U)) continue;
        if (memcmp(rgba + pixel * 4U, frame + pixel * 4U, 3U)) goto done;
        ++matches;
    }
    for (y = 0; y < 12U; ++y) for (x = 0; x < 168U; ++x) {
        size_t dot = y * 168U + x;
        unsigned packed = title.retail_menu_source_bytes[0x1f26U + dot / 2U];
        unsigned index = dot & 1U ? packed & 15U : packed >> 4U;
        size_t pixel = (y + 164U) * NEXUS_FB_W + x + 79U;
        if (!index) continue;
        if (priorities[pixel] != 5U || priorities[pixels + pixel] != 0U ||
            memcmp(rgba + pixel * 4U, frame + pixel * 4U, 3U)) goto done;
        ++prompt_matches;
    }
    ok = matches == 13405U && prompt_matches == 963U;
done:
    free(title.retail_menu_source_bytes);
    free(title.retail_menu_nbg0_bitmap);
    free(layers); free(frame); free(rgba); free(priorities);
    if (ok) puts("PASS: 13405 NBG0 and 963 Start pixels match the Ymir composed frame");
    return ok ? 0 : 1;
}
