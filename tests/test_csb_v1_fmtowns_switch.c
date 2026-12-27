#include "csb_v1_fmtowns_switch.h"
#include "csb_v1_boot.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef _WIN32
#include <fcntl.h>
#include <io.h>
#endif

static int passed;
static int failed;

#define CHECK(condition, text) do { \
    if (condition) ++passed; else { ++failed; printf("FAIL: %s\\n", text); } \
} while (0)

static uint8_t *read_file(const char *path, size_t *out_size)
{
    FILE *file;
    long length;
    uint8_t *bytes = NULL;
    if (!path || !out_size || !(file = fopen(path, "rb"))) return NULL;
    if (fseek(file, 0L, SEEK_END) != 0 || (length = ftell(file)) <= 0 ||
        fseek(file, 0L, SEEK_SET) != 0 ||
        !(bytes = (uint8_t *)malloc((size_t)length)) ||
        fread(bytes, 1u, (size_t)length, file) != (size_t)length) {
        free(bytes);
        fclose(file);
        return NULL;
    }
    fclose(file);
    *out_size = (size_t)length;
    return bytes;
}

/* Emit a source-rendered frame for the optional external capture comparison.
 * The capture and executable remain local and are never included in the tree. */
static int dump_frame(const char *path, const char *language, const char *button)
{
    CSB_V1_FmtownsSwitchReceipt receipt;
    CSB_V1_FmtownsSwitchLanguage lang;
    uint8_t pixels[CSB_FMTOWNS_SWITCH_PIXELS], rgb[256][3];
    uint8_t *bytes;
    size_t size, i;
    int ok;
    if (strcmp(language, "ja") == 0) lang = CSB_FMTOWNS_SWITCH_JAPANESE;
    else if (strcmp(language, "en") == 0) lang = CSB_FMTOWNS_SWITCH_ENGLISH;
    else return 2;
    if (strcmp(button, "none") != 0 &&
        !(strlen(button) == 1u && button[0] >= '0' && button[0] <= '3')) return 2;
#ifdef _WIN32
    /* PPM output must preserve every byte when redirected to a pipe. */
    if (_setmode(_fileno(stdout), _O_BINARY) == -1) return 2;
#endif
    bytes = read_file(path, &size);
    if (!bytes) return 2;
    ok = csb_v1_fmtowns_switch_parse(bytes, size, &receipt) &&
         csb_v1_fmtowns_switch_compose_page(bytes, size, &receipt, lang,
                                             pixels, sizeof(pixels));
    if (ok && strcmp(button, "none") != 0)
        ok = csb_v1_fmtowns_switch_draw_button(bytes, size, &receipt, lang,
                                               (unsigned)(button[0] - '0'),
                                               pixels, sizeof(pixels));
    if (ok) {
        csb_v1_fmtowns_switch_palette_rgb8(receipt.palette, rgb);
        if (printf("P6\n320 200\n255\n") < 0) ok = 0;
        for (i = 0; ok && i < sizeof(pixels); ++i)
            if (fwrite(rgb[pixels[i]], 1u, 3u, stdout) != 3u) ok = 0;
        if (fflush(stdout) != 0) ok = 0;
    }
    free(bytes);
    return ok ? 0 : 2;
}

static void test_switch_palette(void)
{
    CSB_V1_FmtownsSwitchColor palette[16];
    uint8_t rgb8[256][3];
    for (unsigned i = 0; i < 16; ++i) {
        palette[i].red6 = (uint8_t)(i * 4u);
        palette[i].green6 = (uint8_t)(i * 4u + 3u);
        palette[i].blue6 = (uint8_t)((15u - i) * 4u);
    }
    csb_v1_fmtowns_switch_palette_rgb8(palette, rgb8);
    for (unsigned i = 0; i < 256; ++i) {
        unsigned n = i & 15u;
        CHECK(rgb8[i][0] == n * 17u && rgb8[i][1] == n * 17u &&
              rgb8[i][2] == (15u - n) * 17u,
              "switch display expands the high four component bits");
    }
}

static void test_switch_vblank_clock(void)
{
    uint32_t phase = 0u;
    uint16_t remaining = 60u;
    unsigned i;
    for (i = 0; i < 60u; ++i)
        CHECK(!csb_v1_fmtowns_switch_advance_vblanks(&phase, &remaining, 16000u),
              "SWITCHTW stays pending before one source second");
    CHECK(remaining == 3u && phase == 600000u,
          "60 host wakes deliver 57.6 source VBlanks");
    CHECK(!csb_v1_fmtowns_switch_advance_vblanks(&phase, &remaining, 32000u) &&
              remaining == 1u,
          "fractional VBlank phase survives multiple wakes");
    CHECK(csb_v1_fmtowns_switch_advance_vblanks(&phase, &remaining, 16000u) &&
              remaining == 0u && phase == 0u &&
              !csb_v1_fmtowns_switch_advance_vblanks(&phase, &remaining, 16000u),
          "SWITCHTW completes once after sixty VBlanks");
}

static void test_switch_input_boundaries(void)
{
    /* ReDMCSB SWITCH.C F2279 registers inclusive bitmap bounds.
     * The four G4169-G4173 bitmaps use the source positions and sizes. */
    static const unsigned boxes[4][4] = {
        {52u, 15u, 51u, 38u}, {57u, 59u, 42u, 40u},
        {47u, 105u, 62u, 39u}, {50u, 150u, 55u, 31u}
    };
    CSB_V1_FmtownsSwitchReceipt receipt;
    CSB_V1_FmtownsSwitchInputReceipt click;
    size_t index;
    int language;
    memset(&receipt, 0, sizeof(receipt));
    receipt.valid = 1;
    for (index = 0u; index < 4u; ++index) {
        receipt.buttons[index].x = (uint16_t)boxes[index][0];
        receipt.buttons[index].y = (uint16_t)boxes[index][1];
        receipt.buttons[index].width = (uint16_t)boxes[index][2];
        receipt.buttons[index].height = (uint16_t)boxes[index][3];
    }
    for (language = 0; language < 2; ++language) {
        for (index = 0u; index < 4u; ++index) {
            int16_t x = (int16_t)boxes[index][0];
            int16_t y = (int16_t)boxes[index][1];
            int16_t right = (int16_t)(x + boxes[index][2] - 1u);
            int16_t bottom = (int16_t)(y + boxes[index][3] - 1u);
            CSB_V1_FmtownsSwitchLanguage lang =
                (CSB_V1_FmtownsSwitchLanguage)language;
            CHECK(csb_v1_fmtowns_switch_route_click(&receipt, lang, x, y, 1, &click) &&
                  click.valid && click.button_index == index,
                  "top-left source button pixel is active");
            CHECK(csb_v1_fmtowns_switch_route_click(&receipt, lang, right, bottom, 1, &click) &&
                  click.valid && click.button_index == index,
                  "bottom-right source button pixel is active");
            CHECK(click.action == (index == 3u ? CSB_FMTOWNS_SWITCH_ACTION_TOGGLE_LANGUAGE :
                  (CSB_V1_FmtownsSwitchAction)(index + 1u)) &&
                  click.source_exit_status == (index == 3u ? 0u :
                      index + 1u + (lang == CSB_FMTOWNS_SWITCH_ENGLISH ? 3u : 0u)),
                  "source button action and exit status match the language");
            CHECK(!csb_v1_fmtowns_switch_route_click(&receipt, lang, right + 1, bottom, 1, &click) &&
                  !csb_v1_fmtowns_switch_route_click(&receipt, lang, x, bottom + 1, 1, &click) &&
                  !csb_v1_fmtowns_switch_route_click(&receipt, lang, x, y, 0, &click),
                  "outside pixels and button release do not activate");
        }
    }
    receipt.valid = 0;
    CHECK(!csb_v1_fmtowns_switch_route_click(&receipt, CSB_FMTOWNS_SWITCH_ENGLISH,
                                             52, 15, 1, &click) && !click.valid,
          "unbound switch rejects input");
}

int main(int argc, char **argv)
{
    const char *path = argc == 2 ? argv[1] : getenv("FIRESTAFF_CSB_FMTOWNS_SWITCH");
    const char *data_dir;
    const char *home;
    char inferred_path[1024];
    char default_archive[1024];
    CSB_V1_BootStartupLaunch_PC34 launch;
    CSB_V1_FmtownsSwitchReceipt receipt;
    CSB_V1_FmtownsItemDecodeReceipt page;
    CSB_V1_FmtownsSwitchInputReceipt click;
    uint8_t pixels[CSB_FMTOWNS_SWITCH_PIXELS];
    uint8_t *bytes;
    size_t byte_count;
    size_t index;
    int packed_launch = 0;

    if (argc == 5 && strcmp(argv[1], "--dump-frame") == 0)
        return dump_frame(argv[2], argv[3], argv[4]);
    test_switch_palette();
    test_switch_vblank_clock();
    test_switch_input_boundaries();
    if (failed) return 1;
    if (argc == 2 && strcmp(argv[1], "--input-only") == 0) {
        printf("csb_v1_fmtowns_switch input: %d/%d assertions passed\n",
               passed, passed + failed);
        return 0;
    }
    memset(&launch, 0, sizeof(launch));

    /* The native CLI and M11 real-media tests already use this selected F31
     * root.  Reuse it when a stand-alone SWITCHTW path was not supplied so a
     * normal real-data lane proves the actual switch-page decoder instead of
     * reporting a misleading skip.  An explicit argv/env path remains useful
     * for isolated files and takes precedence. */
    if (!path && (data_dir = getenv("FIRESTAFF_CSB_FMTOWNS_GAME_DATA_DIR")) &&
        data_dir[0] != '\0' &&
        snprintf(inferred_path, sizeof(inferred_path), "%s/SWITCHTW.EXP",
                 data_dir) > 0 && strlen(inferred_path) < sizeof(inferred_path)) {
        path = inferred_path;
    }
    bytes = path ? read_file(path, &byte_count) : NULL;
    data_dir = getenv("FIRESTAFF_CSB_FMTOWNS_ARCHIVE");
    home = getenv("HOME");
    if (!bytes && (!data_dir || data_dir[0] == '\0') && home && home[0] != '\0' &&
        snprintf(default_archive, sizeof(default_archive),
                 "%s/.firestaff/data/csb/Dungeon-Master-Chaos-Strikes-Back-Expansion-Set-1_FM-Towns_JA-EN.zip",
                 home) > 0 && strlen(default_archive) < sizeof(default_archive)) {
        data_dir = default_archive;
    }
    if (!bytes && data_dir && data_dir[0] != '\0' &&
        csb_v1_boot_startup_launch_alloc_with_variant_pc34(
            data_dir, NULL, NULL, NULL, NULL, CSB_V1_VARIANT_FMTOWNS_EN,
            &launch) && launch.profile && launch.profile->fmtowns_switch_bytes &&
        launch.profile->fmtowns_switch_size > 0u) {
        byte_count = launch.profile->fmtowns_switch_size;
        bytes = (uint8_t *)malloc(byte_count);
        if (bytes) {
            memcpy(bytes, launch.profile->fmtowns_switch_bytes, byte_count);
            packed_launch = 1;
        }
    }
    if (!bytes) {
        csb_v1_boot_startup_launch_cleanup_pc34(&launch);
        puts("SKIP: original SWITCHTW.EXP unavailable in loose or packed F31 media");
        return 77;
    }
    CHECK(csb_v1_fmtowns_switch_parse(bytes, byte_count, &receipt),
          "recognises the complete F31E/F31J resource sequence");
    CHECK(receipt.valid && receipt.japanese_page.width == 320u &&
          receipt.english_page.height == 200u, "keeps both original pages");
    CHECK(receipt.japanese_page_byte_count == 7314u &&
          receipt.english_page_byte_count == 6541u,
          "keeps SWITCHDA.C stream boundaries");
    CHECK(receipt.japanese_page_offset < receipt.english_page_offset,
          "preserves executable resource ordering");
    CHECK(receipt.language_buttons[CSB_FMTOWNS_SWITCH_JAPANESE].source_byte_count ==
              304u &&
          receipt.language_buttons[CSB_FMTOWNS_SWITCH_ENGLISH].source_byte_count ==
              108u,
          "keeps the distinct fourth-button streams for both languages");
    CHECK(receipt.palette_offset < receipt.japanese_page_offset &&
          receipt.palette_byte_count == 68u && receipt.palette[8].red6 == 0x3fu &&
          receipt.palette[8].green6 == 0x3fu && receipt.palette[8].blue6 == 0u,
          "binds C26_SWITCH from the original executable");
    {
        uint8_t rgb8[256][3];
        csb_v1_fmtowns_switch_palette_rgb8(receipt.palette, rgb8);
        CHECK(rgb8[8][0] == 255u && rgb8[8][1] == 255u &&
              rgb8[8][2] == 0u && rgb8[248][0] == 255u,
              "presents the source SWITCH palette at host RGB8 intensity");
    }
    for (index = 0u; index < CSB_FMTOWNS_SWITCH_BUTTON_COUNT; ++index) {
        CHECK(receipt.buttons[index].image.valid &&
              receipt.buttons[index].width != 0u && receipt.buttons[index].height != 0u,
              "decodes a source-owned button");
    }
    CHECK(csb_v1_fmtowns_switch_decode_page(bytes, byte_count, &receipt,
                                            CSB_FMTOWNS_SWITCH_ENGLISH,
                                            pixels, sizeof(pixels), &page),
          "decodes the original English page");
    CHECK(page.pixel_fnv1a != 0u && page.pixel_fnv1a != receipt.japanese_page.pixel_fnv1a,
          "English page remains distinct from Japanese page");
    {
        uint8_t original[CSB_FMTOWNS_SWITCH_PIXELS];
        unsigned language;
        for (language = 0u; language < 2u; ++language) {
            CSB_V1_FmtownsSwitchLanguage lang =
                (CSB_V1_FmtownsSwitchLanguage)language;
            size_t x, y, changed = 0u, outside = 0u;
            const CSB_V1_FmtownsSwitchButton *button =
                &receipt.language_buttons[lang];
            CHECK(csb_v1_fmtowns_switch_decode_page(
                      bytes, byte_count, &receipt, lang,
                      original, sizeof(original), &page),
                  "decodes the source switch page");
            CHECK(csb_v1_fmtowns_switch_compose_page(
                      bytes, byte_count, &receipt, lang, pixels, sizeof(pixels)) &&
                  memcmp(pixels, original, sizeof(original)) == 0,
                  "F2279 registers buttons without drawing them over the page");
            CHECK(csb_v1_fmtowns_switch_draw_button(
                      bytes, byte_count, &receipt, lang, 3u, pixels, sizeof(pixels)),
                  "F2280 draws the selected language button");
            for (y = 0u; y < CSB_FMTOWNS_SWITCH_HEIGHT; ++y) {
                for (x = 0u; x < CSB_FMTOWNS_SWITCH_WIDTH; ++x) {
                    size_t pos = y * CSB_FMTOWNS_SWITCH_WIDTH + x;
                    if (pixels[pos] == original[pos]) continue;
                    if (x >= button->x && x < (size_t)button->x + button->width &&
                        y >= button->y && y < (size_t)button->y + button->height)
                        ++changed;
                    else ++outside;
                }
            }
            CHECK(changed != 0u && outside == 0u,
                  "only the selected button changes before the next page");
        }
    }
    /* F2280 draws each selected button before the exit or language branch.
     * Verify the decoded source bitmap and preserve every outside pixel. */
    for (unsigned language = 0u; language < 2u; ++language) {
        for (index = 0u; index < CSB_FMTOWNS_SWITCH_BUTTON_COUNT; ++index) {
            uint8_t original[CSB_FMTOWNS_SWITCH_PIXELS];
            const CSB_V1_FmtownsSwitchButton *button = index == 3u
                ? &receipt.language_buttons[language] : &receipt.buttons[index];
            uint32_t hash = 2166136261u;
            size_t x, y;
            int outside_ok = 1;
            CHECK(csb_v1_fmtowns_switch_compose_page(bytes, byte_count, &receipt,
                      (CSB_V1_FmtownsSwitchLanguage)language, original, sizeof(original)),
                  "composes the unselected page");
            memcpy(pixels, original, sizeof(original));
            CHECK(csb_v1_fmtowns_switch_draw_button(bytes, byte_count, &receipt,
                      (CSB_V1_FmtownsSwitchLanguage)language, (unsigned)index,
                      pixels, sizeof(pixels)), "draws each source button");
            for (y = 0; y < CSB_FMTOWNS_SWITCH_HEIGHT; ++y)
                for (x = 0; x < CSB_FMTOWNS_SWITCH_WIDTH; ++x) {
                    size_t pos = y * CSB_FMTOWNS_SWITCH_WIDTH + x;
                    if (x >= button->x && x < (size_t)button->x + button->width &&
                        y >= button->y && y < (size_t)button->y + button->height)
                        hash = (hash ^ pixels[pos]) * 16777619u;
                    else if (pixels[pos] != original[pos]) outside_ok = 0;
                }
            CHECK(outside_ok && hash == button->image.pixel_fnv1a,
                  "selected button matches its source and leaves the rest intact");
        }
    }
    CHECK(csb_v1_fmtowns_switch_route_click(&receipt, CSB_FMTOWNS_SWITCH_ENGLISH,
                                            52, 15, 1, &click) && click.valid &&
          click.button_index == 0u && click.source_exit_status == 4u &&
          click.action == CSB_FMTOWNS_SWITCH_ACTION_STORY,
          "English first button routes to AUTOEXEC Story exit 4");
    CHECK(csb_v1_fmtowns_switch_route_click(&receipt, CSB_FMTOWNS_SWITCH_JAPANESE,
                                            57, 59, 1, &click) &&
          click.source_exit_status == 2u &&
          click.action == CSB_FMTOWNS_SWITCH_ACTION_UTILITY,
          "Japanese second button routes to utility exit 2");
    CHECK(csb_v1_fmtowns_switch_route_click(&receipt, CSB_FMTOWNS_SWITCH_ENGLISH,
                                            50, 150, 1, &click) &&
          click.source_exit_status == 0u &&
          click.action == CSB_FMTOWNS_SWITCH_ACTION_TOGGLE_LANGUAGE,
          "fourth button toggles language without an exit status");
    CHECK(!csb_v1_fmtowns_switch_route_click(&receipt, CSB_FMTOWNS_SWITCH_ENGLISH,
                                             0, 0, 1, &click),
          "does not invent a hit outside source button rectangles");
    CHECK(!csb_v1_fmtowns_switch_parse(bytes, 100u, &receipt),
          "rejects truncated executable");
    free(bytes);
    if (packed_launch) csb_v1_boot_startup_launch_cleanup_pc34(&launch);
    printf("csb_v1_fmtowns_switch: %d/%d assertions passed\n", passed, passed + failed);
    return failed ? 1 : 0;
}
