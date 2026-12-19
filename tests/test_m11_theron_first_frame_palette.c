/* Run through tests/test_theron_v1_frame3800_surface.py --gameplay-4300.
 * The wrapper authenticates all capture files before execution. */
#include "m11_game_view.h"
#include "render_sdl_m11.h"
#include "theron_v1_boot.h"
#include "theron_v1_vram_trace_loader.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int read_capture(const char *prefix, const char *suffix,
                        unsigned char *data, size_t size) {
    char path[4096];
    int n = snprintf(path, sizeof(path), "%s.%s", prefix, suffix);
    if (n < 0 || (size_t)n >= sizeof(path)) return 0;
    FILE *f = fopen(path, "rb");
    if (!f) return 0;
    int ok = fread(data, 1, size, f) == size && fgetc(f) == EOF && !ferror(f);
    fclose(f);
    return ok;
}

int main(int argc, char **argv) {
    unsigned char vram[THERON_VRAM_SIZE], vce[THERON_VCE_SIZE];
    unsigned char sat[THERON_VDC_SAT_SIZE], frame[320 * 200];
    uint8_t before[256][3], actual[256][3], actual8[256][3];
    M11_GameViewState view;
    Theron_V1_Viewport *vp = calloc(1, sizeof(*vp));
    Theron_V1_World *world = calloc(1, sizeof(*world));
    TrAssetBundle *assets = calloc(1, sizeof(*assets));
    int result = 1;
    /* The capture verifier passes no mode for the original frame 3800. */
    if ((argc != 2 && (argc != 3 || strcmp(argv[2], "--gameplay-4300"))) ||
        !vp || !world || !assets) goto done;
    if (!read_capture(argv[1], "vram", vram, sizeof(vram)) ||
        !read_capture(argv[1], "vce", vce, sizeof(vce)) ||
        !read_capture(argv[1], "sat", sat, sizeof(sat))) goto done;
    vp->initialized = 1;
    vp->fb.w = vp->fb.stride = 320;
    vp->fb.h = 200;
    vp->fb.data = calloc(320 * 200, 1);
    if (!vp->fb.data ||
        theron_v1_vram_trace_load_raw(vp, vram, sizeof(vram), vce, sizeof(vce)))
        goto done;
    vp->vdc_sat_trace_data = sat;
    vp->vdc_sat_loaded = vp->vdc_state_loaded = 1;
    vp->vdc_bxr = vp->vdc_byr = 0;
    vp->vdc_cr = 0x00c8;
    vp->vdc_mwr = 0x005a;
    vp->vdc_bat_width = vp->vdc_bat_height = 64;
    vp->vdc_display_width = 320;
    vp->vdc_display_height = 200;
    if (theron_v1_vram_trace_populate_tiles(vp, 0, 64, 64) <= 0) goto done;
    if (vp->host_palette_source_count != 0) {
        fprintf(stderr, "Palette mapping unexpectedly exists before first draw\n");
        goto done;
    }
    memset(&view, 0, sizeof(view));
    view.active = 1;
    view.sourceKind = M11_GAME_SOURCE_THERON_TRACK02;
    view.theronWorld = world;
    view.theronViewport = vp;
    view.theronAssets = assets;
    view.theronState.startup_phase = THERON_STARTUP_PHASE_IN_DUNGEON;
    view.theronState.level_loaded = 1;
    memset(before, 0x3f, sizeof(before));
    M11_Render_SetIndexedPaletteRgb6(before);
    memset(frame, 0, sizeof(frame));
    M11_GameView_Draw(&view, frame, 320, 200);
    if (!vp->host_palette_source_count ||
        !M11_Render_CopyIndexedPaletteRgb6(actual) ||
        !M11_Render_CopyIndexedPaletteRgb8(actual8)) {
        fprintf(stderr, "No first-frame palette mapping\n");
        goto done;
    }
    for (unsigned i = 0; i < vp->host_palette_source_count; ++i) {
        unsigned source = vp->host_palette_source_indices[i];
        uint32_t rgba = vp->palette.entries[source].rgba;
        uint8_t expected[3] = { (rgba >> 18) & 63, (rgba >> 10) & 63,
                                (rgba >> 2) & 63 };
        uint8_t expected8[3] = { (rgba >> 16) & 255, (rgba >> 8) & 255,
                                 rgba & 255 };
        if (memcmp(actual8[i], expected8, 3)) {
            fprintf(stderr, "Exact VCE RGB8 mismatch at %u (source %u)\n", i, source);
            goto done;
        }
        if (memcmp(actual[i], expected, 3)) {
            fprintf(stderr, "First-frame palette mismatch at %u (source %u)\n", i, source);
            goto done;
        }
    }
    printf("First-frame authenticated Theron palette passed (%u colors)\n",
           (unsigned)vp->host_palette_source_count);
    result = 0;
done:
    if (vp) {
        vp->vdc_sat_trace_data = NULL;
        theron_v1_vram_trace_unload(vp);
        free(vp->fb.data);
    }
    free(vp);
    free(world);
    free(assets);
    return result;
}
