#include "m11_game_view.h"
#include "csb_v1_audio_runtime_pc34_compat.h"
#include "csb_v1_boot.h"
#include "csb_v1_fmtowns_graphics_dat.h"
#include "csb_v1_inscription_presentation.h"
#include "csb_v1_viewport_pc34_compat.h"
#include "csb_v1_dungeon_world_pc34_compat.h"
#include "asset_loader_m11.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct F31PitSource {
    const CSB_V1_BootProfile *profile;
    const M11_AssetSlot *bitmap;
    int graphic_index;
    int test_ordinal;
    unsigned int bitmap_calls;
    unsigned int geometry_calls;
} F31PitSource;

static int provide_f31_pit_graphic(void *user_data, int graphic_index,
                                   const uint8_t **pixels, int *width, int *height)
{
    F31PitSource *source = (F31PitSource *)user_data;
    if (!source || graphic_index != source->graphic_index || !source->bitmap ||
        !source->bitmap->loaded || !source->bitmap->pixels) return 0;
    source->bitmap_calls++;
    *pixels = source->bitmap->pixels;
    *width = (int)source->bitmap->width;
    *height = (int)source->bitmap->height;
    return 1;
}

static int resolve_f31_c696_pit(void *user_data, int graphic_index,
                                int zone_index, int width, int height,
                                int *x, int *y)
{
    F31PitSource *source = (F31PitSource *)user_data;
    if (!source || !source->profile) return 0;
    if (zone_index == 1506) {
        source->geometry_calls++;
        return csb_v1_fmtowns_media720_floor_ornament_origin(
            source->profile->fmtowns_graphics_bytes,
            source->profile->fmtowns_graphics_size, graphic_index, zone_index,
            width, height, x, y);
    }
    source->geometry_calls++;
    return csb_v1_fmtowns_media720_floorpit_origin(
        source->profile->fmtowns_graphics_bytes,
        source->profile->fmtowns_graphics_size, graphic_index, zone_index,
        width, height, x, y);
}

static int f31_d2c_test_ordinal(void *user_data, int relative_forward,
                                int relative_side)
{
    const F31PitSource *source = (const F31PitSource *)user_data;
    if (!source || relative_forward != 2 || relative_side != 0) return 0;
    return source->test_ordinal;
}

static uint16_t f31_le16(const uint8_t *bytes)
{
    return (uint16_t)bytes[0] | ((uint16_t)bytes[1] << 8);
}

/* Independent C696 zone decoder for the F0108 raster oracle. ReDMCSB
 * COORD.C F0635 uses the record alignment, then clips to the viewport. */
static int expected_f31_ornament_origin(
    const CSB_V1_BootProfile *profile, int zone, int width, int height,
    int *out_x, int *out_y)
{
    uint8_t layout[10000];
    CSB_V1_FmtownsItemDecodeReceipt receipt;
    uint16_t ranges;
    size_t records;
    if (!profile || !out_x || !out_y || width <= 0 || height <= 0 ||
        !csb_v1_fmtowns_graphics_copy_raw_item(
            profile->fmtowns_graphics_bytes, profile->fmtowns_graphics_size,
            696u, layout, sizeof(layout), &receipt) || !receipt.valid ||
        receipt.stream_byte_count < 4u || f31_le16(layout) != 0xfc0du)
        return 0;
    ranges = f31_le16(layout + 2u);
    if ((size_t)ranges > (receipt.stream_byte_count - 4u) / 4u) return 0;
    records = 4u + (size_t)ranges * 4u;
    for (uint16_t range = 0; range < ranges; ++range) {
        uint16_t first = f31_le16(layout + 4u + (size_t)range * 4u);
        uint16_t last = f31_le16(layout + 6u + (size_t)range * 4u);
        if (last < first || (size_t)(last - first + 1u) >
                (receipt.stream_byte_count - records) / 8u) return 0;
        for (uint32_t index = first; index <= last; ++index, records += 8u) {
            const uint8_t *record = layout + records;
            int type = f31_le16(record);
            const int parent = f31_le16(record + 2u);
            int anchor_x, anchor_y;
            if ((int)index != zone) continue;
            if (parent != 4 || (type != 0 && type != 6 && type != 8 &&
                type != 11 && type != 12 && type != 15)) return 0;
            anchor_x = (int)(int16_t)f31_le16(record + 4u);
            anchor_y = (int)(int16_t)f31_le16(record + 6u);
            if (type >= 10) {
                if (type == 12) anchor_x += 223;
                if (type == 15) anchor_x += 112;
                type -= 10;
            }
            *out_x = type == 0 || type == 5 ? anchor_x - ((width + 1) >> 1)
                   : type == 2 || type == 6 ? anchor_x - (width - 1) : anchor_x;
            *out_y = type == 0 || type == 6 || type == 8
                   ? anchor_y - ((height + 1) >> 1) : anchor_y;
            return 1;
        }
    }
    return 0;
}

static int check_fmtowns_wall_frames(const CSB_V1_BootProfile *profile)
{
    static const struct {
        DM1_ViewSquareIndex square;
        int graphic, zone, width, height;
    } cases[] = {
        {DM1_VIEW_SQUARE_D3L2,104,702,44,49},
        {DM1_VIEW_SQUARE_D3R2,103,703,44,49},
        {DM1_VIEW_SQUARE_D3C,107,704,70,49},
        {DM1_VIEW_SQUARE_D3L,106,705,83,49},
        {DM1_VIEW_SQUARE_D3R,105,706,83,49},
        {DM1_VIEW_SQUARE_D2L2,99,707,8,52},
        {DM1_VIEW_SQUARE_D2R2,98,708,8,52},
        {DM1_VIEW_SQUARE_D2C,102,709,106,74},
        {DM1_VIEW_SQUARE_D2L,101,710,78,74},
        {DM1_VIEW_SQUARE_D2R,100,711,78,74},
        {DM1_VIEW_SQUARE_D1C,97,712,160,111},
        {DM1_VIEW_SQUARE_D1L,96,713,60,111},
        {DM1_VIEW_SQUARE_D1R,95,714,60,111},
        {DM1_VIEW_SQUARE_D0L,94,716,33,136},
        {DM1_VIEW_SQUARE_D0R,93,717,33,136}
    };
    uint8_t pixels[224u * 136u];
    size_t i;
    for (i = 0; i < sizeof(cases) / sizeof(cases[0]); ++i) {
        const DM1_WallFrame *frame = csb_v1_fmtowns_wall_frame_pc34(cases[i].square);
        CSB_V1_FmtownsItemDecodeReceipt bitmap = {0};
        int x, y, expected_x, expected_y;
        if (!frame || !csb_v1_fmtowns_graphics_decode_item(
                profile->fmtowns_graphics_bytes, profile->fmtowns_graphics_size,
                (uint16_t)cases[i].graphic, pixels, sizeof(pixels), &bitmap) ||
            !bitmap.valid || bitmap.width != cases[i].width ||
            bitmap.height != cases[i].height ||
            frame->byte_width != bitmap.width || frame->height != bitmap.height ||
            !expected_f31_ornament_origin(profile, cases[i].zone,
                bitmap.width, bitmap.height, &expected_x, &expected_y) ||
            !csb_v1_fmtowns_media720_floorpit_layout_origin(
                profile->fmtowns_layout696_bytes, profile->fmtowns_layout696_size,
                cases[i].graphic, cases[i].zone, bitmap.width, bitmap.height,
                &x, &y) ||
            x != expected_x || y != expected_y ||
            frame->left_x != x || frame->top_y != y ||
            frame->right_x != x + bitmap.width - 1 ||
            frame->bottom_y != y + bitmap.height - 1) {
            fprintf(stderr, "FAIL: F31 wall G%d/C%d frame or origin (%d,%d) %ux%u\n",
                    cases[i].graphic, cases[i].zone, frame ? (int)frame->left_x : -1,
                    frame ? (int)frame->top_y : -1, (unsigned)bitmap.width, (unsigned)bitmap.height);
            return 0;
        }
    }
    puts("PASS: original F31 wall dimensions and C696 origins for 15 zones");
    return 1;
}

static int check_fmtowns_f0108_all_lane_geometry(
    const CSB_V1_BootProfile *profile)
{
    static const int increments[11] = { 0, 0, 0, 1, 0, 2, 3, 2, 4, 5, 4 };
    unsigned int checked = 0u, source_null = 0u;
    if (!profile || !profile->fmtowns_graphics_bytes ||
        !profile->fmtowns_graphics_size) return 0;
    for (int selector = 0; selector < 9; ++selector) {
        for (int view = 0; view < 11; ++view) {
            int x = 0, y = 0;
            const int graphic = 385 + selector * 6 + increments[view];
            const int zone = 1500 + view;
            int cached_x = 0, cached_y = 0;
            int expected_x = 0, expected_y = 0;
            int expected_ok;
            const int raw_ok = csb_v1_fmtowns_media720_floor_ornament_origin(
                    profile->fmtowns_graphics_bytes,
                    profile->fmtowns_graphics_size, graphic, zone,
                    16, 7, &x, &y);
            const int cached_ok = csb_v1_fmtowns_media720_floor_ornament_layout_origin(
                    profile->fmtowns_layout696_bytes,
                    profile->fmtowns_layout696_size, graphic, zone,
                    16, 7, &cached_x, &cached_y);
            if (!expected_f31_ornament_origin(profile, zone, 16, 7,
                                              &expected_x, &expected_y)) {
                fprintf(stderr, "FAIL: F31 C696 source record C%d\n", zone);
                return 0;
            }
            expected_ok = expected_x < 224 && expected_y < 136 &&
                          expected_x + 16 > 0 && expected_y + 7 > 0;
            if (raw_ok != expected_ok ||
                (raw_ok && (x != expected_x || y != expected_y)) ||
                raw_ok != cached_ok ||
                (raw_ok && (x != cached_x || y != cached_y))) {
                fprintf(stderr, "FAIL: F31 C696 cached F0108 G%d/C%d\n",
                        graphic, zone);
                return 0;
            }
            if (!raw_ok) {
                /* ReDMCSB COORD.C F0635 returns NULL for the two farthest
                 * lanes in the authentic F31 C696 layout. */
                if (view > 1) {
                    fprintf(stderr,
                        "FAIL: F31 C696 missing selector %d view %d G%d/C%d\n",
                        selector, view, graphic, zone);
                    return 0;
                }
                ++source_null;
                continue;
            }
            ++checked;
        }
    }
    printf("PASS: original F31 C696 resolves %u F0108 placements; "
           "%u far-lane placements match source NULL\n", checked, source_null);
    if (checked != 81u || source_null != 18u) return 0;

    /* F31 MEDIA720 uses G0195 set 0 for both pressure-pad selectors 04
     * and 07, unlike the Atari MEDIA009 table. Check the actual IMG2 sizes
     * against C696/F0635 rather than a fixed synthetic bitmap size. */
    for (int selector = 4; selector <= 7; selector += 3) {
        uint8_t pixels[224u * 136u];
        for (int view = 0; view < 11; ++view) {
            CSB_V1_FmtownsItemDecodeReceipt bitmap;
            int x = 0, y = 0, expected_x = 0, expected_y = 0;
            const int graphic = 385 + selector * 6 + increments[view];
            const int zone = 1500 + view;
            int actual, expected;
            if (!csb_v1_fmtowns_graphics_decode_item(
                    profile->fmtowns_graphics_bytes,
                    profile->fmtowns_graphics_size, (uint16_t)graphic,
                    pixels, sizeof(pixels), &bitmap) || !bitmap.valid ||
                !expected_f31_ornament_origin(profile, zone, bitmap.width,
                    bitmap.height, &expected_x, &expected_y)) {
                fprintf(stderr, "FAIL: original F31 pressure pad G%d/C%d\n",
                        graphic, zone);
                return 0;
            }
            expected = expected_x < 224 && expected_y < 136 &&
                expected_x + bitmap.width > 0 && expected_y + bitmap.height > 0;
            actual = csb_v1_fmtowns_media720_floor_ornament_layout_origin(
                profile->fmtowns_layout696_bytes, profile->fmtowns_layout696_size,
                graphic, zone, bitmap.width, bitmap.height, &x, &y);
            if (actual != expected || (actual && (x != expected_x || y != expected_y))) {
                fprintf(stderr, "FAIL: original F31 pressure pad G%d/C%d "
                        "size=%ux%u\n", graphic, zone,
                        (unsigned)bitmap.width, (unsigned)bitmap.height);
                return 0;
            }
        }
    }
    puts("PASS: original F31 round and tiny pressure-pad dimensions and clipping");
    return 1;
}

static int check_fmtowns_inscription_anchors(
    const CSB_V1_BootProfile *profile)
{
    uint8_t layout[10000];
    CSB_V1_FmtownsItemDecodeReceipt receipt;
    int center_x[4], bottom_y[4];
    if (!profile || !profile->fmtowns_graphics_bytes ||
        !csb_v1_fmtowns_graphics_copy_raw_item(
            profile->fmtowns_graphics_bytes, profile->fmtowns_graphics_size,
            696u, layout, sizeof(layout), &receipt) ||
        !csb_v1_inscription_media720_f0635_lines(
            layout, receipt.stream_byte_count, 0, center_x, bottom_y)) {
        fputs("FAIL: authentic F31 C696 inscription anchors\n", stderr);
        return 0;
    }
    if (center_x[0] != 112 || center_x[1] != 112 ||
        center_x[2] != 112 || center_x[3] != 112) {
        fprintf(stderr,
                "FAIL: original F31 C1000..C1003 centers are %d,%d,%d,%d\n",
                center_x[0], center_x[1], center_x[2], center_x[3]);
        return 0;
    }
    puts("PASS: original F31 C1000..C1003 inscription centers match F0635");
    return 1;
}

/* Exercise the production CSB viewport drawer against authentic F31 pit
 * graphics and C696 zones. The retail MINI.DAT has no convenient pit pose,
 * so open a corridor square only in memory and restore it before returning. */
static int check_fmtowns_floor_pit_render(M11_GameViewState *view,
                                         CSB_V1_BootProfile *profile)
{
    CSB_V1_DungeonData *dungeon = profile->runtime.dungeon_handle;
    static const int graphics[] = {
        49, 50, 51, 52, 53, 54, 55, 56, 57, 58, 59, 60, 61, 62, 63
    };
    const M11_AssetSlot *bitmaps[sizeof(graphics) / sizeof(graphics[0])];
    static const struct {
        int side;
        int depth;
        int zone;
        int graphic;
        int invisible;
    } scenarios[] = {
        { -2, 3, 850, 49, 0 }, { 2, 3, 851, 49, 0 },
        { -1, 3, 852, 50, 0 }, { 0, 3, 853, 51, 0 },
        { 1, 3, 854, 50, 0 },
        { -1, 2, 855, 52, 0 }, { 1, 2, 857, 52, 0 },
        { -1, 2, 855, 58, 1 }, { 1, 2, 857, 58, 1 },
        { 0, 2, 856, 53, 0 }, { 0, 2, 856, 59, 1 },
        { -1, 1, 858, 54, 0 }, { 1, 1, 860, 54, 0 },
        { -1, 1, 858, 60, 1 }, { 1, 1, 860, 60, 1 },
        { 0, 1, 859, 55, 0 }, { 0, 1, 859, 61, 1 },
        { -1, 0, 861, 56, 0 }, { -1, 0, 861, 62, 1 },
        { 0, 0, 862, 57, 0 }, { 0, 0, 862, 63, 1 },
        { 1, 0, 863, 56, 0 }, { 1, 0, 863, 62, 1 }
    };
    unsigned char before[320u * 200u], after[320u * 200u];
    F31PitSource source;
    int old_level = profile->runtime.current_level;
    int old_x = profile->runtime.party_x;
    int old_y = profile->runtime.party_y;
    int old_dir = profile->runtime.party_dir;
    int reject_x = 0, reject_y = 0;
    int result = 1;

    for (size_t i = 0; i < sizeof(graphics) / sizeof(graphics[0]); ++i)
        bitmaps[i] = M11_AssetLoader_Load(&view->assetLoader,
                                          (unsigned int)graphics[i]);

    if (!dungeon || dungeon->square_bytes != 1 || !bitmaps[0] ||
        !bitmaps[0]->loaded || !bitmaps[0]->pixels ||
        bitmaps[0]->width != 22u || bitmaps[0]->height != 10u) {
        fputs("FAIL: authentic F31 floor-pit graphics", stderr);
        return 0;
    }
    for (size_t i = 0; i < sizeof(graphics) / sizeof(graphics[0]); ++i) {
        if (!bitmaps[i] || !bitmaps[i]->loaded || !bitmaps[i]->pixels) {
            fprintf(stderr, "FAIL: authentic F31 floor-pit graphic G%03d\n",
                    graphics[i]);
            return 0;
        }
    }
    if (csb_v1_fmtowns_media720_floorpit_origin(
            profile->fmtowns_graphics_bytes, profile->fmtowns_graphics_size,
            49, 855, 22, 10, &reject_x, &reject_y) ||
        csb_v1_fmtowns_media720_floorpit_origin(
            profile->fmtowns_graphics_bytes, profile->fmtowns_graphics_size,
            53, 857, 22, 10, &reject_x, &reject_y)) {
        fputs("FAIL: F31 floor-pit geometry accepted an invalid graphic/zone pair\n",
              stderr);
        return 0;
    }
    source.profile = profile;
    for (size_t scenario = 0; scenario < sizeof(scenarios) / sizeof(scenarios[0]);
         ++scenario) {
        const int side = scenarios[scenario].side;
        const int depth = scenarios[scenario].depth;
        const int zone = scenarios[scenario].zone;
        const int graphic = scenarios[scenario].graphic;
        const int invisible = scenarios[scenario].invisible;
        const M11_AssetSlot *bitmap = NULL;
        int level_found = -1, party_x = -1, party_y = -1, direction = -1;
        int pit_x = -1, pit_y = -1;
        size_t pit_offset = 0u;
        uint8_t original_square = 0u;
        int original_ornaments = 0;
        CSB_V1_ViewportRuntimeDrawerBinding binding;
        CSB_V1_ViewportRuntimeDrawCounts draw_counts;
        int viewport_x = 0, viewport_y = 0;
        int pit_draw_x = -1, pit_draw_y = -1;
        unsigned int source_matches = 0u;
        unsigned int baseline_bitmap_calls;

        for (size_t i = 0; i < sizeof(graphics) / sizeof(graphics[0]); ++i)
            if (graphics[i] == graphic) bitmap = bitmaps[i];
        if (!bitmap) {
            fprintf(stderr, "FAIL: no authentic F31 pit graphic G%03d\n", graphic);
            result = 0;
            continue;
        }

        {
            int raw_x = 0, raw_y = 0, cached_x = 0, cached_y = 0;
            int raw_ok = csb_v1_fmtowns_media720_floorpit_origin(
                profile->fmtowns_graphics_bytes, profile->fmtowns_graphics_size,
                graphic, zone, (int)bitmap->width, (int)bitmap->height, &raw_x, &raw_y);
            int cached_ok = csb_v1_fmtowns_media720_floorpit_layout_origin(
                profile->fmtowns_layout696_bytes, profile->fmtowns_layout696_size,
                graphic, zone, (int)bitmap->width, (int)bitmap->height,
                &cached_x, &cached_y);
            if (!raw_ok || !cached_ok || raw_x != cached_x || raw_y != cached_y) {
                fprintf(stderr, "FAIL: F31 C%d/G%03d cached pit origin differs\n",
                        zone, graphic);
                result = 0;
                continue;
            }
        }

        for (int level = 0; level < dungeon->level_count && level_found < 0;
             ++level) {
            for (int y = 0; y < dungeon->level_heights[level] && level_found < 0;
                 ++y) {
                for (int x = 0; x < dungeon->level_widths[level] && level_found < 0;
                     ++x) {
                    if (csb_v1_dungeon_get_square_type(dungeon, level, x, y) != 1)
                        continue;
                    for (int dir = 0; dir < 4 && level_found < 0; ++dir) {
                        for (int py = 0; py < dungeon->level_heights[level] &&
                                             level_found < 0; ++py) {
                            for (int px = 0; px < dungeon->level_widths[level]; ++px) {
                                int rx, ry, nx, ny;
                                if (csb_v1_dungeon_get_square_type(
                                        dungeon, level, px, py) != 1 ||
                                    csb_v1_dungeon_f0150_get_relative_location_pc34(
                                        dir, depth, side, x, y, &rx, &ry) != 0 ||
                                    rx != px || ry != py ||
                                    csb_v1_dungeon_f0150_get_relative_location_pc34(
                                        dir, depth, side < 0 ? -1 : 1, x, y,
                                        &nx, &ny) != 0 ||
                                    csb_v1_dungeon_get_square_type(
                                        dungeon, level, nx, ny) == 0) continue;
                                level_found = level;
                                party_x = x; party_y = y; direction = dir;
                                pit_x = px; pit_y = py;
                                pit_offset = (size_t)dungeon->level_offsets[level] +
                                    (size_t)px * (size_t)dungeon->level_heights[level] +
                                    (size_t)py;
                                break;
                            }
                        }
                    }
                }
            }
        }
        if (level_found < 0) {
            fprintf(stderr, "FAIL: F31 C696 C%d pose/geometry\n", zone);
            result = 0;
            continue;
        }
        original_square = dungeon->raw_data[pit_offset];
        original_ornaments = dungeon->map_random_floor_ornament_count[level_found];
        profile->runtime.current_level = level_found;
        profile->runtime.party_x = party_x;
        profile->runtime.party_y = party_y;
        profile->runtime.party_dir = direction;
        csb_v1_dungeon_set_current(dungeon);
        csb_v1_dungeon_set_current_level(level_found);
        dungeon->map_random_floor_ornament_count[level_found] = 0;
        csb_v1_boot_viewport_origin_pc34(profile, &viewport_x, &viewport_y);
        memset(&binding, 0, sizeof(binding));
        source.bitmap = bitmap;
        source.graphic_index = graphic;
        source.bitmap_calls = source.geometry_calls = 0u;
        binding.real_graphics_session = 1;
        binding.graphic_provider_callback = provide_f31_pit_graphic;
        binding.graphic_provider_user_data = &source;
        binding.floor_pit_geometry_callback = resolve_f31_c696_pit;
        binding.floor_pit_geometry_user_data = &source;
        if (!resolve_f31_c696_pit(&source, graphic, zone,
                                  (int)bitmap->width, (int)bitmap->height,
                                  &pit_draw_x, &pit_draw_y)) {
            result = 0;
            dungeon->raw_data[pit_offset] = original_square;
            dungeon->map_random_floor_ornament_count[level_found] = original_ornaments;
            continue;
        }
        memset(before, 0, sizeof(before));
        memset(&draw_counts, 0, sizeof(draw_counts));
        int corridor_ok = csb_v1_boot_render_viewport_frame_pc34(
            profile, before, 320, 200, &binding, &draw_counts);
        baseline_bitmap_calls = source.bitmap_calls;
        dungeon->raw_data[pit_offset] = (uint8_t)(0x48u | (invisible ? 0x04u : 0u));
        memset(after, 0, sizeof(after));
        memset(&draw_counts, 0, sizeof(draw_counts));
        int pit_ok = csb_v1_boot_render_viewport_frame_pc34(
            profile, after, 320, 200, &binding, &draw_counts);
        for (unsigned int sy = 0u; sy < bitmap->height; ++sy) {
            for (unsigned int sx = 0u; sx < bitmap->width; ++sx) {
                const unsigned int source_x = side < 0 ? sx : bitmap->width - 1u - sx;
                const int screen_x = viewport_x + pit_draw_x + (int)sx;
                const int screen_y = viewport_y + pit_draw_y + (int)sy;
                const uint8_t color = bitmap->pixels[(size_t)sy * bitmap->width + source_x];
                if (screen_x >= 0 && screen_x < 320 && screen_y >= 0 &&
                    screen_y < 200 && color != 10u &&
                    after[(size_t)screen_y * 320u + (size_t)screen_x] == color)
                    ++source_matches;
            }
        }
        dungeon->raw_data[pit_offset] = original_square;
        dungeon->map_random_floor_ornament_count[level_found] = original_ornaments;
        if (!corridor_ok || !pit_ok || source_matches == 0u ||
            source.bitmap_calls <= baseline_bitmap_calls) {
            fprintf(stderr, "FAIL: F31 viewport renderer did not rasterize C%d G%03d "
                    "(corridor=%d pit=%d exact-pixels=%u provider=%u baseline=%u "
                    "geometry=%u)\n",
                    zone, graphic, corridor_ok, pit_ok, source_matches, source.bitmap_calls,
                    baseline_bitmap_calls, source.geometry_calls);
            result = 0;
        } else {
            printf("PASS: authentic F31 D%d%s floor pit G%03d rasterized %u pixels\n",
                   depth, side < 0 ? "L" : side > 0 ? "R" : "C",
                   graphic, source_matches);
        }
    }
    profile->runtime.current_level = old_level;
    profile->runtime.party_x = old_x;
    profile->runtime.party_y = old_y;
    profile->runtime.party_dir = old_dir;
    csb_v1_dungeon_set_current(dungeon);
    csb_v1_dungeon_set_current_level(old_level);
    return result;
}


/* F0676/F0677 and F0116..F0118 select the D3 stair bitmap and
 * C800..C804/C813..C817 anchors. */
static int resolve_f31_stairs(void *user_data, int graphic, int zone,
                             int width, int height, int *x, int *y)
{
    F31PitSource *source = (F31PitSource *)user_data;
    if (!source || !source->profile) return 0;
    source->geometry_calls++;
    if ((zone >= 805 && zone <= 810) || (zone >= 818 && zone <= 823))
        return csb_v1_media720_f0635_stairs_front_d12_origin(
            source->profile->fmtowns_layout696_bytes,
            source->profile->fmtowns_layout696_size, 0, zone,
            width, height, x, y);
    return csb_v1_media720_f0635_stairs_front_d3_origin(
        source->profile->fmtowns_layout696_bytes,
        source->profile->fmtowns_layout696_size, 0, zone,
        width, height, x, y);
}

/* Independent F0635 decoder for source C696 stair anchors. */
static int expected_f31_stair_origin(const CSB_V1_BootProfile *profile,
                                     int zone, int width, int *x, int *y)
{
    const uint8_t *layout = profile->fmtowns_layout696_bytes;
    size_t size = profile->fmtowns_layout696_size, record;
    if (!layout || size < 4 || f31_le16(layout) != 0xfc0d) return 0;
    unsigned ranges = f31_le16(layout + 2);
    if (!ranges || ranges > (size - 4) / 4) return 0;
    record = 4 + ranges * 4;
    for (unsigned r = 0; r < ranges; ++r) {
        unsigned first = f31_le16(layout + 4 + r * 4);
        unsigned last = f31_le16(layout + 6 + r * 4);
        if (last < first) return 0;
        for (unsigned i = first; i <= last; ++i, record += 8) {
            if (record + 8 > size) return 0;
            if ((int)i != zone) continue;
            int type = f31_le16(layout + record);
            int parent = f31_le16(layout + record + 2);
            int dx = (int16_t)f31_le16(layout + record + 4);
            int dy = (int16_t)f31_le16(layout + record + 6);
            if (parent != 4 || (type != 11 && type != 12 && type != 15))
                return 0;
            *x = type == 11 ? dx : type == 12 ? 224 + dx - width :
                 112 + dx - ((width + 1) >> 1);
            *y = dy;
            return 1;
        }
    }
    return 0;
}

static int check_fmtowns_front_stairs(M11_GameViewState *view,
                                      CSB_V1_BootProfile *profile)
{
    CSB_V1_DungeonData *d = profile->runtime.dungeon_handle;
    const int old_level = profile->runtime.current_level;
    const int old_x = profile->runtime.party_x, old_y = profile->runtime.party_y;
    const int old_dir = profile->runtime.party_dir;
    unsigned char frame[320u * 200u], baseline[320u * 200u];
    int result = 1, vx = 0, vy = 0;
    if (!d || d->square_bytes != 1) return 0;
    csb_v1_boot_viewport_origin_pc34(profile, &vx, &vy);
    for (int depth = 1; depth <= 3; ++depth)
    for (int down = 0; down < 2; ++down)
    for (int side = depth == 3 ? -2 : -1;
         side <= (depth == 3 ? 2 : 1); ++side) {
        int right = side > 0;
        int level = -1, px = 0, py = 0, dir = 0, sx = 0, sy = 0;
        int offset_index = depth == 3 ? (side == 0 ? 1 : 0) :
            depth == 2 ? (side == 0 ? 3 : 2) : (side == 0 ? 5 : 4);
        int graphic = 108 + (down ? 7 : 0) + offset_index;
        int zone = (depth == 3 ? (side == -2 ? 800 : side == 2 ? 801 :
                                  803 + side) :
                    depth == 2 ? 806 + side : 809 + side) + down * 13;
        const M11_AssetSlot *bitmap = M11_AssetLoader_Load(&view->assetLoader, graphic);
        int x = 0, y = 0;
        if (!bitmap || !bitmap->loaded || !bitmap->pixels) { result = 0; continue; }
        for (int l = 0; l < d->level_count && level < 0; ++l) {
            if (d->map_wall_set[l] != 0) continue;
            for (int yy = 0; yy < d->level_heights[l] && level < 0; ++yy)
                for (int xx = 0; xx < d->level_widths[l] && level < 0; ++xx) {
                    if (csb_v1_dungeon_get_square_type(d, l, xx, yy) != 1) continue;
                    for (int direction = 0; direction < 4 && level < 0; ++direction)
                        for (int qy = 0; qy < d->level_heights[l] && level < 0; ++qy)
                            for (int qx = 0; qx < d->level_widths[l]; ++qx) {
                                int rx, ry;
                                if (csb_v1_dungeon_get_square_type(d, l, qx, qy) != 1 ||
                                    csb_v1_dungeon_f0150_get_relative_location_pc34(
                                      direction, depth, side, xx, yy, &rx, &ry) ||
                                    rx != qx || ry != qy) continue;
                                { int nx, ny;
                                  if (csb_v1_dungeon_f0150_get_relative_location_pc34(
                                      direction, depth, side < 0 ? -1 : 1, xx, yy, &nx, &ny) ||
                                      (side != 0 && csb_v1_dungeon_get_square_type(d, l, nx, ny) == 0)) continue;
                                }
                                level = l; px = xx; py = yy; dir = direction;
                                sx = qx; sy = qy; break;
                            }
                }
        }
        if (level < 0) { result = 0; continue; }
        size_t offset = (size_t)d->level_offsets[level] +
            (size_t)sx * (size_t)d->level_heights[level] + (size_t)sy;
        uint8_t original = d->raw_data[offset];
        int ornaments = d->map_random_floor_ornament_count[level];
        profile->runtime.current_level = level;
        profile->runtime.party_x = px; profile->runtime.party_y = py;
        profile->runtime.party_dir = dir;
        csb_v1_dungeon_set_current(d);
        csb_v1_dungeon_set_current_level(level);
        d->map_random_floor_ornament_count[level] = 0;
        F31PitSource source = { profile, bitmap, graphic, 0, 0, 0 };
        CSB_V1_ViewportRuntimeDrawerBinding binding;
        CSB_V1_ViewportRuntimeDrawCounts counts;
        memset(&binding, 0, sizeof(binding)); memset(&counts, 0, sizeof(counts));
        binding.real_graphics_session = 1;
        binding.graphic_provider_callback = provide_f31_pit_graphic;
        binding.graphic_provider_user_data = &source;
        binding.floor_pit_geometry_callback = resolve_f31_stairs;
        binding.floor_pit_geometry_user_data = &source;
        int geometry = resolve_f31_stairs(&source, graphic, zone,
                         bitmap->width, bitmap->height, &x, &y);
        memset(baseline, 0, sizeof(baseline));
        int baseline_ok = csb_v1_boot_render_viewport_frame_pc34(
            profile, baseline, 320, 200, &binding, &counts);
        source.bitmap_calls = source.geometry_calls = 0u;
        d->raw_data[offset] = (uint8_t)(0x60u | ((unsigned)((dir & 1) ^ 1) << 3) | (down ? 0u : 4u));
        memset(frame, 0, sizeof(frame));
        int rendered = csb_v1_boot_render_viewport_frame_pc34(
            profile, frame, 320, 200, &binding, &counts);
        unsigned matches = 0;
        int expected_x = 0, expected_y = 0;
        if (geometry && expected_f31_stair_origin(profile, zone, bitmap->width,
                                                   &expected_x, &expected_y) &&
            x == expected_x && y == expected_y)
            for (unsigned by = 0; by < bitmap->height; ++by)
                for (unsigned bx = 0; bx < bitmap->width; ++bx) {
                    unsigned src_x = right ? bitmap->width - 1u - bx : bx;
                    int tx = vx + x + (int)bx, ty = vy + y + (int)by;
                    uint8_t color = bitmap->pixels[(size_t)by * bitmap->width + src_x];
                    if (tx >= 0 && tx < 320 && ty >= 0 && ty < 200 &&
                        color != 10u && frame[(size_t)ty * 320u + tx] == color &&
                        baseline[(size_t)ty * 320u + tx] != color)
                        ++matches;
                }
        d->raw_data[offset] = original;
        d->map_random_floor_ornament_count[level] = ornaments;
        if (!baseline_ok || !rendered || !matches || !source.bitmap_calls || !source.geometry_calls) {
            fprintf(stderr, "FAIL: F31 stairs G%d/C%d rendered=%d geometry=%d matches=%u calls=%u\n",
                    graphic, zone, rendered, geometry, matches, source.bitmap_calls);
            result = 0;
        } else printf("PASS: F31 stairs G%d/C%d exact source pixels=%u\n", graphic, zone, matches);
    }
    profile->runtime.current_level = old_level;
    profile->runtime.party_x = old_x; profile->runtime.party_y = old_y;
    profile->runtime.party_dir = old_dir;
    csb_v1_dungeon_set_current(d);
    csb_v1_dungeon_set_current_level(old_level);
    return result;
}

static int check_fmtowns_d2c_floor_ornament_render(
    M11_GameViewState *view, CSB_V1_BootProfile *profile)
{
    CSB_V1_DungeonData *dungeon = profile->runtime.dungeon_handle;
    CSB_V1_ViewportRuntimeDrawerBinding binding;
    CSB_V1_ViewportRuntimeDrawCounts draw_counts;
    F31PitSource source;
    unsigned char absent[320u * 200u], present[320u * 200u];
    const M11_AssetSlot *bitmap;
    int old_level, old_x, old_y, old_dir, original_count;
    int map_x = 0, map_y = 0, party_x, party_y, direction;
    int local_x = 0, local_y = 0, viewport_x = 0, viewport_y = 0;
    int graphic, ordinal, result = 1;
    unsigned int absent_matches = 0u, present_matches = 0u;

    if (!view || !profile || !dungeon || dungeon->level_count <= 0 ||
        dungeon->square_bytes != 1 ||
        dungeon->level_widths[0] <= 3 || dungeon->level_heights[0] <= 13 ||
        dungeon->map_floor_ornament_count[0] < 2) {
        fputs("FAIL: F31 D2C F0108 fixture bounds\n", stderr);
        return 0;
    }
    old_level = profile->runtime.current_level;
    old_x = profile->runtime.party_x;
    old_y = profile->runtime.party_y;
    old_dir = profile->runtime.party_dir;
    original_count = dungeon->map_random_floor_ornament_count[0];
    party_x = 1;
    party_y = 13;
    direction = 1;
    if (csb_v1_dungeon_f0150_get_relative_location_pc34(
            direction, 2, 0, party_x, party_y, &map_x, &map_y) != 0 ||
        map_x != 3 || map_y != 13) {
        fputs("FAIL: F31 D2C F0108 fixture pose mapping\n", stderr);
        return 0;
    }
    profile->runtime.current_level = 0;
    profile->runtime.party_x = party_x;
    profile->runtime.party_y = party_y;
    profile->runtime.party_dir = direction;
    csb_v1_dungeon_set_current(dungeon);
    csb_v1_dungeon_set_current_level(0);
    if (csb_v1_dungeon_get_raw_square(dungeon, 0, map_x, map_y) != 0xb4) {
        fputs("FAIL: F31 D2C F0108 original square is not 0xb4\n", stderr);
        result = 0;
        goto restore;
    }
    ordinal = csb_v1_boot_floor_ornament_ordinal_pc34(profile, 2, 0);
    if (ordinal != 2 || ordinal > dungeon->map_floor_ornament_count[0]) {
        fprintf(stderr, "FAIL: F31 D2C F0108 M558 ordinal %d (expected 2)\n",
                ordinal);
        result = 0;
        goto restore;
    }
    graphic = 385 + (int)dungeon->map_floor_ornament_indices[0][ordinal - 1] * 6 + 3;
    bitmap = M11_AssetLoader_Load(&view->assetLoader, (unsigned int)graphic);
    if (!bitmap || !bitmap->loaded || !bitmap->pixels ||
        !expected_f31_ornament_origin(
            profile, 1506, (int)bitmap->width, (int)bitmap->height,
            &local_x, &local_y)) {
        fprintf(stderr, "FAIL: authentic F31 D2C F0108 G%03d/C1506 source\n",
                graphic);
        result = 0;
        goto restore;
    }
    csb_v1_boot_viewport_origin_pc34(profile, &viewport_x, &viewport_y);
    memset(&binding, 0, sizeof(binding));
    source.profile = profile;
    source.bitmap = bitmap;
    source.graphic_index = graphic;
    source.bitmap_calls = source.geometry_calls = 0u;
    binding.real_graphics_session = 1;
    binding.graphic_provider_callback = provide_f31_pit_graphic;
    binding.graphic_provider_user_data = &source;
    binding.floor_pit_geometry_callback = resolve_f31_c696_pit;
    binding.floor_pit_geometry_user_data = &source;
    binding.floor_ornament_geometry_callback = resolve_f31_c696_pit;
    binding.floor_ornament_geometry_user_data = &source;

    binding.floor_ornament_ordinal_callback = f31_d2c_test_ordinal;
    binding.floor_ornament_ordinal_user_data = &source;
    source.test_ordinal = 0;
    memset(absent, 0, sizeof(absent));
    memset(&draw_counts, 0, sizeof(draw_counts));
    if (!csb_v1_boot_render_viewport_frame_pc34(
            profile, absent, 320, 200, &binding, &draw_counts)) {
        fputs("FAIL: F31 D2C F0108 empty-selector viewport render\n", stderr);
        result = 0;
        goto restore;
    }
    source.test_ordinal = ordinal;
    memset(present, 0, sizeof(present));
    memset(&draw_counts, 0, sizeof(draw_counts));
    if (!csb_v1_boot_render_viewport_frame_pc34(
            profile, present, 320, 200, &binding, &draw_counts)) {
        fputs("FAIL: F31 D2C F0108 source viewport render\n", stderr);
        result = 0;
        goto restore;
    }
    for (unsigned int sy = 0u; sy < bitmap->height; ++sy) {
        for (unsigned int sx = 0u; sx < bitmap->width; ++sx) {
            const uint8_t color = bitmap->pixels[(size_t)sy * bitmap->width + sx];
            const int screen_x = viewport_x + local_x + (int)sx;
            const int screen_y = viewport_y + local_y + (int)sy;
            if (color == 10u || screen_x < 0 || screen_x >= 320 ||
                screen_y < 0 || screen_y >= 200) continue;
            if (absent[(size_t)screen_y * 320u + (size_t)screen_x] == color)
                ++absent_matches;
            if (present[(size_t)screen_y * 320u + (size_t)screen_x] == color)
                ++present_matches;
        }
    }
    if (present_matches == 0u || present_matches <= absent_matches ||
        source.bitmap_calls == 0u) {
        fprintf(stderr,
                "FAIL: F31 D2C F0108 did not rasterize source pixels "
                "(absent=%u present=%u provider=%u)\n",
                absent_matches, present_matches, source.bitmap_calls);
        result = 0;
    } else {
        printf("PASS: original F31 D2C F0108 G%03d/C1506 rasterized %u pixels; "
               "zero ordinal matched %u\n",
               graphic, present_matches, absent_matches);
    }

restore:
    dungeon->map_random_floor_ornament_count[0] = original_count;
    profile->runtime.current_level = old_level;
    profile->runtime.party_x = old_x;
    profile->runtime.party_y = old_y;
    profile->runtime.party_dir = old_dir;
    csb_v1_dungeon_set_current(dungeon);
    csb_v1_dungeon_set_current_level(old_level);
    return result;
}

/* Standalone boot rendering must use F31 F0107's C696 geometry even
 * when no M11 geometry binding was supplied. Decode only original graphics
 * requested by this pose. The explicit rejecting callback exercises the
 * fallback independently of the default. */
typedef struct F31WallProbe {
    CSB_V1_BootProfile *profile;
    uint8_t *pixels[700];
    int width[700], height[700];
    unsigned int geometry_calls;
} F31WallProbe;

static int f31_wall_probe_graphic(void *user, int index,
                                  const uint8_t **pixels, int *width, int *height)
{
    F31WallProbe *probe = user;
    CSB_V1_DungeonData *d = probe->profile->runtime.dungeon_handle;
    int floor_set = d->map_floor_set[0], wall_set = d->map_wall_set[0], native = index;
    if (index == -1) native = 78 + floor_set * 2;
    else if (index == -2) native = 79 + floor_set * 2;
    else if (index >= 86 && index <= 92) native = 86 + wall_set * 40 + index - 86;
    else if (index >= 93 && index <= 107) native = 86 + wall_set * 40 + 7 + index - 93;
    if (native < 0 || native >= 700) return 0;
    if (!probe->pixels[native]) {
        CSB_V1_FmtownsItemDecodeReceipt receipt;
        uint8_t *buffer = malloc(224u * 136u);
        if (!buffer) return 0;
        if (!csb_v1_fmtowns_graphics_decode_item(probe->profile->fmtowns_graphics_bytes,
                probe->profile->fmtowns_graphics_size, native, buffer, 224u * 136u,
                &receipt)) {
            free(buffer);
            return 0;
        }
        probe->pixels[native] = buffer;
        probe->width[native] = receipt.width;
        probe->height[native] = receipt.height;
    }
    *pixels = probe->pixels[native];
    *width = probe->width[native];
    *height = probe->height[native];
    return 1;
}

static int f31_wall_probe_source_geometry(
    void *user, int set, int view, int width, int height, int max_height,
    int *sx, int *sy, int *rx, int *ry, int *x, int *y)
{
    F31WallProbe *probe = user;
    ++probe->geometry_calls;
    return csb_v1_fmtowns_media720_wall_ornament_geometry(
        probe->profile->fmtowns_layout696_bytes, probe->profile->fmtowns_layout696_size,
        set, view, width, height, max_height, sx, sy, rx, ry, x, y);
}

static int f31_wall_probe_reject_geometry(
    void *user, int set, int view, int width, int height, int max_height,
    int *sx, int *sy, int *rx, int *ry, int *x, int *y)
{
    F31WallProbe *probe = user;
    (void)set; (void)view; (void)width; (void)height; (void)max_height;
    (void)sx; (void)sy; (void)rx; (void)ry; (void)x; (void)y;
    ++probe->geometry_calls;
    return 0;
}

static int test_f31_standalone_wall_geometry(CSB_V1_BootProfile *profile)
{
    F31WallProbe probe = {0};
    CSB_V1_ViewportRuntimeDrawerBinding binding = {0};
    CSB_V1_ViewportRuntimeDrawCounts counts = {0};
    CSB_V1_RuntimeProfile *runtime = &profile->runtime;
    int old_level = runtime->current_level, old_x = runtime->party_x;
    int old_y = runtime->party_y, old_dir = runtime->party_dir;
    uint8_t normal[320 * 200] = {0}, rejected[320 * 200] = {0};
    uint8_t explicit_source[320 * 200] = {0};
    int ok;
    probe.profile = profile;
    runtime->current_level = 0;
    runtime->party_x = 14; runtime->party_y = 7; runtime->party_dir = 1;
    csb_v1_dungeon_set_current(runtime->dungeon_handle);
    csb_v1_dungeon_set_current_level(0);
    binding.real_graphics_session = 1;
    binding.graphic_provider_callback = f31_wall_probe_graphic;
    binding.graphic_provider_user_data = &probe;
    ok = csb_v1_boot_render_viewport_frame_pc34(profile, normal, 320, 200,
                                                 &binding, &counts);
    binding.wall_ornament_geometry_callback = f31_wall_probe_source_geometry;
    binding.wall_ornament_geometry_user_data = &probe;
    ok = ok && csb_v1_boot_render_viewport_frame_pc34(profile, explicit_source, 320, 200,
                                                        &binding, &counts);
    ok = ok && probe.geometry_calls && memcmp(normal, explicit_source, sizeof(normal)) == 0;
    probe.geometry_calls = 0;
    binding.wall_ornament_geometry_callback = f31_wall_probe_reject_geometry;
    ok = ok && csb_v1_boot_render_viewport_frame_pc34(profile, rejected, 320, 200,
                                                        &binding, &counts);
    ok = ok && probe.geometry_calls && memcmp(normal, rejected, sizeof(normal)) != 0;
    for (int i = 0; i < 700; ++i) free(probe.pixels[i]);
    runtime->current_level = old_level;
    runtime->party_x = old_x; runtime->party_y = old_y; runtime->party_dir = old_dir;
    csb_v1_dungeon_set_current(runtime->dungeon_handle);
    csb_v1_dungeon_set_current_level(old_level);
    if (!ok) fprintf(stderr, "FAIL: F31 standalone F0107 geometry or override\n");
    else puts("PASS: F31 standalone F0107 source geometry and explicit override");
    return ok;
}

int main(int argc, char **argv)
{
    const char *archive = getenv("FIRESTAFF_CSB_FMTOWNS_ARCHIVE");
    const char *language = getenv("FIRESTAFF_CSB_FMTOWNS_GAME_LANGUAGE");
    const int japanese = language && strcmp(language, "ja") == 0;
    M11_GameLaunchSpec spec;
    M11_GameViewState view;
    CsbV1FmtownsSoundPayload sound;
    const CSB_V1_BootProfile *profile;

    if (!archive || !archive[0]) {
        puts("SKIP: FIRESTAFF_CSB_FMTOWNS_ARCHIVE not set");
        return 77;
    }
    memset(&spec, 0, sizeof(spec));
    spec.title = "CHAOS STRIKES BACK";
    spec.gameId = "csb";
    spec.sourceId = "csb";
    spec.dataDir = archive;
    /* The launcher passes M12's authenticated edition identity with the
     * selected archive.  English F31 has no separate boolean flag, so omit
     * neither this identity nor the Japanese switch: otherwise M11 must
     * correctly reject an arbitrary direct CSB ZIP instead of guessing its
     * platform. */
    spec.verifiedAssetMd5 = japanese
        ? "761d6fc588b31aeaaa9caf3725e111b9"
        : "405b757038eea3c263e60f240854d6de";
    spec.csbFmtownsJapanese = japanese;
    spec.rendererBackend = M12_RENDERER_BACKEND_SOFTWARE;
    spec.presentationMode = M12_PRESENTATION_V1_ORIGINAL;
    spec.presentationWidth = 320;
    spec.presentationHeight = 200;
    M11_GameView_Init(&view);
    if (!M11_GameView_Start(&view, &spec)) {
        fprintf(stderr, "FAIL: packed CSB FM Towns M11 start\n");
        M11_GameView_Shutdown(&view);
        return 1;
    }
    if (!view.csbBootProfile || !view.active) {
        fprintf(stderr, "FAIL: packed CSB FM Towns M11 runtime ownership\n");
        M11_GameView_Shutdown(&view);
        return 1;
    }
    profile = (const CSB_V1_BootProfile*)view.csbBootProfile;
    if (getenv("FIRESTAFF_CSB_F31_WALL_PROBE")) {
        int ok = !japanese && profile->runtime.dungeon_handle &&
            test_f31_standalone_wall_geometry((CSB_V1_BootProfile *)profile);
        M11_GameView_Shutdown(&view);
        return ok ? 0 : 1;
    }
    if (!japanese) {
        for (int label = 0; label < 3; ++label) {
            int x = 0, y = 0;
            if (!csb_v1_media720_f0355_label_origin(
                    profile->fmtowns_layout696_bytes,
                    profile->fmtowns_layout696_size, 0, label, &x, &y) ||
                x < 0 || x + (label == 1 ? 42 : label == 0 ? 36 : 24) > 224 ||
                y < 0 || y + 6 > 136) {
                fprintf(stderr, "FAIL: F31E C%d F0355 label origin\n",
                        547 + label);
                return 1;
            }
            printf("PASS: original F31E C%d label origin (%d,%d)\n",
                   547 + label, x, y);
        }
    }
    for (int value = 0; value < 3; ++value) {
        int x = 0, y = 0;
        if (!csb_v1_media720_f0290_value_origin(
                profile->fmtowns_layout696_bytes,
                profile->fmtowns_layout696_size, 0, value, &x, &y) ||
            x < 0 || x + 47 >= 224 || y < 0 || y + 5 >= 136) {
            fprintf(stderr, "FAIL: F31 C%d F0290 origin (%d,%d)\n",
                    550 + value, x, y);
            return 1;
        }
        printf("PASS: original F31 C%d F0290 origin (%d,%d)\n",
               550 + value, x, y);
    }
    if (!check_fmtowns_wall_frames(profile)) {
        M11_GameView_Shutdown(&view);
        return 1;
    }
    if (argc == 2 && strcmp(argv[1], "--wall-geometry") == 0) {
        M11_GameView_Shutdown(&view);
        return 0;
    }
    if (!check_fmtowns_inscription_anchors(profile)) {
        M11_GameView_Shutdown(&view);
        return 1;
    }
    if (!check_fmtowns_f0108_all_lane_geometry(profile)) {
        M11_GameView_Shutdown(&view);
        return 1;
    }
    {
        CsbV1AudioRuntime runtime;
        CsbV1AudioRequest requests[2] = {0};
        int16_t index = -1;
        int16_t volume = 0;
        int i;

        csb_v1_audio_runtime_init(&runtime);
        requests[0].soundIndex = CSB_V1_SOUND_METALLIC_THUD;
        requests[1].soundIndex = CSB_V1_SOUND_SWITCH;
        for (i = 0; i < 2; ++i) {
            CsbV1FmtownsSoundPayload original = {0};
            requests[i].mode = CSB_V1_MODE_PLAY_IF_PRIORITIZED;
            requests[i].volume = (int16_t)(127 - i * 40);
            if (!csb_v1_audio_runtime_load_fmtowns_sound_payload_bytes(
                    profile->fmtowns_graphics_bytes,
                    profile->fmtowns_graphics_size,
                    requests[i].soundIndex, &original) ||
                original.byteCount == 0u ||
                !csb_v1_audio_runtime_request_fmtowns(&runtime,
                                                        &requests[i])) {
                fputs("FAIL: original F31 pair did not enter sound queue\n", stderr);
                csb_v1_audio_runtime_fmtowns_sound_payload_free(&original);
                M11_GameView_Shutdown(&view);
                return 1;
            }
            csb_v1_audio_runtime_fmtowns_sound_payload_free(&original);
        }
        requests[1].volume = 128;
        if (csb_v1_audio_runtime_request_fmtowns(&runtime, &requests[1])) {
            fputs("FAIL: F31 sound accepted volume above source maximum\n",
                  stderr);
            M11_GameView_Shutdown(&view);
            return 1;
        }
        requests[1].volume = 87;
        if (csb_v1_audio_runtime_flush_pending_fmtowns(&runtime) != 2 ||
            runtime.totalCompletedPlays != 2u ||
            !csb_v1_audio_runtime_completed_play_details_at(
                &runtime, 1u, &index, &volume) ||
            index != requests[0].soundIndex || volume != requests[0].volume ||
            !csb_v1_audio_runtime_completed_play_details_at(
                &runtime, 2u, &index, &volume) ||
            index != requests[1].soundIndex || volume != requests[1].volume) {
            fputs("FAIL: F31 lost one of two original sounds in one tick\n", stderr);
            M11_GameView_Shutdown(&view);
            return 1;
        }
        puts("PASS: two original F31 sounds survive the same source tick");
    }
    memset(&sound, 0, sizeof(sound));
    if (!csb_v1_audio_runtime_load_fmtowns_sound_payload_bytes(
            profile->fmtowns_graphics_bytes, profile->fmtowns_graphics_size,
            0, &sound) ||
        sound.byteCount == 0u || sound.spec.graphicIndex != 671u) {
        fprintf(stderr, "FAIL: packed CSB FM Towns authentic runtime sound: %s\n",
                profile->graphics_path);
        csb_v1_audio_runtime_fmtowns_sound_payload_free(&sound);
        M11_GameView_Shutdown(&view);
        return 1;
    }
    {
        unsigned int hash = 2166136261u;
        size_t index;
        for (index = 0u; index < sound.byteCount; ++index) {
            hash ^= sound.bytes[index];
            hash *= 16777619u;
        }
        if (!M11_Audio_PlayCsbFmtownsRuntimePcm(
                &view.audioState, (const int8_t*)sound.bytes,
                (int)sound.byteCount, 127, hash) ||
            !view.audioState.csbFmtownsRuntimeSoundAccepted ||
            view.audioState.csbFmtownsRuntimeSoundByteCount !=
                (int)sound.byteCount ||
            view.audioState.csbFmtownsRuntimeSoundMixerVolume != view.audioState.sfxVolume) {
            fprintf(stderr, "FAIL: packed CSB FM Towns 5500 Hz PCM transport\n");
            csb_v1_audio_runtime_fmtowns_sound_payload_free(&sound);
            M11_GameView_Shutdown(&view);
            return 1;
        }
        for (int volume = 1; volume <= 127; ++volume) {
            if (!M11_Audio_PlayCsbFmtownsRuntimePcm(&view.audioState,
                    (const int8_t*)sound.bytes, (int)sound.byteCount, volume, hash) ||
                view.audioState.csbFmtownsRuntimeSoundMixerVolume !=
                    (view.audioState.sfxVolume * volume + 63) / 127) {
                fputs("FAIL: Towns native 127-step driver volume\n", stderr);
                csb_v1_audio_runtime_fmtowns_sound_payload_free(&sound);
                M11_GameView_Shutdown(&view);
                return 1;
            }
        }
    }
    csb_v1_audio_runtime_fmtowns_sound_payload_free(&sound);
    for (int event = 0; event < CSB_V1_SOUND_COUNT; ++event) {
        unsigned int hash = 2166136261u;
        if (!csb_v1_audio_runtime_load_fmtowns_sound_payload_bytes(
                profile->fmtowns_graphics_bytes, profile->fmtowns_graphics_size,
                (int16_t)event, &sound)) {
            fprintf(stderr, "FAIL: original F31 sound event %d\n", event);
            M11_GameView_Shutdown(&view);
            return 1;
        }
        {
            const unsigned char* original = profile->fmtowns_graphics_bytes;
            size_t offset = 4u + 728u * 8u;
            size_t count;
            unsigned char* damaged;
            CsbV1FmtownsSoundPayload rejected = {0};
            for (unsigned int record = 0; record < sound.spec.graphicIndex; ++record)
                offset += original[4u + record * 2u] |
                          ((unsigned int)original[5u + record * 2u] << 8);
            if (offset + 2u > profile->fmtowns_graphics_size) {
                csb_v1_audio_runtime_fmtowns_sound_payload_free(&sound);
                M11_GameView_Shutdown(&view);
                return 1;
            }
            count = ((size_t)original[offset] << 8) | original[offset + 1u];
            if (count != sound.byteCount || count > profile->fmtowns_graphics_size - offset - 2u) {
                fputs("FAIL: F31 PCM byte count does not match original container\n", stderr);
                csb_v1_audio_runtime_fmtowns_sound_payload_free(&sound);
                M11_GameView_Shutdown(&view);
                return 1;
            }
            for (size_t sample = 0u; sample < count; ++sample) {
                /* F0060 converts to RF5C68 sign-magnitude. The host payload
                 * additionally converts that representation to signed PCM. */
                unsigned char raw = original[offset + 2u + sample];
                int expected = raw < 0x80u ? 0x7f - (int)raw : 0x80 - (int)raw;
                if (sound.bytes[sample] != (unsigned char)(int8_t)expected) {
                    fputs("FAIL: F31 PCM does not match TOWNSIO.C F0060 conversion\n", stderr);
                    csb_v1_audio_runtime_fmtowns_sound_payload_free(&sound);
                    M11_GameView_Shutdown(&view);
                    return 1;
                }
            }
            /* Damage only a private RAM copy of authenticated media. The
             * loader must reject a count that runs beyond the sound record. */
            damaged = malloc(profile->fmtowns_graphics_size);
            if (!damaged) {
                csb_v1_audio_runtime_fmtowns_sound_payload_free(&sound);
                M11_GameView_Shutdown(&view);
                return 1;
            }
            memcpy(damaged, original, profile->fmtowns_graphics_size);
            damaged[offset] = damaged[offset + 1u] = 0xffu;
            int accepted = csb_v1_audio_runtime_load_fmtowns_sound_payload_bytes(
                damaged, profile->fmtowns_graphics_size, (int16_t)event, &rejected);
            free(damaged);
            if (accepted || rejected.bytes || rejected.byteCount) {
                fputs("FAIL: out-of-record F31 sample count accepted\n", stderr);
                csb_v1_audio_runtime_fmtowns_sound_payload_free(&rejected);
                csb_v1_audio_runtime_fmtowns_sound_payload_free(&sound);
                M11_GameView_Shutdown(&view);
                return 1;
            }
        }
        for (size_t b = 0; b < sound.byteCount; ++b) {
            hash ^= sound.bytes[b];
            hash *= 16777619u;
        }
        if (!M11_Audio_PlayCsbFmtownsRuntimePcm(&view.audioState,
                (const int8_t*)sound.bytes, (int)sound.byteCount, 127, hash) ||
            view.audioState.csbFmtownsRuntimePcm.sampleCount !=
                (int)((sound.byteCount * M11_AUDIO_SAMPLE_RATE + 5499u) / 5500u)) {
            csb_v1_audio_runtime_fmtowns_sound_payload_free(&sound);
            M11_GameView_Shutdown(&view);
            return 1;
        }
        for (int p = 0; p < view.audioState.csbFmtownsRuntimePcm.sampleCount; ++p) {
            size_t source = (size_t)p * 5500u / M11_AUDIO_SAMPLE_RATE;
            int value;
            if (source >= sound.byteCount) source = sound.byteCount - 1u;
            value = sound.bytes[source];
            if (value >= 128) value -= 256;
            if (view.audioState.csbFmtownsRuntimePcm.samples[p] != value / 128.0f) {
                csb_v1_audio_runtime_fmtowns_sound_payload_free(&sound);
                M11_GameView_Shutdown(&view);
                return 1;
            }
        }
        csb_v1_audio_runtime_fmtowns_sound_payload_free(&sound);
    }
    puts("PASS: all 35 F31 sound events match original signed PCM at 5500 Hz");
    puts("PASS: packed CSB FM Towns runtime sound uses original GRAPHICS.DAT PCM");
    puts("PASS: packed CSB FM Towns M11 starts from original ZIP");
    /* Exercise the original GAME/Enter path before inspecting inventory.
     * MINI.DAT supplies the champion and dungeon; do not fabricate a party. */
    /* SWITCHTW is reached after the original animation and its VBlank
     * wait. Dispatch the native left-button mask only when Game is live. */
    for (int tick = 0; tick < 12000 && !view.csbFmtownsSwitchBound; ++tick)
        (void)M11_GameView_AdvanceIdleTick(&view);
    for (int tick = 0; tick < 80 && view.csbFmtownsSwitchVblanksRemaining; ++tick)
        (void)M11_GameView_AdvanceIdleTick(&view);
    if (!view.csbFmtownsSwitchBound || view.csbFmtownsSwitchVblanksRemaining ||
        M11_GameView_HandlePointerButton(&view, 52, 110,
            DM1_V1_MOUSE_MASK_LEFT_PC34) != M11_GAME_INPUT_REDRAW ||
        !view.csbState.startup_entrance_active ||
        M11_GameView_HandlePointerButton(&view, 250, 50,
            DM1_V1_MOUSE_MASK_LEFT_PC34) != M11_GAME_INPUT_REDRAW ||
        !view.csbState.startup_entrance_opening_active) {
        fputs("FAIL: original F31 SWITCHTW/Game/Enter handoff\n", stderr);
        M11_GameView_Shutdown(&view);
        return 1;
    }
    for (int tick = 0; tick < 240 && view.csbState.startup_entrance_active; ++tick)
        (void)M11_GameView_AdvanceIdleTick(&view);
    if (profile->runtime.champion_count != 1 ||
        !profile->runtime.dungeon_handle) {
        fputs("FAIL: original F31 GAME/Enter inventory world not loaded\n", stderr);
        M11_GameView_Shutdown(&view);
        return 1;
    }
    puts("PASS: original F31 MINI.DAT party and dungeon loaded for inventory");
    if (!check_fmtowns_front_stairs(&view, (CSB_V1_BootProfile *)view.csbBootProfile)) {
        M11_GameView_Shutdown(&view);
        return 1;
    }
    if (!check_fmtowns_floor_pit_render(&view,
            (CSB_V1_BootProfile *)view.csbBootProfile)) {
        M11_GameView_Shutdown(&view);
        return 1;
    }
    if (!check_fmtowns_d2c_floor_ornament_render(
            &view, (CSB_V1_BootProfile *)view.csbBootProfile)) {
        M11_GameView_Shutdown(&view);
        return 1;
    }
    {
        int residents = 0;
        int containers = profile->runtime.dungeon_handle->thing_type_counts[9];
        for (int index = 0; index < containers; ++index) {
            uint16_t slots[8];
            int count = csb_v1_runtime_read_container_slots(&profile->runtime,
                (uint16_t)((9 << 10) | index), slots);
            if (count < 0 || count > 8) {
                fputs("FAIL: original F31 container read rejected\n", stderr);
                M11_GameView_Shutdown(&view);
                return 1;
            }
            residents += count;
        }
        printf("original F31 inventory: containers=%d residents=%d\n", containers, residents);
        for (int chestIndex = 0; chestIndex < containers; ++chestIndex) {
            uint16_t chest = (uint16_t)((9 << 10) | chestIndex);
            uint16_t slots[8];
            int x, y, w, h;
            uint8_t layout[10000];
            CSB_V1_FmtownsItemDecodeReceipt layoutReceipt;
            CSB_V1_F31InventorySlotRectangle rectangles[8];
            if (!csb_v1_fmtowns_graphics_copy_raw_item(profile->fmtowns_graphics_bytes,
                    profile->fmtowns_graphics_size, 696u, layout, sizeof(layout), &layoutReceipt) ||
                !csb_v1_media720_f0635_f31_chest_rectangles(layout,
                    layoutReceipt.stream_byte_count, 0, rectangles)) {
                fputs("FAIL: original F31 chest rectangle graph\n", stderr);
                M11_GameView_Shutdown(&view);
                return 1;
            }
            x = rectangles[0].x; y = rectangles[0].y;
            w = rectangles[0].width; h = rectangles[0].height;
            fprintf(stderr, "original F31 C537: %d,%d %dx%d\n", x, y, w, h);
            int count = csb_v1_runtime_read_container_slots(&profile->runtime, chest, slots);
            if (count == 0) continue;
            if (count <= 0 ||
                !csb_v1_runtime_write_inventory_slot_from_boot_profile_pc34(
                    view.csbBootProfile, 0, 1, chest) ||
                !csb_v1_runtime_write_leader_hand_from_boot_profile_pc34(
                    view.csbBootProfile, THING_NONE)) {
                fputs("FAIL: original F31 chest input setup\n", stderr);
                M11_GameView_Shutdown(&view);
                return 1;
            }
            /* ReDMCSB PANEL.C F0355 lines 2299-2305 owns G0423
             * separately from the GAMEBLOCK leader. Open the actual
             * champion inventory command before CHEST.C F0333; simply
             * setting inventoryPanelActive leaves G0423 unset and the next
             * runtime mirror correctly closes the invalid panel. */
            if (view.inventoryPanelActive &&
                view.dm1InventoryChampionOrdinal != 1)
                (void)M11_GameView_HandleInput(&view,
                    M12_MENU_INPUT_CHAMPION_1_INVENTORY);
            if (!view.inventoryPanelActive)
                (void)M11_GameView_HandleInput(&view,
                    M12_MENU_INPUT_CHAMPION_1_INVENTORY);
            if (!view.inventoryPanelActive ||
                view.dm1InventoryChampionOrdinal != 1 ||
                !DM1_V1_M11Runtime_OpenActionHandChestPc34Compat(&view)) {
                fputs("FAIL: original F31 champion inventory or chest input setup\n", stderr);
                M11_GameView_Shutdown(&view);
                return 1;
            }
            for (int slot = 0; slot < count; ++slot) {
            for (int mode = 0; mode < 2; ++mode) {
            view.presentationMode = mode ? M12_PRESENTATION_V21_UPSCALED : M12_PRESENTATION_V1_ORIGINAL;
            x = rectangles[slot].x; y = rectangles[slot].y;
            w = rectangles[slot].width; h = rectangles[slot].height;
            (void)M11_GameView_HandlePointer(&view, x + w / 2, 33 + y + h / 2, 1);
            (void)M11_GameView_HandlePointerButtonRelease(&view,
                x + w / 2, 33 + y + h / 2, DM1_V1_MOUSE_MASK_LEFT_PC34);
            if (DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(&view) != slots[slot]) {
                fprintf(stderr, "FAIL: F31 chest pickup got=%04x expected=%04x\n",
                    DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(&view), slots[slot]);
                M11_GameView_Shutdown(&view);
                return 1;
            }
            /* CHEST.C F0333/F0334 retains the hole until close. Returning
             * the object must empty the hand, not swap with its neighbour. */
            if (!DM1_V1_M11Runtime_OpenActionHandChestPc34Compat(&view)) return 1;
            (void)M11_GameView_HandlePointer(&view, x + w / 2, 33 + y + h / 2, 1);
            (void)M11_GameView_HandlePointerButtonRelease(&view,
                x + w / 2, 33 + y + h / 2, DM1_V1_MOUSE_MASK_LEFT_PC34);
            int canReturn = (csb_v1_runtime_object_allowed_slots_from_boot_profile_pc34(
                view.csbBootProfile, slots[slot]) & 0x0400u) != 0;
            if (DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(&view) !=
                    (canReturn ? THING_NONE : slots[slot])) {
                fprintf(stderr, "FAIL: F31 replacement chest=%d slot=%d hand=%04x\n",
                    chestIndex, slot, DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(&view));
                fprintf(stderr, "source allowed slots=%04x original=%04x\n",
                    csb_v1_runtime_object_allowed_slots_from_boot_profile_pc34(view.csbBootProfile, slots[slot]), slots[slot]);
                M11_GameView_Shutdown(&view);
                return 1;
            }
            if (!canReturn) {
                /* Original dungeons can pre-place oversized equipment in
                 * chests. F0302 still rejects inserting it (G0038=0x0400).
                 * Preserve that rejection, then reset this test placement. */
                DM1_V1_M11Runtime_CloseOpenChestPc34Compat(&view);
                DM1_V1_M11Runtime_ClearLeaderHandObjectPc34Compat(&view);
                if (!csb_v1_runtime_write_container_slots_from_boot_profile_pc34(
                        view.csbBootProfile, chest, slots) ||
                    !DM1_V1_M11Runtime_OpenActionHandChestPc34Compat(&view)) return 1;
            }
            }
            }
            DM1_V1_M11Runtime_CloseOpenChestPc34Compat(&view);
            {
                uint16_t after[8];
                if (csb_v1_runtime_read_container_slots(&profile->runtime, chest, after) != count ||
                    memcmp(after, slots, sizeof(after)) != 0) return 1;
            }
            /* CHEST.C F0333:30-38: switching G0426 closes the old panel
             * before initializing the next. Preserve both original lists
             * and the picked-up resident across this owner transition. */
            if (containers > 1) {
                uint16_t other = (uint16_t)((9 << 10) | ((chestIndex + 1) % containers));
                uint16_t otherBefore[8], otherAfter[8], after[8];
                int otherCount = csb_v1_runtime_read_container_slots(&profile->runtime, other, otherBefore);
                if (otherCount < 0 || !DM1_V1_M11Runtime_OpenActionHandChestPc34Compat(&view)) return 1;
                x = rectangles[0].x; y = rectangles[0].y;
                (void)M11_GameView_HandlePointer(&view, x + 8, 33 + y + 8, 1);
                (void)M11_GameView_HandlePointerButtonRelease(&view, x + 8, 33 + y + 8,
                    DM1_V1_MOUSE_MASK_LEFT_PC34);
                if (!csb_v1_runtime_write_inventory_slot_from_boot_profile_pc34(
                        view.csbBootProfile, 0, 1, other) ||
                    !DM1_V1_M11Runtime_OpenActionHandChestPc34Compat(&view) ||
                    DM1_V1_M11Runtime_GetOpenChestThingPc34Compat(&view) != other ||
                    DM1_V1_M11Runtime_GetLeaderHandThingPc34Compat(&view) != slots[0] ||
                    csb_v1_runtime_read_container_slots(&profile->runtime, chest, after) != count - 1 ||
                    memcmp(after, slots + 1, (size_t)(count - 1) * sizeof(slots[0])) != 0) {
                    fputs("FAIL: F31 chest owner switch lost original contents\n", stderr);
                    M11_GameView_Shutdown(&view);
                    return 1;
                }
                DM1_V1_M11Runtime_CloseOpenChestPc34Compat(&view);
                if (csb_v1_runtime_read_container_slots(&profile->runtime, other, otherAfter) != otherCount ||
                    memcmp(otherBefore, otherAfter, sizeof(otherAfter)) != 0) return 1;
                DM1_V1_M11Runtime_ClearLeaderHandObjectPc34Compat(&view);
                if (!csb_v1_runtime_write_container_slots_from_boot_profile_pc34(
                        view.csbBootProfile, chest, slots)) return 1;
            }
        }
    }
    M11_GameView_Shutdown(&view);
    return 0;
}
