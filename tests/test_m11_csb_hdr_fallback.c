#include "render_sdl_m11.h"
#include <math.h>
#include "../src/engine/m11_dm1_hdr_display.h"
#include "../src/engine/m11_csb_hdr_display.h"
#include <SDL3/SDL.h>
#include <stdio.h>
#include <string.h>

static int check_display_properties(void)
{
    SDL_PropertiesID props=SDL_CreateProperties();
    SDL_PropertiesID window=SDL_CreateProperties();
    int ok=0;
    if (!props || !window) goto done;
    if (!SDL_SetBooleanProperty(window, SDL_PROP_WINDOW_HDR_ENABLED_BOOLEAN, true)) goto done;
    if (!SDL_SetNumberProperty(props,SDL_PROP_RENDERER_OUTPUT_COLORSPACE_NUMBER,
                                SDL_COLORSPACE_SRGB_LINEAR) ||
        !SDL_SetBooleanProperty(props,SDL_PROP_RENDERER_HDR_ENABLED_BOOLEAN,true) ||
        !SDL_SetFloatProperty(props,SDL_PROP_RENDERER_HDR_HEADROOM_FLOAT,4.0f) ||
        !SDL_SetFloatProperty(props,SDL_PROP_RENDERER_SDR_WHITE_POINT_FLOAT,1.0f)) goto done;
    if (m11_hdr_headroom(window,props)!=4.0f || m11_csb_hdr_renderer_supported(props)) goto done;
    static const SDL_PixelFormat no_float[] = {SDL_PIXELFORMAT_RGBA32, SDL_PIXELFORMAT_UNKNOWN};
    static const SDL_PixelFormat float_formats[] = {SDL_PIXELFORMAT_RGBA64_FLOAT, SDL_PIXELFORMAT_UNKNOWN};
    if (!SDL_SetPointerProperty(props, SDL_PROP_RENDERER_TEXTURE_FORMATS_POINTER, (void *)no_float) ||
        m11_csb_hdr_renderer_supported(props) ||
        !SDL_SetPointerProperty(props, SDL_PROP_RENDERER_TEXTURE_FORMATS_POINTER, (void *)float_formats) ||
        !m11_csb_hdr_renderer_supported(props) ||
        !SDL_SetBooleanProperty(window, SDL_PROP_WINDOW_HDR_ENABLED_BOOLEAN, false) ||
        m11_hdr_headroom(window,props)!=0.0f ||
        !SDL_SetBooleanProperty(window, SDL_PROP_WINDOW_HDR_ENABLED_BOOLEAN, true)) goto done;
    /* An SDR display may later become HDR without recreating the renderer. */
    if (!SDL_SetBooleanProperty(props, SDL_PROP_RENDERER_HDR_ENABLED_BOOLEAN, false) ||
        !m11_csb_hdr_renderer_supported(props) || m11_hdr_headroom(window,props)!=0.0f ||
        !SDL_SetBooleanProperty(props, SDL_PROP_RENDERER_HDR_ENABLED_BOOLEAN, true)) goto done;
    if (!SDL_SetFloatProperty(props,SDL_PROP_RENDERER_SDR_WHITE_POINT_FLOAT,0.0f) ||
        m11_hdr_headroom(window,props)!=0.0f) goto done;
    if (!SDL_SetFloatProperty(props,SDL_PROP_RENDERER_SDR_WHITE_POINT_FLOAT,NAN) ||
        m11_hdr_headroom(window,props)!=0.0f) goto done;
    if (!SDL_SetFloatProperty(props,SDL_PROP_RENDERER_SDR_WHITE_POINT_FLOAT,1.0f) ||
        !SDL_SetBooleanProperty(props,SDL_PROP_RENDERER_HDR_ENABLED_BOOLEAN,false) ||
        m11_hdr_headroom(window,props)!=0.0f) goto done;
    if (!SDL_SetBooleanProperty(props,SDL_PROP_RENDERER_HDR_ENABLED_BOOLEAN,true) ||
        !SDL_SetNumberProperty(props,SDL_PROP_RENDERER_OUTPUT_COLORSPACE_NUMBER,
                               SDL_COLORSPACE_SRGB) ||
        m11_hdr_headroom(window,props)!=0.0f || m11_csb_hdr_renderer_supported(props)) goto done;
    ok=1;
done:
    SDL_DestroyProperties(props);
    SDL_DestroyProperties(window);
    return ok;
}

int main(void)
{
    unsigned char page[4 * 4 * 4];
    float viewport[2 * 2 * 4] = {0};
    uint16_t half[2 * 2 * 4] = {0};
    int w = 0, h = 0, result = 1;
    if (!check_display_properties()) return 1;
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
