#include "nexus_v1_retail_title_menu_renderer.h"
#include "nexus_v1_title_nbg0_source.h"
#include "nexus_v1_title_menu_layout.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static uint32_t le32(const uint8_t *p)
{
    return (uint32_t)p[0] | (uint32_t)p[1] << 8U |
        (uint32_t)p[2] << 16U | (uint32_t)p[3] << 24U;
}

static uint8_t *read_pinned(const char *path, size_t size, uint64_t expected)
{
    FILE *file = fopen(path, "rb");
    uint8_t *bytes = malloc(size);
    uint64_t hash = UINT64_C(1469598103934665603);
    size_t i;
    if (!file || !bytes || fread(bytes, 1, size, file) != size ||
        fgetc(file) != EOF) {
        if (file) fclose(file);
        free(bytes);
        return NULL;
    }
    fclose(file);
    for (i = 0; i < size; ++i) {
        hash ^= bytes[i];
        hash *= UINT64_C(1099511628211);
    }
    if (hash != expected) {
        free(bytes);
        return NULL;
    }
    return bytes;
}

typedef struct {
    uint64_t layers_hash, frame_hash;
    unsigned frame_index, serial, marker;
    size_t sprite_pixels;
} Capture;

static int check_capture(const char *title_path, const char *dm_path,
    const char *layers_path, const char *frame_path, const Capture *capture,
    unsigned pass)
{
    const size_t pixels = (size_t)NEXUS_FB_W * NEXUS_FB_H;
    const size_t layer_size = 6108936U;
    Nexus_TitleScreen title = {0};
    Nexus_V1_RetailTitleMenuState menu;
    uint8_t *dm = NULL, *layers = NULL, *frame = NULL, *rgba = NULL;
    uint8_t *priority = NULL;
    uint8_t seen[NEXUS_FB_H][2] = {{0}};
    size_t offset = 8U, x, y, matches = 0, sprite_matches = 0;
    int ok = 0;

    if (!title_path || !dm_path || !layers_path || !frame_path || !capture ||
        pass > 1U) return 0;
    title.retail_menu_source_size = 112216U;
    title.retail_menu_source_region = NEXUS_V1_TITLE_MENU_SOURCE_JAPANESE;
    title.retail_menu_source_bytes = read_pinned(title_path, 112216U,
        UINT64_C(0x064414f722d0409c));
    dm = read_pinned(dm_path, 555144U, UINT64_C(0x8d82bb551f4c5b67));
    layers = read_pinned(layers_path, layer_size, capture->layers_hash);
    frame = read_pinned(frame_path, pixels * 4U, capture->frame_hash);
    title.retail_menu_nbg0_bitmap = malloc(NEXUS_V1_TITLE_NBG0_BITMAP_BYTES);
    rgba = calloc(pixels, 4U);
    priority = calloc(pixels * 2U, 1U);
    if (!title.retail_menu_source_bytes || !dm || !layers || !frame ||
        !title.retail_menu_nbg0_bitmap || !rgba || !priority ||
        memcmp(layers, "YMLYR001", 8U) ||
        !nexus_v1_title_nbg0_build_bitmap(title.retail_menu_source_bytes, 112216U,
            title.retail_menu_nbg0_bitmap, NEXUS_V1_TITLE_NBG0_BITMAP_BYTES))
        goto done;
    for (x = 0; x < 3U; ++x)
        if (!nexus_v1_title_menu_layout(dm, 555144U, x, 0,
            title.retail_menu_layout[x], NEXUS_V1_TITLE_MENU_SPRITE_COUNT))
            goto done;
    title.retail_menu_layout_valid = 1;
    nexus_v1_retail_title_menu_init(&menu);
    if (nexus_v1_retail_title_menu_reduce(&menu,
            NEXUS_V1_RETAIL_TITLE_MENU_INPUT_OPEN, 0) !=
            NEXUS_V1_RETAIL_TITLE_MENU_RESULT_MENU_OPENED) goto done;
    /* Each capture binds a marker phase without establishing its initial
     * value at the live transition. */
    menu.marker_clock.frame = (uint16_t)capture->marker;
    while (offset < layer_size) {
        unsigned row, layer, width, index;
        const uint8_t *colors, *priorities;
        if (layer_size - offset < 28U || le32(layers + offset) != capture->frame_index ||
            le32(layers + offset + 8U) != capture->serial) {
            /* The second complete pass is present in the same trace. */
            if (layer_size - offset < 28U || le32(layers + offset) != capture->frame_index ||
                le32(layers + offset + 8U) != capture->serial + 1U) goto done;
        }
        row = le32(layers + offset + 20U);
        layer = layers[offset + 25U];
        width = (unsigned)layers[offset + 26U] |
            (unsigned)layers[offset + 27U] << 8U;
        index = layer == 0U ? 0U : 1U;
        offset += 28U;
        if (row >= NEXUS_FB_H || width != NEXUS_FB_W ||
            layer_size - offset < width * 6U) goto done;
        colors = layers + offset;
        priorities = colors + width * 4U;
        if (le32(layers + offset - 20U) == capture->serial + pass &&
            (layer == 0U || layer == 2U)) {
            if (seen[row][index]++) goto done;
            for (x = 0; x < width; ++x) {
                size_t pixel = (size_t)row * width + x;
                priority[index * pixels + pixel] = priorities[x];
                if (!index) {
                    /* Priority-five menu sprites must come from TITLE.BIN.
                     * Retain the captured scene only for other priorities. */
                    if (priorities[x] && priorities[x] != 5U)
                        memcpy(rgba + pixel * 4U, colors + x * 4U, 3U);
                    rgba[pixel * 4U + 3U] = 255U;
                }
            }
        }
        offset += width * 6U;
    }
    for (y = 0; y < NEXUS_FB_H; ++y)
        if (!seen[y][0] || !seen[y][1]) goto done;
    if (!nexus_v1_retail_title_menu_overlay_rgba(&title, &menu, 0,
            rgba, pixels * 4U)) goto done;
    /* Compare the visible NBG0 and menu sprite priority. Other sprite
     * commands are not yet source-bound by the menu overlay. */
    for (y = 0; y < NEXUS_FB_H; ++y) for (x = 0; x < NEXUS_FB_W; ++x) {
        size_t pixel = y * NEXUS_FB_W + x;
        if (priority[pixel] == 5U) {
            if (memcmp(rgba + pixel * 4U, frame + pixel * 4U, 3U)) goto done;
            ++sprite_matches;
        }
        if (priority[pixels + pixel] != 4U || priority[pixel] >= 4U) continue;
        if (!title.retail_menu_nbg0_bitmap[y * 512U + x] ||
            memcmp(rgba + pixel * 4U, frame + pixel * 4U, 3U)) goto done;
        ++matches;
    }
    ok = matches == 18513U && sprite_matches == capture->sprite_pixels;
done:
    free(title.retail_menu_source_bytes);
    free(title.retail_menu_nbg0_bitmap);
    free(dm); free(layers); free(frame); free(rgba); free(priority);
    if (ok) printf("PASS: %zu NBG0 and %zu menu sprite pixels match Ymir frame %u pass %u\n",
        matches, sprite_matches, capture->frame_index, capture->serial + pass);
    return ok;
}

int main(void)
{
    static const Capture captures[] = {
        {UINT64_C(0x89d3e61c0d860c93), UINT64_C(0x6f7ded538836de18),
            89U, 179U, 5U, 1451U},
        {UINT64_C(0x9642e97612e2dce7), UINT64_C(0x5ad419b92d6ead38),
            8037U, 9092U, 3U, 1461U}
    };
    const char *title = getenv("FIRESTAFF_NEXUS_JAPANESE_TITLE_BIN");
    const char *dm = getenv("FIRESTAFF_NEXUS_JAPANESE_DM_BIN");
    const char *layers[] = {getenv("FIRESTAFF_NEXUS_YMIR_MENU_LAYERS"),
        getenv("FIRESTAFF_NEXUS_YMIR_SYSTEM_MENU_LAYERS")};
    const char *frames[] = {getenv("FIRESTAFF_NEXUS_YMIR_MENU_RENDERED"),
        getenv("FIRESTAFF_NEXUS_YMIR_SYSTEM_MENU_RENDERED")};
    unsigned i;
    int configured = 0;
    for (i = 0; i < 2U; ++i) {
        if (!layers[i] && !frames[i]) continue;
        configured = 1;
        if (!check_capture(title, dm, layers[i], frames[i], &captures[i], 0U) ||
            !check_capture(title, dm, layers[i], frames[i], &captures[i], 1U))
            return 1;
    }
    return configured ? 0 : 77;
}
