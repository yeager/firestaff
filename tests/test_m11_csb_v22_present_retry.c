#include "m11_csb_v22_present.h"
#include "csb_v22_gl_frame_bridge.h"
#include "render_sdl_m11.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int attempts, allow_open, presents, last_scale, presented_width;

int M11_Render_CopyIndexedPaletteRgb6(uint8_t out[256][3])
{
    memset(out, 0, 256u * 3u);
    return 1;
}

void M11_Render_SetV2PresentationActive(int active) { (void)active; }
void M11_Render_SetModernPresentationActive(int active) { (void)active; }

int M11_Render_PresentRGBA(const unsigned char *rgba, int width, int height)
{
    (void)rgba; (void)height;
    presented_width = width;
    ++presents;
    return M11_RENDER_OK;
}

void csb_v22_gl_presenter_close(CSB_V22_GLPresenter *presenter)
{
    memset(presenter, 0, sizeof(*presenter));
}

int csb_v22_gl_presenter_draw_with_endgame_flag(
    CSB_V22_GLPresenter *presenter, int enabled, int scale, int discontinuity,
    int suppress, const CSB_V1_BootProfile *profile,
    const CSB_V1_RuntimeProfile *runtime, const uint8_t page_palette[256][3],
    const uint8_t viewport_palette[16][3], const uint8_t *page,
    size_t page_size, int stride, uint8_t *rgba, size_t rgba_size,
    int rgba_stride, int *quads)
{
    (void)enabled; (void)discontinuity; (void)suppress;
    last_scale = scale;
    (void)profile; (void)runtime; (void)page_palette; (void)viewport_palette;
    (void)page; (void)page_size; (void)stride; (void)rgba;
    (void)rgba_size; (void)rgba_stride; (void)quads;
    ++attempts;
    if (!allow_open) return 0;
    presenter->bridge.session.state = presenter;
    static uint8_t page_pixel[4];
    presenter->bridge.page_rgba = page_pixel;
    return allow_open == 1;
}

#define CHECK(expr) do { if (!(expr)) { \
    fprintf(stderr, "failed line %d: %s\n", __LINE__, #expr); return 1; \
} } while (0)

int main(void)
{
    M11_GameViewState *view = calloc(1, sizeof(*view));
    CSB_V1_BootProfile *profile = calloc(1, sizeof(*profile));
    uint8_t page[320 * 200] = {0};
    CHECK(view && profile);
    profile->variant_id = CSB_V1_VARIANT_FMTOWNS_EN;
    profile->runtime.dungeon_handle = (CSB_V1_DungeonData *)profile;
    view->active = 1;
    view->sourceKind = M11_GAME_SOURCE_CSB_BOOT;
    view->presentationMode = M12_PRESENTATION_V22_MODERN;
    view->csbBootProfile = profile;
    view->csbFmtownsDungeonPalettesValid = 1;
    CHECK(!M11_CsbV22Present_Draw(view, page) && attempts == 1 && last_scale == 3);
    CHECK(!M11_CsbV22Present_Draw(view, page) && attempts == 1);
    view->presentationWidth = 1280;
    view->presentationHeight = 800;
    CHECK(!M11_CsbV22Present_Draw(view, page) && attempts == 2 && last_scale == 4);
    allow_open = 2;
    M11_CsbV22Present_Close();
    CHECK(!M11_CsbV22Present_Draw(view, page) && attempts == 3);
    CHECK(!M11_CsbV22Present_Draw(view, page) && attempts == 4);
    allow_open = 1;
    CHECK(M11_CsbV22Present_Draw(view, page) && attempts == 5 &&
          presents == 1 && presented_width == 1280);
    view->presentationWidth = 320;
    view->presentationHeight = 200;
    CHECK(M11_CsbV22Present_Draw(view, page) && attempts == 6 && last_scale == 3 &&
          presented_width == 960);
    view->presentationMode = M12_PRESENTATION_V1_ORIGINAL;
    CHECK(!M11_CsbV22Present_Draw(view, page));
    view->presentationMode = M12_PRESENTATION_V22_MODERN;
    CHECK(M11_CsbV22Present_Draw(view, page) && attempts == 7 && presents == 3);
    M11_CsbV22Present_Close();
    free(profile);
    free(view);
    return 0;
}
