/* V2.1 with the REAL-ESRGAN scaling filter through the real host presenter.
 * The HUD must keep its arrangement, the view its colors, and Original
 * mode and the other filters their picture. FIRESTAFF_NEURAL_CAPTURE names a
 * directory for PPM files, FIRESTAFF_NEURAL_TIMING=1 times a walk. */
#include "main_loop_m11.h"
#include "m11_game_view.h"
#include "m11_neural_view.h"
#include "menu_startup_m12.h"
#include "render_sdl_m11.h"
#include "dm1_v1_viewport_3d_pc34_compat.h"

#include <SDL3/SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

static M11_GameViewState view;
static uint8_t source[320 * 200 * 4];

static double ms(Uint64 since)
{
    return 1000.0 * (double)(SDL_GetPerformanceCounter() - since) /
        (double)SDL_GetPerformanceFrequency();
}

static int present(void)
{
    M11_GameView_Draw(&view, M11_Render_GetFramebuffer(), 320, 200);
    return M11_Render_ExpandIndexedRGBA(M11_Render_GetFramebuffer(), 320, 200,
            source, 320 * 4) &&
        M11_MainLoop_TestPresentDm1ModernGameFrame(&view, 270, 150);
}

static uint8_t *copy(int *w, int *h)
{
    const uint8_t *rgba = M11_Render_GetPresentedRGBA(w, h);
    return rgba ? SDL_memcpy(SDL_malloc((size_t)*w * (size_t)*h * 4u), rgba,
        (size_t)*w * (size_t)*h * 4u) : NULL;
}

static void capture(const char *name, const uint8_t *rgba, int w, int h)
{
    const char *directory = getenv("FIRESTAFF_NEURAL_CAPTURE");
    char path[1024];
    if (!directory || snprintf(path, sizeof(path), "%s/%s.ppm", directory, name) >= (int)sizeof(path))
        return;
    FILE *file = fopen(path, "wb");
    if (!file) return;
    fprintf(file, "P6 %d %d 255\n", w, h);
    for (int i = 0; i < w * h; ++i) fwrite(rgba + i * 4, 1, 3, file);
    fclose(file);
}

/* Mean difference of the source pixels from their enlarged cells. */
static double drift(const uint8_t *rgba, int scale, int inside)
{
    double error = 0.0;
    unsigned count = 0;
    for (int y = 0; y < 200; ++y) for (int x = 0; x < 320; ++x) {
        if ((x < 224 && y >= 33 && y < 169) != inside) continue;
        for (int c = 0; c < 3; ++c, ++count) {
            int sum = 0;
            for (int v = 0; v < scale; ++v) for (int u = 0; u < scale; ++u)
                sum += rgba[((y * scale + v) * 320 * scale + x * scale + u) * 4 + c];
            error += abs(sum / (scale * scale) - source[(y * 320 + x) * 4 + c]);
        }
    }
    return error / count;
}

static int same(const uint8_t *a, const uint8_t *b, int w, int h)
{
    return a && b && !memcmp(a, b, (size_t)w * (size_t)h * 4u);
}

static int walk(void)
{
    double plain = 0.0, first = 0.0, ready = 0.0, again = 0.0, worst = 0.0;
    enum { TURNS = 12 };
    M11_Render_SetScaleFilter(M11_SCALE_FILTER_LINEAR);
    for (int i = 0; i < TURNS; ++i) {
        const Uint64 start = SDL_GetPerformanceCounter();
        view.world.party.direction = i % 4;
        if (!present()) return 0;
        plain += ms(start);
    }
    M11_Render_SetScaleFilter(M11_SCALE_FILTER_REALESRGAN);
    M11_NeuralView_Close();
    for (int i = 0; i < TURNS; ++i) {
        view.world.party.mapX = 9;
        view.world.party.mapY = 13 - i / 4;
        view.world.party.direction = i % 4;
        Uint64 start = SDL_GetPerformanceCounter();
        if (!present()) return 0;
        const double shown = ms(start);
        if (!M11_NeuralView_Wait(60000)) return 0;
        const double done = ms(start);
        start = SDL_GetPerformanceCounter();
        if (!present()) return 0;
        first += shown;
        ready += done;
        again += ms(start);
        worst = SDL_max(worst, done);
    }
    printf("%d logical cores: linear %.1f ms, first picture %.1f ms, network done %.1f ms (worst %.1f), "
           "finished picture %.1f ms\n", SDL_GetNumLogicalCPUCores(),
           plain / TURNS, first / TURNS, ready / TURNS, worst, again / TURNS);
    return 1;
}

int main(int argc, char **argv)
{
    const char *archive = getenv("FIRESTAFF_DM1_PC34_ARCHIVE");
    const int width = argc > 2 ? atoi(argv[1]) : 1280, height = argc > 2 ? atoi(argv[2]) : 800;
    struct stat st;
    uint8_t rgb6[256][3], *plain = NULL, *interim = NULL, *done = NULL, *after = NULL;
    int result = 1, w, h, w2, h2;
    if (!archive || stat(archive, &st)) return 77;
    M11_GameView_Init(&view);
    if (!M11_GameView_StartDm1(&view, archive) ||
        M11_Render_Init(width, height, M11_SCALE_FIT) != M11_RENDER_OK ||
        !dm1_viewport_3d_build_pc34_indexed_palette_for_map(
            M11_GameView_GetDungeonPaletteIndex(&view),
            &view.world.dungeon->maps[view.world.party.mapIndex], rgb6) ||
        M11_Render_SetIndexedPaletteRgb6((const uint8_t (*)[3])rgb6) != M11_RENDER_OK) goto done;
    view.presentationMode = M12_PRESENTATION_V21_UPSCALED;
    view.presentationWidth = width;
    view.presentationHeight = height;
    view.world.party.mapX = 9;
    view.world.party.mapY = 13;
    view.world.party.direction = 1;
    M11_Render_SetScaleFilter(M11_SCALE_FILTER_LINEAR);
    if (!present() || !(plain = copy(&w2, &h2))) goto done;
    capture("v21-linear", plain, w2, h2);

    M11_Render_SetScaleFilter(M11_SCALE_FILTER_REALESRGAN);
    if (!present() || !(interim = copy(&w, &h)) || w % 320 || w / 320 != h / 200) goto done;
    if (!M11_NeuralView_Wait(60000)) {
        fputs("The network is not available in this build\n", stderr);
        result = 77;
        goto done;
    }
    if (!present() || !(done = copy(&w, &h)) || same(interim, done, w, h)) goto done;
    capture("v21-interim", interim, w, h);
    capture("v21-realesrgan", done, w, h);
    const double hud = drift(done, w / 320, 0), dungeon = drift(done, w / 320, 1);
    printf("scale %d, mean cell error: HUD %.2f, dungeon %.2f\n", w / 320, hud, dungeon);
    if (hud > 8.0 || dungeon > 8.0) goto done;

    /* The pointer reaches the same source pixel at every corner. */
    for (int i = 0; i < 4; ++i)
        if (!M11_MainLoop_TestPresentDm1ModernGameFrame(&view, i & 1 ? 318 : 1, i & 2 ? 198 : 1))
            goto done;

    /* Original keeps its picture. */
    {
        uint8_t *with = NULL, *without = NULL;
        view.presentationMode = M12_PRESENTATION_V1_ORIGINAL;
        if (!present() || !(with = copy(&w, &h))) goto done;
        M11_Render_SetScaleFilter(M11_SCALE_FILTER_LINEAR);
        const int equal = present() && (without = copy(&w2, &h2)) && w == w2 && h == h2 &&
            same(with, without, w, h);
        SDL_free(with);
        SDL_free(without);
        if (!equal) {
            fputs("Original mode changed with the filter\n", stderr);
            goto done;
        }
    }
    view.presentationMode = M12_PRESENTATION_V21_UPSCALED;
    M11_Render_SetScaleFilter(M11_SCALE_FILTER_LINEAR);
    if (!present() || !(after = copy(&w2, &h2)) || !same(plain, after, w2, h2)) goto done;
    M11_Render_SetScaleFilter(M11_SCALE_FILTER_REALESRGAN);
    if (getenv("FIRESTAFF_NEURAL_TIMING") && !walk()) goto done;
    puts("Real-ESRGAN draws only the V2.1 dungeon view");
    result = 0;
done:
    if (result == 1) fprintf(stderr, "Real-ESRGAN V2.1 check failed\n");
    SDL_free(plain);
    SDL_free(interim);
    SDL_free(done);
    SDL_free(after);
    M11_NeuralView_Close();
    M11_GameView_Shutdown(&view);
    M11_Render_Shutdown();
    return result;
}
