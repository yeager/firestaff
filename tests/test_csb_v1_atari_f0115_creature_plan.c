#include "csb_v1_atari_f0115_creature_plan.h"
#include "csb_v1_graphics_atari_st_loader_pc34_compat.h"
#include "csb_v1_boot.h"
#include "m11_game_view.h"
#include "dm1_v1_creature_render_pc34_compat.h"
#include "asset_loader_m11.h"
#include "memory_creature_ai_pc34_compat.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Test-only entry point: exercise the production native F0115 object blitter
 * with the original Atari G0209 aspect selected explicitly. */
extern int M11_GameView_TestProbeCsbAtariF0115ObjectAspect(
    M11_GameViewState *state, unsigned char *framebuffer, int width, int height,
    int objectAspectIndex, int relativeCell, int pileIndex,
    int forward, int side);

static int render_expected_d3c_object(
    unsigned char *framebuffer, const M11_AssetSlot *asset,
    const unsigned char *aspect, const unsigned char *coordinate,
    unsigned int shift_index)
{
    static const unsigned char g0217[16][2] = {
        {2,5},{0,6},{5,7},{3,0},{7,1},{1,2},{6,3},{3,3},
        {5,5},{2,6},{7,7},{1,0},{3,1},{6,2},{1,3},{5,3}
    };
    static const signed char g0223_d3[8] = {0,1,1,1,0,-1,-1,-1};
    static const unsigned char d3_palette[16] = {
        0,12,1,3,4,3,0,6,3,9,10,11,0,2,14,13
    };
    const unsigned int shift_x = g0217[shift_index][0];
    const unsigned int shift_y = g0217[shift_index][1];
    const int byte_width = ((int)aspect[2] * 16 + 8) >> 5;
    const int height = ((int)aspect[3] * 16 + 8) >> 5;
    const int flip = (aspect[4] & 1u) != 0u;
    const int padding = flip ? (7 - ((byte_width - 1) & 7)) * 2 : 0;
    int center = (int)coordinate[0] + g0223_d3[shift_x];
    int bottom = (int)coordinate[1] + g0223_d3[shift_y];
    int top = bottom - height + 1;
    int left = center - byte_width + 1;
    int right = center + byte_width;
    int source_x;
    unsigned int xstep, ystep;
    int drew = 0;

    if (!asset || !asset->pixels || asset->width != (unsigned short)(aspect[2] * 2u) ||
        asset->height != aspect[3] || byte_width <= 0 || height <= 0) return 0;
    if (bottom > 135) bottom = 135;
    if (left < 0) left = 0;
    if (right > 223) right = 223;
    if (left > right || top > bottom) return 0;
    source_x = left ? padding : byte_width - center - 1;
    xstep = ((unsigned)asset->width * 1024u / (unsigned)(byte_width * 2)) * 64u;
    ystep = ((unsigned)asset->height * 1024u / (unsigned)height) * 64u;
    for (int y = top; y <= bottom; ++y) {
        const int screen_y = 33 + y;
        const unsigned int sy = (ystep / 2u + 32767u +
            (unsigned)(y - top) * ystep) >> 16;
        if (screen_y < 0 || screen_y >= 200 || sy >= asset->height) continue;
        for (int x = left; x <= right; ++x) {
            int native_x = source_x + x - left;
            const int screen_x = 48 + x;
            unsigned int sx;
            unsigned char color;
            if (flip) native_x = ((byte_width + 7) & ~7) * 2 - 1 - native_x;
            if (native_x < 0 || native_x >= byte_width * 2 ||
                screen_x < 0 || screen_x >= 320) continue;
            sx = (xstep / 2u + 32767u + (unsigned)native_x * xstep) >> 16;
            if (sx >= asset->width) continue;
            color = d3_palette[asset->pixels[sy * asset->width + sx] & 15u];
            if (color != 10u) {
                framebuffer[screen_y * 320 + screen_x] = color;
                drew = 1;
            }
        }
    }
    return drew;
}

static int check_cell_order(uint16_t word, int expected_count,
                            int expected_door_pass,
                            const uint8_t *expected_cells,
                            const uint8_t *expected_last_back)
{
    CSB_V1_AtariF0115CellOrder order;
    int result = csb_v1_atari_f0115_decode_cell_order(word, &order);
    int i;
    if (result != expected_count || order.door_front_pass != expected_door_pass)
        return 0;
    for (i = 0; i < expected_count; ++i) {
        if (order.view_cell[i] != expected_cells[i] ||
            order.drawing_last_back_row_cell[i] != expected_last_back[i])
            return 0;
        if (i + 1 < expected_count && order.remaining_after[i] == 0u)
            return 0;
        if (i + 1 == expected_count && order.remaining_after[i] != 0u)
            return 0;
    }
    return 1;
}

static int check_cell_order_unit(void)
{
    static const uint8_t c01[] = { 0u, 1u };
    static const uint8_t c01_last[] = { 0u, 1u };
    static const uint8_t c32[] = { 3u, 2u };
    /* F0115 has counted the cell when it compares CellCounter with 1, so
     * the exception holds for the first cell, not for the second. */
    static const uint8_t c32_last[] = { 1u, 0u };
    /* The squares beside the party have one cell in each row. A pair of
     * half-square creatures that faces the party belongs to the front row. */
    static const uint8_t left[] = { 1u, 2u }, right[] = { 0u, 3u };
    static const uint8_t side_last[] = { 1u, 0u };
    static const uint8_t all_cells[] = { 0u, 1u, 3u, 2u };
    static const uint8_t all_cells_last[] = { 0u, 1u, 0u, 0u };
    CSB_V1_AtariF0115CellOrder order;
    CSB_V1_AtariF0115PassEvent events[16];

    if (!check_cell_order(0x0218u, 2, 1, c01, c01_last) ||
        !check_cell_order(0x0349u, 2, 2, c32, c32_last) ||
        !check_cell_order(0x0032u, 2, 0, left, side_last) ||
        !check_cell_order(0x0041u, 2, 0, right, side_last) ||
        !check_cell_order(0x3421u, 4, 0, all_cells, all_cells_last)) {
        fprintf(stderr, "ReDMCSB MEDIA020 F0115 cell order mismatch\n");
        return 1;
    }
    if (csb_v1_atari_f0115_decode_cell_order(0u, &order) != 0 ||
        !order.alcove_only || order.count != 0u ||
        csb_v1_atari_f0115_decode_cell_order(0x0005u, &order) != -1 ||
        csb_v1_atari_f0115_decode_cell_order(0x00a8u, &order) != -1) {
        fprintf(stderr, "invalid/alcove ReDMCSB F0115 order handling mismatch\n");
        return 2;
    }
    if (csb_v1_atari_f0115_scaled_dimension(56u, 16u) != 28u ||
        csb_v1_atari_f0115_scaled_dimension(84u, 16u) != 42u ||
        csb_v1_atari_f0115_scaled_dimension(56u, 20u) != 35u ||
        csb_v1_atari_f0115_scaled_dimension(84u, 20u) != 52u ||
        csb_v1_atari_f0115_scaled_dimension(56u, 32u) != 56u ||
        csb_v1_atari_f0115_scale_for_depth(2) != 16u ||
        csb_v1_atari_f0115_scale_for_depth(1) != 20u ||
        csb_v1_atari_f0115_scale_for_depth(0) != 32u ||
        csb_v1_atari_f0115_scale_for_depth(-1) != 0u ||
        csb_v1_atari_f0115_scale_for_depth(3) != 0u) {
        fprintf(stderr, "ReDMCSB M078 scaled-dimension rounding mismatch\n");
        return 3;
    }
    {
        static const uint8_t normal_cells[] = {0u, 1u, 3u, 2u};
        static const uint8_t door1_cells[] = {0u, 1u};
        static const uint8_t door2_cells[] = {3u, 2u};
        const uint16_t orders[] = {0x3421u, 0x0218u, 0x0349u};
        const uint8_t *expected_cells[] = {
            normal_cells, door1_cells, door2_cells
        };
        const unsigned int expected_cells_count[] = {4u, 2u, 2u};
        const uint8_t expected_pass[] = {0u, 1u, 2u};
        unsigned int sample;

        for (sample = 0u; sample < 3u; ++sample) {
            const unsigned int cell_count = expected_cells_count[sample];
            const int count = csb_v1_atari_f0115_plan_pass_events(
                orders[sample], events,
                sizeof(events) / sizeof(events[0]));
            unsigned int cell;
            const unsigned int expected_total = cell_count * 3u + 1u +
                (expected_pass[sample] == 1u ? 0u : 1u);
            if (count != (int)expected_total) {
                fprintf(stderr,
                        "F0115 event count mismatch for order 0x%04x\n",
                        orders[sample]);
                return 6;
            }
            for (cell = 0u; cell < cell_count; ++cell) {
                static const uint8_t expected_layers[] = {
                    CSB_V1_ATARI_F0115_OBJECT_LAYER,
                    CSB_V1_ATARI_F0115_CREATURE_LAYER,
                    CSB_V1_ATARI_F0115_PROJECTILE_LAYER
                };
                unsigned int layer;
                for (layer = 0u; layer < 3u; ++layer) {
                    const CSB_V1_AtariF0115PassEvent *event =
                        &events[cell * 3u + layer];
                    if (event->view_cell != expected_cells[sample][cell] ||
                        event->layer != expected_layers[layer] ||
                        event->door_front_view_pass != expected_pass[sample] ||
                        event->remaining_view_cells !=
                            events[cell * 3u].remaining_view_cells ||
                        event->drawing_last_back_row_cell !=
                            events[cell * 3u].drawing_last_back_row_cell) {
                        fprintf(stderr,
                                "F0115 cell event order mismatch for order 0x%04x cell %u layer %u\n",
                                orders[sample], cell, layer);
                        return 7;
                    }
                }
                if (events[cell * 3u].remaining_view_cells !=
                        events[cell * 3u + 1u].remaining_view_cells ||
                    events[cell * 3u].remaining_view_cells !=
                        events[cell * 3u + 2u].remaining_view_cells ||
                    events[cell * 3u].drawing_last_back_row_cell !=
                        events[cell * 3u + 1u].drawing_last_back_row_cell ||
                    events[cell * 3u].drawing_last_back_row_cell !=
                        events[cell * 3u + 2u].drawing_last_back_row_cell) {
                    fprintf(stderr,
                            "F0115 cell metadata mismatch for order 0x%04x cell %u\n",
                            orders[sample], cell);
                    return 7;
                }
            }
            {
                const unsigned int post_index = cell_count * 3u;
                const unsigned int expected_post_count =
                    expected_pass[sample] == 1u ? 1u : 2u;
                if (events[post_index].layer !=
                        CSB_V1_ATARI_F0115_EXPLOSION_LAYER ||
                    events[post_index].view_cell !=
                        CSB_V1_ATARI_F0115_POST_CELL ||
                    events[post_index].door_front_view_pass !=
                        expected_pass[sample] ||
                    (expected_post_count == 2u &&
                     (events[post_index + 1u].layer !=
                          CSB_V1_ATARI_F0115_FLUXCAGE_LAYER ||
                      events[post_index + 1u].view_cell !=
                          CSB_V1_ATARI_F0115_POST_CELL ||
                      events[post_index + 1u].door_front_view_pass !=
                          expected_pass[sample]))) {
                    fprintf(stderr,
                            "F0115 post-cell event order mismatch for order 0x%04x\n",
                            orders[sample]);
                    return 8;
                }
            }
        }
        if (csb_v1_atari_f0115_plan_pass_events(0u, events,
                sizeof(events) / sizeof(events[0])) != 0 ||
            csb_v1_atari_f0115_plan_pass_events(0x3421u, events, 13u) != -1 ||
            csb_v1_atari_f0115_plan_pass_events(0x0005u, events,
                sizeof(events) / sizeof(events[0])) != -1) {
            fprintf(stderr, "F0115 pass event validation mismatch\n");
            return 9;
        }
    }
    for (int direction = 0; direction < 4; ++direction) {
        for (int view_cell = 0; view_cell < 4; ++view_cell) {
            for (unsigned int pile = 0u; pile < 32u; ++pile) {
                unsigned int shift_index = 99u;
                const unsigned int absolute_cell =
                    ((unsigned int)direction + (unsigned int)view_cell) & 3u;
                const unsigned int expected =
                    (((absolute_cell & 1u) << 3) + pile) & 15u;
                if (!csb_v1_atari_f0115_object_shift_index(
                        direction, view_cell, pile, &shift_index) ||
                    shift_index != expected) {
                    fprintf(stderr,
                            "ReDMCSB F0115 G0217 shift index mismatch "
                            "direction=%d view-cell=%d pile=%u\n",
                            direction, view_cell, pile);
                    return 4;
                }
            }
        }
    }
    {
        const unsigned int after_zero_pixel_draw =
            csb_v1_atari_f0115_object_pile_ordinal_advance(0u, 47, 0);
        const unsigned int after_missing_coordinate =
            csb_v1_atari_f0115_object_pile_ordinal_advance(0u, 0, 0);
        unsigned int next_shift = 0u;
        unsigned int unchanged_shift = 99u;
        if (after_zero_pixel_draw != 1u ||
            !csb_v1_atari_f0115_object_shift_index(
                0, 0, after_zero_pixel_draw, &next_shift) ||
            next_shift != 1u || after_missing_coordinate != 0u ||
            !csb_v1_atari_f0115_object_shift_index(
                0, 0, after_missing_coordinate, &unchanged_shift) ||
            unchanged_shift != 0u ||
            csb_v1_atari_f0115_object_pile_ordinal_advance(1u, -1, 0) != 1u) {
        fprintf(stderr,
                    "ReDMCSB F0115 pile ordinal must follow source coordinate, "
                    "not framebuffer pixel writes\n");
            return 10;
        }
    }
    {
        unsigned int shift_index = 0u;
        if (csb_v1_atari_f0115_object_shift_index(4, 0, 0u,
                                                   &shift_index) ||
            csb_v1_atari_f0115_object_shift_index(0, 4, 0u,
                                                   &shift_index) ||
            !csb_v1_atari_f0115_object_shift_index(0, 0, 8u,
                                                    &shift_index) ||
            shift_index != 8u ||
            !csb_v1_atari_f0115_object_shift_index(1, 0, 8u,
                                                    &shift_index) ||
            shift_index != 0u) {
            fprintf(stderr, "invalid Atari G0217 shift index was accepted\n");
            return 5;
        }
    }
    puts("ReDMCSB MEDIA020 F0115 cell orders verified");
    return 0;
}

/* Use the original Atari C558 and decoded C559 artwork with two in-memory
 * copies of one eligible object in the same source cell. Clip the first
 * object's draw at the retained viewport edge, then ensure its source G0218
 * Y still advances the second object's G0217/G0223 placement. */
static int check_original_media_transparent_pile(
    const char *graphics_path, const unsigned char *c558)
{
    static const char suffix[] = "::GRAPHICS.DAT";
    CSB_V1_BootProfile *boot = NULL;
    M11_GameViewState *view = NULL;
    unsigned char *clipped = NULL;
    unsigned char *slot_zero = NULL;
    unsigned char *slot_one = NULL;
    unsigned char *expected = NULL;
    char stx_path[1024];
    const char *member;
    size_t stx_length;
    int ok = 0;
    int aspect_index;
    int candidate_count = 0, clipped_count = 0, shifted_count = 0;
    int visible_count = 0, matched_count = 0;

    if (!graphics_path || !c558 || !(member = strstr(graphics_path, suffix))) {
        fprintf(stderr, "missing original Atari STX path for F0115 pile probe\n");
        return 0;
    }
    stx_length = (size_t)(member - graphics_path);
    if (stx_length == 0u || stx_length >= sizeof(stx_path)) return 0;
    while (stx_length > 0u && graphics_path[stx_length - 1u] != '/')
        --stx_length;
    if (stx_length == 0u) return 0;
    --stx_length;
    memcpy(stx_path, graphics_path, stx_length);
    stx_path[stx_length] = '\0';

    boot = (CSB_V1_BootProfile *)calloc(1u, sizeof(*boot));
    view = (M11_GameViewState *)calloc(1u, sizeof(*view));
    clipped = (unsigned char *)malloc(320u * 200u);
    slot_zero = (unsigned char *)malloc(320u * 200u);
    slot_one = (unsigned char *)malloc(320u * 200u);
    expected = (unsigned char *)malloc(320u * 200u);
    if (!boot || !view || !clipped || !slot_zero || !slot_one || !expected) goto done;

    csb_v1_boot_profile_init(boot);
    if (csb_v1_boot_scan_assets(boot, stx_path) != 0 ||
        csb_v1_boot_enter_game(boot) != 0 || !boot->graphics_verified ||
        !boot->graphics_path[0]) {
        fprintf(stderr, "original Atari STX did not admit GRAPHICS.DAT\n");
        goto done;
    }
    M11_GameView_Init(view);
    if (!M11_AssetLoader_InitCsbAtariStFromFile(
            &view->assetLoader, boot->graphics_path)) goto done;
    view->active = 1;
    view->assetsAvailable = 1;
    view->sourceKind = M11_GAME_SOURCE_CSB_BOOT;
    view->csbBootProfile = boot;
    /* A nonzero session owner is required by the production source-graphic
     * binder; the profile and all bytes it authenticates are original media. */
    view->csbStartupExpectedPackageIdentity = 1u;

    for (aspect_index = 0; aspect_index < 85; ++aspect_index) {
        const unsigned char *aspect = c558 + 1642u +
            (size_t)aspect_index * 6u;
        const unsigned char *coordinates;
        const int coordinate_set = aspect[5];
        const int source_y = coordinate_set >= 0 && coordinate_set < 3
            ? c558[
                  1156u + (((size_t)coordinate_set * 10u) * 5u + 2u) * 2u + 1u]
            : 0;
        const M11_AssetSlot *native_asset;
        int shifted_ordinal;
        unsigned int shift_index;
        int clipped_result;
        int zero_result;
        int one_result;
        int oracle_drawn;

        if (source_y == 0 || aspect[0] >= 86u ||
            aspect[2] == 0u || aspect[3] == 0u) continue;
        coordinates = c558 +
            1156u + (((size_t)coordinate_set * 10u) * 5u + 2u) * 2u;
        if (coordinates[0] == 0u) continue;
        native_asset = M11_AssetLoader_Load(
            &view->assetLoader, 360u + aspect[0]);
        if (!native_asset || !native_asset->pixels ||
            native_asset->width != (unsigned short)(aspect[2] * 2u) ||
            native_asset->height != aspect[3]) continue;
        ++candidate_count;

        memset(clipped, 0x5a, 320u * 200u);
        if (!csb_v1_atari_f0115_object_shift_index(
                3, 2, 0u, &shift_index) || shift_index != 8u) continue;
        clipped_result = M11_GameView_TestProbeCsbAtariF0115ObjectAspect(
            view, clipped, 48, 200, aspect_index, 2, (int)shift_index, 3, 0);
        if (clipped_result != 0) continue;
        ++clipped_count;

        shifted_ordinal = (int)csb_v1_atari_f0115_object_pile_ordinal_advance(
            0u, source_y, clipped_result);
        if (shifted_ordinal != 1 ||
            !csb_v1_atari_f0115_object_shift_index(
                3, 2, (unsigned int)shifted_ordinal, &shift_index) ||
            shift_index != 9u) continue;
        ++shifted_count;

        memset(slot_zero, 0x5a, 320u * 200u);
        memset(slot_one, 0x5a, 320u * 200u);
        zero_result = M11_GameView_TestProbeCsbAtariF0115ObjectAspect(
            view, slot_zero, 320, 200, aspect_index, 2,
            (int)(shift_index - 1u), 3, 0);
        one_result = M11_GameView_TestProbeCsbAtariF0115ObjectAspect(
            view, slot_one, 320, 200, aspect_index, 2, (int)shift_index, 3, 0);
        memset(expected, 0x5a, 320u * 200u);
        if (zero_result > 0 && one_result > 0) ++visible_count;
        oracle_drawn = render_expected_d3c_object(
            expected, native_asset, aspect, coordinates,
            shift_index);
        if (zero_result > 0 && one_result > 0 && oracle_drawn &&
            memcmp(expected, slot_one, 320u * 200u) != 0) {
            for (size_t pixel = 0u; pixel < 320u * 200u; ++pixel) {
                if (expected[pixel] != slot_one[pixel]) {
                    fprintf(stderr,
                            "oracle mismatch aspect=%d pixel=%lu expected=%u actual=%u\n",
                            aspect_index, (unsigned long)pixel,
                            (unsigned)expected[pixel], (unsigned)slot_one[pixel]);
                    break;
                }
            }
        }
        if (zero_result <= 0 || one_result <= 0 ||
            memcmp(slot_zero, slot_one, 320u * 200u) == 0 ||
            !oracle_drawn ||
            memcmp(expected, slot_one, 320u * 200u) != 0) continue;
        ++matched_count;

        printf("PASS: original Atari F0115 in-memory two-object pile aspect=%d sourceY=%d firstDraw=%d nextShift=%u; clipped first draw leaves no pixels and moves the authentic second sprite\n",
               aspect_index, source_y, clipped_result, shift_index);
        ok = 1;
        break;
    }
    if (!ok) {
        fprintf(stderr,
                "no original Atari C558/C559 object produced a clipped-first, visible-second same-cell pile fixture (candidates=%d clipped=%d shifted=%d visible=%d matched=%d metadata=%d)\n",
                candidate_count, clipped_count, shifted_count, visible_count,
                matched_count, view ? view->dm1NativeObjectMetadataValid : 0);
    }

done:
    if (view) {
        view->csbBootProfile = NULL;
        M11_GameView_Shutdown(view);
    }
    if (boot) csb_v1_boot_cleanup(boot);
    free(boot);
    free(view);
    free(clipped);
    free(slot_zero);
    free(slot_one);
    free(expected);
    return ok;
}

/* This test consumes original Atari ST GRAPHICS.DAT (or a supported virtual
 * media path such as archive::member). It returns 77 when media is absent. */
int main(int argc, char **argv)
{
    if (argc > 1 && strcmp(argv[1], "--unit") == 0)
        return check_cell_order_unit();
    const char *path = argc > 1 ? argv[1] : getenv("FIRESTAFF_CSB_ATARI_GRAPHICS");
    CSB_AtariStLoader loader;
    CSB_V1_AtariF0115CreatureInput input = {0};
    CSB_V1_AtariF0115CreaturePlan plan;
    uint8_t *c558;
    int result;

    if (check_cell_order_unit() != 0) return 6;

    if (!path || !path[0]) return 77;
    csb_atari_st_graphics_loader_init(&loader);
    if (!csb_atari_st_graphics_loader_open(&loader, path) ||
        loader.item_count != 563u ||
        loader.items[558u].decompressed_size != CSB_V1_ATARI_F0115_C558_SIZE) {
        csb_atari_st_graphics_loader_close(&loader);
        fprintf(stderr, "cannot read authentic Atari C558 from %s\n", path);
        return 1;
    }
    c558 = (uint8_t *)malloc(CSB_V1_ATARI_F0115_C558_SIZE);
    if (!c558 || csb_atari_st_graphics_loader_read_item(
            &loader, 558u, c558, CSB_V1_ATARI_F0115_C558_SIZE) !=
            CSB_V1_ATARI_F0115_C558_SIZE) {
        free(c558);
        csb_atari_st_graphics_loader_close(&loader);
        return 2;
    }

    /* ReDMCSB G0243 Atari Scorpion profile: size 2, GraphicInfo 0x623D.
     * The fixture's C04 state describes one centered creature. */
    input.c558 = c558;
    input.c558_size = CSB_V1_ATARI_F0115_C558_SIZE;
    input.creature_type = 0;
    input.creature_count_minus_one = 0;
    input.cells = CSB_V1_ATARI_F0115_SINGLE_CENTERED;
    input.directions = 2u; /* Face the party: F0115 front pose, delta 2. */
    input.creature_size = 2;
    input.graphic_info = 0x623d;
    input.view_square = 0; /* D3C */
    input.view_cell = 0;

    result = csb_v1_atari_f0115_plan_creature(&input, &plan);
    if (result != 1 || plan.coordinate_set != 1 ||
        plan.coordinate_cell != 4 || plan.anchor_x != 111 ||
        plan.anchor_y != 75 || plan.bitmap_index != 446 ||
        plan.source_depth != 2 || plan.source_byte_width != 56 ||
        plan.height != 84 || plan.transparent_color != 13 ||
        plan.palette_transparent_color != 2 ||
        !plan.requires_derived_depth_bitmap) {
        fprintf(stderr, "Atari F0115 centered D3C mismatch: result=%d set=%d cell=%d anchor=%d,%d graphic=%d depth=%d byte-width=%d height=%d transparent=%d mapped-transparent=%d derived=%d\n",
                result, plan.coordinate_set, plan.coordinate_cell,
                plan.anchor_x, plan.anchor_y, plan.bitmap_index,
                plan.source_depth, plan.source_byte_width, plan.height,
                plan.transparent_color, plan.palette_transparent_color,
                plan.requires_derived_depth_bitmap);
        free(c558);
        csb_atari_st_graphics_loader_close(&loader);
        return 3;
    }

    /* D0C is explicitly skipped by F0115. G0224 row 9 is D0L; it must not
     * accidentally be consumed as D0C. D0L folds to row 9 and uses depth 0. */
    input.view_square = 9;
    if (csb_v1_atari_f0115_plan_creature(&input, &plan) != 0) {
        fprintf(stderr, "Atari F0115 must skip creature draw on D0C\n");
        free(c558);
        csb_atari_st_graphics_loader_close(&loader);
        return 4;
    }
    input.view_square = 10;
    result = csb_v1_atari_f0115_plan_creature(&input, &plan);
    if (result != 1 || plan.anchor_x != 57 - 100 || plan.anchor_y != 130 ||
        plan.source_depth != 0 || plan.transparent_color != 13 ||
        plan.palette_transparent_color != 13 ||
        plan.requires_derived_depth_bitmap) {
        fprintf(stderr, "Atari F0115 D0L fold/depth plan disagrees with C558\n");
        free(c558);
        csb_atari_st_graphics_loader_close(&loader);
        return 5;
    }

    /* L0167: two half-square creatures (type 11, cells 0 and 2) that face the
     * party are both drawn on the last cell, side by side, each with its own
     * aspect. A single one, or a pair seen from the side, asks for no second. */
    {
        CSB_V1_AtariF0115CreaturePlan second;
        input.creature_type = 11;
        input.creature_count_minus_one = 1;
        input.cells = 0x08;
        input.directions = 0x0a;
        input.creature_size = 1;
        input.graphic_info = 0x0000;
        input.view_square = 6; /* D1C */
        input.view_cell = 2;
        input.remaining_view_cells = 0;
        input.aspect[0] = 0;
        input.aspect[1] = 0;
        result = csb_v1_atari_f0115_plan_creature(&input, &plan);
        input.second_of_pair = 1;
        if (result != 1 || !plan.pair_follows ||
            csb_v1_atari_f0115_plan_creature(&input, &second) != 1 ||
            second.pair_follows || second.creature_index != !plan.creature_index ||
            second.coordinate_cell != !plan.coordinate_cell ||
            second.anchor_x == plan.anchor_x ||
            second.direction_delta != plan.direction_delta) {
            fprintf(stderr, "Atari F0115 must draw both creatures of a pair\n");
            free(c558);
            csb_atari_st_graphics_loader_close(&loader);
            return 6;
        }
        input.second_of_pair = 0;
        input.directions = 0x05;
        if (csb_v1_atari_f0115_plan_creature(&input, &plan) < 0 ||
            plan.pair_follows) {
            fprintf(stderr, "Atari F0115 pair seen from the side is drawn cell by cell\n");
            free(c558);
            csb_atari_st_graphics_loader_close(&loader);
            return 6;
        }
        input.creature_count_minus_one = 0;
        input.cells = 0x00;
        input.directions = 0x02;
        if (csb_v1_atari_f0115_plan_creature(&input, &plan) != 1 ||
            plan.pair_follows) {
            fprintf(stderr, "Atari F0115 lone half-square creature has no partner\n");
            free(c558);
            csb_atari_st_graphics_loader_close(&loader);
            return 6;
        }
    }

    /* Walk original C558 poses for every CSB creature profile. The test
     * intentionally uses authentic type/size/GraphicInfo tables and checks
     * every visible M618 selection through Firestaff's real Atari decoder.
     * Archive decompressed_size is packed storage size, not pixel dimensions. */
    {
        /* MEDIA389 DUNGEON.C G0243 Attributes & C03_SIZE mask. */
        static const uint8_t csb_atari_creature_sizes[27] = {
            2u, 0u, 0u, 0u, 1u, 1u, 0u, 0u, 0u,
            2u, 0u, 2u, 0u, 2u, 0u, 1u, 0u, 0u,
            0u, 0u, 2u, 2u, 0u, 2u, 2u, 2u, 2u
        };
        M11_AssetLoader assets;
        unsigned int plans_checked = 0u;
        unsigned int side_plans = 0u;
        unsigned int back_plans = 0u;
        unsigned int attack_plans = 0u;
        unsigned int special_d2_plans = 0u;
        memset(&assets, 0, sizeof(assets));
        if (!M11_AssetLoader_InitCsbAtariStFromFile(&assets, path) ||
            !assets.csbAtariSt || assets.graphicCount != 563u) {
            M11_AssetLoader_Shutdown(&assets);
            free(c558);
            csb_atari_st_graphics_loader_close(&loader);
            fprintf(stderr, "cannot initialize original CSB Atari M618 decoder\n");
            return 10;
        }
        for (int creature_type = 0; creature_type < 27; ++creature_type) {
            const struct CreatureBehaviorProfile_Compat *profile =
                CREATURE_GetProfile_Compat(creature_type);
            const uint8_t *creature_aspect = c558 +
                CSB_V1_ATARI_F0115_G0219_OFFSET +
                (size_t)creature_type * CSB_V1_ATARI_F0115_G0219_STRIDE;
            if (!profile || profile->creatureType != creature_type ||
                (profile->attributes & 3) != csb_atari_creature_sizes[creature_type]) {
                fprintf(stderr, "missing CSB G0243 behavior profile for creature %d\n",
                        creature_type);
                M11_AssetLoader_Shutdown(&assets);
                free(c558);
                csb_atari_st_graphics_loader_close(&loader);
                return 7;
            }
            for (int view_square = 0; view_square <= 6; view_square += 3) {
                for (int party_direction = 0; party_direction < 4; ++party_direction) {
                    for (int direction_delta = 0; direction_delta < 4; ++direction_delta) {
                        for (int attacking = 0; attacking <= 1; ++attacking) {
                          for (int flip = 0; flip <= 1; ++flip) {
                            const unsigned int facing =
                                (unsigned int)((party_direction - direction_delta) & 3);
                            unsigned int bitmap_index;
                            unsigned int graphic_info;
                            unsigned int expected_offset = 0u;
                            int expected_side;
                            int expected_back;
                            int expected_attack;
                            int expected_special_d2;
                            int expected_mirror;
                            unsigned short bitmap_width = 0u;
                            unsigned short bitmap_height = 0u;
                            const M11_AssetSlot *bitmap_asset;
                            const uint8_t frame = (uint8_t)(
                                (attacking ? 0x80u : 0u) | (flip ? 0x40u : 0u));

                            input.creature_type = creature_type;
                            input.creature_count_minus_one = 0;
                            input.cells = CSB_V1_ATARI_F0115_SINGLE_CENTERED;
                            input.directions = (uint16_t)facing;
                            memset(input.aspect, 0, sizeof(input.aspect));
                            input.aspect[0] = frame;
                            input.creature_size = profile->attributes & 3;
                            graphic_info = dm1_creature_graphic_info(creature_type);
                            input.graphic_info = (uint16_t)graphic_info;
                            input.party_direction = party_direction;
                            input.view_square = view_square;
                            input.view_cell = 2;
                            input.remaining_view_cells = 0;
                            input.drawing_last_back_row_cell = 0;
                            input.door_front_view_pass = 0;

                            result = csb_v1_atari_f0115_plan_creature(&input, &plan);
                            if (result < 0) {
                                fprintf(stderr,
                                        "invalid authentic F0115 plan type=%d square=%d party=%d delta=%d attacking=%d\n",
                                        creature_type, view_square, party_direction,
                                        direction_delta, attacking);
                                M11_AssetLoader_Shutdown(&assets);
                                free(c558);
                                csb_atari_st_graphics_loader_close(&loader);
                                return 8;
                            }
                            if (result == 0) continue; /* C558 says not visible. */
                            expected_side = (graphic_info & 0x0008u) &&
                                            (direction_delta & 1);
                            expected_back = !expected_side &&
                                            (graphic_info & 0x0010u) &&
                                            direction_delta == 0;
                            expected_attack = !expected_side && !expected_back &&
                                              attacking &&
                                              (graphic_info & 0x0020u);
                            expected_special_d2 = view_square >= 3 && view_square <= 5 &&
                                (graphic_info & 0x0080u) && !expected_side &&
                                !expected_back && !expected_attack;
                            if (expected_side) expected_offset = 1u;
                            else if (expected_back)
                                expected_offset = (graphic_info & 0x0008u) ? 2u : 1u;
                            else if (expected_attack)
                                expected_offset = 1u +
                                    ((graphic_info & 0x0008u) != 0u) +
                                    ((graphic_info & 0x0010u) != 0u);
                            expected_mirror = expected_side
                                ? direction_delta == 1
                                : expected_special_d2
                                    ? (graphic_info & 0x0100u) != 0u
                                    : expected_attack
                                        ? flip != 0
                                        : !expected_back &&
                                          (graphic_info & 0x0004u) && flip;
                            if (plan.uses_side_bitmap != expected_side ||
                                plan.uses_back_bitmap != expected_back ||
                                plan.uses_attack_bitmap != expected_attack ||
                                plan.uses_special_d2_front != expected_special_d2 ||
                                plan.bitmap_index != (int)(446u +
                                    ((unsigned int)creature_aspect[0] << 8 |
                                     creature_aspect[1]) + expected_offset) ||
                                plan.mirrored != expected_mirror) {
                                fprintf(stderr,
                                        "F0115 pose selection differs from source type=%d square=%d delta=%d attack=%d flip=%d bitmap=%d mirror=%d\n",
                                        creature_type, view_square, direction_delta,
                                        attacking, flip, plan.bitmap_index,
                                        plan.mirrored);
                                M11_AssetLoader_Shutdown(&assets);
                                free(c558);
                                csb_atari_st_graphics_loader_close(&loader);
                                return 11;
                            }
                            ++plans_checked;
                            if (expected_side) ++side_plans;
                            if (expected_back) ++back_plans;
                            if (expected_attack) ++attack_plans;
                            if (expected_special_d2) ++special_d2_plans;
                            bitmap_index = (unsigned int)plan.bitmap_index;
                            if (bitmap_index < 446u || bitmap_index >= 563u ||
                                !M11_AssetLoader_QuerySize(&assets, bitmap_index,
                                                          &bitmap_width,
                                                          &bitmap_height) ||
                                bitmap_width != (unsigned short)(plan.source_byte_width * 2) ||
                                bitmap_height != (unsigned short)plan.height ||
                                !(bitmap_asset = M11_AssetLoader_Load(&assets,
                                                                      bitmap_index)) ||
                                !bitmap_asset->loaded || !bitmap_asset->pixels ||
                                bitmap_asset->width != bitmap_width ||
                                bitmap_asset->height != bitmap_height) {
                                fprintf(stderr,
                                        "authentic F0115 pose selects missing/mismatched M618 asset type=%d square=%d delta=%d attack=%d bitmap=%u expected=%dx%d\n",
                                        creature_type, view_square, direction_delta,
                                        attacking, bitmap_index,
                                        plan.source_byte_width * 2, plan.height);
                                M11_AssetLoader_Shutdown(&assets);
                                free(c558);
                                csb_atari_st_graphics_loader_close(&loader);
                                return 9;
                            }
                          }
                        }
                    }
                }
            }
        }
        M11_AssetLoader_Shutdown(&assets);
        if (plans_checked == 0u || side_plans == 0u || back_plans == 0u ||
            attack_plans == 0u || special_d2_plans == 0u) {
            fprintf(stderr,
                    "F0115 real-media pose matrix did not cover all source branches: plans=%u side=%u back=%u attack=%u specialD2=%u\n",
                    plans_checked, side_plans, back_plans, attack_plans,
                    special_d2_plans);
            free(c558);
            csb_atari_st_graphics_loader_close(&loader);
            return 12;
        }
        printf("verified %u authentic Atari creature plans (side=%u back=%u attack=%u specialD2=%u)\n",
               plans_checked, side_plans, back_plans, attack_plans,
               special_d2_plans);
    }

    if (!check_original_media_transparent_pile(path, c558)) {
        free(c558);
        csb_atari_st_graphics_loader_close(&loader);
        return 13;
    }

    free(c558);
    csb_atari_st_graphics_loader_close(&loader);
    printf("authentic Atari C558 F0115 creature plans verified: %s\n", path);
    return 0;
}
