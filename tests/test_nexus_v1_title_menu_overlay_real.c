#include "nexus_v1_retail_title_menu_renderer.h"
#include "nexus_v1_title_nbg0_source.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static uint8_t *read_asset(const char *root, const char *name, size_t size)
{
    char path[4096];
    uint8_t *data;
    FILE *file;
    if (snprintf(path, sizeof(path), "%s/%s", root, name) >= (int)sizeof(path)) return NULL;
    file = fopen(path, "rb");
    if (!file) return NULL;
    data = malloc(size);
    if (!data || fread(data, 1, size, file) != size || fgetc(file) != EOF) {
        free(data);
        data = NULL;
    }
    fclose(file);
    return data;
}

int main(int argc, char **argv)
{
    const char *region = argc == 2 ? argv[1] : "japanese";
    const char *root = NULL;
    int source_region = NEXUS_V1_TITLE_MENU_SOURCE_NONE;
    Nexus_TitleScreen title = {0};
    Nexus_V1_RetailTitleMenuState menu;
    Nexus_Framebuffer *underlay = NULL;
    uint8_t *dm = NULL, *reference = NULL, *overlay = NULL;
    const size_t pixels = (size_t)NEXUS_FB_W * NEXUS_FB_H;
    size_t i, preserved;
    unsigned row, frame;
    int ok = 0;
    if (!strcmp(region, "japanese")) {
        root = getenv("FIRESTAFF_NEXUS_JAPANESE_TITLE_DIR");
        source_region = NEXUS_V1_TITLE_MENU_SOURCE_JAPANESE;
    } else if (!strcmp(region, "english")) {
        root = getenv("FIRESTAFF_NEXUS_ENGLISH_TITLE_DIR");
        source_region = NEXUS_V1_TITLE_MENU_SOURCE_ENGLISH;
    } else if (!strcmp(region, "french")) {
        root = getenv("FIRESTAFF_NEXUS_FRENCH_TITLE_DIR");
        source_region = NEXUS_V1_TITLE_MENU_SOURCE_FRENCH;
    } else return 1;
    if (!root || !root[0]) return 77;
    title.retail_menu_source_size = 112216U;
    title.retail_menu_source_region = source_region;
    title.retail_menu_source_bytes = read_asset(root, "TITLE.BIN", 112216U);
    title.retail_menu_nbg0_bitmap = malloc(NEXUS_V1_TITLE_NBG0_BITMAP_BYTES);
    dm = read_asset(root, "DM.BIN", 555144U);
    underlay = malloc(sizeof(*underlay));
    reference = malloc(pixels * 4U);
    overlay = malloc(pixels * 4U);
    if (!title.retail_menu_source_bytes || !title.retail_menu_nbg0_bitmap || !dm ||
        !underlay || !reference || !overlay || !nexus_v1_title_nbg0_build_bitmap(
            title.retail_menu_source_bytes, 112216U, title.retail_menu_nbg0_bitmap,
            NEXUS_V1_TITLE_NBG0_BITMAP_BYTES)) goto done;
    for (row = 0; row < 3U; ++row)
        if (!nexus_v1_title_menu_layout(dm, 555144U, row, 0,
                title.retail_menu_layout[row], NEXUS_V1_TITLE_MENU_SPRITE_COUNT)) goto done;
    title.retail_menu_layout_valid = 1;
    nexus_fb_init(underlay);
    for (i = 0; i < 256U; ++i) underlay->palette[i] = UINT32_C(0xff000000);
    nexus_v1_retail_title_menu_init(&menu);
    menu.menu_active = 1;
    for (row = 0; row < 8U; ++row) for (frame = 0; frame < NEXUS_V1_TITLE_MENU_MARKER_FRAMES; ++frame) {
        menu.selection = (Nexus_V1_RetailTitleMenuSelection)(row < 3U ? row : 2U);
        menu.configuration_active = row >= 3U;
        menu.configuration_row = (Nexus_V1_RetailConfigurationRow)(row >= 3U ? row - 3U : 0U);
        menu.marker_clock.frame = (uint16_t)frame;
        if (!nexus_v1_retail_title_menu_render_rgba(&title, &menu, underlay, 0, reference, pixels * 4U))
            goto done;
        for (i = 0; i < pixels; ++i) {
            overlay[i * 4U] = overlay[i * 4U + 1U] = overlay[i * 4U + 2U] = 0;
            overlay[i * 4U + 3U] = 255U;
        }
        if (!nexus_v1_retail_title_menu_overlay_rgba(&title, &menu, 0, overlay, pixels * 4U)) goto done;
        for (i = 0; i < pixels; ++i) {
            unsigned nbg0 = menu.configuration_active ? 0U :
                title.retail_menu_nbg0_bitmap[(i / NEXUS_FB_W) * 512U + i % NEXUS_FB_W];
            unsigned channel;
            for (channel = 0; channel < 3U; ++channel) {
                int difference = (int)overlay[i * 4U + channel] - reference[i * 4U + channel];
                if (difference < 0 || difference > (nbg0 ? 8 : 0)) goto done;
            }
            if (overlay[i * 4U + 3U] != 255U) goto done;
        }
        memcpy(reference, overlay, pixels * 4U);
        for (i = 0; i < pixels; ++i) {
            memcpy(overlay + i * 4U, title.retail_menu_source_bytes + (i % 1024U) * 3U, 3U);
            overlay[i * 4U + 3U] = 255U;
        }
        if (!nexus_v1_retail_title_menu_overlay_rgba(&title, &menu, 0, overlay, pixels * 4U)) goto done;
        preserved = 0;
        for (i = 0; i < pixels; ++i) {
            const uint8_t *original = title.retail_menu_source_bytes + (i % 1024U) * 3U;
            unsigned channel;
            if (!memcmp(overlay + i * 4U, original, 3U)) ++preserved;
            else for (channel = 0; channel < 3U; ++channel) {
                int difference = (int)overlay[i * 4U + channel] - reference[i * 4U + channel];
                if (difference < 0 || difference > (int)((original[channel] + 31U) / 32U)) goto done;
            }
        }
        if (!preserved) goto done;
    }
    memset(overlay, 0x5a, pixels * 4U);
    if (nexus_v1_retail_title_menu_overlay_rgba(&title, &menu, 0, overlay, 1U) || overlay[0] != 0x5a)
        goto done;
    title.retail_menu_source_bytes[0] ^= 1U;
    if (nexus_v1_retail_title_menu_overlay_rgba(&title, &menu, 0, overlay, pixels * 4U) || overlay[0] != 0x5a)
        goto done;
    ok = 1;
done:
    free(title.retail_menu_source_bytes);
    free(title.retail_menu_nbg0_bitmap);
    free(dm);
    free(underlay);
    free(reference);
    free(overlay);
    if (ok) puts("PASS: regional menu and Configuration RGBA overlays");
    return ok ? 0 : 1;
}
