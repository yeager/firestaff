#include "m11_game_view.h"
#include "nexus_v1_engine.h"
#include "nexus_v1_launcher.h"
#include "nexus_v1_movement.h"
#include "nexus_v1_title.h"
#include "nexus_v1_title_nbg0_source.h"
#include "nexus_v1_title_cg.h"
#include "nexus_v1_title_menu_layout.h"
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include "nexus_v1_retail_title_menu.h"
#include "nexus_v1_retail_title_menu_renderer.h"
#include "render_sdl_m11.h"

#include <stdio.h>

/* Read the deliberately staged original English title assets for this test. */
static uint8_t *read_title_asset(const char *root, const char *name, size_t *size)
{
    char path[4096];
    FILE *file;
    long length;
    uint8_t *data;
    if (snprintf(path, sizeof(path), "%s/%s", root, name) >= (int)sizeof(path))
        return NULL;
    file = fopen(path, "rb");
    if (!file) return NULL;
    if (fseek(file, 0, SEEK_END) || (length = ftell(file)) <= 0 ||
        length > 1024 * 1024 || fseek(file, 0, SEEK_SET)) {
        fclose(file);
        return NULL;
    }
    data = malloc((size_t)length);
    if (!data || fread(data, 1, (size_t)length, file) != (size_t)length) {
        free(data);
        fclose(file);
        return NULL;
    }
    fclose(file);
    *size = (size_t)length;
    return data;
}

/* Build the host underlay independently, then exercise the RGBA layer API. */
static int reference_native_menu(const Nexus_TitleScreen *title,
    const Nexus_V1_RetailTitleMenuState *menu, int animation, uint8_t *rgba)
{
    Nexus_Framebuffer *frame = malloc(sizeof(*frame));
    size_t pixel;
    int use_map = menu->configuration_active ||
        title->retail_menu_source_region == NEXUS_V1_TITLE_MENU_SOURCE_ENGLISH ||
        title->retail_menu_source_region == NEXUS_V1_TITLE_MENU_SOURCE_FRENCH;
    if (!frame) return 0;
    nexus_fb_init(frame);
    if (use_map) nexus_render_title(title, frame, animation);
    for (pixel = 0; pixel < (size_t)NEXUS_FB_W * NEXUS_FB_H; ++pixel) {
        uint32_t color = use_map ? frame->palette[frame->color_buffer[pixel]] : 0U;
        rgba[4U * pixel] = (uint8_t)(color >> 16U);
        rgba[4U * pixel + 1U] = (uint8_t)(color >> 8U);
        rgba[4U * pixel + 2U] = (uint8_t)color;
        rgba[4U * pixel + 3U] = 255U;
    }
    free(frame);
    return nexus_v1_retail_title_menu_overlay_rgba(title, menu, animation,
        rgba, (size_t)NEXUS_FB_W * NEXUS_FB_H * 4U);
}

static int check_western_native_menu(const char *environment_name, int region)
{
    const char *root = getenv(environment_name);
    Nexus_TitleScreen title = {0};
    Nexus_V1_RetailTitleMenuState menu;
    Nexus_Framebuffer *frame;
    uint8_t *bin, *cg, *rgba, *reference, *dm;
    size_t bin_size = 0, cg_size = 0, dm_size = 0, pixel;
    unsigned row;
    int ok;
    if (!root || !root[0]) return 1;
    bin = read_title_asset(root, "TITLE.BIN", &bin_size);
    cg = read_title_asset(root, "TITLE.CG", &cg_size);
    dm = read_title_asset(root, "DM.BIN", &dm_size);
    frame = malloc(sizeof(*frame));
    rgba = malloc(NEXUS_FB_W * NEXUS_FB_H * 4U);
    reference = malloc(NEXUS_FB_W * NEXUS_FB_H * 4U);
    ok = bin && cg && dm && frame && rgba && reference && bin_size == 112216U &&
         nexus_v1_title_decode_mapd(bin + 0xe278U, bin_size - 0xe278U,
                                   cg, cg_size, &title);
    if (ok) {
        title.retail_menu_source_bytes = bin;
        title.retail_menu_source_size = bin_size;
        title.retail_menu_source_region = region;
        bin = NULL;
        title.retail_menu_nbg0_bitmap = malloc(NEXUS_V1_TITLE_NBG0_BITMAP_BYTES);
        ok = title.retail_menu_nbg0_bitmap && nexus_v1_title_nbg0_build_bitmap(
            title.retail_menu_source_bytes, title.retail_menu_source_size,
            title.retail_menu_nbg0_bitmap, NEXUS_V1_TITLE_NBG0_BITMAP_BYTES);
        for (row = 0; ok && row < 3U; ++row)
            ok = nexus_v1_title_menu_layout(dm, dm_size, row, 0,
                title.retail_menu_layout[row], NEXUS_V1_TITLE_MENU_SPRITE_COUNT);
        title.retail_menu_layout_valid = ok;
        nexus_v1_retail_title_menu_init(&menu);
        menu.menu_active = 1;
    }
    for (row = 0; ok && row < 8U; ++row) {
        int animation = (int)row * 7;
        size_t transparent = (size_t)NEXUS_FB_W * NEXUS_FB_H;
        uint32_t underlay = 0, config_underlay = 0;
        menu.selection = (Nexus_V1_RetailTitleMenuSelection)(row < 3U ? row : 2U);
        menu.configuration_active = row >= 3U;
        menu.configuration_row = (Nexus_V1_RetailConfigurationRow)(row >= 3U ? row - 3U : 0U);
        nexus_fb_init(frame);
        nexus_render_title(&title, frame, animation);
        config_underlay = frame->palette[frame->color_buffer[200U * NEXUS_FB_W]];
        if (!menu.configuration_active) {
            for (pixel = 0; pixel < (size_t)120U * NEXUS_FB_W; ++pixel) {
                if (!title.retail_menu_nbg0_bitmap[(pixel / NEXUS_FB_W) * 512U + pixel % NEXUS_FB_W]) {
                    transparent = pixel;
                    underlay = frame->palette[frame->color_buffer[pixel]];
                    break;
                }
            }
            if (transparent == (size_t)NEXUS_FB_W * NEXUS_FB_H) ok = 0;
        }
        {
            int indexed = ok && nexus_v1_retail_title_menu_render(&title, &menu, frame, animation);
            ok = ok && (indexed || menu.configuration_active) &&
                 nexus_v1_retail_title_menu_render_native_rgba(&title, &menu, animation,
                     rgba, NEXUS_FB_W * NEXUS_FB_H * 4U);
            ok = ok && reference_native_menu(&title, &menu, animation, reference) &&
                 memcmp(rgba, reference, NEXUS_FB_W * NEXUS_FB_H * 4U) == 0;
        }
        if (ok && !menu.configuration_active &&
            region != NEXUS_V1_TITLE_MENU_SOURCE_JAPANESE &&
            frame->palette[frame->color_buffer[transparent]] != underlay) ok = 0;
        if (ok && menu.configuration_active) {
            /* NBG0 has priority zero. This pixel lies outside all sprites. */
            size_t sample = 200U * NEXUS_FB_W;
            ok = rgba[sample * 4U] == (uint8_t)(config_underlay >> 16) &&
                 rgba[sample * 4U + 1U] == (uint8_t)(config_underlay >> 8) &&
                 rgba[sample * 4U + 2U] == (uint8_t)config_underlay;
        }

    }
    /* Check every live marker frame against the regional retail texture and
     * palette, including the mirrored right-hand sprite. */
    for (row = 0; ok && row < NEXUS_V1_TITLE_MENU_MARKER_FRAMES; ++row) {
        size_t image, palette;
        unsigned x, y, side;
        menu.configuration_active = 0;
        menu.selection = NEXUS_V1_RETAIL_TITLE_MENU_NEW_GAME;
        menu.marker_clock.frame = (uint16_t)row;
        nexus_fb_init(frame);
        ok = nexus_v1_title_menu_marker_span(row, &image, &palette) &&
             nexus_v1_retail_title_menu_render(&title, &menu, frame, 0);
        for (side = 0; ok && side < 2U; ++side)
            for (y = 0; ok && y < 24U; ++y) for (x = 0; ok && x < 24U; ++x) {
                unsigned sx = side ? 23U - x : x;
                size_t dot = y * 24U + sx;
                unsigned packed = title.retail_menu_source_bytes[image + dot / 2U];
                unsigned index = (dot & 1U) ? packed & 15U : packed >> 4U;
                size_t dest = (144U + y) * NEXUS_FB_W + (side ? 191U : 104U) + x;
                if (!index || (side && 191U + x < 193U)) continue;
                {
                    const uint8_t *p = title.retail_menu_source_bytes + palette + index * 2U;
                    unsigned word = ((unsigned)p[0] << 8U) | p[1];
                    unsigned r = ((word & 31U) * 8U * 31U) / 32U;
                    unsigned g = (((word >> 5U) & 31U) * 8U * 31U) / 32U;
                    unsigned b = (((word >> 10U) & 31U) * 8U * 31U) / 32U;
                    if (frame->palette[frame->color_buffer[dest]] !=
                        (UINT32_C(0xff000000) | (r << 16U) | (g << 8U) | b)) ok = 0;
                }
            }
    }
    /* Configuration uses the same live marker descriptors as the main menu. */
    for (row = 0; ok && row < NEXUS_V1_TITLE_MENU_MARKER_FRAMES; ++row) {
        size_t image, palette;
        unsigned x, y, side;
        menu.configuration_active = 1;
        menu.configuration_row = NEXUS_V1_RETAIL_CONFIGURATION_MUSIC;
        menu.marker_clock.frame = (uint16_t)row;
        nexus_fb_init(frame);
        ok = nexus_v1_title_menu_marker_span(row, &image, &palette) &&
             nexus_v1_retail_title_menu_render(&title, &menu, frame, 0);
        for (side = 0; ok && side < 2U; ++side)
            for (y = 0; ok && y < 24U; ++y) for (x = 0; ok && x < 24U; ++x) {
                unsigned sx = side ? 23U - x : x;
                size_t dot = y * 24U + sx;
                unsigned packed = title.retail_menu_source_bytes[image + dot / 2U];
                unsigned index = (dot & 1U) ? packed & 15U : packed >> 4U;
                size_t dest = (60U + y) * NEXUS_FB_W + (side ? 234U : 10U) + x;
                if (index) {
                    const uint8_t *p = title.retail_menu_source_bytes + palette + index * 2U;
                    unsigned word = ((unsigned)p[0] << 8U) | p[1];
                    unsigned r = ((word & 31U) * 8U * 31U) / 32U;
                    unsigned g = (((word >> 5U) & 31U) * 8U * 31U) / 32U;
                    unsigned b = (((word >> 10U) & 31U) * 8U * 31U) / 32U;
                    if (frame->palette[frame->color_buffer[dest]] !=
                        (UINT32_C(0xff000000) | (r << 16U) | (g << 8U) | b)) ok = 0;
                }
            }
    }
    if (ok) {
        /* A regional label must match the actual source bytes. */
        menu.configuration_active = 0;
        title.retail_menu_source_region =
            region == NEXUS_V1_TITLE_MENU_SOURCE_ENGLISH
                ? NEXUS_V1_TITLE_MENU_SOURCE_FRENCH
                : NEXUS_V1_TITLE_MENU_SOURCE_ENGLISH;
        ok = !nexus_v1_retail_title_menu_render_native_rgba(
            &title, &menu, 0, rgba, NEXUS_FB_W * NEXUS_FB_H * 4U);
        title.retail_menu_source_region = region;
    }
    nexus_title_free(&title);
    free(bin);
    free(cg);
    free(dm);
    free(frame);
    free(rgba);
    free(reference);
    return ok;
}

/* Compare native boot output with the loaded retail title at each MAPD change. */
static int check_live_native_boot(const Nexus_TitleScreen *title)
{
    static const int starts[] = {0, 40, 81, 121, 161};
    Nexus_Framebuffer *frame = malloc(sizeof(*frame));
    uint8_t *rgba = malloc(NEXUS_FB_W * NEXUS_FB_H * 4U);
    size_t i, pixel;
    int ok = frame && rgba;
    if (ok) {
        memset(rgba, 0x5a, NEXUS_FB_W * NEXUS_FB_H * 4U);
        ok = !nexus_v1_title_render_boot_rgba(title, 0, rgba,
                  NEXUS_FB_W * NEXUS_FB_H * 4U) && rgba[0] == 0x5a;
    }
    for (i = 0; ok && i < sizeof(starts) / sizeof(starts[0]); ++i) {
        int boot = nexus_title_boot_warning_frames() + starts[i];
        nexus_fb_init(frame);
        ok = nexus_render_boot_title_frame(title, frame, boot) &&
             nexus_v1_title_render_boot_rgba(title, boot, rgba,
                 NEXUS_FB_W * NEXUS_FB_H * 4U);
        if (ok && nexus_title_full_boot_start_ready(boot))
            ok = nexus_v1_retail_title_prompt_render(title, frame);
        for (pixel = 0; ok && pixel < NEXUS_FB_W * NEXUS_FB_H; ++pixel) {
            uint32_t color = frame->palette[frame->color_buffer[pixel]];
            ok = rgba[pixel * 4U] == (uint8_t)(color >> 16) &&
                 rgba[pixel * 4U + 1U] == (uint8_t)(color >> 8) &&
                 rgba[pixel * 4U + 2U] == (uint8_t)color &&
                 rgba[pixel * 4U + 3U] == 255U;
        }
    }
    if (ok) {
        Nexus_TitleScreen invalid = *title;
        size_t opaque = 0;
        invalid.retail_menu_source_size = 0;
        nexus_fb_init(frame);
        frame->color_buffer[0] = 37;
        ok = !nexus_v1_retail_title_prompt_render(&invalid, frame) &&
             frame->color_buffer[0] == 37 &&
             nexus_v1_retail_title_prompt_render(title, frame);
        for (pixel = 0; ok && pixel < 168U * 12U; ++pixel) {
            const uint8_t *source = title->retail_menu_source_bytes;
            uint8_t packed = source[0x1f26U + pixel / 2U];
            unsigned index = pixel & 1U ? packed & 15U : packed >> 4U;
            uint16_t word;
            uint32_t expected, actual;
            size_t destination;
            if (!index) continue;
            ++opaque;
            word = (uint16_t)((source[0x1f06U + index * 2U] << 8U) |
                              source[0x1f07U + index * 2U]);
            expected = UINT32_C(0xff000000) |
                (((word & 31U) * 8U * 31U / 32U) << 16U) |
                ((((word >> 5U) & 31U) * 8U * 31U / 32U) << 8U) |
                (((word >> 10U) & 31U) * 8U * 31U / 32U);
            destination = (164U + pixel / 168U) * NEXUS_FB_W + 79U + pixel % 168U;
            actual = frame->palette[frame->color_buffer[destination]];
            if (actual != expected) ok = 0;
        }
        if (opaque != (title->retail_menu_source_region == NEXUS_V1_TITLE_MENU_SOURCE_FRENCH
                       ? 926U : 963U)) ok = 0;
    }
    free(rgba);
    free(frame);
    return ok;
}

/* A diagnostic shift distinguishes decoded hit testing from fixed rectangles.
 * Restore the authenticated layout and menu state after the check. */
static int check_live_layout_pointer(M11_GameViewState *state, Nexus_TitleScreen *title)
{
    Nexus_V1_RetailTitleMenuState saved = state->nexusState.retail_title_menu;
    Nexus_V1_TitleMenuLayoutSprite *label = NULL;
    int16_t original_x;
    size_t i;
    int ok;
    if (!title->retail_menu_layout_valid || !saved.menu_active ||
        saved.configuration_active || saved.selection != NEXUS_V1_RETAIL_TITLE_MENU_NEW_GAME)
        return 0;
    for (i = 0; i < NEXUS_V1_TITLE_MENU_SPRITE_COUNT; ++i) {
        Nexus_V1_TitleMenuLayoutSprite *sprite = &title->retail_menu_layout[saved.selection][i];
        if (sprite->sprite_id == 0x334U) label = sprite;
    }
    if (!label || label->x != 109 || label->y != 177) return 0;
    original_x = label->x;
    label->x = 140;
    ok = M11_GameView_HandlePointerButton(state, 110, 181, DM1_V1_MOUSE_MASK_LEFT_PC34) ==
             M11_GAME_INPUT_IGNORED &&
         !state->nexusState.retail_title_menu.configuration_active;
    label->x = original_x;
    state->nexusState.retail_title_menu = saved;
    if (ok) {
        Nexus_V1_RetailTitleMenuState *menu = &state->nexusState.retail_title_menu;
        menu->selection = NEXUS_V1_RETAIL_TITLE_MENU_CONFIGURATION;
        menu->configuration_active = 1;
        menu->marker_clock.frame = 14;
        menu->marker_clock.timer = 1;
        (void)M11_GameView_AdvanceIdleTick(state);
        ok = menu->marker_clock.frame == 0 && menu->marker_clock.timer == 4;
        state->nexusState.retail_title_menu = saved;
    }
    return ok;
}

/* Exercise the host draw route using the title loaded by the real launcher.
 * Compare its indexed pixels with the source-bound menu renderer. */
static int check_live_retail_menu_draw(M11_GameViewState *state,
                                       const Nexus_TitleScreen *title)
{
    Nexus_Framebuffer *expected = malloc(sizeof(*expected));
    uint8_t *actual = malloc(NEXUS_FB_W * NEXUS_FB_H);
    uint8_t *native = malloc(NEXUS_FB_W * NEXUS_FB_H * 4U);
    uint8_t *reference = malloc(NEXUS_FB_W * NEXUS_FB_H * 4U);
    Nexus_V1_RetailTitleMenuState saved = state->nexusState.retail_title_menu;
    unsigned row;
    int ok = expected && actual && native && reference;
    for (row = 0; ok && row < 13U; ++row) {
        Nexus_V1_RetailTitleMenuState *menu = &state->nexusState.retail_title_menu;
        *menu = saved;
        if (row < 3U) {
            menu->selection = (Nexus_V1_RetailTitleMenuSelection)row;
        } else {
            unsigned configuration = row - 3U;
            menu->selection = NEXUS_V1_RETAIL_TITLE_MENU_CONFIGURATION;
            menu->configuration_active = 1;
            menu->configuration_row = (Nexus_V1_RetailConfigurationRow)(configuration % 5U);
            if (configuration >= 5U) {
                menu->music_enabled = !saved.music_enabled;
                menu->stereo_enabled = !saved.stereo_enabled;
                menu->easy_level_enabled = !saved.easy_level_enabled;
                menu->monster_gauge_enabled = !saved.monster_gauge_enabled;
            }
        }
        nexus_fb_init(expected);
        if (!nexus_render_boot_title_frame(title, expected,
                                          state->nexusState.title_frame)) {
            ok = 0;
            break;
        }
        memset(actual, 0x5a, NEXUS_FB_W * NEXUS_FB_H);
        {
            int indexed = nexus_v1_retail_title_menu_render(title,
                &state->nexusState.retail_title_menu, expected,
                state->nexusState.title_frame - nexus_title_boot_warning_frames());
            ok = indexed || menu->configuration_active;
            if (ok) {
                int frame = state->nexusState.title_frame - nexus_title_boot_warning_frames();
                memset(native, 0x5a, NEXUS_FB_W * NEXUS_FB_H * 4U);
                ok = !nexus_v1_retail_title_menu_render_native_rgba(title, menu, frame,
                         native, NEXUS_FB_W * NEXUS_FB_H * 4U - 1U) && native[0] == 0x5a &&
                     nexus_v1_retail_title_menu_render_native_rgba(title, menu, frame,
                         native, NEXUS_FB_W * NEXUS_FB_H * 4U);
                ok = ok && reference_native_menu(title, menu, frame, reference) &&
                     memcmp(native, reference, NEXUS_FB_W * NEXUS_FB_H * 4U) == 0;
            }
            if (!indexed) continue;
        }
        if (ok) {
            M11_GameView_Draw(state, actual, NEXUS_FB_W, NEXUS_FB_H);
            uint8_t palette[256][3];
            unsigned color;
            ok = memcmp(actual, expected->color_buffer,
                        NEXUS_FB_W * NEXUS_FB_H) == 0 &&
                 M11_Render_CopyIndexedPaletteRgb8(palette) == 1;
            for (color = 0; ok && color < 256U; ++color) {
                uint32_t rgba = expected->palette[color];
                ok = palette[color][0] == (uint8_t)(rgba >> 16) &&
                     palette[color][1] == (uint8_t)(rgba >> 8) &&
                     palette[color][2] == (uint8_t)rgba;
            }
        }
    }
    state->nexusState.retail_title_menu = saved;
    free(native);
    free(reference);
    free(actual);
    free(expected);
    return ok;
}

/* The pinned Ymir gameplay capture is an explicit debug-only producer.
 * Exercise the same New Game handoff through both desktop input paths. */
static int check_debug_gameplay_handoff(const char *data_dir)
{
    const char *capture = getenv("FIRESTAFF_NEXUS_GAMEPLAY_CAPTURE_DIR");
    if (!capture || !*capture) return 1;
    if (!data_dir || !*data_dir) return 0;
    for (int mouse = 0; mouse < 2; ++mouse) {
        M11_GameViewState view;
        Nexus_TitleScreen *title = NULL;
        Nexus_V1_Engine *engine;
        M11_GameInputResult result;
        int ok = 0;
        if (nexus_v1_launcher_init_with_debug(data_dir, 1) != 0) return 0;
        engine = nexus_v1_launcher_get_engine();
        M11_GameView_Init(&view);
        view.active = 1;
        view.sourceKind = M11_GAME_SOURCE_NEXUS_DGN;
        view.nexusEngine = engine;
        view.nexusState.title_active = 1;
        view.nexusState.title_frame = nexus_title_boot_start_ready_frames();
        nexus_v1_retail_title_menu_init(&view.nexusState.retail_title_menu);
        view.nexusState.retail_title_menu.menu_active = 1;
        title = calloc(1, sizeof(*title));
        if (!engine || !title || nexus_title_load(title, engine) != 0) goto cleanup;
        view.nexusTitleScreen = title;
        title = NULL; /* The view owns the loaded title. */
        if (mouse) {
            result = M11_GameView_HandlePointerButton(&view, 150, 156,
                DM1_V1_MOUSE_MASK_LEFT_PC34);
        } else {
            result = M11_GameView_HandleInput(&view, M12_MENU_INPUT_ACCEPT);
        }
        if (result != M11_GAME_INPUT_REDRAW || view.nexusState.title_active ||
            !engine->gameplay_session || !nexus_viewport_source_scene_ready(engine->viewport))
            goto cleanup;
        {
            Nexus_V1_SceneCamera before = engine->viewport->source_scene->camera;
            view.nexusState.hand_pointer_active = 0;
            if (mouse) {
                const Nexus_HitRect *pad;
                if (engine->hud_hit_rect_count != NEXUS_HIT_RECT_COUNT) goto cleanup;
                pad = &engine->hud_hit_rects[NEXUS_HIT_MOVEMENT_PAD];
                result = M11_GameView_HandlePointerButton(&view,
                    pad->x1 + (pad->x2 - pad->x1) / 2,
                    pad->y1 + (pad->y2 - pad->y1) / 4,
                    DM1_V1_MOUSE_MASK_LEFT_PC34);
            } else {
                result = M11_GameView_HandleInput(&view, M12_MENU_INPUT_UP);
            }
            if (result != M11_GAME_INPUT_REDRAW ||
                !nexus_viewport_source_scene_ready(engine->viewport) ||
                !memcmp(&before, &engine->viewport->source_scene->camera, sizeof(before)))
                goto cleanup;
        }
        ok = 1;
cleanup:
        if (title) { nexus_title_free(title); free(title); }
        M11_GameView_Shutdown(&view);
        nexus_v1_launcher_shutdown();
        if (!ok) return 0;
    }
    return 1;
}

int main(void)
{
    M11_GameViewState state;
    Nexus_V1_Engine *test_engine = calloc(1U, sizeof(*test_engine));
    int failures = 0;

    if (!test_engine || nexus_sound_init(&test_engine->audio) != 0) {
        free(test_engine);
        return 1;
    }

    M11_GameView_Init(&state);
    state.active = 1;
    state.sourceKind = M11_GAME_SOURCE_NEXUS_DGN;
    state.nexusEngine = test_engine;
    state.nexusState.title_active = 1;
    state.nexusState.title_frame = 0;
    while (!nexus_title_full_boot_start_ready(state.nexusState.title_frame)) {
        ++state.nexusState.title_frame;
    }
    nexus_v1_retail_title_menu_init(&state.nexusState.retail_title_menu);

    if (M11_GameView_HandleInput(&state, M12_MENU_INPUT_ACTION) !=
            M11_GAME_INPUT_REDRAW ||
        !state.nexusState.retail_title_menu.menu_active ||
        state.nexusState.retail_title_menu.selection !=
            NEXUS_V1_RETAIL_TITLE_MENU_NEW_GAME) {
        fprintf(stderr, "FAIL: Start opens the retail menu\n");
        ++failures;
    }
    if (M11_GameView_HandleInput(&state, M12_MENU_INPUT_ACCEPT) !=
            M11_GAME_INPUT_REDRAW ||
        !state.nexusState.title_active ||
        !state.nexusState.retail_title_menu.menu_active ||
        state.nexusState.champion_select_active) {
        fprintf(stderr,
                "FAIL: retail New Game dispatch stays on the title when no authenticated launcher is initialized\n");
        ++failures;
    }
    if (M11_GameView_HandleInput(&state, M12_MENU_INPUT_DOWN) !=
            M11_GAME_INPUT_REDRAW ||
        state.nexusState.retail_title_menu.selection !=
            NEXUS_V1_RETAIL_TITLE_MENU_CONTINUE ||
        state.nexusState.startup_save_select_active ||
        state.nexusState.champion_select_active) {
        fprintf(stderr, "FAIL: Down selects retail Continue only\n");
        ++failures;
    }
    if (M11_GameView_HandleInput(&state, M12_MENU_INPUT_UP) !=
            M11_GAME_INPUT_REDRAW ||
        state.nexusState.retail_title_menu.selection !=
            NEXUS_V1_RETAIL_TITLE_MENU_NEW_GAME) {
        fprintf(stderr, "FAIL: Up returns Continue to New Game\n");
        ++failures;
    }
    if (M11_GameView_HandleInput(&state, M12_MENU_INPUT_DOWN) !=
            M11_GAME_INPUT_REDRAW ||
        state.nexusState.retail_title_menu.selection !=
            NEXUS_V1_RETAIL_TITLE_MENU_CONTINUE ||
        M11_GameView_HandleInput(&state, M12_MENU_INPUT_DOWN) !=
            M11_GAME_INPUT_REDRAW ||
        state.nexusState.retail_title_menu.selection !=
            NEXUS_V1_RETAIL_TITLE_MENU_CONFIGURATION) {
        fprintf(stderr, "FAIL: Down advances through Continue to Configuration\n");
        ++failures;
    }
    if (M11_GameView_HandleInput(&state, M12_MENU_INPUT_UP) !=
            M11_GAME_INPUT_REDRAW ||
        state.nexusState.retail_title_menu.selection !=
            NEXUS_V1_RETAIL_TITLE_MENU_CONTINUE) {
        fprintf(stderr, "FAIL: Up returns Configuration to Continue\n");
        ++failures;
    }
    if (M11_GameView_HandleInput(&state, M12_MENU_INPUT_DOWN) !=
            M11_GAME_INPUT_REDRAW ||
        state.nexusState.retail_title_menu.selection !=
            NEXUS_V1_RETAIL_TITLE_MENU_CONFIGURATION) {
        fprintf(stderr, "FAIL: Down returns Continue to Configuration\n");
        ++failures;
    }
    if (M11_GameView_HandleInput(&state, M12_MENU_INPUT_DOWN) !=
            M11_GAME_INPUT_REDRAW ||
        state.nexusState.retail_title_menu.selection !=
            NEXUS_V1_RETAIL_TITLE_MENU_CONFIGURATION) {
        fprintf(stderr, "FAIL: unsupported lower edge preserves selection\n");
        ++failures;
    }
    state.nexusState.startup_save_slot_mask = 1u;
    if (M11_GameView_HandleInput(&state, M12_MENU_INPUT_ACCEPT) !=
            M11_GAME_INPUT_REDRAW ||
        state.nexusState.title_active != 1 ||
        state.nexusState.startup_save_select_active ||
        state.nexusState.champion_select_active) {
        fprintf(stderr, "FAIL: Configuration does not enter generic menu routes\n");
        ++failures;
    }

    nexus_v1_retail_title_menu_init(&state.nexusState.retail_title_menu);
    state.nexusState.startup_save_select_active = 0;
    state.nexusState.champion_select_active = 0;
    if (M11_GameView_HandleInput(&state, M12_MENU_INPUT_ACTION) !=
            M11_GAME_INPUT_REDRAW ||
        M11_GameView_HandleInput(&state, M12_MENU_INPUT_DOWN) !=
            M11_GAME_INPUT_REDRAW) {
        fprintf(stderr, "FAIL: retail Continue route can be selected\n");
        ++failures;
    }
    state.nexusState.startup_save_slot_mask = 1u;
    if (M11_GameView_HandleInput(&state, M12_MENU_INPUT_ACCEPT) !=
            M11_GAME_INPUT_REDRAW ||
        !state.nexusState.retail_title_menu.menu_active ||
        state.nexusState.startup_save_select_active ||
        state.nexusState.champion_select_active) {
        fprintf(stderr,
                "FAIL: Firestaff save mask does not impersonate Saturn BKR\n");
        ++failures;
    }

    nexus_v1_retail_title_menu_init(&state.nexusState.retail_title_menu);
    state.nexusState.title_active = 1;
    state.nexusState.title_frame = 0;
    while (!nexus_title_full_boot_start_ready(state.nexusState.title_frame)) {
        ++state.nexusState.title_frame;
    }
    if (M11_GameView_HandlePointerButton(
            &state, 10, 10, DM1_V1_MOUSE_MASK_LEFT_PC34) !=
            M11_GAME_INPUT_REDRAW ||
        !state.nexusState.retail_title_menu.menu_active) {
        fprintf(stderr, "FAIL: title prompt mouse click opens retail menu\n");
        ++failures;
    }
    if (M11_GameView_HandlePointerButton(
            &state, 150, 156, DM1_V1_MOUSE_MASK_LEFT_PC34) !=
            M11_GAME_INPUT_REDRAW ||
        !state.nexusState.title_active ||
        !state.nexusState.retail_title_menu.menu_active ||
        state.nexusState.champion_select_active) {
        fprintf(stderr,
                "FAIL: retail New Game mouse click dispatch stays on title when launcher is unavailable\n");
        ++failures;
    }
    if (M11_GameView_HandlePointerButton(
            &state, 150, 168, DM1_V1_MOUSE_MASK_LEFT_PC34) !=
            M11_GAME_INPUT_REDRAW ||
        state.nexusState.retail_title_menu.selection !=
            NEXUS_V1_RETAIL_TITLE_MENU_CONTINUE) {
        fprintf(stderr, "FAIL: authentic Continue row responds to mouse\n");
        ++failures;
    }
    if (M11_GameView_HandleInput(&state, M12_MENU_INPUT_ACCEPT) !=
            M11_GAME_INPUT_REDRAW ||
        !state.nexusState.title_active ||
        !state.nexusState.retail_title_menu.menu_active ||
        state.nexusState.retail_title_menu.selection !=
            NEXUS_V1_RETAIL_TITLE_MENU_CONTINUE) {
        fprintf(stderr, "FAIL: missing quicksave leaves Continue on the title\n");
        ++failures;
    }
    /* Continue must activate on every click, including when already selected.
     * With no Saturn save admitted, keyboard Accept and pointer activation
     * both leave the retail menu open. */
    if (M11_GameView_HandlePointerButton(
            &state, 150, 168, DM1_V1_MOUSE_MASK_LEFT_PC34) !=
            M11_GAME_INPUT_REDRAW ||
        !state.nexusState.retail_title_menu.menu_active ||
        state.nexusState.startup_save_select_active ||
        state.nexusState.champion_select_active) {
        fprintf(stderr, "FAIL: Continue mouse activation follows keyboard Accept\n");
        ++failures;
    }
    {
        Nexus_TitleScreen *title_screen = calloc(1, sizeof(*title_screen));
        if (!title_screen) {
            fprintf(stderr, "FAIL: allocate regional title source receipt\n");
            ++failures;
        } else {
            title_screen->retail_menu_source_region =
                NEXUS_V1_TITLE_MENU_SOURCE_JAPANESE;
            state.nexusTitleScreen = title_screen;
            /* A regional tag alone cannot authorize Japanese row geometry. */
            if (M11_GameView_HandlePointerButton(
                    &state, 150, 181, DM1_V1_MOUSE_MASK_LEFT_PC34) !=
                    M11_GAME_INPUT_IGNORED ||
                state.nexusState.retail_title_menu.configuration_active) {
                fprintf(stderr, "FAIL: missing Japanese layout admitted a click\n");
                ++failures;
            }
            if (M11_GameView_HandleInput(&state, M12_MENU_INPUT_DOWN) !=
                    M11_GAME_INPUT_REDRAW ||
                M11_GameView_HandleInput(&state, M12_MENU_INPUT_ACCEPT) !=
                    M11_GAME_INPUT_REDRAW ||
                state.nexusState.retail_title_menu.selection !=
                    NEXUS_V1_RETAIL_TITLE_MENU_CONFIGURATION ||
                !state.nexusState.retail_title_menu.configuration_active) {
                fprintf(stderr,
                        "FAIL: Japanese Configuration row opens from a mouse click\n");
                ++failures;
            }
            state.nexusState.retail_title_menu.music_enabled = 0;
            state.nexusState.retail_title_menu.stereo_enabled = 1;
            if (M11_GameView_HandlePointerButton(
                    &state, 185, 83, DM1_V1_MOUSE_MASK_LEFT_PC34) !=
                    M11_GAME_INPUT_REDRAW ||
                state.nexusState.retail_title_menu.configuration_row !=
                    NEXUS_V1_RETAIL_CONFIGURATION_SOUND ||
                state.nexusState.retail_title_menu.music_enabled != 0 ||
                state.nexusState.retail_title_menu.stereo_enabled != 1) {
                fprintf(stderr,
                        "FAIL: y=83 selects Sound without changing its value\n");
                ++failures;
            }
            if (M11_GameView_HandlePointerButton(
                    &state, 185, 95, DM1_V1_MOUSE_MASK_LEFT_PC34) !=
                    M11_GAME_INPUT_REDRAW ||
                state.nexusState.retail_title_menu.stereo_enabled != 0) {
                fprintf(stderr, "FAIL: clicking the Mono sprite selects Mono\n");
                ++failures;
            }
            if (M11_GameView_HandlePointerButton(
                    &state, 250, 115, DM1_V1_MOUSE_MASK_LEFT_PC34) !=
                    M11_GAME_INPUT_REDRAW ||
                state.nexusState.retail_title_menu.configuration_row !=
                    NEXUS_V1_RETAIL_CONFIGURATION_LEVEL ||
                !state.nexusState.retail_title_menu.easy_level_enabled ||
                M11_GameView_HandlePointerButton(
                    &state, 40, 185, DM1_V1_MOUSE_MASK_LEFT_PC34) !=
                    M11_GAME_INPUT_REDRAW ||
                state.nexusState.retail_title_menu.configuration_active) {
                fprintf(stderr,
                        "FAIL: Japanese retail Configuration responds to mouse and Exit\n");
                ++failures;
            }
            state.nexusState.retail_title_menu.music_enabled = 1;
            state.nexusState.retail_title_menu.stereo_enabled = 1;
            state.nexusState.retail_title_menu.selection =
                NEXUS_V1_RETAIL_TITLE_MENU_CONTINUE;
            title_screen->retail_menu_source_region =
                NEXUS_V1_TITLE_MENU_SOURCE_ENGLISH;
            if (M11_GameView_HandlePointerButton(
                    &state, 150, 181, DM1_V1_MOUSE_MASK_LEFT_PC34) !=
                    M11_GAME_INPUT_REDRAW ||
                state.nexusState.retail_title_menu.selection !=
                    NEXUS_V1_RETAIL_TITLE_MENU_CONFIGURATION ||
                !state.nexusState.retail_title_menu.configuration_active) {
                fprintf(stderr,
                        "FAIL: English Configuration row opens from a mouse click\n");
                ++failures;
            }
            if (state.nexusState.retail_title_menu.music_enabled != 1) {
                fprintf(stderr, "FAIL: English Configuration opens with Music ON\n");
                ++failures;
            }
            if (M11_GameView_HandleInput(&state, M12_MENU_INPUT_ACCEPT) !=
                    M11_GAME_INPUT_REDRAW || test_engine->audio.music_enabled ||
                M11_GameView_HandlePointerButton(&state, 185, 70,
                    DM1_V1_MOUSE_MASK_LEFT_PC34) != M11_GAME_INPUT_REDRAW ||
                !test_engine->audio.music_enabled ||
                M11_GameView_HandlePointerButton(&state, 220, 70,
                    DM1_V1_MOUSE_MASK_LEFT_PC34) != M11_GAME_INPUT_REDRAW ||
                test_engine->audio.music_enabled ||
                M11_GameView_HandlePointerButton(&state, 185, 70,
                    DM1_V1_MOUSE_MASK_LEFT_PC34) != M11_GAME_INPUT_REDRAW ||
                !test_engine->audio.music_enabled) {
                fprintf(stderr, "FAIL: Configuration music reaches the sound engine\n");
                ++failures;
            }
            if (M11_GameView_HandleInput(&state, M12_MENU_INPUT_DOWN) !=
                    M11_GAME_INPUT_REDRAW ||
                state.nexusState.retail_title_menu.configuration_row !=
                    NEXUS_V1_RETAIL_CONFIGURATION_SOUND ||
                M11_GameView_HandleInput(&state, M12_MENU_INPUT_ACCEPT) !=
                    M11_GAME_INPUT_REDRAW ||
                state.nexusState.retail_title_menu.stereo_enabled) {
                fprintf(stderr,
                        "FAIL: Configuration keyboard navigation changes Stereo to Mono\n");
                ++failures;
            }
            if (M11_GameView_HandlePointerButton(
                    &state, 250, 115, DM1_V1_MOUSE_MASK_LEFT_PC34) !=
                    M11_GAME_INPUT_REDRAW ||
                state.nexusState.retail_title_menu.configuration_row !=
                    NEXUS_V1_RETAIL_CONFIGURATION_LEVEL ||
                !state.nexusState.retail_title_menu.easy_level_enabled) {
                fprintf(stderr,
                        "FAIL: Configuration mouse selects the authentic Easy option\n");
                ++failures;
            }
            if (M11_GameView_HandlePointerButton(
                    &state, 40, 185, DM1_V1_MOUSE_MASK_LEFT_PC34) !=
                    M11_GAME_INPUT_REDRAW ||
                state.nexusState.retail_title_menu.configuration_active) {
                fprintf(stderr,
                        "FAIL: Configuration mouse activates the Exit row\n");
                ++failures;
            }
            if (M11_GameView_HandleInput(&state, M12_MENU_INPUT_ACCEPT) !=
                    M11_GAME_INPUT_REDRAW ||
                !state.nexusState.retail_title_menu.configuration_active ||
                M11_GameView_HandleInput(&state, M12_MENU_INPUT_BACK) !=
                    M11_GAME_INPUT_REDRAW ||
                state.nexusState.retail_title_menu.configuration_active ||
                state.nexusState.retail_title_menu.selection !=
                    NEXUS_V1_RETAIL_TITLE_MENU_CONFIGURATION) {
                fprintf(stderr,
                        "FAIL: B returns Configuration to the retail title menu\n");
                ++failures;
            }
        }
    }
    if (M11_GameView_HandlePointerButton(
            &state, 150, 195, DM1_V1_MOUSE_MASK_LEFT_PC34) !=
            M11_GAME_INPUT_IGNORED ||
        state.nexusState.retail_title_menu.selection !=
            NEXUS_V1_RETAIL_TITLE_MENU_CONFIGURATION) {
        fprintf(stderr, "FAIL: clicks outside title rows do not change selection\n");
        ++failures;
    }
    M11_GameView_Shutdown(&state);
    nexus_sound_shutdown(&test_engine->audio);
    free(test_engine);
    {
        const char *data_dir = getenv("FIRESTAFF_NEXUS_DATA_DIR");
        int launcher_ready = data_dir && data_dir[0]
            ? nexus_v1_launcher_init(data_dir) == 0 : 0;
        if (data_dir && data_dir[0] && !launcher_ready) {
            fprintf(stderr, "FAIL: initialize authentic Nexus launcher\n");
            ++failures;
        }
        if (launcher_ready) {
            int input_kind;
            for (input_kind = 0; input_kind < 2; ++input_kind) {
                M11_GameViewState live_state;
                Nexus_V1_Engine *engine = nexus_v1_launcher_get_engine();
                Nexus_TitleScreen *live_title = calloc(1U, sizeof(*live_title));
                M11_GameInputResult input_result;
                int title_load_result = live_title ? nexus_title_load(live_title, engine) : -1;
                M11_GameView_Init(&live_state);
                live_state.active = 1;
                live_state.sourceKind = M11_GAME_SOURCE_NEXUS_DGN;
                live_state.nexusEngine = engine;
                live_state.nexusState.title_active = 1;
                live_state.nexusState.title_frame = 0;
                while (!nexus_title_full_boot_start_ready(
                           live_state.nexusState.title_frame)) {
                    ++live_state.nexusState.title_frame;
                }
                nexus_v1_retail_title_menu_init(
                    &live_state.nexusState.retail_title_menu);
                if (!live_title || title_load_result != 0 ||
                    live_title->retail_menu_source_region ==
                        NEXUS_V1_TITLE_MENU_SOURCE_NONE ||
                    (live_title->retail_menu_source_region ==
                         NEXUS_V1_TITLE_MENU_SOURCE_JAPANESE &&
                     (!live_title->retail_menu_layout_valid ||
                      !live_title->retail_menu_nbg0_bitmap ||
                      !nexus_v1_title_cg_is_retail(live_title->retail_title_cg,
                          live_title->retail_title_cg_size)))) {
                    fprintf(stderr, "Title load result=%d region=%d\n", title_load_result,
                            live_title ? live_title->retail_menu_source_region : -1);
                    if (live_title) nexus_title_free(live_title);
                    free(live_title);
                    fprintf(stderr, "FAIL: load authentic Nexus title for Configuration\n");
                    ++failures;
                    M11_GameView_Shutdown(&live_state);
                    nexus_v1_launcher_shutdown();
                    break;
                }
                if (!check_live_native_boot(live_title)) {
                    fprintf(stderr, "FAIL: native retail boot composition\n");
                    ++failures;
                }
                live_state.nexusTitleScreen = live_title;
                (void)M11_GameView_HandleInput(
                    &live_state, M12_MENU_INPUT_ACTION);
                if (!check_live_layout_pointer(&live_state, live_title)) {
                    fprintf(stderr, "FAIL: host retail pointer uses decoded menu geometry\n");
                    ++failures;
                }
                if (!check_live_retail_menu_draw(&live_state, live_title)) {
                    fprintf(stderr, "FAIL: host retail title menu composition\n");
                    ++failures;
                }
                if (input_kind == 0) {
                    (void)M11_GameView_HandleInput(&live_state, M12_MENU_INPUT_DOWN);
                    (void)M11_GameView_HandleInput(&live_state, M12_MENU_INPUT_DOWN);
                    (void)M11_GameView_HandleInput(&live_state, M12_MENU_INPUT_ACCEPT);
                } else {
                    if (M11_GameView_HandlePointerButton(&live_state, 150, 181,
                            DM1_V1_MOUSE_MASK_LEFT_PC34) != M11_GAME_INPUT_REDRAW) {
                        fprintf(stderr, "FAIL: authentic Configuration row click\n");
                        ++failures;
                    }
                }
                if (!live_state.nexusState.retail_title_menu.configuration_active ||
                    (input_kind == 0
                        ? M11_GameView_HandleInput(&live_state, M12_MENU_INPUT_ACCEPT)
                        : M11_GameView_HandlePointerButton(&live_state, 220, 70,
                            DM1_V1_MOUSE_MASK_LEFT_PC34)) != M11_GAME_INPUT_REDRAW ||
                    engine->audio.music_enabled) {
                    fprintf(stderr, "FAIL: authentic Configuration music selection\n");
                    ++failures;
                }
                if (input_kind == 0) {
                    for (int row = 0; row < 3; ++row) {
                        (void)M11_GameView_HandleInput(&live_state, M12_MENU_INPUT_DOWN);
                        (void)M11_GameView_HandleInput(&live_state, M12_MENU_INPUT_ACCEPT);
                    }
                } else {
                    (void)M11_GameView_HandlePointerButton(&live_state, 190, 94,
                        DM1_V1_MOUSE_MASK_LEFT_PC34);
                    (void)M11_GameView_HandlePointerButton(&live_state, 250, 116,
                        DM1_V1_MOUSE_MASK_LEFT_PC34);
                    (void)M11_GameView_HandlePointerButton(&live_state, 220, 140,
                        DM1_V1_MOUSE_MASK_LEFT_PC34);
                }
                (void)M11_GameView_HandleInput(&live_state, M12_MENU_INPUT_BACK);
                (void)M11_GameView_HandleInput(&live_state, M12_MENU_INPUT_ACCEPT);
                if (!live_state.nexusState.retail_title_menu.configuration_active ||
                    live_state.nexusState.retail_title_menu.music_enabled ||
                    live_state.nexusState.retail_title_menu.stereo_enabled ||
                    !live_state.nexusState.retail_title_menu.easy_level_enabled ||
                    live_state.nexusState.retail_title_menu.monster_gauge_enabled) {
                    fprintf(stderr, "FAIL: retain authentic Configuration selections\n");
                    ++failures;
                }
                if (input_kind == 0) {
                    (void)M11_GameView_HandleInput(&live_state, M12_MENU_INPUT_UP);
                    (void)M11_GameView_HandleInput(&live_state, M12_MENU_INPUT_UP);
                    (void)M11_GameView_HandleInput(&live_state, M12_MENU_INPUT_UP);
                    (void)M11_GameView_HandleInput(&live_state, M12_MENU_INPUT_LEFT);
                    if (!live_state.nexusState.retail_title_menu.music_enabled || !engine->audio.music_enabled) {
                        fprintf(stderr, "FAIL: keyboard selects Music On\n");
                        ++failures;
                    }
                    (void)M11_GameView_HandleInput(&live_state, M12_MENU_INPUT_RIGHT);
                }
                (void)M11_GameView_HandleInput(&live_state, M12_MENU_INPUT_BACK);
                (void)M11_GameView_HandleInput(&live_state, M12_MENU_INPUT_UP);
                (void)M11_GameView_HandleInput(&live_state, M12_MENU_INPUT_UP);
                if (input_kind == 0) {
                    input_result = M11_GameView_HandleInput(
                        &live_state, M12_MENU_INPUT_ACCEPT);
                } else {
                    input_result = M11_GameView_HandlePointerButton(
                        &live_state, 150, 156,
                        DM1_V1_MOUSE_MASK_LEFT_PC34);
                }
                if (!engine || input_result != M11_GAME_INPUT_REDRAW ||
                    !engine->level_loaded || !engine->game.game_started ||
                    engine->game.current_level !=
                        NEXUS_V1_FIRST_PLAYABLE_LEVEL ||
                    engine->game.dungeon_start.status !=
                        NEXUS_V1_DUNGEON_START_READY ||
                    engine->game.party_x != 29 ||
                    engine->game.party_y != 47 ||
                    engine->game.party_dir != NEXUS_DIR_NORTH ||
                    engine->audio.music_enabled ||
                    (live_state.nexusState.title_active &&
                     !live_state.nexusState.startup_dgn_render_blocked &&
                     !live_state.nexusState.startup_dgn_viewport_host_blocks_runtime &&
                     live_state.nexusState.startup_dgn_render_ready) ||
                    (!live_state.nexusState.title_active &&
                     (live_state.nexusState.startup_dgn_render_blocked ||
                      live_state.nexusState.startup_dgn_viewport_host_blocks_runtime ||
                      !live_state.nexusState.startup_dgn_render_ready)) ||
                    live_state.nexusState.champion_select_active) {
                    fprintf(stderr,
                            "FAIL: authentic retail New Game %s handoff\n",
                            input_kind == 0 ? "keyboard" : "mouse");
                    ++failures;
                } else {
                    printf("PASS: authentic retail New Game %s level load (level %d, %d,%d,N)\n",
                           input_kind == 0 ? "keyboard" : "mouse",
                           engine->game.current_level,
                           engine->game.party_x,
                           engine->game.party_y);
                    {
                        Nexus_V1_StartupRuntimeState runtime = {0};
                        Nexus_V1_StartupChampionExecution execution = {0};
                        Nexus_V1_StartupRuntimeRouteReceipt route;
                        runtime.engine = engine;
                        execution.kind = NEXUS_V1_STARTUP_CHAMPION_EXEC_START_DUNGEON;
                        if (!nexus_v1_launcher_startup_runtime_route_from_champion_execution(
                                &runtime, &execution, NULL, NULL, 0, &route) ||
                            route.route == NEXUS_V1_STARTUP_RUNTIME_HANDOFF_ASSET_BLOCKED ||
                            route.route == NEXUS_V1_STARTUP_RUNTIME_HANDOFF_INVALID) {
                            fprintf(stderr, "FAIL: committed retail start did not reach DGN evaluation\n");
                            ++failures;
                        } else {
                            printf("Retail runtime route: %s; handoff=%s; DGN=%s; plan=%s\n",
                                   route.status ? route.status : "unknown",
                                   route.runtime_handoff.status ? route.runtime_handoff.status : "unknown",
                                   nexus_v1_dgn_renderer_handoff_status_name(
                                       route.runtime_handoff.dgn_handoff.status),
                                   nexus_v1_dgn_renderer_handoff_status_name(
                                       route.runtime_handoff.render_plan.status));
                        }
                    }
                    if (live_state.nexusState.title_active)
                        printf("Nexus presentation blocked: render_ready=%d render_blocked=%d "
                               "viewport_blocked=%d viewport_status=%d "
                               "commands=%d pixels=%d\n",
                               live_state.nexusState.startup_dgn_render_ready,
                               live_state.nexusState.startup_dgn_render_blocked,
                               live_state.nexusState.startup_dgn_viewport_host_blocks_runtime,
                               live_state.nexusState.startup_dgn_viewport_host_route_status,
                               live_state.nexusState.startup_dgn_viewport_host_rasterized_commands,
                               live_state.nexusState.startup_dgn_viewport_host_written_pixels);
                }
                /* Use the loaded retail IBS and HUD to check when the host
                 * cursor can safely be replaced by the native overlay. */
                if (engine) {
                    int title_active = live_state.nexusState.title_active;
                    int save_active = live_state.nexusState.startup_save_select_active;
                    int champion_active = live_state.nexusState.champion_select_active;
                    int source_bound = engine->item_ibs_runtime_source.source_bound;
                    int pointer_active = live_state.nexusState.hand_pointer_active;
                    if (engine->level_loaded && engine->game.game_started &&
                        engine->hud_hit_rect_count == NEXUS_HIT_RECT_COUNT) {
                        const Nexus_HitRect *pad = &engine->hud_hit_rects[NEXUS_HIT_MOVEMENT_PAD];
                        int x0 = pad->x1, y0 = pad->y1;
                        int width = pad->x2 - pad->x1, height = pad->y2 - pad->y1;
                        /* Saturn turns and travel advance a continuous pose per tick.
                         * The cardinal cell need not change on the first input. */
                        uint16_t heading = engine->game.saturn_live_heading;
                        uint8_t placement[16];
                        int tick;
                        memcpy(placement, engine->game.saturn_live_placement, sizeof(placement));
                        live_state.nexusState.title_active = 0;
                        live_state.nexusState.startup_save_select_active = 0;
                        live_state.nexusState.champion_select_active = 0;
                        live_state.nexusState.hand_pointer_active = 1;
                        if (M11_GameView_HandlePointerButton(&live_state, x0 + width / 8,
                                y0 + height / 4, DM1_V1_MOUSE_MASK_LEFT_PC34) != M11_GAME_INPUT_REDRAW ||
                            !engine->game.saturn_live_pose_bound ||
                            (uint16_t)(engine->game.saturn_live_heading - heading) == 0 ||
                            (uint16_t)(engine->game.saturn_live_heading - heading) >= 0x8000U) {
                            fprintf(stderr, "FAIL: active hand pointer movement pad turn\n");
                            ++failures;
                        }
                        heading = engine->game.saturn_live_heading;
                        live_state.nexusState.hand_pointer_x = x0 + width * 7 / 8;
                        live_state.nexusState.hand_pointer_y = y0 + height / 4;
                        live_state.nexusState.hand_pointer_position_known = 1;
                        if (M11_GameView_HandleInput(&live_state, M12_MENU_INPUT_ACTION) != M11_GAME_INPUT_REDRAW ||
                            !engine->game.saturn_live_pose_bound ||
                            (uint16_t)(engine->game.saturn_live_heading - heading) <= 0x8000U) {
                            fprintf(stderr, "FAIL: keyboard action on active movement pad\n");
                            ++failures;
                        }
                        tick = engine->game.tick_count;
                        (void)M11_GameView_HandlePointerButton(&live_state, 200, 100,
                            DM1_V1_MOUSE_MASK_LEFT_PC34);
                        if (engine->game.tick_count != tick ||
                            M11_GameView_HandleInput(&live_state, M12_MENU_INPUT_ACTION) != M11_GAME_INPUT_IGNORED) {
                            fprintf(stderr, "FAIL: unrelated hand pointer region dispatched movement\n");
                            ++failures;
                        }
                        {
                            int dir, turns, tx = 0, ty = 0, found = 0;
                            int px = engine->game.party_x, py = engine->game.party_y;
                            for (dir = 0; dir < 4; ++dir) {
                                nexus_target_square(px, py, dir, 1, 0, 0, &tx, &ty);
                                if (nexus_v1_level_get_square(&engine->current_level, tx, ty) == NEXUS_SQUARE_FLOOR &&
                                    nexus_v1_level_move_allowed(&engine->current_level, px, py, tx, ty)) {
                                    found = 1;
                                    break;
                                }
                            }
                            if (found) {
                                uint16_t target = (uint16_t)(0x8000U - (unsigned)dir * 0x4000U);
                                for (turns = 0; turns < 512; ++turns) {
                                    uint16_t delta = (uint16_t)(engine->game.saturn_live_heading - target);
                                    if (delta <= 512U || delta >= 65536U - 512U) break;
                                    if (M11_GameView_HandleInput(&live_state, M12_MENU_INPUT_TURN_RIGHT) != M11_GAME_INPUT_REDRAW)
                                        break;
                                }
                                memcpy(placement, engine->game.saturn_live_placement, sizeof(placement));
                                if (turns == 512 ||
                                    M11_GameView_HandlePointerButton(&live_state, x0 + width / 2,
                                        y0 + height / 4, DM1_V1_MOUSE_MASK_LEFT_PC34) != M11_GAME_INPUT_REDRAW ||
                                    !engine->game.saturn_live_pose_bound ||
                                    !memcmp(placement, engine->game.saturn_live_placement, sizeof(placement))) {
                                    fprintf(stderr, "FAIL: authentic retail continuous movement\n");
                                    ++failures;
                                }
                            } else {
                                fprintf(stderr, "FAIL: no adjacent authentic retail floor\n");
                                ++failures;
                            }
                        }
                        tick = engine->game.tick_count;
                        M11_GameView_SetPauseReason(&live_state, M11_GAME_PAUSE_REASON_INPUT, 1);
                        (void)M11_GameView_HandlePointerButton(&live_state, x0 + width / 8,
                            y0 + height / 4, DM1_V1_MOUSE_MASK_LEFT_PC34);
                        if (engine->game.tick_count != tick ||
                            M11_GameView_HandleInput(&live_state, M12_MENU_INPUT_ACTION) != M11_GAME_INPUT_REDRAW ||
                            M11_GameView_IsPaused(&live_state)) {
                            fprintf(stderr, "FAIL: paused movement pad or resume\n");
                            ++failures;
                        }
                        live_state.nexusState.title_active = title_active;
                        live_state.nexusState.startup_save_select_active = save_active;
                        live_state.nexusState.champion_select_active = champion_active;
                        live_state.nexusState.hand_pointer_active = pointer_active;
                    }
                    live_state.nexusState.title_active = 0;
                    live_state.nexusState.startup_save_select_active = 0;
                    live_state.nexusState.champion_select_active = 0;
                    {
                        int level_loaded = live_state.nexusState.level_loaded;
                        live_state.nexusState.level_loaded = 1;
                        live_state.nexusState.hand_pointer_active = 0;
                        live_state.nexusState.desktop_pointer_active = 0;
                        if (M11_GameView_HandlePointerMove(&live_state, 120, 80) != M11_GAME_INPUT_REDRAW ||
                            live_state.nexusState.hand_pointer_active ||
                            !live_state.nexusState.desktop_pointer_active ||
                            live_state.nexusState.hand_pointer_x != 120 ||
                            live_state.nexusState.hand_pointer_y != 80 ||
                            !M11_GameView_NexusPointerOverlayReady(&live_state, 320, 224)) {
                            fprintf(stderr, "FAIL: desktop mouse cursor requires keyboard pointer mode\n");
                            ++failures;
                        }
                        if (M11_GameView_NexusPointerOverlayReady(&live_state, 320, 224)) {
                            unsigned char frame[320 * 224 * 4];
                            memset(frame, 0x5a, sizeof(frame));
                            M11_GameView_DrawNexusPointerOverlay(&live_state, frame, 320, 224);
                            M11_Render_ApplyPendingRgbaOverlay(frame, 320, 224);
                            for (int y = 0; y < 16; ++y) {
                                for (int x = 0; x < 16; ++x) {
                                    uint8_t packed = engine->item_ibs_bank.regular_image_texels[65][y * 8 + x / 2];
                                    unsigned index = (x & 1) ? packed & 15U : packed >> 4;
                                    uint16_t color = engine->item_ibs_bank.palette_bgr555[6][index];
                                    const unsigned char *pixel = frame + ((72 + y) * 320 + 112 + x) * 4;
                                    int correct = index ? pixel[0] == ((color & 31U) << 3U) &&
                                        pixel[1] == (((color >> 5U) & 31U) << 3U) &&
                                        pixel[2] == (((color >> 10U) & 31U) << 3U) && pixel[3] == 255U :
                                        pixel[0] == 0x5a && pixel[1] == 0x5a &&
                                        pixel[2] == 0x5a && pixel[3] == 0x5a;
                                    if (!correct) {
                                        fprintf(stderr, "FAIL: Nexus cursor Saturn color at %d,%d\n", x, y);
                                        ++failures;
                                        y = 16;
                                        break;
                                    }
                                }
                            }
                        }
                        live_state.nexusState.level_loaded = level_loaded;
                        live_state.nexusState.desktop_pointer_active = 0;
                    }
                    live_state.nexusState.hand_pointer_active = 1;
                    live_state.nexusState.hand_pointer_position_known = 1;
                    live_state.nexusState.hand_pointer_x = 313;
                    live_state.nexusState.hand_pointer_y = 219;
                    if (!M11_GameView_NexusPointerOverlayReady(&live_state, 320, 224)) {
                        fprintf(stderr, "FAIL: retail Nexus pointer overlay unavailable\n");
                        ++failures;
                    }
                    engine->item_ibs_runtime_source.source_bound = 0;
                    if (M11_GameView_NexusPointerOverlayReady(&live_state, 320, 224)) {
                        fprintf(stderr, "FAIL: missing IBS may hide the host cursor\n");
                        ++failures;
                    }
                    engine->item_ibs_runtime_source.source_bound = source_bound;
                    live_state.nexusState.hand_pointer_x = 314;
                    if (M11_GameView_NexusPointerOverlayReady(&live_state, 320, 224)) {
                        fprintf(stderr, "FAIL: clipped Nexus pointer accepted\n");
                        ++failures;
                    }
                    live_state.nexusState.hand_pointer_x = 313;
                    live_state.nexusState.title_active = 1;
                    if (M11_GameView_NexusPointerOverlayReady(&live_state, 320, 224)) {
                        fprintf(stderr, "FAIL: title may hide the host cursor\n");
                        ++failures;
                    }
                    live_state.nexusState.title_active = title_active;
                    live_state.nexusState.startup_save_select_active = save_active;
                    live_state.nexusState.champion_select_active = champion_active;
                }
                M11_GameView_Shutdown(&live_state);
                nexus_v1_launcher_shutdown();
                if (input_kind == 0 &&
                    nexus_v1_launcher_init(data_dir) != 0) {
                    fprintf(stderr,
                            "FAIL: reinitialize authentic Nexus launcher for mouse route\n");
                    ++failures;
                    break;
                }
            }
        } else {
            puts("SKIP: authentic Nexus media unavailable for M11 New Game handoff");
        }
    }
    {
        const char *data_dir = getenv("FIRESTAFF_NEXUS_DATA_DIR");
        const char *save_dir = getenv("FIRESTAFF_NEXUS_CONTINUE_SAVE_DIR");
        if (data_dir && save_dir && *save_dir) {
            for (int mouse = 0; mouse < 2; ++mouse) {
                M11_GameViewState live;
                Nexus_V1_Engine *engine;
                M11_GameInputResult result;
                if (nexus_v1_launcher_init(data_dir) != 0) {
                    ++failures;
                    break;
                }
                engine = nexus_v1_launcher_get_engine();
                if (snprintf(engine->save_manager.save_dir,
                        sizeof(engine->save_manager.save_dir), "%s", save_dir) >=
                        (int)sizeof(engine->save_manager.save_dir)) {
                    ++failures;
                    nexus_v1_launcher_shutdown();
                    break;
                }
                engine->save_manager.initialized = 1;
                M11_GameView_Init(&live);
                live.active = 1;
                live.sourceKind = M11_GAME_SOURCE_NEXUS_DGN;
                live.nexusEngine = engine;
                live.nexusState.title_active = 1;
                live.nexusState.title_frame = nexus_title_boot_start_ready_frames();
                nexus_v1_retail_title_menu_init(&live.nexusState.retail_title_menu);
                live.nexusState.retail_title_menu.menu_active = 1;
                live.nexusState.retail_title_menu.selection =
                    NEXUS_V1_RETAIL_TITLE_MENU_CONTINUE;
                result = mouse ? M11_GameView_HandlePointerButton(&live, 150, 168,
                    DM1_V1_MOUSE_MASK_LEFT_PC34) :
                    M11_GameView_HandleInput(&live, M12_MENU_INPUT_ACCEPT);
                if (result != M11_GAME_INPUT_REDRAW || live.nexusState.title_active ||
                    !live.nexusState.level_loaded || !engine->game.saturn_live_pose_bound) {
                    fprintf(stderr, "FAIL: %s Continue did not resume the native quicksave\n",
                        mouse ? "mouse" : "keyboard");
                    ++failures;
                }
                M11_GameView_Shutdown(&live);
                nexus_v1_launcher_shutdown();
            }
        }
    }
    if (!check_debug_gameplay_handoff(getenv("FIRESTAFF_NEXUS_DATA_DIR"))) {
        fprintf(stderr, "FAIL: debug capture New Game handoff or movement\n");
        ++failures;
    }
    if (!check_western_native_menu("FIRESTAFF_NEXUS_ENGLISH_TITLE_DIR",
                                   NEXUS_V1_TITLE_MENU_SOURCE_ENGLISH) ||
        !check_western_native_menu("FIRESTAFF_NEXUS_FRENCH_TITLE_DIR",
                                   NEXUS_V1_TITLE_MENU_SOURCE_FRENCH)) {
        fprintf(stderr, "FAIL: native Western retail menu composition\n");
        ++failures;
    }
    if (failures == 0) {
        puts("PASS: Nexus retail title input stays within its evidence-bounded state");
    }
    return failures ? 1 : 0;
}
