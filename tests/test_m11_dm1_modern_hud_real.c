/* Original PC34 HUD pages through the real host presenter. Modern mode must
 * smooth the artwork without moving any of it, and Original mode must keep
 * its source pixels. Set FIRESTAFF_MODERN_HUD_CAPTURE to a directory to write
 * the compared pages as PPM files. */
#include "main_loop_m11.h"
#include "m11_game_view.h"
#include "menu_startup_m12.h"
#include "render_sdl_m11.h"
#include "dm1_v1_viewport_3d_pc34_compat.h"

#include <SDL3/SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

static M11_GameViewState view;
static uint8_t palette[256][3];

static int poll_commands(void)
{
    if (!M11_GameView_UsesDm1SourceCommandQueue(&view)) return 1;
    for (int i = 0; i < 64 && view.dm1V1MovementPipeline.commandQueue.count; ++i)
        (void)M11_GameView_PollDm1SourceCommands(&view);
    return !view.dm1V1MovementPipeline.commandQueue.count;
}

static int click(int x, int y, int button)
{
    M11_GameView_Draw(&view, M11_Render_GetFramebuffer(), 320, 200);
    int result = M11_GameView_HandlePointerButton(&view, x, y, button);
    if (!poll_commands()) return 0;
    M11_GameView_HandlePointerButtonRelease(&view, x, y, button);
    return poll_commands() && result != M11_GAME_INPUT_IGNORED;
}

static void capture(const char *name, const uint8_t *rgba, int w, int h, int channels)
{
    const char *directory = getenv("FIRESTAFF_MODERN_HUD_CAPTURE");
    char path[1024];
    if (!directory || !*directory ||
        snprintf(path, sizeof(path), "%s/%s.ppm", directory, name) >= (int)sizeof(path)) return;
    FILE *file = fopen(path, "wb");
    if (!file) return;
    fprintf(file, "P6 %d %d 255\n", w, h);
    for (int i = 0; i < w * h; ++i) {
        if (channels == 1) fwrite(palette[rgba[i]], 1, 3, file);
        else fwrite(rgba + i * 4, 1, 3, file);
    }
    fclose(file);
}

/* Averaging each enlarged cell must lead back to its source pixel, and a
 * cell inside a flat area must be unchanged. A moved, resized or missing
 * element fails both. */
static int same_arrangement(const char *name, const uint8_t *page, const uint8_t *rgba,
                            int scale, int whole)
{
    uint8_t entries[256], colors[1024];
    double error = 0.0;
    unsigned cells = 0, flat = 0, shades = 0;
    for (int i = 0; i < 256; ++i) entries[i] = (uint8_t)i;
    if (!M11_Render_ExpandIndexedRGBA(entries, 256, 1, colors, sizeof(colors))) return 0;
    for (int i = 0; i < 256; ++i) memcpy(palette[i], colors + i * 4, 3);
    for (int y = 0; y < 200; ++y) for (int x = 0; x < 320; ++x) {
        if (!whole && x < 224 && y >= 33 && y < 169) continue;
        const uint8_t *want = palette[page[y * 320 + x]];
        int uniform = 1, exact = 1, sum[3] = {0};
        for (int j = y - 2; j <= y + 2; ++j) for (int i = x - 2; i <= x + 2; ++i)
            if (i >= 0 && j >= 0 && i < 320 && j < 200 &&
                (x < 224 && y >= 33 && y < 169) == (i < 224 && j >= 33 && j < 169) &&
                memcmp(palette[page[j * 320 + i]], want, 3)) uniform = 0;
        for (int v = 0; v < scale; ++v) for (int u = 0; u < scale; ++u) {
            const uint8_t *p = rgba + ((size_t)(y * scale + v) * 320u * scale + x * scale + u) * 4u;
            exact &= !memcmp(p, want, 3);
            for (int c = 0; c < 3; ++c) sum[c] += p[c];
        }
        if (uniform && !exact) {
            fprintf(stderr, "%s: flat pixel changed at %d,%d\n", name, x, y);
            return 0;
        }
        flat += uniform != 0;
        shades += !exact;
        for (int c = 0; c < 3; ++c) error += abs(sum[c] / (scale * scale) - want[c]);
        ++cells;
    }
    error /= 3.0 * cells;
    printf("%s: scale %d, %u cells, %u flat, %u smoothed, mean cell error %.2f\n",
           name, scale, cells, flat, shades, error);
    return shades > 100 && error < 8.0;
}

static int page(const char *name, int whole)
{
    static uint8_t source[320 * 200];
    char label[64];
    int w, h;
    M11_GameView_Draw(&view, M11_Render_GetFramebuffer(), 320, 200);
    memcpy(source, M11_Render_GetFramebuffer(), sizeof(source));
    Uint64 start = SDL_GetPerformanceCounter();
    if (!M11_MainLoop_TestPresentDm1ModernGameFrame(&view, 270, 150)) {
        fprintf(stderr, "%s: presentation or pointer round trip failed\n", name);
        return 0;
    }
    double first = 1000.0 * (double)(SDL_GetPerformanceCounter() - start) /
        (double)SDL_GetPerformanceFrequency();
    start = SDL_GetPerformanceCounter();
    if (!M11_MainLoop_TestPresentDm1ModernGameFrame(&view, 270, 150)) return 0;
    printf("%s: first %.1f ms, repeat %.1f ms\n", name, first,
        1000.0 * (double)(SDL_GetPerformanceCounter() - start) /
        (double)SDL_GetPerformanceFrequency());
    const uint8_t *rgba = M11_Render_GetPresentedRGBA(&w, &h);
    if (!rgba || w % 320 || w / 320 != h / 200) return 0;
    if (!same_arrangement(name, source, rgba, w / 320, whole)) return 0;
    snprintf(label, sizeof(label), "%s-source", name);
    capture(label, source, 320, 200, 1);
    snprintf(label, sizeof(label), "%s-modern-%d", name, w / 320);
    capture(label, rgba, w, h, 4);
    return 1;
}

int main(int argc, char **argv)
{
    const int width = argc > 2 ? atoi(argv[1]) : 1280, height = argc > 2 ? atoi(argv[2]) : 800;
    const char *archive = getenv("FIRESTAFF_DM1_PC34_ARCHIVE");
    struct stat st;
    uint8_t rgb6[256][3];
    int result = 1, w, h;
    if (!archive || stat(archive, &st)) return 77;
    M11_GameView_Init(&view);
    if (!M11_GameView_StartDm1(&view, archive) ||
        strcmp(view.bootAssetMd5, "fa6b1aa29e191418713bf2cda93d962e") ||
        M11_Render_Init(width, height, M11_SCALE_FIT) != M11_RENDER_OK) goto done;
    if (!dm1_viewport_3d_build_pc34_indexed_palette_for_map(
            M11_GameView_GetDungeonPaletteIndex(&view),
            &view.world.dungeon->maps[view.world.party.mapIndex], rgb6) ||
        M11_Render_SetIndexedPaletteRgb6((const uint8_t (*)[3])rgb6) != M11_RENDER_OK) goto done;
    view.presentationMode = M12_PRESENTATION_V22_MODERN;
    view.world.party.mapX = 9;
    view.world.party.mapY = 13;
    view.world.party.direction = 1;
    if (!page("hall", 0)) goto done;
    /* Recruit Tiggy so the panel has names, bars, icons and movement arrows. */
    if (!click(112, 83, M11_DM1_MOUSE_MASK_LEFT) || !view.candidateMirrorPanelActive ||
        !page("candidate", 1) ||
        !click(130, 115, M11_DM1_MOUSE_MASK_LEFT) ||
        view.world.party.championCount != 1 || !page("party", 0)) goto done;
    if (!click(112, 83, M11_DM1_MOUSE_MASK_RIGHT) || !view.inventoryPanelActive ||
        !page("inventory", 1)) goto done;

    if (width != 1280 || height != 800) {
        printf("PC34 Modern HUD keeps the original arrangement at %dx%d\n", width, height);
        result = 0;
        goto done;
    }

    /* Original mode shows nothing but palette colors, cell by cell. */
    view.presentationMode = M12_PRESENTATION_V1_ORIGINAL;
    view.presentationWidth = 1280;
    view.presentationHeight = 800;
    M11_GameView_Draw(&view, M11_Render_GetFramebuffer(), 320, 200);
    if (!M11_MainLoop_TestPresentDm1ModernGameFrame(&view, 270, 150)) goto done;
    const uint8_t *rgba = M11_Render_GetPresentedRGBA(&w, &h);
    if (!rgba || w % 320 || w / 320 != h / 200) goto done;
    for (int y = 0; y < h; ++y) for (int x = 0; x < w; ++x)
        if (memcmp(rgba + ((size_t)y * w + x) * 4u,
                palette[M11_Render_GetFramebuffer()[(y / (h / 200)) * 320 + x / (w / 320)]], 3)) {
            fprintf(stderr, "original mode changed at %d,%d\n", x, y);
            goto done;
        }
    puts("PC34 Modern HUD keeps the original arrangement");
    result = 0;
done:
    if (result) fprintf(stderr, "Modern HUD page check failed\n");
    M11_GameView_Shutdown(&view);
    M11_Render_Shutdown();
    return result;
}
