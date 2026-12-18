#include "nexus_v1_retail_title_menu_renderer.h"
#include "nexus_v1_title_nbg0_source.h"

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int parse_int(const char *text, int *out_value)
{
    char *end = NULL;
    long value;
    if (!text || !out_value) {
        return 0;
    }
    errno = 0;
    value = strtol(text, &end, 10);
    if (errno != 0 || end == text || *end != '\0' || value < 0 || value > 1000000) {
        return 0;
    }
    *out_value = (int)value;
    return 1;
}

int main(int argc, char **argv)
{
    enum { TITLE_BIN_BYTES = 112216 };
    FILE *input = NULL;
    FILE *output = NULL;
    Nexus_TitleScreen title;
    Nexus_V1_RetailTitleMenuState state;
    Nexus_Framebuffer *framebuffer = NULL;
    uint8_t *rgba = NULL;
    int row;
    int music;
    int stereo;
    int easy;
    int gauge;
    int marker_frame;
    int source_region = NEXUS_V1_TITLE_MENU_SOURCE_ENGLISH;
    int result = 1;

    if ((argc != 9 && argc != 10) ||
        !parse_int(argv[3], &row) ||
        !parse_int(argv[4], &music) ||
        !parse_int(argv[5], &stereo) ||
        !parse_int(argv[6], &easy) ||
        !parse_int(argv[7], &gauge) ||
        !parse_int(argv[8], &marker_frame) || marker_frame >= 15 ||
        row > NEXUS_V1_RETAIL_CONFIGURATION_EXIT || music > 1 ||
        stereo > 1 || easy > 1 || gauge > 1 ||
        (argc == 10 && strcmp(argv[9], "japanese") != 0 &&
         strcmp(argv[9], "english") != 0 && strcmp(argv[9], "french") != 0)) {
        fprintf(stderr,
                "usage: %s TITLE.BIN OUTPUT ROW MUSIC STEREO EASY GAUGE MARKER [english|japanese|french]\n",
                argc > 0 ? argv[0] : "probe_nexus_retail_configuration_renderer");
        return 2;
    }
    if (argc == 10 && strcmp(argv[9], "japanese") == 0) {
        source_region = NEXUS_V1_TITLE_MENU_SOURCE_JAPANESE;
    } else if (argc == 10 && strcmp(argv[9], "french") == 0) {
        source_region = NEXUS_V1_TITLE_MENU_SOURCE_FRENCH;
    }

    memset(&title, 0, sizeof(title));
    input = fopen(argv[1], "rb");
    if (!input) {
        perror("open TITLE.BIN");
        goto cleanup;
    }
    title.retail_menu_source_bytes = malloc(TITLE_BIN_BYTES);
    if (!title.retail_menu_source_bytes ||
        fread(title.retail_menu_source_bytes, 1, TITLE_BIN_BYTES, input) !=
            TITLE_BIN_BYTES ||
        fgetc(input) != EOF) {
        fprintf(stderr, "TITLE.BIN is missing or has an unexpected size\n");
        goto cleanup;
    }
    fclose(input);
    input = NULL;
    title.retail_menu_source_size = TITLE_BIN_BYTES;
    title.retail_menu_source_region = source_region;
    title.retail_menu_nbg0_bitmap = malloc(NEXUS_V1_TITLE_NBG0_BITMAP_BYTES);
    if (!title.retail_menu_nbg0_bitmap ||
        !nexus_v1_title_nbg0_build_bitmap(title.retail_menu_source_bytes, TITLE_BIN_BYTES,
            title.retail_menu_nbg0_bitmap, NEXUS_V1_TITLE_NBG0_BITMAP_BYTES)) goto cleanup;
    title.retail_menu_layout_valid = 1;

    nexus_v1_retail_title_menu_init(&state);
    state.menu_active = 1;
    state.selection = NEXUS_V1_RETAIL_TITLE_MENU_CONFIGURATION;
    state.configuration_active = 1;
    state.configuration_row = (Nexus_V1_RetailConfigurationRow)row;
    state.music_enabled = music;
    state.stereo_enabled = stereo;
    state.easy_level_enabled = easy;
    state.monster_gauge_enabled = gauge;
    state.marker_clock.frame = (uint16_t)marker_frame;
    framebuffer = calloc(1, sizeof(*framebuffer));
    rgba = malloc(NEXUS_FB_W * NEXUS_FB_H * 4U);
    if (!framebuffer || !rgba ||
        !nexus_v1_retail_title_menu_render_rgba(&title, &state, framebuffer,
            0, rgba, NEXUS_FB_W * NEXUS_FB_H * 4U)) {
        fprintf(stderr, "retail Configuration renderer rejected the input\n");
        goto cleanup;
    }

    output = fopen(argv[2], "wb");
    if (!output) {
        perror("open renderer output");
        goto cleanup;
    }
    if (fwrite(rgba, 1, NEXUS_FB_W * NEXUS_FB_H * 4U, output) !=
            NEXUS_FB_W * NEXUS_FB_H * 4U) {
        perror("write renderer output");
        goto cleanup;
    }
    result = 0;

cleanup:
    if (output) {
        fclose(output);
    }
    if (input) {
        fclose(input);
    }
    free(rgba);
    free(framebuffer);
    free(title.retail_menu_nbg0_bitmap);
    free(title.retail_menu_source_bytes);
    return result;
}
