/* Exercise the M11 CSB presentation hook with a real F31 profile.
 * The SDL presentation boundary is captured locally by the stubs below. */
#include "m11_csb_v22_present.h"
#include "render_sdl_m11.h"
#include "csb_v1_boot.h"
#include "csb_v22_fmtowns_material.h"

#include <SDL3/SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static uint8_t palette[256][3];
static int presented, bad_dimensions;
static int expected_width = 960, expected_height = 600;
static uint32_t presented_hash;
static int benchmarking;

static int compare_frame_times(const void *a, const void *b)
{
    double x = *(const double *)a, y = *(const double *)b;
    return (x > y) - (x < y);
}

#ifndef FIRESTAFF_CSB_REAL_SDL_PROBE
int M11_Render_CopyIndexedPaletteRgb6(uint8_t out_rgb6[256][3])
{
    memcpy(out_rgb6, palette, sizeof(palette));
    return 1;
}

void M11_Render_SetV2PresentationActive(int active) { (void)active; }
void M11_Render_SetModernPresentationActive(int active) { (void)active; }

int M11_Render_PresentRGBA(const unsigned char *rgba, int width, int height)
{
    if (!rgba || width != expected_width || height != expected_height) {
        bad_dimensions = 1;
        return M11_RENDER_ERR_INVALID_ARG;
    }
    presented_hash = 2166136261u;
    if (!benchmarking)
        for (size_t i = 0; i < (size_t)width * height * 4u; ++i)
            presented_hash = (presented_hash ^ rgba[i]) * 16777619u;
    ++presented;
    return M11_RENDER_OK;
}

#endif

static int draw_view(const M11_GameViewState *view, const uint8_t *page)
{
    int drawn = M11_CsbV22Present_Draw(view, page);
#ifdef FIRESTAFF_CSB_REAL_SDL_PROBE
    if (drawn) {
        int width = 0, height = 0;
        const uint8_t *rgba = M11_Render_GetPresentedRGBA(&width, &height);
        if (!rgba || width != expected_width || height != expected_height) {
            bad_dimensions = 1;
            return 0;
        }
        presented_hash = 2166136261u;
        if (!benchmarking)
            for (size_t i = 0; i < (size_t)width * height * 4u; ++i)
                presented_hash = (presented_hash ^ rgba[i]) * 16777619u;
        ++presented;
    }
#endif
    return drawn;
}

int main(int argc, char **argv)
{
    CSB_V1_BootStartupLaunch_PC34 launch = {0};
    M11_GameViewState *view = NULL;
    uint8_t *page = NULL;
    int ok = 0, variant;
    if (argc != 3 || (strcmp(argv[2], "en") && strcmp(argv[2], "ja"))) return 2;
    variant = strcmp(argv[2], "ja") == 0
        ? CSB_V1_VARIANT_FMTOWNS_JA : CSB_V1_VARIANT_FMTOWNS_EN;
#ifdef FIRESTAFF_CSB_REAL_SDL_PROBE
    if (M11_Render_InitWithWindowMode(960, 600, 1, M11_WINDOW_MODE_WINDOWED) !=
        M11_RENDER_OK ||
#else
    if (!SDL_Init(SDL_INIT_VIDEO) ||
#endif
        !csb_v1_boot_startup_launch_alloc_with_variant_pc34(
            argv[1], NULL, NULL, NULL, NULL, variant,
            &launch)) goto done;
    view = calloc(1, sizeof(*view));
    page = malloc(320u * 200u);
    if (!view || !page || !launch.profile ||
        !csb_v22_fmtowns_base_palette_rgb6(launch.profile->fmtowns_executable_bytes,
            launch.profile->fmtowns_executable_size, 0, palette)) goto done;
#ifdef FIRESTAFF_CSB_REAL_SDL_PROBE
    if (M11_Render_SetIndexedPaletteRgb6((const uint8_t (*)[3])palette) !=
        M11_RENDER_OK) goto done;
#endif
    memset(page, 17, 320u * 200u);
    view->active = 1;
    view->sourceKind = M11_GAME_SOURCE_CSB_BOOT;
    view->presentationMode = M12_PRESENTATION_V22_MODERN;
    view->csbBootProfile = launch.profile;
    view->csbFmtownsDungeonPalettesValid = 1;
    memcpy(view->csbFmtownsDungeonRegistersRgb6, palette, 16u * 3u);
    launch.profile->runtime.current_level = 0;
    launch.profile->runtime.party_x = 8;
    launch.profile->runtime.party_y = 15;
    launch.profile->runtime.party_dir = 3;
    if (!draw_view(view, page) || presented != 1 ||
        bad_dimensions || !presented_hash) goto done;
    view->csbState.startup_title_active = 1;
    if (draw_view(view, page) || presented != 1) goto done;
    view->csbState.startup_title_active = 0;
    view->csbFmtownsDungeonPalettesValid = 0;
    if (draw_view(view, page) || presented != 1) goto done;
    view->csbFmtownsDungeonPalettesValid = 1;
    view->endgameDoNotDrawFluxcages = 1;
    if (!draw_view(view, page) || presented != 2) goto done;
    view->presentationWidth = expected_width = 1280;
    view->presentationHeight = expected_height = 800;
    if (!draw_view(view, page) || presented != 3 ||
        bad_dimensions) goto done;
    if (getenv("FIRESTAFF_CSB_TEST_LARGE_OUTPUT")) {
        view->presentationWidth = 3840;
        view->presentationHeight = 2160;
        expected_width = 3520;
        expected_height = 2200;
        if (!draw_view(view, page) || presented != 4 || bad_dimensions) goto done;
        view->presentationWidth = 7680;
        if (!draw_view(view, page) || presented != 5 || bad_dimensions) goto done;
    }
    if (getenv("FIRESTAFF_CSB_BENCH_LARGE_OUTPUT")) {
        double times[30];
        uint64_t frequency = SDL_GetPerformanceFrequency();
        view->presentationWidth = 3840;
        view->presentationHeight = 2160;
        expected_width = 3520;
        expected_height = 2200;
        benchmarking = 1;
        for (int sample = -5; sample < 30; ++sample) {
            uint64_t start = SDL_GetPerformanceCounter();
            if (!draw_view(view, page)) goto done;
            if (sample >= 0)
                times[sample] = (double)(SDL_GetPerformanceCounter() - start) *
                                1000.0 / (double)frequency;
        }
        benchmarking = 0;
        qsort(times, 30, sizeof(times[0]), compare_frame_times);
        printf("CSB Modern 4K target: frames=30 p50=%.3fms p95=%.3fms\n",
               times[15], times[28]);
    }
    {
        int previous = presented;
        view->presentationMode = M12_PRESENTATION_V1_ORIGINAL;
        if (draw_view(view, page) || presented != previous) goto done;
    }
    printf("CSB M11 hook: F31 %s scene, resize, startup and Original checked\n",
           argv[2]);
    ok = 1;
done:
    if (view) {
        view->presentationMode = M12_PRESENTATION_V1_ORIGINAL;
        (void)draw_view(view, page);
    }
    M11_CsbV22Present_Close();
    free(page);
    free(view);
    csb_v1_boot_startup_launch_cleanup_pc34(&launch);
#ifdef FIRESTAFF_CSB_REAL_SDL_PROBE
    M11_Render_Shutdown();
#endif
    SDL_Quit();
    return ok ? 0 : 1;
}
