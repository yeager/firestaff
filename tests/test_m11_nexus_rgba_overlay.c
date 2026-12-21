#include "render_sdl_m11.h"
#include "../src/engine/m11_rgba_overlay.h"
#include <stdio.h>
#include <string.h>

#define CHECK(expr) do { if (!(expr)) { fprintf(stderr, "line %d: %s\n", __LINE__, #expr); return 1; } } while (0)

int main(void)
{
    static unsigned char scene[320 * 224 * 4];
    static unsigned char output[320 * 200 * 4];
    unsigned char scaled[4 * 4 * 4] = {0};
    unsigned char sample[] = {200, 100, 50, 255, 20, 40, 60, 128};
    size_t i;
    for (i = 0; i < sizeof(scene); i += 4) {
        scene[i] = 37; scene[i+1] = 82; scene[i+2] = 141; scene[i+3] = 255;
    }
    memset(output, 0, sizeof(output));
    CHECK(M11_Render_SetNextIndexedRgbaOverlay(scene, 320, 224, 0, 0) == M11_RENDER_OK);
    scene[0] = 0;
    M11_Render_ApplyPendingRgbaOverlay(output, 320, 200);
    for (i = 0; i < sizeof(output); i += 4)
        CHECK(output[i] == 37 && output[i+1] == 82 && output[i+2] == 141 && output[i+3] == 255);
    memset(output, 0, sizeof(output));
    M11_Render_ApplyPendingRgbaOverlay(output, 320, 200);
    CHECK(output[0] == 0);

    CHECK(M11_Render_SetNextIndexedRgbaOverlay(sample, 2, 1, 0, 0) == M11_RENDER_OK);
    m11_apply_next_rgba_overlay(scaled, 2, 2, 4, 4);
    for (i = 0; i < 16; ++i) {
        size_t row = i / 4, col = i % 4;
        if (row < 2 && col < 2) CHECK(scaled[i*4] == 200 && scaled[i*4+3] == 255);
        else if (row < 2) CHECK(scaled[i*4] == 10 && scaled[i*4+1] == 20 && scaled[i*4+2] == 30 && scaled[i*4+3] == 255);
        else CHECK(scaled[i*4] == 0 && scaled[i*4+3] == 0);
    }
    memset(scaled, 0, sizeof(scaled));
    CHECK(M11_Render_SetNextIndexedRgbaOverlay(sample, 2, 1, -1, 1) == M11_RENDER_OK);
    m11_apply_next_rgba_overlay(scaled, 2, 2, 4, 4);
    CHECK(scaled[(2 * 4) * 4] == 10 && scaled[(2 * 4 + 2) * 4] == 0);
    CHECK(M11_Render_SetNextIndexedRgbaOverlay(sample, 2, 1, 0, 0) == M11_RENDER_OK);
    CHECK(M11_Render_SetNextIndexedRgbaOverlay(sample, 321, 1, 0, 0) == M11_RENDER_ERR_INVALID_ARG);
    memset(scaled, 0, sizeof(scaled));
    m11_apply_next_rgba_overlay(scaled, 2, 2, 4, 4);
    CHECK(scaled[0] == 0);
    return 0;
}
