#include "render_sdl_m11.h"
#include <SDL3/SDL.h>
#include <stdio.h>
#include <string.h>

int main(void)
{
    unsigned char page[4 * 4 * 4];
    float viewport[2 * 2 * 4] = {0};
    uint16_t half[2 * 2 * 4] = {0};
    int w = 0, h = 0, result = 1;
    memset(page, 127, sizeof(page));
    SDL_SetEnvironmentVariable(SDL_GetEnvironment(), "FIRESTAFF_CSB_HDR10", "1", true);
    M11_Render_SetBackendPreference(1);
    if (M11_Render_InitWithWindowMode(320, 200, M11_SCALE_STRETCH,
                                      M11_WINDOW_MODE_WINDOWED) != M11_RENDER_OK)
        return 1;
    if (M11_Render_CsbHdrHeadroom() != 0.0f ||
        M11_Render_PresentCsbHdr(page, 4, 4, viewport, 2, 2, 1, 1) ||
        M11_Render_PresentCsbHdr(NULL, 4, 4, viewport, 2, 2, 1, 1) ||
        M11_Render_PresentCsbHdrFull(viewport, 2, 2) ||
        M11_Render_PresentCsbHdrFull(NULL, 2, 2) ||
        M11_Render_PresentCsbHdrFullHalf(half, 2, 2) ||
        M11_Render_PresentCsbHdrFullHalf(NULL, 2, 2) ||
        M11_Render_PresentRGBA(page, 4, 4) != M11_RENDER_OK)
        goto done;
    if (!M11_Render_GetPresentedRGBA(&w, &h) || w != 4 || h != 4) goto done;
    result = 0;
done:
    M11_Render_Shutdown();
    if (!result) puts("CSB HDR unavailable on software renderer; SDR presentation retained");
    return result;
}
