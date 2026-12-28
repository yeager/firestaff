#include "csb_v1_fmtowns_utility_render.h"
#include "fmtowns_bios_host.h"
#include "fmtowns_tbios_shim.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef FIRESTAFF_TEST_M11_INPUT
#include "m11_game_view.h"
#endif

static int check_japanese_controls(void)
{
    const char *path = getenv("FIRESTAFF_CSB_FMTOWNS_GAME_DATA_DIR");
    const char *home = getenv("HOME");
    const char *rom_path = getenv("FIRESTAFF_FMTOWNS_FONT_ROM");
    const fmtowns_bios_host_t *previous = fmtowns_bios_host_current_pc34();
    CSB_V1_FmtownsUtilityHandoffReceipt handoff = {0};
    CSB_V1_FmtownsUtilityJapaneseFileDialogReceipt plain = {0}, controlled;
    uint8_t original[38], kana, *rom = NULL, *a = NULL, *b = NULL;
    char filename[4096];
    FILE *file;
    int ok = 0;
    size_t i;
    if (path && *path) snprintf(filename, sizeof(filename), "%s/UTILJ.EXP", path);
    else if (home) snprintf(filename, sizeof(filename),
        "%s/.firestaff/data/csb/fmtowns_iso/UTILJ.EXP", home);
    else return 1;
    file = fopen(filename, "rb");
    if (!file) { puts("SKIP: original UTILJ.EXP unavailable"); return 1; }
    if (fseek(file, 0x11918, SEEK_SET) ||
        fread(original, 1, sizeof(original), file) != sizeof(original) ||
        fseek(file, 0x118a0, SEEK_SET) || fread(&kana, 1, 1, file) != 1 ||
        original[0] != 0x83u || original[1] != 0x51u || kana != 0xb9u) {
        fclose(file); return 0;
    }
    fclose(file);
    rom = calloc(8192u, 32u);
    a = malloc(CSB_V1_FMTOWNS_UTILITY_JAPANESE_SCREEN_PIXELS);
    b = malloc(CSB_V1_FMTOWNS_UTILITY_JAPANESE_SCREEN_PIXELS);
    if (!rom || !a || !b) goto done;
    if (rom_path && *rom_path && (file = fopen(rom_path, "rb"))) {
        size_t bytes = fread(rom, 1, 8192u * 32u, file);
        fclose(file);
        if (bytes != 8192u * 32u) goto done;
    } else {
        /* Synthetic glyph device, with visible ink even for ESC and '|'. */
        memset(rom, 0x80, 8192u * 32u);
    }
    if (!fmtowns_tbios_shim_load_rom_pc34(rom, 8192u * 32u)) goto done;
    fmtowns_bios_host_bind_pc34(fmtowns_tbios_shim_host_pc34());
    handoff.valid = handoff.static_art_verified = 1;
    handoff.language = CSB_FMTOWNS_SWITCH_JAPANESE;
    plain.valid = 1;
    /* Two original SJIS glyphs from the save title, arranged on two lines. */
    memcpy(plain.save_title, original, 2);
    plain.save_title[2] = '\n';
    memcpy(plain.save_title + 3, original + 2, 2);
    plain.choices[0] = kana; plain.choices[1] = '\n';
    plain.choices[2] = kana; plain.choices[3] = '\n';
    plain.choices[4] = kana;
    controlled = plain;
    memset(controlled.save_title, 0, sizeof(controlled.save_title));
    controlled.save_title[0] = 0x1b;
    controlled.save_title[1] = '|';
    memcpy(controlled.save_title + 2, plain.save_title, 5);
    memset(controlled.choices, 0, sizeof(controlled.choices));
    controlled.choices[0] = 0x1b; controlled.choices[1] = '|';
    memcpy(controlled.choices + 2, plain.choices, 6);
    if (!csb_v1_fmtowns_utility_render_japanese_file_dialog(&handoff, &plain,
            1, a, CSB_V1_FMTOWNS_UTILITY_JAPANESE_SCREEN_PIXELS) ||
        !csb_v1_fmtowns_utility_render_japanese_file_dialog(&handoff, &controlled,
            1, b, CSB_V1_FMTOWNS_UTILITY_JAPANESE_SCREEN_PIXELS)) goto done;
    for (i = 0; i < CSB_V1_FMTOWNS_UTILITY_JAPANESE_SCREEN_PIXELS; ++i)
        if (a[i] != b[i]) goto done;
    ok = 1;
done:
    fmtowns_bios_host_bind_pc34(previous);
    (void)fmtowns_tbios_shim_load_rom_pc34(NULL, 0);
    free(rom); free(a); free(b);
    if (!ok) fprintf(stderr, "F31J F0952 zero-width controls mismatch\n");
    return ok;
}

int main(void)
{
    unsigned int failures = 0u;
    if (!check_japanese_controls()) ++failures;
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
