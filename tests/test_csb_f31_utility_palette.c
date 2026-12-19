#include "csb_v1_fmtowns_utility_render.h"
#include <stdio.h>
#ifdef FIRESTAFF_TEST_M11_INPUT
#include "m11_game_view.h"
#include <stdlib.h>
#endif

int main(void)
{
    unsigned int failures = 0u;
    /* F7045 divides signed coordinates before testing portrait bounds. */
    {
        static const struct { int x, y, valid, px, py; } cases[] = {
            {155, 58, 1, 0, 0}, {156, 59, 1, 0, 0},
            {157, 60, 1, 0, 0}, {159, 62, 1, 0, 0},
            {160, 63, 1, 1, 1}, {252, 146, 1, 31, 28},
            {154, 60, 0, 0, 0}, {157, 57, 0, 0, 0},
            {253, 60, 0, 0, 0}, {157, 147, 0, 0, 0}
        };
        for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); ++i) {
            int x = -1, y = -1;
            int valid = csb_v1_fmtowns_utility_stroke_pixel_at(
                cases[i].x, cases[i].y, &x, &y);
            if (valid != cases[i].valid ||
                (valid && (x != cases[i].px || y != cases[i].py))) ++failures;
        }
    }
    for (int y = 40; y <= 172; ++y) {
        for (int x = 283; x <= 306; ++x) {
            uint8_t index = 255u;
            int hit = csb_v1_fmtowns_utility_palette_index_at(x, y, &index);
            int expected = x >= 286 && x <= 303 && y >= 43 && y <= 169;
            if (hit != expected ||
                (hit && index != (uint8_t)((y - 43) / 8)) ||
                (!hit && index != 255u)) ++failures;
        }
    }
    if (csb_v1_fmtowns_utility_palette_index_at(286, 43, NULL)) ++failures;
    /* ReDMCSB CEDT006.C G2274 and DEFS.H C00..C15, in source order. */
    {
        static const uint8_t expected[16] = {
            0, 12, 1, 2, 13, 15, 3, 5, 10, 8, 9, 11, 7, 6, 4, 14
        };
        for (unsigned int i = 0; i < 16; ++i) {
            uint8_t color = 255;
            if (!csb_v1_fmtowns_utility_palette_color((uint8_t)i, &color) ||
                color != expected[i]) ++failures;
        }
        {
            uint8_t color;
            if (csb_v1_fmtowns_utility_palette_color(16, &color) ||
                csb_v1_fmtowns_utility_palette_color(0, NULL)) ++failures;
        }
    }
#ifdef FIRESTAFF_TEST_M11_INPUT
    {
        M11_GameViewState *view = calloc(1u, sizeof(*view));
        if (!view) return 2;
        /* No raster is bound in this input-only fixture. Check the source
         * selection state independently of presentation. */
        view->active = 1;
        view->csbFmtownsUtilityBound = 1;
        view->csbFmtownsUtilityJapaneseActive = 1;
        view->csbFmtownsUtilityJapaneseEditorActive = 1;
        view->csbFmtownsUtilityPaletteDragActive = 1;
        (void)M11_GameView_HandlePointerMove(view, 572, 134);
        if (view->csbFmtownsUtilitySelectedColor != 3u ||
            !view->csbFmtownsUtilityPaletteDragActive) ++failures;
        (void)M11_GameView_HandlePointerMove(view, 570, 134);
        if (view->csbFmtownsUtilityPaletteDragActive) ++failures;
        (void)M11_GameView_HandlePointerMove(view, 572, 150);
        if (view->csbFmtownsUtilitySelectedColor != 3u) ++failures;
        free(view);
    }
#endif
    if (failures) fprintf(stderr, "F7043/F7045 input mismatches: %u\n", failures);
    return failures ? 1 : 0;
}
