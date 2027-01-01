#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "csb_v1_csbwin_layout_0232.h"
#include "csb_v1_csbwin_objdesc_022f.h"
#include "csb_v1_csbwin_planar_bitmap.h"
#include "csb_v1_csbwin_viewport_graphics_map.h"
#include "csb_v1_graphics_atari_st_loader_pc34_compat.h"
#include "csb_v1_boot.h"
#include "asset_loader_m11.h"

static int failures;

typedef struct {
    uint8_t pixels[33][128 * 128];
    int widths[33];
    int heights[33];
    int deny_graphic;
} TestHudSource0232;

typedef struct {
    const char *graphics_dat_path;
    uint8_t *pixels[33];
    int widths[33];
    int heights[33];
} RealHudSource0232;

#define CHECK(expr) do { \
    if (!(expr)) { \
        fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #expr); \
        ++failures; \
    } \
} while (0)

static void put_be16(uint8_t *bytes, size_t offset, int value)
{
    bytes[offset] = (uint8_t)((unsigned)value >> 8);
    bytes[offset + 1u] = (uint8_t)value;
}

static void put_rect(uint8_t *bytes, size_t offset,
                     int x1, int x2, int y1, int y2)
{
    put_be16(bytes, offset, x1);
    put_be16(bytes, offset + 2u, x2);
    put_be16(bytes, offset + 4u, y1);
    put_be16(bytes, offset + 6u, y2);
}

static int write_standard_graphics_dat(const char *path, const uint8_t *graphic)
{
    FILE *file = fopen(path, "wb");
    uint8_t word[2];
    int index;

    if (!file) return 0;
    put_be16(word, 0u, 563);
    if (fwrite(word, 1, sizeof(word), file) != sizeof(word)) goto failed;
    for (index = 0; index < 563; ++index) {
        put_be16(word, 0u, index == 0x232 ?
                 CSB_V1_CSBWIN_LAYOUT_0232_DECODED_SIZE : 0);
        if (fwrite(word, 1, sizeof(word), file) != sizeof(word)) goto failed;
    }
    for (index = 0; index < 563; ++index) {
        put_be16(word, 0u, index == 0x232 ?
                 CSB_V1_CSBWIN_LAYOUT_0232_DECODED_SIZE : 0);
        if (fwrite(word, 1, sizeof(word), file) != sizeof(word)) goto failed;
    }
    if (fwrite(graphic, 1, CSB_V1_CSBWIN_LAYOUT_0232_DECODED_SIZE, file) !=
        CSB_V1_CSBWIN_LAYOUT_0232_DECODED_SIZE) goto failed;
    fclose(file);
    return 1;
failed:
    fclose(file);
    return 0;
}

/* PC3.4 and Atari/CSBWin packages both commonly call this file
 * GRAPHICS.DAT.  The optional real-data lane is specifically for CSBWin's
 * big-endian 563-entry catalog; silently treating a PC package as that
 * catalog gives misleading failures when a broad data-root environment
 * variable is exported. */
static int is_csbwin_graphics_dat(const char *path)
{
    CSB_AtariStLoader loader;
    int valid;

    if (!path || !path[0]) return 0;
    csb_atari_st_graphics_loader_init(&loader);
    valid = csb_atari_st_graphics_loader_open(&loader, path) &&
        loader.item_count == 563u &&
        loader.items[0x232u].decompressed_size ==
            CSB_V1_CSBWIN_LAYOUT_0232_DECODED_SIZE;
    csb_atari_st_graphics_loader_close(&loader);
    return valid;
}

static void check_real_layout(const char *path)
{
    CSB_V1_CSBWinLayout0232 layout;
    size_t index;

    if (!path || !path[0]) return;
    CHECK(csb_v1_csbwin_layout_0232_read_graphics_dat(path, &layout));
    if (!layout.valid) return;
    /* DATA.C G0021 Atari ST tables. Check every color, including each
     * row boundary, against the independently documented source. */
    static const uint16_t atari_palettes[6][16] = {
        {0x000, 0x333, 0x444, 0x310, 0x066, 0x420, 0x040, 0x060, 0x700, 0x750, 0x643, 0x770, 0x222, 0x555, 0x007, 0x777},
        {0x000, 0x222, 0x333, 0x310, 0x066, 0x410, 0x030, 0x050, 0x600, 0x640, 0x532, 0x760, 0x111, 0x444, 0x006, 0x666},
        {0x000, 0x111, 0x222, 0x210, 0x066, 0x310, 0x020, 0x040, 0x500, 0x530, 0x421, 0x750, 0x000, 0x333, 0x005, 0x555},
        {0x000, 0x000, 0x111, 0x100, 0x066, 0x210, 0x010, 0x030, 0x400, 0x420, 0x310, 0x640, 0x000, 0x222, 0x004, 0x444},
        {0x000, 0x000, 0x000, 0x000, 0x066, 0x100, 0x000, 0x020, 0x300, 0x310, 0x200, 0x530, 0x000, 0x111, 0x003, 0x333},
        {0x000, 0x000, 0x000, 0x000, 0x066, 0x000, 0x000, 0x010, 0x200, 0x200, 0x100, 0x320, 0x000, 0x000, 0x002, 0x222},
    };
    for (index = 0; index < 6u; ++index) {
        CHECK(memcmp(layout.viewport_palettes[index], atari_palettes[index],
                     sizeof(atari_palettes[index])) == 0);
    }
    for (index = 0; index < 4u; ++index) {
        CHECK(csb_v1_csbwin_layout_0232_rect_is_screen_valid(
            &layout.party_direction[index]));
    }
    CHECK(csb_v1_csbwin_layout_0232_rect_is_screen_valid(&layout.eye_box));
    CHECK(csb_v1_csbwin_layout_0232_rect_is_screen_valid(&layout.mouth_box));
    /* Authentic C232 frames are C017-local. G0449 A20 accepts only
     * the inner 16x16 pixels after the viewport is placed at (48,33). */
    {
        int command = -1;
        CHECK(layout.eye_box.x1 == 11 && layout.eye_box.y1 == 12 &&
              layout.mouth_box.x1 == 55 && layout.mouth_box.y1 == 12);
        CHECK(csb_v1_csbwin_layout_0232_inventory_face_at_point(
            &layout, 48, 33, 60, 46, &command) && command == 71);
        CHECK(csb_v1_csbwin_layout_0232_inventory_face_at_point(
            &layout, 48, 33, 75, 61, &command) && command == 71);
        CHECK(csb_v1_csbwin_layout_0232_inventory_face_at_point(
            &layout, 48, 33, 104, 46, &command) && command == 70);
        CHECK(csb_v1_csbwin_layout_0232_inventory_face_at_point(
            &layout, 48, 33, 119, 61, &command) && command == 70);
        CHECK(!csb_v1_csbwin_layout_0232_inventory_face_at_point(
            &layout, 48, 33, 64, 20, &command) && command == 0);
        CHECK(!csb_v1_csbwin_layout_0232_inventory_face_at_point(
            &layout, 48, 33, 103, 45, &command) && command == 0);
        CHECK(!csb_v1_csbwin_layout_0232_inventory_face_at_point(
            &layout, 48, 33, 120, 62, &command) && command == 0);
    }
    CHECK(csb_v1_csbwin_layout_0232_rect_is_screen_valid(&layout.poison_box));
    CHECK(csb_v1_csbwin_layout_0232_rect_is_screen_valid(
        &layout.food_water_box));
    CHECK(csb_v1_csbwin_layout_0232_rect_is_screen_valid(
        &layout.movement_box));
    CHECK(csb_v1_csbwin_layout_0232_rect_is_screen_valid(&layout.magic_box));
    /* COMMAND.C G0449 A20 uses the 16x16 icon pixels, without
     * F0619's visual border. C232 stores viewport-relative coordinates. */
    static const int xy[30][2] = {
        {6,53},{62,53},{34,26},{34,46},{34,66},{34,86},{6,90},
        {79,73},{62,90},{79,90},{6,33},{6,73},{62,73},{66,33},
        {83,16},{100,16},{117,16},{134,16},{151,16},{168,16},
        {185,16},{202,16},{83,33},{100,33},{117,33},{134,33},
        {151,33},{168,33},{185,33},{202,33}
    };
    {
        uint16_t slot;
        for (int i = 0; i < 30; ++i) {
            const int x = 48 + xy[i][0], y = 33 + xy[i][1];
            for (int dy = 0; dy < 16; ++dy)
                for (int dx = 0; dx < 16; ++dx)
                    CHECK(csb_v1_csbwin_layout_0232_inventory_slot_at_point(
                        &layout, 48, 33, x + dx, y + dy, &slot) && slot == i);
        }
        CHECK(!csb_v1_csbwin_layout_0232_inventory_slot_at_point(
            &layout, 48, 33, 53, 94, &slot));
        CHECK(!csb_v1_csbwin_layout_0232_inventory_slot_at_point(
            &layout, 48, 33, 70, 94, &slot));
    }
    CHECK(layout.default_graphic_list[0] != 0u);
    CHECK(layout.default_graphic_list[
        CSB_V1_CSBWIN_LAYOUT_0232_DEFAULT_GRAPHIC_COUNT - 1u] != 0u);
}

/* CSBWin CSB.h::OBJDESC and CSBCode.cpp::ReadTablesFromGraphicsFile prove
 * item 0x22f's 180 six-byte records. Compare the public read-only decoder
 * directly to the bytes expanded from the operator-supplied Atari media so
 * this test cannot accidentally validate a PC fallback or host struct layout. */
static void check_real_objdesc(const char *path)
{
    CSB_V1_CSBWinObjectDescriptionTable022f table;
    CSB_AtariStLoader loader;
    uint8_t *bytes = NULL;
    size_t index;

    if (!path || !path[0]) return;
    memset(&table, 0, sizeof(table));
    CHECK(csb_v1_csbwin_objdesc_022f_read_graphics_dat(path, &table));
    if (!table.valid) return;
    csb_atari_st_graphics_loader_init(&loader);
    CHECK(csb_atari_st_graphics_loader_open(&loader, path));
    if (loader.item_count != 563u ||
        loader.items[CSB_V1_CSBWIN_OBJDESC_022F_ITEM_INDEX].decompressed_size !=
            CSB_V1_CSBWIN_OBJDESC_022F_DECODED_SIZE) {
        csb_atari_st_graphics_loader_close(&loader);
        return;
    }
    bytes = (uint8_t *)malloc(CSB_V1_CSBWIN_OBJDESC_022F_DECODED_SIZE);
    CHECK(bytes != NULL);
    if (bytes) {
        CHECK(csb_atari_st_graphics_loader_read_item(
            &loader, CSB_V1_CSBWIN_OBJDESC_022F_ITEM_INDEX, bytes,
            CSB_V1_CSBWIN_OBJDESC_022F_DECODED_SIZE) ==
            (int)CSB_V1_CSBWIN_OBJDESC_022F_DECODED_SIZE);
        for (index = 0u; index < CSB_V1_CSBWIN_OBJDESC_022F_COUNT; ++index) {
            const uint8_t *record = bytes +
                CSB_V1_CSBWIN_OBJDESC_022F_TABLE_OFFSET + index *
                CSB_V1_CSBWIN_OBJDESC_022F_RECORD_SIZE;
            CHECK(table.entries[index].object_type ==
                  (int16_t)(((uint16_t)record[0] << 8) | record[1]));
            CHECK(table.entries[index].graphic_class == record[2]);
            CHECK(table.entries[index].attack_class == (int8_t)record[3]);
            CHECK(table.entries[index].carry_locations ==
                  (uint16_t)(((uint16_t)record[4] << 8) | record[5]));
        }
    }
    free(bytes);
    csb_atari_st_graphics_loader_close(&loader);
}

static void check_floor_decoration_source_stride(void)
{
    CSB_V1_CSBWinFloorDecorationDraw draw;
    uint8_t source[32u * 4u];
    uint8_t frame[16u * 2u];
    unsigned i;
    for (i = 0u; i < sizeof(source); ++i)
        source[i] = (uint8_t)(((i % 16u) + (i / 16u) * 3u) % 10u);
    memset(&draw, 0, sizeof(draw));
    draw.valid = 1;
    draw.projection.x2 = 15u;
    draw.projection.y2 = 1u;
    draw.projection.source_stride = 8u;
    draw.projection.source_height = 2u;
    for (int mirror = 0; mirror <= 1; ++mirror) {
        draw.mirrored = mirror;
        memset(frame, 0xee, sizeof(frame));
        CHECK(csb_v1_csbwin_viewport_floor_decoration_blit(
            &draw, source, 32u, 4u, 10u, frame, 16, 2));
        for (i = 0u; i < sizeof(frame); ++i) {
            unsigned x = i % 16u;
            unsigned src = (i / 16u) * 16u + (mirror ? 15u - x : x);
            CHECK(frame[i] == source[src]);
        }
    }
}

static void check_atari_door_ornament_coordinate_sets(void)
{
    /* ReDMCSB DUNVIEW.C:917-929, MEDIA009 G0196. */
    static const uint8_t expected[12] = {0, 1, 1, 1, 0, 2, 3, 1, 2, 2, 1, 1};
    uint8_t raw[84] = {0};
    CSB_V1_DungeonData dungeon;
    CSB_V1_AtariDoorOrnamentPlan plan;
    memset(&dungeon, 0, sizeof(dungeon));
    dungeon.raw_data = raw;
    dungeon.raw_size = sizeof(raw);
    dungeon.square_bytes = 1;
    dungeon.level_count = 1;
    dungeon.level_offsets[0] = 60;
    dungeon.level_widths[0] = 12;
    dungeon.level_heights[0] = 1;
    raw[56] = 12;
    for (unsigned i = 0; i < 12; ++i) raw[72 + i] = (uint8_t)i;
    for (unsigned i = 0; i < 12; ++i) {
        for (unsigned depth = 0; depth < 3; ++depth) {
            CHECK(csb_v1_csbwin_atari_door_ornament_plan(
                &dungeon, 0, (uint16_t)((i + 1u) << 1), 4u,
                (uint8_t)depth, 0u, &plan));
            CHECK(plan.graphic_index == 303u + i &&
                  plan.coordinate_set == expected[i] && plan.depth == depth);
        }
    }
}

static void check_atari_door_window_plan(void)
{
    CSB_V1_AtariDoorOrnamentPlan plan;
    memset(&plan, 0xff, sizeof(plan));
    CHECK(!csb_v1_csbwin_atari_door_window_plan(1, 1u, NULL));
    CHECK(!csb_v1_csbwin_atari_door_window_plan(0, 1u, &plan));
    CHECK(!plan.graphic_index && !plan.coordinate_set && !plan.depth);
    CHECK(!csb_v1_csbwin_atari_door_window_plan(1, 0u, &plan));
    CHECK(csb_v1_csbwin_atari_door_window_plan(1, 1u, &plan));
    CHECK(plan.graphic_index == 302u && plan.coordinate_set == 1u &&
          plan.depth == 0u);
}

static void check_atari_door_ornaments(const char *graphics_path,
                                      const char *dungeon_path)
{
    CSB_V1_DungeonData dungeon;
    CSB_V1_AtariDoorOrnamentPlan plan;
    M11_AssetLoader loader;
    uint8_t panel[96u * 88u];
    const M11_AssetSlot *asset;
    unsigned depth, x, y;
    if (!graphics_path || !dungeon_path) return;
    memset(&dungeon, 0, sizeof(dungeon));
    CHECK(csb_v1_dungeon_load_from_file(&dungeon, dungeon_path) == 0);
    if (!dungeon.raw_data) return;
    CHECK(M11_AssetLoader_InitCsbAtariStFromFile(&loader, graphics_path));
    /* Authentic CSB ST map 0 has one door TOC entry, global 0.
     * Its ordinal is stored in DOOR bits 1..4. */
    for (depth = 0u; depth < 3u; ++depth) {
        CHECK(csb_v1_csbwin_atari_door_ornament_plan(
            &dungeon, 0, 2u, 4u, (uint8_t)depth, 0u, &plan));
        CHECK(plan.graphic_index == 303u && plan.coordinate_set == 0u &&
              plan.depth == depth);
        CHECK(!csb_v1_csbwin_atari_door_ornament_plan(
            &dungeon, 0, 0u, 4u, (uint8_t)depth, 0u, &plan));
        CHECK(!csb_v1_csbwin_atari_door_ornament_plan(
            &dungeon, 0, 4u, 4u, (uint8_t)depth, 0u, &plan));
        CHECK(csb_v1_csbwin_atari_door_ornament_plan(
            &dungeon, 0, 2u, 5u, (uint8_t)depth, 1u, &plan));
        CHECK(plan.graphic_index == 301u && plan.coordinate_set == 1u);
    }
    asset = M11_AssetLoader_Load(&loader, 303u);
    CHECK(asset && asset->width == 32u && asset->height == 19u);
    if (asset && asset->pixels && asset->width == 32u && asset->height == 19u) {
        const unsigned char *source = asset->pixels;
        CHECK(csb_v1_csbwin_atari_door_ornament_plan(&dungeon, 0, 2u, 4u, 0u, 0u, &plan));
        memset(panel, 0x0e, sizeof(panel));
        CHECK(csb_v1_csbwin_atari_door_ornament_composite(
            &plan, source, 32u, 19u, panel, 96u, 88u));
        for (y = 0u; y < 88u; ++y) for (x = 0u; x < 96u; ++x) {
            uint8_t expected = 14u;
            if (x >= 32u && x < 64u && y >= 13u && y < 32u) {
                uint8_t color = source[(y - 13u) * 32u + x - 32u];
                if (color != 9u) expected = color;
            }
            CHECK(panel[y * 96u + x] == expected);
        }
        /* D3 uses F0129's source-centre sampling and G0200 palette.
         * First sample at floor((source/destination)/2) in each axis. */
        CHECK(csb_v1_csbwin_atari_door_ornament_plan(&dungeon, 0, 2u, 4u, 2u, 0u, &plan));
        memset(panel, 14, sizeof(panel));
        CHECK(csb_v1_csbwin_atari_door_ornament_composite(
            &plan, source, 32u, 19u, panel, 48u, 41u));
        {
            static const uint8_t palette[16] = {0,12,1,3,4,3,0,6,3,9,10,11,0,2,0,13};
            for (y = 0u; y < 10u; ++y) for (x = 0u; x < 15u; ++x) {
                unsigned rx = ((1024u * 32u) / 15u) << 6u;
                unsigned ry = ((1024u * 19u) / 10u) << 6u;
                unsigned sx = (((rx >> 1u) + 32767u) + x * rx) >> 16u;
                unsigned sy = (((ry >> 1u) + 32767u) + y * ry) >> 16u;
                uint8_t color = palette[source[sy * 32u + sx]];
                CHECK(panel[(8u + y) * 48u + 17u + x] == (color == 9u ? 14u : color));
            }
        }
    }
    asset = M11_AssetLoader_Load(&loader, 301u);
    CHECK(asset && asset->pixels && asset->width == 96u && asset->height == 88u);
    if (asset && asset->pixels && asset->width == 96u && asset->height == 88u) {
        CHECK(csb_v1_csbwin_atari_door_ornament_plan(&dungeon, 0, 0u, 5u, 0u, 1u, &plan));
        memset(panel, 14, sizeof(panel));
        CHECK(csb_v1_csbwin_atari_door_ornament_composite(
            &plan, asset->pixels, 96u, 88u, panel, 96u, 88u));
        for (y = 0u; y < 88u; ++y) for (x = 0u; x < 96u; ++x) {
            uint8_t color = asset->pixels[y * 96u + x];
            CHECK(panel[y * 96u + x] == (color == 9u ? 14u : color));
        }
    }
    M11_AssetLoader_Shutdown(&loader);
    csb_v1_dungeon_free(&dungeon);
}

static void check_real_floor_decoration_pixels(
    M11_AssetLoader *asset_loader,
    const CSB_V1_CSBWinFloorDecorationDraw *draw,
    unsigned *resolved_count, unsigned *opaque_count)
{
    const M11_AssetSlot *asset;
    uint8_t frame[320u * 200u];
    unsigned opaque_pixels = 0u;
    unsigned changed_pixels = 0u;
    unsigned y;

    CHECK(draw && draw->valid && draw->graphic_index >= 241u &&
          draw->projection.source_stride != 0u &&
          draw->projection.source_height != 0u);
    if (!draw || !draw->valid) return;
    asset = M11_AssetLoader_Load(asset_loader, draw->graphic_index);
    CHECK(asset && asset->loaded && asset->pixels);
    if (!asset || !asset->loaded || !asset->pixels) return;
    memset(frame, 0xee, sizeof(frame));
    if (!csb_v1_csbwin_viewport_floor_decoration_blit(
            draw, asset->pixels, asset->width, asset->height,
            10u, frame, 320, 200)) {
        fprintf(stderr,
                "F0108 blit rejected graphic=%u source=%ux%u stride=%u height=%u zone=%u,%u-%u,%u mirror=%d\n",
                draw->graphic_index, asset->width, asset->height,
                draw->projection.source_stride,
                draw->projection.source_height,
                draw->projection.x1, draw->projection.y1,
                draw->projection.x2, draw->projection.y2, draw->mirrored);
        CHECK(0);
    }
    /* ReDMCSB DUNVIEW.C F0108 passes G0206's byte width to
     * F0132, which advances the source by that width on every scanline.
     * The native record may have a larger decoded extent. */
    if (asset->width > (unsigned)draw->projection.source_stride * 2u &&
        (asset->width % 16u) == 0u &&
        ((unsigned)draw->projection.source_stride * 2u % 16u) == 0u) {
        unsigned yy, xx;
        unsigned width = (unsigned)draw->projection.source_stride * 2u;
        for (yy = 0; yy < draw->projection.source_height; ++yy) {
            for (xx = 0; xx < width; ++xx) {
                unsigned sx = draw->mirrored ? width - 1u - xx : xx;
                unsigned char expected = asset->pixels[yy * width + sx];
                unsigned char actual = frame[(draw->projection.y1 + yy) * 320u +
                                             draw->projection.x1 + xx];
                CHECK(actual == (expected == 10u ? 0xeeu : expected));
            }
        }
    }
    ++*resolved_count;
    for (y = 0u; y < 200u; ++y) {
        unsigned x;
        for (x = 0u; x < 320u; ++x) {
            const int inside = x >= draw->projection.x1 &&
                x <= draw->projection.x2 && y >= draw->projection.y1 &&
                y <= draw->projection.y2;
            if (!inside) {
                CHECK(frame[y * 320u + x] == 0xeeu);
            } else if (frame[y * 320u + x] != 0xeeu) {
                ++changed_pixels;
            }
        }
    }
    for (y = 0u; y < (unsigned)asset->width * asset->height; ++y) {
        if (asset->pixels[y] != 10u) ++opaque_pixels;
    }
    if (opaque_pixels != 0u) {
        ++*opaque_count;
        /* ReDMCSB's far-centre footprint crop can be transparent while its
         * larger backing graphic contains the other perspective marks. */
        if (draw->graphic_index >= 247u) CHECK(changed_pixels != 0u);
    }
}

static void check_real_floor_decorations(const char *graphics_path,
                                         const char *dungeon_path)
{
    CSB_V1_CSBWinViewportLayout022e layout;
    CSB_V1_DungeonData dungeon;
    M11_AssetLoader asset_loader;
    int level;
    unsigned resolved_count = 0u;
    unsigned opaque_count = 0u;

    if (!graphics_path || !graphics_path[0] || !dungeon_path || !dungeon_path[0])
        return;
    memset(&dungeon, 0, sizeof(dungeon));
    CHECK(csb_v1_csbwin_viewport_layout_022e_read_graphics_dat(
        graphics_path, &layout));
    CHECK(csb_v1_dungeon_load_from_file(&dungeon, dungeon_path) == 0);
    if (!layout.valid || dungeon.square_bytes != 1 ||
        !M11_AssetLoader_InitCsbAtariStFromFile(
            &asset_loader, graphics_path)) {
        csb_v1_dungeon_free(&dungeon);
        return;
    }
    for (level = 0; level < dungeon.level_count; ++level) {
        int ordinal;
        for (ordinal = 1; ordinal <= dungeon.map_floor_ornament_count[level];
             ++ordinal) {
            uint8_t relative_cell;
            CSB_V1_CSBWinFloorDecorationDraw draw;
            for (relative_cell = 0u; relative_cell < 9u; ++relative_cell) {
                CHECK(csb_v1_csbwin_viewport_floor_decoration_draw_atari_st(
                    &layout, &dungeon, level, (uint16_t)ordinal,
                    relative_cell, &draw));
                if (draw.valid) check_real_floor_decoration_pixels(
                    &asset_loader, &draw, &resolved_count, &opaque_count);
            }
        }
    }
    /* Some authentic CSB files contain no map-local floor-ornament TOC even
     * though their original Atari graphics bank still owns F0108's complete
     * type/position matrix. Exercise G0195 coordinate set 0 and G0191's nine
     * source bitmap increments with the real decoded Atari art. */
    if (resolved_count == 0u) {
        uint8_t relative_cell;
        for (relative_cell = 0u; relative_cell < 9u; ++relative_cell) {
            CSB_V1_CSBWinFloorDecorationDraw draw;
            memset(&draw, 0, sizeof(draw));
            draw.valid = 1;
            draw.graphic_index = (uint16_t)(247u +
                layout.relative_cell_graphic_increment[relative_cell]);
            draw.mirrored = relative_cell == 2u || relative_cell == 5u ||
                            relative_cell == 8u;
            draw.projection = layout.floor_decoration_descriptors[0][relative_cell];
            check_real_floor_decoration_pixels(
                &asset_loader, &draw, &resolved_count, &opaque_count);
        }
    }
    if (dungeon.level_count > 0) {
        const int saved_count = dungeon.map_floor_ornament_count[0];
        const uint8_t saved_toc = dungeon.map_floor_ornament_indices[0][0];
        static const uint8_t cells[] = {0u, 2u};
        size_t cell_index;
        /* G0195's Atari CSB mapping must keep TOC entry 1 on coordinate set 0.
         * Its D3L and D3R source art both resolve to graphic 253; D3R mirrors. */
        dungeon.map_floor_ornament_count[0] = 1;
        dungeon.map_floor_ornament_indices[0][0] = 1u;
        for (cell_index = 0u; cell_index < sizeof(cells); ++cell_index) {
            CSB_V1_CSBWinFloorDecorationDraw draw;
            const uint8_t cell = cells[cell_index];
            CHECK(csb_v1_csbwin_viewport_floor_decoration_draw_atari_st(
                &layout, &dungeon, 0, 1u, cell, &draw));
            CHECK(draw.valid && draw.graphic_index == 253u &&
                  draw.mirrored == (cell == 2u) &&
                  memcmp(&draw.projection,
                         &layout.floor_decoration_descriptors[0][cell],
                         sizeof(draw.projection)) == 0);
            if (draw.valid) check_real_floor_decoration_pixels(
                &asset_loader, &draw, &resolved_count, &opaque_count);
        }
        /* Atari C558 G0195[4]=2, G0191[D2C]=3. F0108 draws C274. */
        {
            CSB_V1_CSBWinFloorDecorationDraw draw;
            dungeon.map_floor_ornament_indices[0][0] = 4u;
            CHECK(csb_v1_csbwin_viewport_floor_decoration_draw_atari_st(
                &layout, &dungeon, 0, 1u, 4u, &draw));
            CHECK(draw.valid && draw.graphic_index == 274u && !draw.mirrored &&
                  draw.projection.x1 == 96u && draw.projection.x2 == 127u &&
                  draw.projection.y1 == 80u && draw.projection.y2 == 85u &&
                  draw.projection.source_stride == 16u &&
                  draw.projection.source_height == 6u);
            if (draw.valid) check_real_floor_decoration_pixels(
                &asset_loader, &draw, &resolved_count, &opaque_count);
        }
        /* STARTUP2.C prepares the dedicated Atari footprint bank 241-246
         * with G0206 set 1. Its source dimensions must match the decoded
         * native graphics, including the mirrored right-hand views. */
        {
            uint8_t relative_cell;
            for (relative_cell = 0u; relative_cell < 9u; ++relative_cell) {
                CSB_V1_CSBWinFloorDecorationDraw draw;
                const M11_AssetSlot *asset;
                CHECK(csb_v1_csbwin_viewport_floor_footprints_draw_atari_st(
                    &layout, relative_cell, 0, &draw));
                CHECK(draw.valid && draw.graphic_index ==
                      241u + layout.relative_cell_graphic_increment[
                          relative_cell] &&
                      draw.mirrored == (relative_cell % 3u == 2u));
                if (draw.valid) {
                    asset = M11_AssetLoader_Load(&asset_loader, draw.graphic_index);
                    CHECK(asset && asset->loaded &&
                          asset->width == draw.projection.source_stride * 2u &&
                          asset->height == draw.projection.source_height);
                    check_real_floor_decoration_pixels(
                        &asset_loader, &draw, &resolved_count, &opaque_count);
                }
            }
        }
        dungeon.map_floor_ornament_count[0] = saved_count;
        dungeon.map_floor_ornament_indices[0][0] = saved_toc;
    }
    CHECK(resolved_count > 0u);
    CHECK(opaque_count > 0u);
    if (resolved_count != 0u) {
        printf("CSB Atari F0108 real-media draws=%u opaque=%u\n",
               resolved_count, opaque_count);
    }
    M11_AssetLoader_Shutdown(&asset_loader);
    csb_v1_dungeon_free(&dungeon);
}

static void check_footprint_window(void)
{
    CSB_V1_BootProfile profile;
    CSB_V1_DungeonData dungeon;
    uint8_t map[25];
    DM1_V1_NeedsScentPc34Compat *scent;

    memset(&profile, 0, sizeof(profile));
    memset(&dungeon, 0, sizeof(dungeon));
    memset(map, (uint8_t)(DUNGEON_ELEMENT_CORRIDOR << 5), sizeof(map));
    dungeon.level_count = 1;
    dungeon.square_bytes = 1;
    dungeon.level_widths[0] = 5;
    dungeon.level_heights[0] = 5;
    dungeon.level_offsets[0] = 0;
    dungeon.raw_size = (int)sizeof(map);
    dungeon.raw_data = map;
    profile.runtime.dungeon_handle = &dungeon;
    profile.runtime.current_level = 0;
    profile.runtime.party_x = 2;
    profile.runtime.party_y = 2;
    profile.runtime.party_dir = 0;
    profile.runtime.pc34_party_scents.count = 1u;
    profile.runtime.pc34_party_scents.firstScentIndex = 0u;
    profile.runtime.pc34_party_scents.lastScentIndex = 1u;
    scent = &profile.runtime.pc34_party_scents.entries[0];
    scent->mapX = 2u;
    scent->mapY = 1u;
    scent->mapIndex = 0u;
    CHECK(csb_v1_boot_floor_footprints_visible_pc34(&profile, 1, 0));
    profile.runtime.pc34_party_scents.lastScentIndex = 0u;
    CHECK(!csb_v1_boot_floor_footprints_visible_pc34(&profile, 1, 0));

    profile.runtime.pc34_party_scents.lastScentIndex = 1u;
    map[2u * 5u + 1u] = (uint8_t)(DUNGEON_ELEMENT_DOOR << 5);
    CHECK(csb_v1_boot_floor_footprints_visible_pc34(&profile, 1, 0));
    map[2u * 5u + 1u] = (uint8_t)((DUNGEON_ELEMENT_PIT << 5) | 0x08u);
    CHECK(!csb_v1_boot_floor_footprints_visible_pc34(&profile, 1, 0));
    map[2u * 5u + 1u] |= 0x01u; /* Open imaginary pits allow footprints. */
    CHECK(csb_v1_boot_floor_footprints_visible_pc34(&profile, 1, 0));
    map[2u * 5u + 1u] = (uint8_t)(DUNGEON_ELEMENT_STAIRS << 5);
    CHECK(!csb_v1_boot_floor_footprints_visible_pc34(&profile, 1, 0));
    map[2u * 5u + 1u] = (uint8_t)((DUNGEON_ELEMENT_FAKEWALL << 5) | 0x04u);
    /* F0172 falls through T0172029, which unconditionally allows
     * footprints even when the random-ornament bit is clear. */
    CHECK(csb_v1_boot_floor_footprints_visible_pc34(&profile, 1, 0));
    map[2u * 5u + 1u] |= 0x08u;
    CHECK(csb_v1_boot_floor_footprints_visible_pc34(&profile, 1, 0));
    map[2u * 5u + 1u] &= (uint8_t)~0x04u;
    CHECK(!csb_v1_boot_floor_footprints_visible_pc34(&profile, 1, 0));
}

static void check_real_false_wall_material(const char *dungeon_path)
{
    CSB_V1_DungeonData dungeon;
    int level;
    int hidden_count = 0;

    if (!dungeon_path || !dungeon_path[0]) return;
    memset(&dungeon, 0, sizeof(dungeon));
    CHECK(csb_v1_dungeon_load_from_file(&dungeon, dungeon_path) == 0);
    if (dungeon.square_bytes != 1) {
        csb_v1_dungeon_free(&dungeon);
        return;
    }
    for (level = 0; level < dungeon.level_count; ++level) {
        int x;
        for (x = 0; x < dungeon.level_widths[level]; ++x) {
            int y;
            for (y = 0; y < dungeon.level_heights[level]; ++y) {
                int raw = csb_v1_dungeon_f0151_get_square_pc34(
                    &dungeon, level, x, y);
                if (raw < 0 || ((unsigned int)raw >> 5) != 6u) continue;
                if ((raw & 0x04) == 0) {
                    ++hidden_count;
                    CHECK(csb_v1_csbwin_viewport_square_uses_stone_material(
                        (uint8_t)raw));
                } else {
                    CHECK(!csb_v1_csbwin_viewport_square_uses_stone_material(
                        (uint8_t)raw));
                }
            }
        }
    }
    /* The supplied original ST dungeon contains hidden false walls. Its
     * initial-state bytes need not contain a revealed one: that state is a
     * timer/DSA mutation, so pin its documented byte form directly rather
     * than manufacture a save file. */
    CHECK(hidden_count > 0);
    CHECK(!csb_v1_csbwin_viewport_square_uses_stone_material(0xc4u));
    csb_v1_dungeon_free(&dungeon);
}

static int resolve_test_hud_source(void *user_data, uint16_t graphic_index,
                                   const uint8_t **out_pixels,
                                   int *out_width, int *out_height)
{
    TestHudSource0232 *source = (TestHudSource0232 *)user_data;

    if (!source || graphic_index >= 33u ||
        source->deny_graphic == (int)graphic_index ||
        source->widths[graphic_index] <= 0 ||
        source->heights[graphic_index] <= 0) return 0;
    *out_pixels = source->pixels[graphic_index];
    *out_width = source->widths[graphic_index];
    *out_height = source->heights[graphic_index];
    return 1;
}

static void check_hud_composition(const CSB_V1_CSBWinHudMaterialPlan0232 *plan)
{
    TestHudSource0232 source;
    CSB_V1_CSBWinHudCompositionReceipt0232 receipt;
    uint8_t frame[320 * 200];
    uint8_t unchanged[320 * 200];
    size_t index;

    memset(&source, 0, sizeof(source));
    memset(frame, 0xa5, sizeof(frame));
    for (index = 0; index < plan->count; ++index) {
        const CSB_V1_CSBWinHudMaterial0232 *entry = &plan->entries[index];
        size_t pixel_count;
        source.widths[entry->graphic_index] = 128;
        source.heights[entry->graphic_index] = 128;
        pixel_count = (size_t)source.widths[entry->graphic_index] *
            source.heights[entry->graphic_index];
        memset(source.pixels[entry->graphic_index],
               (int)(0x20u + entry->graphic_index), pixel_count);
    }
    CHECK(csb_v1_csbwin_layout_0232_compose_hud(
        plan, resolve_test_hud_source, &source, frame, sizeof(frame), &receipt));
    CHECK(receipt.valid && receipt.material_count == plan->count &&
          receipt.source_hash != 0u && receipt.composed_hash != 0u);
    CHECK(frame[30u * 320u + 10u] == 0xa5u);
    CHECK(frame[160u * 320u + 216u] == 9u + 0x20u);
    /* C232 food/water/poison rectangles are F0345 inventory content, not
     * static F0128 HUD material. The original viewport at this point stays
     * untouched in that area. */
    CHECK(frame[69u * 320u + 110u] == 0xa5u);
    CHECK(frame[0] == 0xa5u);

    memcpy(unchanged, frame, sizeof(frame));
    source.deny_graphic = 13;
    memset(&receipt, 0, sizeof(receipt));
    CHECK(!csb_v1_csbwin_layout_0232_compose_hud(
        plan, resolve_test_hud_source, &source, frame, sizeof(frame), &receipt));
    CHECK(!receipt.valid && !memcmp(frame, unchanged, sizeof(frame)));
}

static int resolve_real_hud_source(void *user_data, uint16_t graphic_index,
                                   const uint8_t **out_pixels,
                                   int *out_width, int *out_height)
{
    RealHudSource0232 *source = (RealHudSource0232 *)user_data;
    CSB_V1_StartupGraphicDecodeReceipt_PC34 receipt;

    if (!source || !source->graphics_dat_path || graphic_index >= 33u) return 0;
    if (!source->pixels[graphic_index]) {
        memset(&receipt, 0, sizeof(receipt));
        if (!csb_v1_boot_decode_atari_st_graphics_dat_asset_pc34(
                source->graphics_dat_path, graphic_index,
                &source->pixels[graphic_index], &source->widths[graphic_index],
                &source->heights[graphic_index], &receipt) || !receipt.valid) {
            free(source->pixels[graphic_index]);
            source->pixels[graphic_index] = NULL;
            source->widths[graphic_index] = source->heights[graphic_index] = 0;
            return 0;
        }
    }
    *out_pixels = source->pixels[graphic_index];
    *out_width = source->widths[graphic_index];
    *out_height = source->heights[graphic_index];
    return 1;
}

static void check_real_hud_composition(const char *path)
{
    CSB_V1_CSBWinLayout0232 layout;
    CSB_V1_CSBWinHudMaterialPlan0232 plan;
    CSB_V1_CSBWinHudCompositionReceipt0232 receipt;
    RealHudSource0232 source;
    uint8_t frame[320 * 200];
    size_t index;

    if (!path || !path[0]) return;
    memset(&source, 0, sizeof(source));
    source.graphics_dat_path = path;
    CHECK(csb_v1_csbwin_layout_0232_read_graphics_dat(path, &layout));
    CHECK(csb_v1_csbwin_layout_0232_build_hud_material_plan(&layout, &plan));
    CHECK(csb_v1_csbwin_layout_0232_compose_hud(
        &plan, resolve_real_hud_source, &source, frame, sizeof(frame), &receipt));
    CHECK(receipt.valid && receipt.material_count == plan.count &&
          receipt.source_hash != 0u && receipt.composed_hash != 0u);
    CHECK(source.pixels[9] &&
          frame[(size_t)plan.entries[1].destination.y1 * 320u +
                plan.entries[1].destination.x1] == source.pixels[9][0]);
    {
        CSB_V1_CSBWinChampionIcon0232 champions[4] = {
            {1, 2, 1}, {1, 0, 3}, {0, 0, 0}, {0, 0, 0}
        };
        int cell, facing, x, y;
        memset(frame, 0xa5, sizeof(frame));
        CHECK(csb_v1_csbwin_layout_0232_draw_champion_icons(
            &layout, champions, 1, 0, resolve_real_hud_source, &source,
            frame, sizeof(frame)));
        CHECK(source.pixels[28] && source.widths[28] >= 76 &&
              source.heights[28] >= 14);
        if (source.pixels[28] && source.widths[28] >= 76 &&
            source.heights[28] >= 14) {
            for (int i = 0; i < 2; ++i) {
                const uint8_t colors[2] = {7u, 11u};
                const CSB_V1_CSBWinRect0232 *r;
                cell = (champions[i].cell + 3) & 3;
                facing = (champions[i].direction + 3) & 3;
                r = &layout.party_direction[cell];
                for (y = 0; y < 14; ++y) for (x = 0; x < 19; ++x) {
                    const uint8_t c = source.pixels[28][
                        y * source.widths[28] + facing * 19 + x];
                    CHECK(frame[(r->y1 + y) * 320 + r->x1 + x] ==
                          (c == 12u ? colors[i] : c));
                }
            }
        }
        CHECK(frame[layout.party_direction[0].y1 * 320 +
                    layout.party_direction[0].x1] == 0u);
        CHECK(csb_v1_csbwin_layout_0232_draw_champion_icons(
            &layout, champions, 1, 2, resolve_real_hud_source, &source,
            frame, sizeof(frame)));
        CHECK(frame[layout.party_direction[1].y1 * 320 +
                    layout.party_direction[1].x1] == 0u);
    }
    for (index = 0u; index < plan.count; ++index) {
        CHECK(plan.entries[index].kind !=
                  CSB_V1_CSBWIN_HUD_MATERIAL_FOOD_WATER &&
              plan.entries[index].kind !=
                  CSB_V1_CSBWIN_HUD_MATERIAL_FOOD_LABEL &&
              plan.entries[index].kind !=
                  CSB_V1_CSBWIN_HUD_MATERIAL_WATER_LABEL &&
              plan.entries[index].kind != CSB_V1_CSBWIN_HUD_MATERIAL_POISON);
    }
    for (index = 0; index < 33u; ++index) free(source.pixels[index]);
}

static void check_real_viewport_wall_catalog(const char *path)
{
    uint16_t graphic_index;
    unsigned char *pixels;
    CSB_V1_StartupGraphicDecodeReceipt_PC34 receipt;
    int width;
    int height;
    unsigned int wall_set;
    unsigned int slot;

    if (!path || !path[0]) return;
    for (wall_set = 0u; wall_set < 4u; ++wall_set) {
        for (slot = 0u; slot < CSB_V1_CSBWIN_WALLSET_GRAPHIC_COUNT; ++slot) {
            pixels = NULL;
            width = height = 0;
            memset(&receipt, 0, sizeof(receipt));
            CHECK(csb_v1_csbwin_viewport_graphic_index((uint16_t)wall_set,
                (uint16_t)slot, &graphic_index));
            CHECK(csb_v1_boot_decode_atari_st_graphics_dat_asset_pc34(path,
                graphic_index, &pixels, &width, &height, &receipt));
            CHECK(receipt.valid && pixels && width > 0 && height > 0);
            free(pixels);
        }
    }
    /* CSBCode.cpp::CheckCeilingPit (TAG004f04) consumes C063--C068;
     * retain a real-data decoder receipt for every native source bitmap. */
    for (graphic_index = 49u; graphic_index <= 68u; ++graphic_index) {
        pixels = NULL;
        width = height = 0;
        memset(&receipt, 0, sizeof(receipt));
        CHECK(csb_v1_boot_decode_atari_st_graphics_dat_asset_pc34(
            path, graphic_index, &pixels, &width, &height, &receipt));
        CHECK(receipt.valid && pixels && width > 0 && height > 0);
        free(pixels);
    }
    for (wall_set = 0u; wall_set < 4u; ++wall_set) {
        int ceiling;
        for (ceiling = 0; ceiling <= 1; ++ceiling) {
            pixels = NULL;
            width = height = 0;
            memset(&receipt, 0, sizeof(receipt));
            CHECK(csb_v1_csbwin_floor_ceiling_graphic_index(
                (uint16_t)wall_set, ceiling, &graphic_index));
            CHECK(csb_v1_boot_decode_atari_st_graphics_dat_asset_pc34(path,
                graphic_index, &pixels, &width, &height, &receipt));
            CHECK(receipt.valid && pixels && width > 0 && height > 0);
            free(pixels);
        }
    }
}

static void check_real_atari_stair_edges(const char *path)
{
    CSB_V1_CSBWinViewportLayout022e layout;
    M11_AssetLoader loader;
    if (!path || !path[0]) return;
    memset(&layout, 0, sizeof(layout));
    CHECK(csb_v1_csbwin_viewport_layout_022e_read_graphics_dat(path, &layout));
    CHECK(M11_AssetLoader_InitCsbAtariStFromFile(&loader, path));
    if (!layout.valid || !loader.initialized) {
        if (loader.initialized) M11_AssetLoader_Shutdown(&loader);
        return;
    }
    for (unsigned set = 0; set < 4; ++set) {
        for (int right = 0; right < 2; ++right) {
            for (int up = 0; up < 2; ++up) {
                uint16_t graphic = 0;
                int mirrored = -1;
                const CSB_V1_CSBWinViewportProjectionRectangle *projection = NULL;
                const int rect = right ? (up ? 4 : 2) : (up ? 5 : 3);
                const uint16_t expected = (uint16_t)(up ? 105u : 106u);
                const CSB_V1_CSBWinViewportWall wall = right
                    ? CSB_V1_CSBWIN_VIEWPORT_WALL_F1R1
                    : CSB_V1_CSBWIN_VIEWPORT_WALL_F1L1;
                CHECK(csb_v1_csbwin_atari_stair_material(
                    wall, (uint8_t)(0x60u | (up ? 4u : 0u)), 0,
                    (uint16_t)set, &graphic, &mirrored, &layout, &projection));
                CHECK(graphic == expected && mirrored == right &&
                      projection == &layout.stair_edge_rectangles[rect]);
                const M11_AssetSlot *asset = M11_AssetLoader_Load(&loader, graphic);
                CHECK(asset && asset->loaded && asset->pixels && projection &&
                      asset->width >= 2u * projection->source_stride &&
                      asset->height >= projection->source_height);
                if (asset && asset->loaded && asset->pixels && projection &&
                    asset->width >= 2u * projection->source_stride &&
                    asset->height >= projection->source_height) {
                    uint8_t *packed = NULL;
                    size_t packed_size = 0u;
                    CSB_V1_CSBWinPlanarBitmap bitmap;
                    uint8_t viewport[224u * 136u];
                    unsigned matched = 0u;
                    memset(&bitmap, 0, sizeof(bitmap));
                    CHECK(csb_v1_csbwin_planar_bitmap_pack_indexed(
                        asset->pixels, asset->width, asset->height,
                        &packed, &packed_size));
                    bitmap.bytes = packed;
                    bitmap.width = asset->width;
                    bitmap.height = asset->height;
                    bitmap.byte_stride = (uint16_t)(((asset->width + 15u) / 16u) * 8u);
                    memset(viewport, 0xa5, sizeof(viewport));
                    CHECK(packed_size == (size_t)bitmap.byte_stride * bitmap.height);
                    CHECK(csb_v1_csbwin_planar_bitmap_blit_wall_projection(
                        &bitmap, projection, mirrored, viewport, 224, 136, 224));
                    for (int y = projection->y1; y <= projection->y2; ++y) {
                        for (int x = projection->x1; x <= projection->x2; ++x) {
                            int sx = mirrored ? projection->x2 - x : x - projection->x1;
                            int sy = y - projection->y1;
                            uint8_t color = asset->pixels[(size_t)sy * asset->width + sx];
                            if (color != 10u &&
                                viewport[(size_t)y * 224u + (size_t)x] == color)
                                ++matched;
                        }
                    }
                    CHECK(matched > 0u);
                    free(packed);
                }
            }
        }
    }
    M11_AssetLoader_Shutdown(&loader);
}

static void check_real_atari_floor_pit_material(const char *path)
{
    static const struct {
        CSB_V1_CSBWinViewportWall wall;
        uint8_t rect;
    } lanes[] = {
        { CSB_V1_CSBWIN_VIEWPORT_WALL_F2L1, 8 },
        { CSB_V1_CSBWIN_VIEWPORT_WALL_F2,   7 },
        { CSB_V1_CSBWIN_VIEWPORT_WALL_F2R1, 6 },
        { CSB_V1_CSBWIN_VIEWPORT_WALL_F1L1, 5 },
        { CSB_V1_CSBWIN_VIEWPORT_WALL_F1,   4 },
        { CSB_V1_CSBWIN_VIEWPORT_WALL_F1R1, 3 },
        { CSB_V1_CSBWIN_VIEWPORT_WALL_F0L1, 2 },
        { CSB_V1_CSBWIN_VIEWPORT_WALL_F0,   1 },
        { CSB_V1_CSBWIN_VIEWPORT_WALL_F0R1, 0 }
    };
    static const uint8_t expected_graphics[CSB_V1_CSBWIN_VIEWPORT_WALL_COUNT] = {
        0u, 49u, 0u, 49u, 0u, 51u, 52u, 51u, 53u, 54u, 53u, 55u, 56u, 55u
    };
    CSB_V1_CSBWinViewportLayout022e layout;
    M11_AssetLoader loader;
    size_t index;

    if (!path || !path[0]) return;
    memset(&layout, 0, sizeof(layout));
    CHECK(csb_v1_csbwin_viewport_layout_022e_read_graphics_dat(path, &layout));
    CHECK(M11_AssetLoader_InitCsbAtariStFromFile(&loader, path));
    if (!layout.valid || !loader.initialized) {
        if (loader.initialized) M11_AssetLoader_Shutdown(&loader);
        return;
    }
    for (index = 0u; index < sizeof(lanes) / sizeof(lanes[0]); ++index) {
        const CSB_V1_CSBWinViewportProjectionRectangle *projection =
            &layout.floor_pit_rectangles[lanes[index].rect];
        int visibility;
        CHECK(projection->x1 <= projection->x2 &&
              projection->x2 < 224u && projection->y1 <= projection->y2 &&
              projection->y2 < 136u && projection->source_stride != 0u &&
              projection->source_height != 0u);
        for (visibility = 0; visibility <= 1; ++visibility) {
            uint16_t graphic = 0u;
            uint8_t rect = UINT8_MAX;
            int mirrored = -1;
            const M11_AssetSlot *asset;
            uint8_t *packed = NULL;
            size_t packed_size = 0u;
            CSB_V1_CSBWinPlanarBitmap bitmap;
            uint8_t viewport[224u * 136u];
            int x;
            int y;
            size_t pixel;
            unsigned opaque_pixels = 0u;
            const uint8_t raw_square = (uint8_t)(0x48u |
                (visibility ? 0x04u : 0u));

            const int has_pit_material =
                csb_v1_csbwin_atari_floor_pit_material(
                    lanes[index].wall, (raw_square & 0x04u) != 0u,
                    &graphic, &mirrored, &rect);
            CHECK(has_pit_material);
            {
                const uint16_t expected_graphic = (uint16_t)(
                    expected_graphics[lanes[index].wall] +
                    (visibility ? 6u : 0u));
                CHECK(graphic == expected_graphic);
            }
            CHECK(rect == lanes[index].rect &&
                  mirrored == (lanes[index].wall ==
                      CSB_V1_CSBWIN_VIEWPORT_WALL_F2R1 ||
                      lanes[index].wall ==
                      CSB_V1_CSBWIN_VIEWPORT_WALL_F1R1 ||
                      lanes[index].wall ==
                      CSB_V1_CSBWIN_VIEWPORT_WALL_F0R1));
            asset = M11_AssetLoader_Load(&loader, graphic);
            CHECK(asset && asset->loaded && asset->pixels &&
                  asset->width > 0u && asset->height > 0u);
            if (!asset || !asset->loaded || !asset->pixels) continue;
            for (pixel = 0u; pixel < (size_t)asset->width * asset->height;
                 ++pixel) {
                if (asset->pixels[pixel] != 0u) ++opaque_pixels;
            }
            CHECK(opaque_pixels != 0u);
            CHECK(csb_v1_csbwin_planar_bitmap_pack_indexed(
                asset->pixels, asset->width, asset->height,
                &packed, &packed_size));
            memset(&bitmap, 0, sizeof(bitmap));
            bitmap.bytes = packed;
            bitmap.width = asset->width;
            bitmap.height = asset->height;
            bitmap.byte_stride = (uint16_t)(((asset->width + 15u) / 16u) * 8u);
            CHECK(packed_size == (size_t)bitmap.byte_stride * bitmap.height);
            memset(viewport, 0xa5, sizeof(viewport));
            CHECK(csb_v1_csbwin_planar_bitmap_blit_wall_projection(
                &bitmap, projection, mirrored, viewport, 224, 136, 224));
            for (y = projection->y1; y <= projection->y2; ++y) {
                for (x = projection->x1; x <= projection->x2; ++x) {
                    uint8_t expected = 0xa5u;
                    const int source_x = (int)projection->source_x +
                        (mirrored ? (int)projection->x2 - x
                                  : x - (int)projection->x1);
                    const int source_y = (int)projection->source_y +
                        y - (int)projection->y1;
                    if (asset->pixels[(size_t)source_y * asset->width +
                                      (size_t)source_x] != 10u) {
                        expected = asset->pixels[(size_t)source_y *
                            asset->width + (size_t)source_x];
                    }
                    CHECK(viewport[(size_t)y * 224u + (size_t)x] == expected);
                }
            }
            free(packed);
        }
    }
    M11_AssetLoader_Shutdown(&loader);
}

static void check_real_viewport_projection_layout(const char *path)
{
    CSB_V1_CSBWinViewportLayout022e layout;
    unsigned int wall;
    unsigned int family;
    unsigned int state;

    if (!path || !path[0]) return;
    CHECK(csb_v1_csbwin_viewport_layout_022e_read_graphics_dat(path, &layout));
    if (!layout.valid) return;
    /* CSBWin Data.h::teleporterRectangles is a raw DrawTeleporter recipe,
     * not a projected wall RectPos.  Confirm the original item 0x22e bytes
     * survive the decoder rather than accepting an absent/zero-filled
     * synthetic table. */
    CHECK(memcmp(layout.teleporter_rectangles[0],
                 layout.teleporter_rectangles[1], 8u) != 0);
    /* Current original Atari-CSBWin 0x22e: the far-centre wall and F0 local
     * cell prove both the packed source coordinates and the no-source case. */
    CHECK(layout.rectangles[0].x1 == 74u && layout.rectangles[0].x2 == 149u &&
          layout.rectangles[0].source_stride == 64u &&
          layout.rectangles[0].source_x == 18u);
    CHECK(layout.rectangles[9].x1 == 0u && layout.rectangles[9].x2 == 223u &&
          layout.rectangles[9].source_stride == 0u &&
          layout.rectangles[9].source_height == 0u);
    /* CSBCode.cpp TAG004c5e takes the four switch placements directly from
     * Byte5094: F3R1=lane 0, F3=1, F2=2 and F1=3. These values are from the
     * supplied Atari ST GRAPHICS.DAT item 0x22e, never PC button geometry. */
    CHECK(layout.door_switch_rectangles[0].x1 == 199u &&
          layout.door_switch_rectangles[0].x2 == 204u &&
          layout.door_switch_rectangles[0].y1 == 41u &&
          layout.door_switch_rectangles[0].y2 == 44u &&
          layout.door_switch_rectangles[0].source_stride == 8u &&
          layout.door_switch_rectangles[0].source_height == 4u);
    CHECK(layout.door_switch_rectangles[1].x1 == 136u &&
          layout.door_switch_rectangles[1].x2 == 141u &&
          layout.door_switch_rectangles[1].y1 == 41u &&
          layout.door_switch_rectangles[1].y2 == 44u &&
          layout.door_switch_rectangles[1].source_stride == 8u &&
          layout.door_switch_rectangles[1].source_height == 4u);
    CHECK(layout.door_switch_rectangles[2].x1 == 144u &&
          layout.door_switch_rectangles[2].x2 == 155u &&
          layout.door_switch_rectangles[2].y1 == 42u &&
          layout.door_switch_rectangles[2].y2 == 47u &&
          layout.door_switch_rectangles[2].source_stride == 8u &&
          layout.door_switch_rectangles[2].source_height == 6u);
    CHECK(layout.door_switch_rectangles[3].x1 == 160u &&
          layout.door_switch_rectangles[3].x2 == 175u &&
          layout.door_switch_rectangles[3].y1 == 44u &&
          layout.door_switch_rectangles[3].y2 == 52u &&
          layout.door_switch_rectangles[3].source_stride == 8u &&
          layout.door_switch_rectangles[3].source_height == 9u);
    /* CSBWin Data.h puts DoorRectsF1R1..DoorRectsF3L1, then track/frame
     * RectPos records directly before wallRectangles.  Reading them from the
     * original 0x22e record prevents later render work from inventing door
     * projection geometry. */
    for (family = 0u;
         family < CSB_V1_CSBWIN_LAYOUT_022E_DOOR_RECTANGLE_FAMILY_COUNT;
         ++family) {
        for (state = 0u;
             state < CSB_V1_CSBWIN_LAYOUT_022E_DOOR_RECTANGLE_STATE_COUNT;
             ++state) {
            CHECK(csb_v1_csbwin_viewport_projection_rectangle_is_valid(
                &layout.door_rectangles[family][state]));
        }
    }
    for (wall = 0u; wall < CSB_V1_CSBWIN_LAYOUT_022E_DOOR_TRACK_RECTANGLE_COUNT;
         ++wall) {
        CHECK(csb_v1_csbwin_viewport_projection_rectangle_is_valid(
            &layout.door_track_rectangles[wall]));
    }
    for (wall = 0u; wall < CSB_V1_CSBWIN_LAYOUT_022E_DOOR_FRAME_RECTANGLE_COUNT;
         ++wall) {
        CHECK(csb_v1_csbwin_viewport_projection_rectangle_is_valid(
            &layout.door_frame_rectangles[wall]));
    }
    for (wall = 0u; wall < CSB_V1_CSBWIN_VIEWPORT_WALL_COUNT; ++wall) {
        uint8_t rectangle_index = UINT8_MAX;
        CHECK(csb_v1_csbwin_viewport_wall_projection_rectangle(
            (CSB_V1_CSBWinViewportWall)wall, &rectangle_index));
        CHECK(rectangle_index < CSB_V1_CSBWIN_VIEWPORT_WALL_COUNT);
        CHECK(csb_v1_csbwin_viewport_projection_rectangle_is_valid(
            &layout.rectangles[rectangle_index]));
    }
    for (wall = 0u;
         wall < CSB_V1_CSBWIN_LAYOUT_022E_FLOOR_PIT_RECTANGLE_COUNT;
         ++wall) {
        CHECK(csb_v1_csbwin_viewport_projection_rectangle_is_valid(
            &layout.floor_pit_rectangles[wall]));
    }
    /* Data.h CeilingPit[9] is a separate predecessor family.  Its F0R1,
     * F0 and F2L1 records prove the offset and native row/stride fields
     * against an operator-owned Atari GRAPHICS.DAT. */
    for (wall = 0u;
         wall < CSB_V1_CSBWIN_LAYOUT_022E_CEILING_PIT_RECTANGLE_COUNT;
         ++wall) {
        CHECK(csb_v1_csbwin_viewport_projection_rectangle_is_valid(
            &layout.ceiling_pit_rectangles[wall]));
    }
    CHECK(layout.ceiling_pit_rectangles[0].x1 == 208u &&
          layout.ceiling_pit_rectangles[0].source_stride == 8u &&
          layout.ceiling_pit_rectangles[1].x1 == 16u &&
          layout.ceiling_pit_rectangles[1].source_stride == 96u &&
          layout.ceiling_pit_rectangles[8].x2 == 79u &&
          layout.ceiling_pit_rectangles[8].source_height == 5u);
    /* CSBWin Data.h's stair RectPos families follow FloorPitRect in original
     * item 0x22e. Code390e.cpp::ReadGraphicsForLevel binds their
     * source graphics from the active wall set, so retain the original
     * rectangles rather than fitting a host stair shape. */
    for (wall = 0u;
         wall < CSB_V1_CSBWIN_LAYOUT_022E_STAIR_EDGE_RECTANGLE_COUNT;
         ++wall) {
        CHECK(csb_v1_csbwin_viewport_projection_rectangle_is_valid(
            &layout.stair_edge_rectangles[wall]));
    }
    for (wall = 0u;
         wall < CSB_V1_CSBWIN_LAYOUT_022E_STAIR_FACING_RECTANGLE_COUNT;
         ++wall) {
        CHECK(csb_v1_csbwin_viewport_projection_rectangle_is_valid(
            &layout.stair_facing_down_rectangles[wall]));
        CHECK(csb_v1_csbwin_viewport_projection_rectangle_is_valid(
            &layout.stair_facing_up_rectangles[wall]));
    }
}

static void check_viewport_wall_plan(
    const CSB_V1_CSBWinViewportLayout022e *layout, uint16_t wall_set)
{
    CSB_V1_CSBWinViewportWallPlan plan;
    size_t draw;

    CHECK(csb_v1_csbwin_viewport_build_wall_plan(wall_set, layout, &plan));
    CHECK(plan.valid && plan.count == CSB_V1_CSBWIN_VIEWPORT_WALL_DRAW_COUNT);
    for (draw = 0u; draw < plan.count; ++draw) {
        const CSB_V1_CSBWinViewportWallDraw *entry = &plan.draws[draw];
        uint8_t rectangle_index = UINT8_MAX;
        uint16_t graphic_index = 0u;
        int mirrored = 0;

        CHECK(entry->wall != CSB_V1_CSBWIN_VIEWPORT_WALL_F0);
        CHECK(csb_v1_csbwin_viewport_wall_projection_rectangle(
            entry->wall, &rectangle_index));
        CHECK(csb_v1_csbwin_viewport_wall_source(
            wall_set, entry->wall, &graphic_index, &mirrored));
        CHECK(entry->graphic_index == graphic_index &&
              entry->mirrored == mirrored &&
              !memcmp(&entry->projection, &layout->rectangles[rectangle_index],
                      sizeof(entry->projection)));
    }
    CHECK(plan.draws[0].wall == CSB_V1_CSBWIN_VIEWPORT_WALL_F3L2 &&
          plan.draws[0].graphic_index ==
              CSB_V1_CSBWIN_WALLSET_FIRST_GRAPHIC + wall_set * 13u + 12u);
    CHECK(plan.draws[4].wall == CSB_V1_CSBWIN_VIEWPORT_WALL_F3R2 &&
          plan.draws[4].mirrored);
    CHECK(plan.draws[plan.count - 1u].wall ==
          CSB_V1_CSBWIN_VIEWPORT_WALL_F0R1);
}

static void check_atari_large_heap_wall_flip(void)
{
    static const struct {
        CSB_V1_CSBWinViewportWall wall;
        uint16_t normal_slot;
        uint16_t flipped_slot;
        int source_flip;
        int source_mirror;
    } cases[] = {
        {CSB_V1_CSBWIN_VIEWPORT_WALL_F3L2, 12u, 12u, 0, 0},
        {CSB_V1_CSBWIN_VIEWPORT_WALL_F3L1, 11u, 11u, 1, 0},
        {CSB_V1_CSBWIN_VIEWPORT_WALL_F3, 11u, 11u, 1, 0},
        {CSB_V1_CSBWIN_VIEWPORT_WALL_F3R1, 11u, 11u, 1, 0},
        {CSB_V1_CSBWIN_VIEWPORT_WALL_F3R2, 12u, 12u, 0, 1},
        {CSB_V1_CSBWIN_VIEWPORT_WALL_F2L1, 10u, 10u, 1, 0},
        {CSB_V1_CSBWIN_VIEWPORT_WALL_F1, 9u, 9u, 1, 0},
        {CSB_V1_CSBWIN_VIEWPORT_WALL_F0L1, 8u, 7u, 1, 0},
        {CSB_V1_CSBWIN_VIEWPORT_WALL_F0R1, 7u, 8u, 1, 0}
    };
    size_t i;
    for (i = 0u; i < sizeof(cases) / sizeof(cases[0]); ++i) {
        uint16_t graphic = 0u;
        int flip = -1;
        int mirrored = -1;
        CHECK(csb_v1_csbwin_viewport_wall_large_heap_variant_pc34(
            2u, cases[i].wall, 0, &graphic, &flip, &mirrored));
        CHECK(graphic == CSB_V1_CSBWIN_WALLSET_FIRST_GRAPHIC + 2u * 13u +
                             cases[i].normal_slot && !flip &&
              mirrored == cases[i].source_mirror);
        CHECK(csb_v1_csbwin_viewport_wall_large_heap_variant_pc34(
            2u, cases[i].wall, 1, &graphic, &flip, &mirrored));
        CHECK(graphic == CSB_V1_CSBWIN_WALLSET_FIRST_GRAPHIC + 2u * 13u +
                             cases[i].flipped_slot &&
              flip == cases[i].source_flip &&
              mirrored == cases[i].source_mirror);
    }
    {
        uint8_t src[128u * 51u];
        uint8_t dst[sizeof(src)];
        memset(src, 1, sizeof(src));
        memset(src + 116, 2, 1u);
        memset(src + 1, 3, 1u);
        CHECK(csb_v1_csbwin_viewport_flip_atari_wall_surface_pc34(
            CSB_V1_CSBWIN_VIEWPORT_WALL_F3L1,
            src, sizeof(src), 128, 51, dst, sizeof(dst)));
        CHECK(dst[0] == 2 && dst[115] == 3 &&
              dst[116] == 10 && dst[127] == 10 && dst[128] == 1);
        CHECK(!csb_v1_csbwin_viewport_flip_atari_wall_surface_pc34(
            CSB_V1_CSBWIN_VIEWPORT_WALL_F3L1,
            src, sizeof(src) - 1u, 128, 51, dst, sizeof(dst)));
    }
    {
        uint8_t src[144u * 71u];
        uint8_t dst[sizeof(src)];
        memset(src, 1, sizeof(src));
        src[135] = 2;
        src[0] = 3;
        CHECK(csb_v1_csbwin_viewport_flip_atari_wall_surface_pc34(
            CSB_V1_CSBWIN_VIEWPORT_WALL_F2L1,
            src, sizeof(src), 144, 71, dst, sizeof(dst)));
        CHECK(dst[0] == 2 && dst[135] == 3 && dst[136] == 10 &&
              dst[143] == 10 && dst[144] == 1);
    }
    {
        uint8_t src[256u * 111u];
        uint8_t dst[sizeof(src)];
        memset(src, 0, sizeof(src));
        src[0] = 4;
        src[255] = 7;
        CHECK(csb_v1_csbwin_viewport_flip_atari_wall_surface_pc34(
            CSB_V1_CSBWIN_VIEWPORT_WALL_F1L1,
            src, sizeof(src), 256, 111, dst, sizeof(dst)));
        CHECK(dst[0] == 7 && dst[255] == 4);
    }
    {
        uint8_t src[32u * 136u];
        uint8_t dst[sizeof(src)];
        memset(src, 0, sizeof(src));
        src[0] = 4;
        src[31] = 7;
        CHECK(csb_v1_csbwin_viewport_flip_atari_wall_surface_pc34(
            CSB_V1_CSBWIN_VIEWPORT_WALL_F0L1,
            src, sizeof(src), 32, 136, dst, sizeof(dst)));
        CHECK(dst[0] == 7 && dst[31] == 4);
    }
    {
        uint8_t page[4u * 5u];
        int row;
        memset(page, 0, sizeof(page));
        for (row = 0; row < 5; ++row) {
            int column;
            if (row == 1 || row == 2) continue;
            for (column = 0; column < 4; ++column) {
                page[row * 4 + column] = (uint8_t)(row * 10 + column);
            }
        }
        CHECK(csb_v1_csbwin_viewport_atari_f0128_flip_floor_ceiling_pc34(
            page, sizeof(page), 4, 5, 1, 2, 2, 1, 0, 0));
        CHECK(page[0] == 0 && page[1] == 1 && page[2] == 2 && page[3] == 3 &&
              page[4] == 0 && page[8] == 0 &&
              page[12] == 33 && page[13] == 32 && page[14] == 31 &&
              page[15] == 30 && page[16] == 43 && page[17] == 42 &&
              page[18] == 41 && page[19] == 40);

        for (row = 0; row < 5; ++row) {
            int column;
            if (row == 1 || row == 2) continue;
            for (column = 0; column < 4; ++column)
                page[row * 4 + column] = (uint8_t)(row * 10 + column);
        }
        CHECK(csb_v1_csbwin_viewport_atari_f0128_flip_floor_ceiling_pc34(
            page, sizeof(page), 4, 5, 1, 2, 2, 0, 0, 0));
        CHECK(page[0] == 3 && page[1] == 2 && page[2] == 1 && page[3] == 0 &&
              page[4] == 0 && page[8] == 0 &&
              page[12] == 30 && page[13] == 31 && page[14] == 32 &&
              page[15] == 33 && page[16] == 40 && page[17] == 41 &&
              page[18] == 42 && page[19] == 43);
    }
}

static void check_viewport_door_plans(
    const CSB_V1_CSBWinViewportLayout022e *layout)
{
    CSB_V1_CSBWinDoorFramePlan frame_plan;
    const CSB_V1_CSBWinViewportProjectionRectangle *first;
    const CSB_V1_CSBWinViewportProjectionRectangle *second;
    CSB_V1_CSBWinViewportLayout022e sliding = *layout;

    for (unsigned family = 0u; family < CSB_V1_CSBWIN_DOOR_PANEL_COUNT;
         ++family)
        for (unsigned index = 0u; index < 10u; ++index)
            if (!sliding.door_rectangles[family][index].source_stride)
                sliding.door_rectangles[family][index].source_stride = 48u;
    layout = &sliding;
    /* F0111 skips a half door without a width: beside the square ahead, the
     * far half lies outside the view while the door slides sideways. */
    for (unsigned state = 1u; state <= 3u; ++state) {
        sliding.door_rectangles[CSB_V1_CSBWIN_DOOR_PANEL_F1R1]
            [6u + state].source_stride = 0u;
        sliding.door_rectangles[CSB_V1_CSBWIN_DOOR_PANEL_F1L1]
            [3u + state].source_stride = 0u;
        CHECK(csb_v1_csbwin_viewport_door_panel_projections(
            layout, CSB_V1_CSBWIN_DOOR_PANEL_F1R1, (uint8_t)state, 0,
            &first, &second));
        CHECK(first && !second);
        CHECK(csb_v1_csbwin_viewport_door_panel_projections(
            layout, CSB_V1_CSBWIN_DOOR_PANEL_F1L1, (uint8_t)state, 0,
            &first, &second));
        CHECK(!first && second);
    }

    CHECK(csb_v1_csbwin_viewport_door_panel_projections(
        layout, CSB_V1_CSBWIN_DOOR_PANEL_F2, 0u, 0, &first, &second));
    CHECK(!first && !second);
    CHECK(csb_v1_csbwin_viewport_door_panel_projections(
        layout, CSB_V1_CSBWIN_DOOR_PANEL_F2, 2u, 1, &first, &second));
    CHECK(first == &layout->door_rectangles[CSB_V1_CSBWIN_DOOR_PANEL_F2][2] &&
          !second);
    CHECK(csb_v1_csbwin_viewport_door_panel_projections(
        layout, CSB_V1_CSBWIN_DOOR_PANEL_F2, 2u, 0, &first, &second));
    CHECK(first == &layout->door_rectangles[CSB_V1_CSBWIN_DOOR_PANEL_F2][5] &&
          second == &layout->door_rectangles[CSB_V1_CSBWIN_DOOR_PANEL_F2][8]);
    CHECK(csb_v1_csbwin_viewport_door_panel_projections(
        layout, CSB_V1_CSBWIN_DOOR_PANEL_F3, 5u, 0, &first, &second));
    CHECK(first == &layout->door_rectangles[CSB_V1_CSBWIN_DOOR_PANEL_F3][0] &&
          !second);
    CHECK(!csb_v1_csbwin_viewport_door_panel_projections(
        layout, CSB_V1_CSBWIN_DOOR_PANEL_COUNT, 1u, 0, &first, &second));
    CHECK(csb_v1_csbwin_viewport_build_door_frame_plan(
        layout, CSB_V1_CSBWIN_DOOR_PANEL_F1, &frame_plan));
    CHECK(frame_plan.valid && frame_plan.count == 3u &&
          frame_plan.draws[0].bitmap_slot == 6u &&
          frame_plan.draws[1].bitmap_slot == 2u &&
          frame_plan.draws[2].bitmap_slot == 0u);
    CHECK(csb_v1_csbwin_viewport_build_door_frame_plan(
        layout, CSB_V1_CSBWIN_DOOR_PANEL_F2, &frame_plan));
    CHECK(frame_plan.count == 3u && frame_plan.draws[0].bitmap_slot == 7u &&
          frame_plan.draws[2].bitmap_slot == 3u && frame_plan.draws[2].mirrored);
    CHECK(csb_v1_csbwin_viewport_build_door_frame_plan(
        layout, CSB_V1_CSBWIN_DOOR_PANEL_F3R1, &frame_plan));
    CHECK(frame_plan.count == 1u && frame_plan.draws[0].bitmap_slot == 5u &&
          frame_plan.draws[0].mirrored);

    /* Original ST dungeon cell bit 3 is the N/S-door axis, not a draw-state
     * bit. Codea59a.cpp:376-386 sends matching axes to roomDOOREDGE, which
     * must not enter DrawDoor. Cover both axes with source-formatted cells. */
    CHECK(!csb_v1_csbwin_viewport_door_is_facing(0x80u, 0));
    CHECK(csb_v1_csbwin_viewport_door_is_facing(0x88u, 0));
    CHECK(csb_v1_csbwin_viewport_door_is_facing(0x80u, 1));
    CHECK(!csb_v1_csbwin_viewport_door_is_facing(0x88u, 1));
    CHECK(!csb_v1_csbwin_viewport_door_is_facing(0x40u, 0));
    CHECK(!csb_v1_csbwin_viewport_door_is_facing(0x80u, -1));
}

static void check_atari_stair_ceiling_pass(void)
{
    /* F0119/F0120/F0122/F0123 reach F0112 for both stair
     * orientations. F0121/F0124 omit C18, F0125/F0126 return
     * for C18, and F0127 calls F0112 after the switch. */
    static const struct {
        CSB_V1_CSBWinViewportWall wall;
        int front;
        int side;
    } cases[] = {
        { CSB_V1_CSBWIN_VIEWPORT_WALL_F3,   0, 0 },
        { CSB_V1_CSBWIN_VIEWPORT_WALL_F2L1, 1, 1 },
        { CSB_V1_CSBWIN_VIEWPORT_WALL_F2,   1, 0 },
        { CSB_V1_CSBWIN_VIEWPORT_WALL_F2R1, 1, 1 },
        { CSB_V1_CSBWIN_VIEWPORT_WALL_F1L1, 1, 1 },
        { CSB_V1_CSBWIN_VIEWPORT_WALL_F1,   1, 0 },
        { CSB_V1_CSBWIN_VIEWPORT_WALL_F1R1, 1, 1 },
        { CSB_V1_CSBWIN_VIEWPORT_WALL_F0L1, 1, 0 },
        { CSB_V1_CSBWIN_VIEWPORT_WALL_F0,   1, 1 },
        { CSB_V1_CSBWIN_VIEWPORT_WALL_F0R1, 0, 0 }
    };
    size_t i;
    int direction;
    for (i = 0u; i < sizeof(cases) / sizeof(cases[0]); ++i) {
        for (direction = 0; direction < 4; ++direction) {
            uint8_t side = (uint8_t)(0x60u | ((direction & 1) << 3));
            uint8_t front = (uint8_t)(side ^ 8u);
            CHECK(csb_v1_csbwin_atari_stair_has_ceiling_pit_pass(
                cases[i].wall, side, direction) == cases[i].side);
            CHECK(csb_v1_csbwin_atari_stair_has_ceiling_pit_pass(
                cases[i].wall, front, direction) == cases[i].front);
        }
    }
}

static void check_atari_near_stair_material(
    const CSB_V1_CSBWinViewportLayout022e *layout)
{
    static const CSB_V1_CSBWinViewportWall walls[] = {
        CSB_V1_CSBWIN_VIEWPORT_WALL_F0L1,
        CSB_V1_CSBWIN_VIEWPORT_WALL_F0R1
    };
    size_t i;
    int direction, up;
    /* F0125/F0126 draw C18 only; C19 has no case. */
    for (i = 0u; i < sizeof(walls) / sizeof(walls[0]); ++i) {
        for (direction = 0; direction < 4; ++direction) {
            for (up = 0; up < 2; ++up) {
                uint16_t graphic;
                int mirrored;
                const CSB_V1_CSBWinViewportProjectionRectangle *projection;
                uint8_t side = (uint8_t)(0x60u | ((direction & 1) << 3) |
                                         (up << 2));
                CHECK(!csb_v1_csbwin_atari_stair_material(walls[i],
                    (uint8_t)(side ^ 8u), direction, 0u, &graphic,
                    &mirrored, layout, &projection));
                CHECK(csb_v1_csbwin_atari_stair_material(walls[i], side,
                    direction, 0u, &graphic, &mirrored, layout, &projection));
                CHECK(graphic == 107u && mirrored == (int)i &&
                    projection == &layout->stair_edge_rectangles[1u - i]);
            }
        }
    }
}

static void check_atari_floor_pit_material_plan(void)
{
    static const struct {
        CSB_V1_CSBWinViewportWall wall;
        uint16_t normal_graphic;
        uint16_t invisible_graphic;
        uint8_t rect;
        int mirrored;
    } cases[] = {
        { CSB_V1_CSBWIN_VIEWPORT_WALL_F2L1, 51, 57, 8, 0 },
        { CSB_V1_CSBWIN_VIEWPORT_WALL_F2,   52, 58, 7, 0 },
        { CSB_V1_CSBWIN_VIEWPORT_WALL_F2R1, 51, 57, 6, 1 },
        { CSB_V1_CSBWIN_VIEWPORT_WALL_F1L1, 53, 59, 5, 0 },
        { CSB_V1_CSBWIN_VIEWPORT_WALL_F1,   54, 60, 4, 0 },
        { CSB_V1_CSBWIN_VIEWPORT_WALL_F1R1, 53, 59, 3, 1 },
        { CSB_V1_CSBWIN_VIEWPORT_WALL_F0L1, 55, 61, 2, 0 },
        { CSB_V1_CSBWIN_VIEWPORT_WALL_F0,   56, 62, 1, 0 },
        { CSB_V1_CSBWIN_VIEWPORT_WALL_F0R1, 55, 61, 0, 1 }
    };
    size_t index;

    /* F0116/F0117/F0118 skip the far pit bitmap when M554 is set.
     * Only the nearer views have an invisible-pit bitmap. */
    {
        static const CSB_V1_CSBWinViewportWall far_walls[] = {
            CSB_V1_CSBWIN_VIEWPORT_WALL_F3L1,
            CSB_V1_CSBWIN_VIEWPORT_WALL_F3,
            CSB_V1_CSBWIN_VIEWPORT_WALL_F3R1
        };
        static const uint16_t graphics[] = { 49u, 50u, 49u };
        static const uint8_t rectangles[] = { 11u, 10u, 9u };
        for (index = 0u; index < sizeof(far_walls) / sizeof(far_walls[0]); ++index) {
            uint16_t graphic = 0u;
            uint8_t rect = UINT8_MAX;
            int mirrored = -1;
            CHECK(csb_v1_csbwin_atari_floor_pit_material(
                far_walls[index], 0, &graphic, &mirrored, &rect));
            CHECK(graphic == graphics[index] && rect == rectangles[index] &&
                  mirrored == (index == 2u));
            CHECK(!csb_v1_csbwin_atari_floor_pit_material(
                far_walls[index], 1, &graphic, &mirrored, &rect));
        }
    }

    for (index = 0u; index < sizeof(cases) / sizeof(cases[0]); ++index) {
        uint16_t graphic = 0u;
        uint8_t rect = UINT8_MAX;
        int mirrored = -1;

        CHECK(csb_v1_csbwin_atari_floor_pit_material(
                  cases[index].wall, 0, &graphic, &mirrored, &rect));
        CHECK(graphic == cases[index].normal_graphic &&
              rect == cases[index].rect &&
              mirrored == cases[index].mirrored);
        CHECK(csb_v1_csbwin_atari_floor_pit_material(
                  cases[index].wall, 1, &graphic, &mirrored, &rect));
        CHECK(graphic == cases[index].invisible_graphic &&
              rect == cases[index].rect &&
              mirrored == cases[index].mirrored);
        /* 0x08 (open) is deliberately absent from this selector: invisible
         * material follows SquareAspect[M554]'s independent 0x04 bit. */
        CHECK(csb_v1_csbwin_atari_floor_pit_material(
                  cases[index].wall, ((0x08u & 0x04u) != 0u),
                  &graphic, &mirrored, &rect) &&
              graphic == cases[index].normal_graphic);
    }
    {
        uint16_t graphic = 0u;
        uint8_t rect = 0u;
        int mirrored = 0;
        CHECK(!csb_v1_csbwin_atari_floor_pit_material(
            CSB_V1_CSBWIN_VIEWPORT_WALL_F3L2, 0,
            &graphic, &mirrored, &rect));
        CHECK(!csb_v1_csbwin_atari_floor_pit_material(
            CSB_V1_CSBWIN_VIEWPORT_WALL_F3L2, 1,
            &graphic, &mirrored, &rect));
    }
}

static void check_wall_projection_blit(
    const CSB_V1_CSBWinViewportLayout022e *layout)
{
    uint8_t source_pixels[48 * 64];
    uint8_t destination[224 * 136];
    uint8_t *packed = NULL;
    size_t packed_count = 0u;
    CSB_V1_CSBWinPlanarBitmap source;
    CSB_V1_CSBWinViewportProjectionRectangle f0;
    const CSB_V1_CSBWinViewportProjectionRectangle *projection;
    int x;
    int y;

    memset(source_pixels, 0, sizeof(source_pixels));
    for (y = 0; y < 64; ++y) {
        for (x = 0; x < 48; ++x) {
            source_pixels[y * 48 + x] = (uint8_t)((x + y) & 15);
        }
    }
    projection = &layout->rectangles[13];
    source_pixels[(size_t)projection->source_y * 48u + projection->source_x] =
        10u;
    CHECK(csb_v1_csbwin_planar_bitmap_pack_indexed(
        source_pixels, 48u, 64u, &packed, &packed_count));
    memset(&source, 0, sizeof(source));
    source.bytes = packed;
    source.width = 48u;
    source.height = 64u;
    source.byte_stride = 24u;
    CHECK(packed_count == 24u * 64u);
    memset(destination, 0xa5, sizeof(destination));
    CHECK(csb_v1_csbwin_planar_bitmap_blit_wall_projection(
        &source, projection, 0, destination, 224, 136, 224));
    CHECK(destination[(size_t)projection->y1 * 224u + projection->x1] ==
          0xa5u);
    CHECK(destination[(size_t)projection->y1 * 224u + projection->x1 + 1u] ==
          source_pixels[(size_t)projection->source_y * 48u +
                        projection->source_x + 1u]);
    memset(destination, 0xa5, sizeof(destination));
    CHECK(csb_v1_csbwin_planar_bitmap_blit_wall_projection(
        &source, projection, 1, destination, 224, 136, 224));
    CHECK(destination[(size_t)projection->y1 * 224u + projection->x1] ==
          source_pixels[(size_t)projection->source_y * 48u +
                        /* F0105 flips the whole bitmap, not the part. */
                        projection->source_stride * 2u - 1u -
                        projection->source_x]);
    /* F0118/F0121/F0124 center stone walls use F0765 without a
     * transparency key. The side-wall copy above still preserves the
     * destination at color 10. */
    memset(destination, 0xa5, sizeof(destination));
    CHECK(csb_v1_csbwin_planar_bitmap_blit_atari_center_wall_projection(
        &source, projection, destination, 224, 136, 224));
    CHECK(destination[(size_t)projection->y1 * 224u + projection->x1] == 10u);
    CHECK(destination[(size_t)projection->y1 * 224u + projection->x1 + 1u] ==
          source_pixels[(size_t)projection->source_y * 48u +
                        projection->source_x + 1u]);
    f0 = layout->rectangles[9];
    f0.source_stride = f0.source_height = f0.source_x = f0.source_y = 0u;
    CHECK(!csb_v1_csbwin_planar_bitmap_blit_wall_projection(
        &source, &f0, 0, destination, 224, 136, 224));
    CHECK(!csb_v1_csbwin_planar_bitmap_blit_atari_center_wall_projection(
        &source, &f0, destination, 224, 136, 224));
    free(packed);
}

static void check_real_viewport_wall_plan(const char *path)
{
    CSB_V1_CSBWinViewportLayout022e layout;
    CSB_V1_CSBWinViewportMaterialPlan material_plan;
    unsigned int floor_set;
    unsigned int wall_set;

    if (!path || !path[0]) return;
    CHECK(csb_v1_csbwin_viewport_layout_022e_read_graphics_dat(path, &layout));
    if (!layout.valid) return;
    /* ReadGraphicsForLevel accepts all sixteen native set selectors. Test the
     * receipt at that breadth against an operator-owned 563-entry archive so
     * M11 can never quietly fall back to the old PC3.4 wall-index domain. */
    for (wall_set = 0u; wall_set < 16u; ++wall_set) {
        check_viewport_wall_plan(&layout, (uint16_t)wall_set);
        for (floor_set = 0u; floor_set < 16u; ++floor_set) {
            size_t command_index;

            memset(&material_plan, 0, sizeof(material_plan));
            CHECK(csb_v1_csbwin_viewport_build_f0128_material_plan(
                (uint16_t)floor_set, (uint16_t)wall_set, &layout,
                &material_plan));
            CHECK(material_plan.valid &&
                  material_plan.floor_graphic_index == 75u + floor_set * 2u &&
                  material_plan.ceiling_graphic_index == 76u + floor_set * 2u &&
                  material_plan.palette_graphic_index == 0x232u &&
                  material_plan.wall_command_count ==
                      CSB_V1_CSBWIN_VIEWPORT_WALL_DRAW_COUNT &&
                  material_plan.plan_hash != 0u);
            for (command_index = 0u;
                 command_index < material_plan.wall_command_count;
                 ++command_index) {
                const CSB_V1_CSBWinViewportMaterialCommand *command =
                    &material_plan.wall_commands[command_index];
                uint16_t graphic_index = 0u;
                int mirrored = 0;

                CHECK(command->wall != CSB_V1_CSBWIN_VIEWPORT_WALL_F0 &&
                      csb_v1_csbwin_viewport_wall_source(
                          (uint16_t)wall_set, command->wall, &graphic_index,
                          &mirrored) && command->graphic_index == graphic_index &&
                      command->mirrored == mirrored &&
                      csb_v1_csbwin_viewport_projection_rectangle_is_valid(
                          &command->projection));
            }
        }
    }
}

/* The DMCSB1 decoder exposes a convenient expanded indexed raster, while
 * CSBWin's viewport blitter addresses the same source through packed bytes.
 * Lock the reversible boundary against every standard wall/floor source, not
 * just a synthetic odd-width sample. */
static void check_real_viewport_planar_roundtrip(const char *path)
{
    unsigned int group;

    if (!path || !path[0]) return;
    for (group = 0u; group < 60u; ++group) {
        uint16_t graphic_index = 0u;
        unsigned char *pixels = NULL;
        uint8_t *packed = NULL;
        size_t packed_count = 0u;
        CSB_V1_CSBWinPlanarBitmap bitmap;
        CSB_V1_StartupGraphicDecodeReceipt_PC34 receipt;
        int width = 0;
        int height = 0;
        size_t pixel;

        if (group < 52u) {
            CHECK(csb_v1_csbwin_viewport_graphic_index(
                (uint16_t)(group / CSB_V1_CSBWIN_WALLSET_GRAPHIC_COUNT),
                (uint16_t)(group % CSB_V1_CSBWIN_WALLSET_GRAPHIC_COUNT),
                &graphic_index));
        } else {
            CHECK(csb_v1_csbwin_floor_ceiling_graphic_index(
                (uint16_t)((group - 52u) / 2u), (int)(group & 1u),
                &graphic_index));
        }
        memset(&receipt, 0, sizeof(receipt));
        CHECK(csb_v1_boot_decode_atari_st_graphics_dat_asset_pc34(path,
            graphic_index, &pixels, &width, &height, &receipt));
        CHECK(pixels && receipt.valid && width > 0 && height > 0);
        if (!pixels || width <= 0 || height <= 0) goto next;
        CHECK(csb_v1_csbwin_planar_bitmap_pack_indexed(pixels,
            (uint16_t)width, (uint16_t)height, &packed, &packed_count));
        memset(&bitmap, 0, sizeof(bitmap));
        bitmap.bytes = packed;
        bitmap.width = (uint16_t)width;
        bitmap.height = (uint16_t)height;
        bitmap.byte_stride = (uint16_t)(((width + 15) / 16) * 8);
        CHECK(packed_count == (size_t)bitmap.byte_stride * bitmap.height);
        for (pixel = 0u; packed && pixel < (size_t)width * height; ++pixel) {
            uint8_t color = 0u;
            CHECK(csb_v1_csbwin_planar_bitmap_pixel_at(&bitmap,
                (uint16_t)(pixel % (size_t)width),
                (uint16_t)(pixel / (size_t)width), &color));
            CHECK(color == pixels[pixel]);
        }
next:
        free(packed);
        free(pixels);
    }
}

/* CSBCode.cpp::DrawTeleporter uses item 73+x1 as a 16-pixel strip and,
 * when y2 is not FF, item 69+(y2&7f) as its packed plane-0 shape.  Exercise
 * every native rectangle recipe against the operator-owned Atari data rather
 * than treating the raw records as a decorative table. */
static void check_real_teleporter_composition(const char *path)
{
    CSB_V1_CSBWinViewportLayout022e layout;
    unsigned int index;

    if (!path || !path[0] ||
        !csb_v1_csbwin_viewport_layout_022e_read_graphics_dat(path, &layout) ||
        !layout.valid) return;
    for (index = 0u;
         index < CSB_V1_CSBWIN_LAYOUT_022E_TELEPORTER_RECTANGLE_COUNT;
         ++index) {
        const uint8_t *recipe = layout.teleporter_rectangles[index];
        unsigned char *field_pixels = NULL;
        unsigned char *mask_pixels = NULL;
        uint8_t *field_packed = NULL;
        uint8_t *mask_packed = NULL;
        size_t field_packed_count = 0u;
        size_t mask_packed_count = 0u;
        CSB_V1_CSBWinPlanarBitmap field;
        CSB_V1_CSBWinPlanarBitmap mask;
        CSB_V1_StartupGraphicDecodeReceipt_PC34 receipt;
        uint8_t viewport[224 * 136];
        int field_width = 0;
        int field_height = 0;
        int mask_width = 0;
        int mask_height = 0;

        memset(&receipt, 0, sizeof(receipt));
        CHECK(csb_v1_boot_decode_atari_st_graphics_dat_asset_pc34(
            path, 73u + recipe[0], &field_pixels, &field_width,
            &field_height, &receipt));
        /* IMAGE1 exposes this 512-byte source as a 32x32 indexed raster,
         * while TAG008c98 walks the original bytes as 8-byte (16-pixel)
         * rows.  Reinterpret exactly that same packed storage as 16x64;
         * this is a memory-layout conversion, never a rescale or a new
         * field texture. */
        CHECK(field_pixels && receipt.valid && field_width == 32 &&
              field_height == 32 && recipe[7] == 64u && recipe[1] < recipe[7]);
        if (!field_pixels || field_width != 32 || field_height != 32 ||
            recipe[7] != 64u || recipe[1] >= recipe[7]) goto next;
        CHECK(csb_v1_csbwin_planar_bitmap_pack_indexed(field_pixels,
            (uint16_t)field_width, (uint16_t)field_height, &field_packed,
            &field_packed_count));
        memset(&field, 0, sizeof(field));
        field.bytes = field_packed;
        field.width = 16u;
        field.height = recipe[7];
        field.byte_stride = 8u;
        if (recipe[3] != 0xffu) {
            memset(&receipt, 0, sizeof(receipt));
            CHECK(csb_v1_boot_decode_atari_st_graphics_dat_asset_pc34(
                path, 69u + (recipe[3] & 0x7fu), &mask_pixels, &mask_width,
                &mask_height, &receipt));
            CHECK(mask_pixels && receipt.valid && mask_width == recipe[4] * 2 &&
                  mask_height == recipe[5]);
            if (!mask_pixels || mask_width != recipe[4] * 2 ||
                mask_height != recipe[5]) goto next;
            CHECK(csb_v1_csbwin_planar_bitmap_pack_indexed(mask_pixels,
                (uint16_t)mask_width, (uint16_t)mask_height, &mask_packed,
                &mask_packed_count));
            memset(&mask, 0, sizeof(mask));
            mask.bytes = mask_packed;
            mask.width = (uint16_t)mask_width;
            mask.height = (uint16_t)mask_height;
            mask.byte_stride = (uint16_t)(((mask_width + 15) / 16) * 8);
        } else {
            memset(&mask, 0, sizeof(mask));
        }
        memset(viewport, 0xa5, sizeof(viewport));
        CHECK(field_packed_count == (size_t)field.byte_stride * field.height &&
              (recipe[3] == 0xffu ||
               mask_packed_count == (size_t)mask.byte_stride * mask.height) &&
              csb_v1_csbwin_planar_bitmap_blit_teleporter(
                  &field, recipe[3] == 0xffu ? NULL : &mask, recipe,
                  &layout.rectangles[index], 0u, 0u, viewport, 224, 136, 224));
next:
        free(mask_packed);
        free(field_packed);
        free(mask_pixels);
        free(field_pixels);
    }
}

/* MEDIA009 DUNVIEW.C G0195: all nine source indices, independent of
 * the CSBWin TOC family table and of optional original media. */
static void check_atari_floor_coordinate_sets(void)
{
    static const uint8_t sets[9] = {0,0,0,0,2,0,0,2,0};
    CSB_V1_CSBWinViewportLayout022e layout;
    CSB_V1_DungeonData dungeon;
    CSB_V1_CSBWinFloorDecorationDraw draw;
    memset(&layout, 0, sizeof(layout));
    memset(&dungeon, 0, sizeof(dungeon));
    layout.valid = 1;
    dungeon.square_bytes = 1;
    dungeon.level_count = 1;
    dungeon.map_floor_ornament_count[0] = 1;
    for (unsigned set = 0; set < 3; ++set) {
        for (unsigned cell = 0; cell < 9; ++cell) {
            CSB_V1_CSBWinFloorDecorationDescriptor *d =
                &layout.floor_decoration_descriptors[set][cell];
            d->x1 = 0; d->x2 = 15; d->y1 = set; d->y2 = set;
            d->source_stride = 8; d->source_height = 1;
        }
    }
    /* Source C558 D2C small pressure plate geometry. */
    layout.floor_decoration_descriptors[2][4] =
        (CSB_V1_CSBWinFloorDecorationDescriptor){96,127,80,85,16,6};
    layout.relative_cell_graphic_increment[4] = 3u;
    dungeon.map_floor_ornament_indices[0][0] = 4u;
    CHECK(csb_v1_csbwin_viewport_floor_decoration_draw_atari_st(
        &layout, &dungeon, 0, 1u, 4u, &draw));
    CHECK(draw.valid && draw.graphic_index == 274u && !draw.mirrored &&
          draw.projection.x1 == 96u && draw.projection.y1 == 80u &&
          draw.projection.source_stride == 16u);
    layout.floor_decoration_descriptors[2][4] =
        (CSB_V1_CSBWinFloorDecorationDescriptor){0,15,2,2,8,1};
    layout.relative_cell_graphic_increment[4] = 0u;
    for (unsigned toc = 0; toc < 9; ++toc) {
        dungeon.map_floor_ornament_indices[0][0] = (uint8_t)toc;
        for (unsigned cell = 0; cell < 9; ++cell) {
            CHECK(csb_v1_csbwin_viewport_floor_decoration_draw_atari_st(
                &layout, &dungeon, 0, 1, (uint8_t)cell, &draw));
            CHECK(draw.valid && draw.projection.y1 == sets[toc]);
        }
    }
    /* STARTUP2.C prepares C15 footprints with MEDIA009 G0206 set 1.
     * The six native graphics are 96x9, 80x15, 112x15, 64x29 and
     * 160x29 (the first two share the 96x9 dimensions). */
    {
        static const CSB_V1_CSBWinFloorDecorationDescriptor footprints[9] = {
            {0,95,66,74,48,9}, {64,159,66,74,48,9},
            {128,223,66,74,48,9}, {0,79,75,89,40,15},
            {56,167,75,89,56,15}, {144,223,75,89,40,15},
            {0,63,90,118,32,29}, {32,191,90,118,80,29},
            {160,223,90,118,32,29}
        };
        for (unsigned cell = 0; cell < 9; ++cell) {
            layout.floor_decoration_descriptors[1][cell] = footprints[cell];
            CHECK(csb_v1_csbwin_viewport_floor_footprints_draw_atari_st(
                &layout, (uint8_t)cell, 1, &draw));
            CHECK(draw.valid && memcmp(&draw.projection, &footprints[cell],
                sizeof(draw.projection)) == 0 && draw.mirrored == (cell % 3u != 0u));
        }
    }
}

/* F0110 MEDIA009 shrinks D1C's 16x9 button before palette conversion. */
static void check_atari_door_button_scaling(void)
{
    static const uint8_t boxes[4][4] = {
        {199,204,41,44}, {136,141,41,44},
        {144,155,42,47}, {160,175,44,52}
    };
    uint8_t source[16*9], frame[224*136];
    CSB_V1_CSBWinViewportProjectionRectangle projection;
    memset(source, 10, sizeof(source));
    source[1*16+1] = 2;
    source[0] = 5;
    for (unsigned lane = 0; lane < 4; ++lane) {
        memset(frame, 7, sizeof(frame));
        memset(&projection, 0, sizeof(projection));
        projection.x1 = boxes[lane][0]; projection.x2 = boxes[lane][1];
        projection.y1 = boxes[lane][2]; projection.y2 = boxes[lane][3];
        projection.source_stride = 8; projection.source_height = 9;
        CHECK(csb_v1_csbwin_atari_door_button_blit(lane, source, 16, 9,
            &projection, frame, 224, 136));
        CHECK(frame[projection.y1*224 + projection.x1] ==
            (lane < 2 ? 12 : lane == 2 ? 1 : 5));
        CHECK(frame[projection.y1*224 + projection.x1 + 1] == 7);
        /* G0198/G0199 map the final source color as well as colors 0..14. */
        memset(source, 15, sizeof(source));
        memset(frame, 7, sizeof(frame));
        CHECK(csb_v1_csbwin_atari_door_button_blit(lane, source, 16, 9,
            &projection, frame, 224, 136));
        CHECK(frame[projection.y1*224 + projection.x1] ==
            (lane < 2 ? 2 : lane == 2 ? 13 : 15));
        memset(source, 10, sizeof(source));
        source[1*16+1] = 2;
        source[0] = 5;
    }
}

static void check_atari_door_animation_indices(void)
{
    static const unsigned expected[4][6] = {
        {0,1,2,3,4,5}, {2,1,0,5,4,3},
        {3,4,5,0,1,2}, {5,4,3,2,1,0}
    };
    CSB_V1_RuntimeProfile runtime;
    uint8_t pixels[6] = {0,1,2,3,4,5};
    memset(&runtime, 0, sizeof(runtime));
    runtime.csbwin_random_seed_valid = 1;
    runtime.csbwin_random_seed = 0;
    CHECK(csb_v1_csbwin_atari_door_animation_prepare(&runtime, pixels, 3, 2));
    /* Seed 0 gives horizontal=0, vertical=1 after two F0028 draws. */
    CHECK(runtime.csbwin_random_seed == UINT32_C(0x0bc9e3fa));
    CHECK(pixels[0] == 3 && pixels[1] == 4 && pixels[2] == 5 &&
          pixels[3] == 0 && pixels[4] == 1 && pixels[5] == 2);
    runtime.csbwin_random_seed_valid = 0;
    CHECK(!csb_v1_csbwin_atari_door_animation_prepare(&runtime, pixels, 3, 2));
    for (unsigned mode = 0; mode < 4; ++mode)
        for (unsigned y = 0; y < 2; ++y)
            for (unsigned x = 0; x < 3; ++x)
                CHECK(csb_v1_csbwin_atari_door_animation_index(3, 2, x, y,
                    mode & 1u, mode & 2u) == expected[mode][y*3+x]);
}

int main(void)
{
    uint8_t graphic[CSB_V1_CSBWIN_LAYOUT_0232_DECODED_SIZE];
    uint8_t objdesc[CSB_V1_CSBWIN_OBJDESC_022F_DECODED_SIZE];
    CSB_V1_CSBWinLayout0232 layout;
    CSB_V1_CSBWinHudMaterialPlan0232 plan;
    char path[512];
    const char *tmpdir;
    const char *real_graphics_dat;
    const char *real_dungeon_dat;
    int index;

    /* F0172 selects roomPIT only when PIT_OPEN is set. Exercise the
     * production Atari viewport dispatch predicate for every square byte. */
    for (unsigned int raw = 0u; raw < 256u; ++raw) {
        const int expected = (raw & 0xe8u) == 0x48u;
        CHECK(csb_v1_csbwin_viewport_square_is_open_pit((uint8_t)raw) == expected);
    }
    check_footprint_window();

    memset(objdesc, 0, sizeof(objdesc));
    put_be16(objdesc, CSB_V1_CSBWIN_OBJDESC_022F_TABLE_OFFSET, 0x1234);
    objdesc[CSB_V1_CSBWIN_OBJDESC_022F_TABLE_OFFSET + 2u] = 0x56u;
    objdesc[CSB_V1_CSBWIN_OBJDESC_022F_TABLE_OFFSET + 3u] = 0xfdu;
    put_be16(objdesc, CSB_V1_CSBWIN_OBJDESC_022F_TABLE_OFFSET + 4u, 0x0401);
    put_be16(objdesc, CSB_V1_CSBWIN_OBJDESC_022F_TABLE_OFFSET +
             179u * CSB_V1_CSBWIN_OBJDESC_022F_RECORD_SIZE, 0x007fu);
    put_be16(objdesc, CSB_V1_CSBWIN_OBJDESC_022F_G0238_OFFSET + 45u * 6u + 4u,
             0x1f00u);
    {
        CSB_V1_CSBWinObjectDescriptionTable022f table;
        unsigned int weapon_ordinal = 0u;
        CHECK(csb_v1_csbwin_objdesc_022f_decode(objdesc, sizeof(objdesc),
                                                 &table));
        CHECK(table.valid && table.entries[0].object_type == 0x1234 &&
              table.entries[0].graphic_class == 0x56u &&
              table.entries[0].attack_class == -3 &&
              table.entries[0].carry_locations == 0x0401u &&
              table.entries[179].object_type == 0x007f);
        CHECK(!csb_v1_csbwin_objdesc_022f_decode(objdesc,
            sizeof(objdesc) - 1u, &table));
        CHECK(!csb_v1_csbwin_objdesc_022f_decode(NULL, sizeof(objdesc),
                                                  &table));
        CHECK(!csb_v1_csbwin_objdesc_022f_decode(objdesc, sizeof(objdesc),
                                                  NULL));
        CHECK(csb_v1_csbwin_objdesc_022f_weapon_m066(
                  objdesc, sizeof(objdesc), 45u, &weapon_ordinal) &&
              weapon_ordinal == 31u);
        CHECK(csb_v1_csbwin_objdesc_022f_weapon_m066(
                  objdesc, sizeof(objdesc), 0u, &weapon_ordinal) &&
              weapon_ordinal == 0u);
        CHECK(!csb_v1_csbwin_objdesc_022f_weapon_m066(
                  objdesc, sizeof(objdesc),
                  CSB_V1_CSBWIN_OBJDESC_022F_G0238_COUNT,
                  &weapon_ordinal));
        CHECK(!csb_v1_csbwin_objdesc_022f_weapon_m066(
                  objdesc, sizeof(objdesc) - 1u, 0u, &weapon_ordinal));
    }

    {
        uint16_t panel_graphic = 0u;
        CHECK(csb_v1_csbwin_door_panel_graphic_index(0u, 0u, 2u,
                                                      &panel_graphic) &&
              panel_graphic == 108u);
        CHECK(csb_v1_csbwin_door_panel_graphic_index(0u, 0u, 1u,
                                                      &panel_graphic) &&
              panel_graphic == 109u);
        CHECK(csb_v1_csbwin_door_panel_graphic_index(0u, 0u, 0u,
                                                      &panel_graphic) &&
              panel_graphic == 110u);
        CHECK(csb_v1_csbwin_door_panel_graphic_index(15u, 1u, 2u,
                                                      &panel_graphic) &&
              panel_graphic == 153u);
        CHECK(csb_v1_csbwin_door_panel_graphic_index(15u, 1u, 0u,
                                                      &panel_graphic) &&
              panel_graphic == 155u);
        CHECK(!csb_v1_csbwin_door_panel_graphic_index(16u, 0u, 0u,
                                                       &panel_graphic));
        CHECK(!csb_v1_csbwin_door_panel_graphic_index(0u, 2u, 0u,
                                                       &panel_graphic));
        CHECK(!csb_v1_csbwin_door_panel_graphic_index(0u, 0u, 3u,
                                                       &panel_graphic));
    }

    {
        uint8_t viewport_layout[CSB_V1_CSBWIN_LAYOUT_022E_DECODED_SIZE];
        CSB_V1_CSBWinViewportLayout022e decoded_layout;
        CSB_V1_CSBWinViewportMaterialPlan material_plan;
        memset(viewport_layout, 0, sizeof(viewport_layout));
        for (index = 0; index < CSB_V1_CSBWIN_VIEWPORT_WALL_COUNT; ++index) {
            uint8_t *rect = viewport_layout +
                CSB_V1_CSBWIN_LAYOUT_022E_WALL_RECTANGLE_OFFSET +
                (size_t)index * 8u;
            rect[0] = (uint8_t)(10 + index);
            rect[1] = (uint8_t)(20 + index);
            rect[2] = 30u;
            rect[3] = 40u;
            rect[4] = 24u;
            rect[5] = 64u;
            rect[6] = 4u;
            rect[7] = 2u;
        }
        for (index = 0;
             (unsigned int)index <
                 CSB_V1_CSBWIN_LAYOUT_022E_TELEPORTER_RECTANGLE_COUNT;
             ++index) {
            uint8_t *rect = viewport_layout +
                CSB_V1_CSBWIN_LAYOUT_022E_TELEPORTER_RECTANGLE_OFFSET +
                (size_t)index * 8u;
            rect[0] = (uint8_t)index;
            rect[1] = (uint8_t)(index + 1);
            rect[2] = (uint8_t)(index + 2);
            rect[3] = (uint8_t)(index + 3);
            rect[4] = (uint8_t)(index + 4);
            rect[5] = (uint8_t)(index + 5);
            rect[6] = (uint8_t)(index + 6);
            rect[7] = (uint8_t)(index + 7);
        }
        CHECK(csb_v1_csbwin_viewport_layout_022e_decode(
            viewport_layout, sizeof(viewport_layout), &decoded_layout));
        CHECK(decoded_layout.valid && decoded_layout.rectangles[0].x1 == 10u &&
              decoded_layout.rectangles[13].x2 == 33u &&
              decoded_layout.rectangles[6].source_stride == 24u &&
              decoded_layout.teleporter_rectangles[0][0] == 0u &&
              decoded_layout.teleporter_rectangles[11][7] == 18u);
        check_viewport_wall_plan(&decoded_layout, 2u);
        memset(&material_plan, 0, sizeof(material_plan));
        CHECK(csb_v1_csbwin_viewport_build_f0128_material_plan(
            2u, 2u, &decoded_layout, &material_plan));
        CHECK(material_plan.valid && material_plan.floor_graphic_index == 79u &&
              material_plan.ceiling_graphic_index == 80u &&
              material_plan.palette_graphic_index == 0x232u &&
              material_plan.wall_command_count ==
                  CSB_V1_CSBWIN_VIEWPORT_WALL_DRAW_COUNT &&
              material_plan.wall_commands[0].wall ==
                  CSB_V1_CSBWIN_VIEWPORT_WALL_F3L2 &&
              material_plan.wall_commands[0].graphic_index == 115u &&
              material_plan.wall_commands[12].wall ==
                  CSB_V1_CSBWIN_VIEWPORT_WALL_F0R1 &&
              material_plan.wall_commands[12].graphic_index == 110u &&
              material_plan.plan_hash != 0u);
        CHECK(!csb_v1_csbwin_viewport_build_f0128_material_plan(
            16u, 2u, &decoded_layout, &material_plan));
        check_viewport_door_plans(&decoded_layout);
        check_atari_stair_ceiling_pass();
        check_atari_near_stair_material(&decoded_layout);
        check_atari_floor_pit_material_plan();
        check_wall_projection_blit(&decoded_layout);
        viewport_layout[CSB_V1_CSBWIN_LAYOUT_022E_WALL_RECTANGLE_OFFSET + 4u] = 0u;
        CHECK(!csb_v1_csbwin_viewport_layout_022e_decode(
            viewport_layout, sizeof(viewport_layout), &decoded_layout));
        CHECK(!csb_v1_csbwin_viewport_layout_022e_decode(
            viewport_layout, sizeof(viewport_layout) - 1u, &decoded_layout));
    }

    memset(graphic, 0, sizeof(graphic));
    for (index = 0; index < 4; ++index) {
        put_rect(graphic, 376u + (size_t)index * 8u,
                 10 + index * 20, 29 + index * 20, 30, 45);
    }
    put_rect(graphic, 424u, 100, 115, 48, 59);
    put_rect(graphic, 432u, 100, 115, 64, 75);
    put_rect(graphic, 864u, 110, 157, 80, 91);
    put_rect(graphic, 872u, 110, 181, 92, 103);
    put_rect(graphic, 880u, 110, 181, 69, 80);
    put_rect(graphic, 904u, 110, 181, 69, 100);
    put_rect(graphic, 1802u, 216, 319, 88, 159);
    put_rect(graphic, 1818u, 216, 319, 160, 199);
    put_be16(graphic, 914u, 112);
    put_be16(graphic, 916u, 71);
    put_be16(graphic, 918u, 44);
    put_be16(graphic, 914u + 45u * 6u, 224);
    put_be16(graphic, 914u + 45u * 6u + 2u, 96);
    put_be16(graphic, 914u + 45u * 6u + 4u, 179);
    for (index = 0; index < 7; ++index) {
        put_be16(graphic, 1218u + (size_t)index * 2u, index * 16);
    }
    put_be16(graphic, 914u + 8u * 6u, 12);
    put_be16(graphic, 914u + 8u * 6u + 2u, 24);
    put_be16(graphic, 1278u, 0x0123);
    put_be16(graphic, 1278u + 2u * 16u + 30u, 0x0765);
    put_be16(graphic, 1534u, 1);
    put_be16(graphic, 1534u + 138u, 562);

    CHECK(csb_v1_csbwin_layout_0232_decode(graphic, sizeof(graphic), &layout));
    {
        uint16_t graphic_index = 0;
        uint8_t rectangle_index = 0u;
        int mirrored = 0;
        CHECK(csb_v1_csbwin_viewport_graphic_index(0u, 0u, &graphic_index) &&
              graphic_index == 77u);
        CHECK(csb_v1_csbwin_viewport_graphic_index(3u, 12u, &graphic_index) &&
              graphic_index == 128u);
        CHECK(!csb_v1_csbwin_viewport_graphic_index(16u, 0u, &graphic_index));
        CHECK(!csb_v1_csbwin_viewport_graphic_index(0u, 13u, &graphic_index));
        CHECK(csb_v1_csbwin_floor_ceiling_graphic_index(3u, 1, &graphic_index) &&
              graphic_index == 82u);
        CHECK(csb_v1_csbwin_packed_byte_width(224u, &graphic_index) &&
              graphic_index == 112u);
        CHECK(csb_v1_csbwin_packed_byte_width(45u, &graphic_index) &&
              graphic_index == 23u);
        CHECK(!csb_v1_csbwin_packed_byte_width(0u, &graphic_index));
        CHECK(csb_v1_csbwin_viewport_wall_source(0u,
            CSB_V1_CSBWIN_VIEWPORT_WALL_F3L2, &graphic_index, &mirrored) &&
              graphic_index == 89u && !mirrored);
        CHECK(csb_v1_csbwin_viewport_wall_source(0u,
            CSB_V1_CSBWIN_VIEWPORT_WALL_F3R2, &graphic_index, &mirrored) &&
              graphic_index == 89u && mirrored);
        CHECK(csb_v1_csbwin_viewport_wall_source(3u,
            CSB_V1_CSBWIN_VIEWPORT_WALL_F0R1, &graphic_index, &mirrored) &&
              graphic_index == 123u && !mirrored);
        {
            static const uint8_t expected_rectangles[
                CSB_V1_CSBWIN_VIEWPORT_WALL_COUNT] = {
                13u, 1u, 0u, 2u, 12u, 4u, 3u, 5u, 7u, 6u, 8u, 10u, 9u,
                11u
            };
            unsigned int wall;
            for (wall = 0u; wall < CSB_V1_CSBWIN_VIEWPORT_WALL_COUNT; ++wall) {
                uint8_t rectangle_index = UINT8_MAX;
                CHECK(csb_v1_csbwin_viewport_wall_projection_rectangle(
                    (CSB_V1_CSBWinViewportWall)wall, &rectangle_index));
                CHECK(rectangle_index == expected_rectangles[wall]);
            }
        }
        CHECK(!csb_v1_csbwin_viewport_wall_projection_rectangle(
            CSB_V1_CSBWIN_VIEWPORT_WALL_COUNT, &rectangle_index));
        CHECK(!csb_v1_csbwin_viewport_wall_source(0u,
            CSB_V1_CSBWIN_VIEWPORT_WALL_F0, &graphic_index, &mirrored));
        CHECK(!csb_v1_csbwin_viewport_wall_source(0u,
            CSB_V1_CSBWIN_VIEWPORT_WALL_COUNT, &graphic_index, &mirrored));
    }
    CHECK(layout.valid);
    CHECK(layout.party_direction[3].x1 == 70 && layout.party_direction[3].x2 == 89);
    CHECK(layout.eye_box.y1 == 48 && layout.mouth_box.y1 == 64);
    CHECK(layout.food_water_box.x2 == 181 && layout.poison_box.y2 == 91);
    CHECK(layout.food_label_box.y1 == 69 && layout.water_label_box.y1 == 92);
    CHECK(layout.movement_box.x1 == 216 && layout.movement_box.y2 == 159);
    CHECK(layout.magic_box.x2 == 319 && layout.magic_box.y1 == 160);
    CHECK(layout.icon_display[0].pixel_x == 112 &&
          layout.icon_display[0].pixel_y == 71 &&
          layout.icon_display[0].object_type == 44);
    CHECK(layout.icon_display[45].pixel_x == 224 &&
          layout.icon_display[45].object_type == 179);
    CHECK(layout.object_graphic_first[0] == 0 &&
          layout.object_graphic_first[6] == 96);
    CHECK(layout.default_graphic_list[0] == 1 &&
          layout.default_graphic_list[69] == 562);
    CHECK(layout.viewport_palettes[0][0] == 0x0123u &&
          layout.viewport_palettes[1][15] == 0x0765u);
    {
        uint8_t charges[8] = { 10u, 0u, 0u, 0u, 0u, 0u, 0u, 0u };
        uint8_t palette_index = UINT8_MAX;
        layout.palette_brightness[0] = 100;
        layout.palette_brightness[1] = 80;
        layout.palette_brightness[2] = 60;
        layout.palette_brightness[3] = 40;
        layout.palette_brightness[4] = 20;
        layout.palette_brightness[5] = 0;
        layout.torch_light_power[10] = 64;
        CHECK(csb_v1_csbwin_layout_0232_select_light_palette(
            &layout, 0, 0, charges, &palette_index) && palette_index == 0u);
        CHECK(csb_v1_csbwin_layout_0232_select_light_palette(
            &layout, 1, 0, charges, &palette_index) && palette_index == 2u);
        /* F0337 consumes five lit hands with weights 64,32,16,8,4.
         * Four hands would total 120 and select row 1 at this threshold. */
        memset(charges, 0, sizeof(charges));
        charges[0] = charges[1] = charges[2] =
            charges[3] = charges[4] = 10u;
        layout.palette_brightness[0] = 123;
        layout.palette_brightness[1] = 80;
        layout.torch_light_power[10] = 64;
        CHECK(csb_v1_csbwin_layout_0232_select_light_palette(
            &layout, 1, 0, charges, &palette_index) && palette_index == 0u);
        /* F0337 sorts four times. With this order the fifth entry is
         * zero after those swaps, although other nonzero entries remain.
         * The four contributions total 94, below the threshold of 95. */
        {
            const uint8_t ordered[8] = {1, 2, 3, 4, 0, 5, 6, 7};
            for (int i = 1; i <= 7; ++i) layout.torch_light_power[i] = i * 8;
            layout.palette_brightness[0] = 95;
            CHECK(csb_v1_csbwin_layout_0232_select_light_palette(
                &layout, 1, 0, ordered, &palette_index) && palette_index == 1u);
        }
        memset(charges, 0, sizeof(charges));
        layout.palette_brightness[0] = 100;
        layout.palette_brightness[1] = 80;
        CHECK(csb_v1_csbwin_layout_0232_select_light_palette(
            &layout, 1, 0, charges, &palette_index) && palette_index == 5u);
    }
    CHECK(csb_v1_csbwin_layout_0232_rect_is_screen_valid(&layout.movement_box));
    CHECK(!csb_v1_csbwin_layout_0232_rect_is_screen_valid(NULL));
    CHECK(csb_v1_csbwin_layout_0232_build_hud_material_plan(&layout, &plan));
    CHECK(plan.valid && plan.count == CSB_V1_CSBWIN_LAYOUT_0232_HUD_MATERIAL_COUNT);
    CHECK(plan.entries[0].graphic_index == 13u &&
          plan.entries[0].destination.y1 == 88);
    CHECK(plan.entries[1].graphic_index == 9u &&
          plan.entries[1].destination.y1 == 160);
    for (index = 0; index < (int)plan.count; ++index) {
        CHECK(plan.entries[index].kind !=
                  CSB_V1_CSBWIN_HUD_MATERIAL_FOOD_WATER &&
              plan.entries[index].kind !=
                  CSB_V1_CSBWIN_HUD_MATERIAL_FOOD_LABEL &&
              plan.entries[index].kind !=
                  CSB_V1_CSBWIN_HUD_MATERIAL_WATER_LABEL &&
              plan.entries[index].kind != CSB_V1_CSBWIN_HUD_MATERIAL_POISON);
    }
    {
        CSB_V1_CSBWinInventoryIconMaterial0232 material;
        CHECK(csb_v1_csbwin_layout_0232_build_inventory_icon_material(
            &layout, 0u, 17u, &material));
        CHECK(material.valid && material.graphic_index == 43u &&
              material.source_x == 16u && material.source_y == 0u &&
              material.destination.pixel_x == 12 &&
              material.destination.pixel_y == 24);
        CHECK(csb_v1_csbwin_layout_0232_build_inventory_icon_material(
            &layout, 29u, 99u, &material));
        CHECK(material.valid && material.graphic_index == 48u &&
              material.source_x == 48u && material.source_y == 0u);
        {
            uint16_t source_slot = UINT16_MAX;
            CHECK(csb_v1_csbwin_layout_0232_inventory_slot_at_point(
                &layout, 48, 33, 60, 57, &source_slot) && source_slot == 0u);
            CHECK(csb_v1_csbwin_layout_0232_inventory_slot_at_point(
                &layout, 48, 33, 75, 72, &source_slot) && source_slot == 0u);
            CHECK(!csb_v1_csbwin_layout_0232_inventory_slot_at_point(
                &layout, 48, 33, 59, 56, &source_slot) &&
                source_slot == UINT16_MAX);
        }
        CHECK(!csb_v1_csbwin_layout_0232_build_inventory_icon_material(
            &layout, 30u, 0u, &material));
    }
    check_hud_composition(&plan);
    check_atari_large_heap_wall_flip();
    layout.magic_box.y2 = 200;
    CHECK(!csb_v1_csbwin_layout_0232_rect_is_screen_valid(&layout.magic_box));
    CHECK(!csb_v1_csbwin_layout_0232_decode(graphic, sizeof(graphic) - 1u, &layout));
    CHECK(!csb_v1_csbwin_layout_0232_decode(NULL, sizeof(graphic), &layout));
    CHECK(!csb_v1_csbwin_layout_0232_decode(graphic, sizeof(graphic), NULL));

    tmpdir = getenv("TMPDIR");
    if (!tmpdir || !tmpdir[0]) tmpdir = ".";
    snprintf(path, sizeof(path), "%s/firestaff-csbwin-layout-0232-%lu.dat",
             tmpdir, (unsigned long)clock());
    CHECK(write_standard_graphics_dat(path, graphic));
    CHECK(csb_v1_csbwin_layout_0232_read_graphics_dat(path, &layout));
    CHECK(layout.valid && layout.party_direction[0].x1 == 10);
    remove(path);

    /* The fixture proves format mechanics.  CI/users may additionally point
     * this at a legally supplied Atari/CSBWin GRAPHICS.DAT to prove that the
     * fixed offsets survive real source bytes. */
    check_atari_floor_coordinate_sets();
    check_atari_door_animation_indices();
    check_atari_door_button_scaling();
    real_graphics_dat = getenv("FIRESTAFF_CSBWIN_GRAPHICS_DAT");
    real_dungeon_dat = getenv("FIRESTAFF_CSBWIN_DUNGEON_DAT");
    if (real_graphics_dat && real_graphics_dat[0] &&
        !is_csbwin_graphics_dat(real_graphics_dat)) {
        fprintf(stderr,
                "SKIP: FIRESTAFF_CSBWIN_GRAPHICS_DAT is not a CSBWin "
                "563-entry Atari GRAPHICS.DAT: %s\n",
                real_graphics_dat);
    } else {
        check_real_layout(real_graphics_dat);
        check_real_objdesc(real_graphics_dat);
        check_real_hud_composition(real_graphics_dat);
        check_real_viewport_wall_catalog(real_graphics_dat);
        check_real_viewport_projection_layout(real_graphics_dat);
        check_real_atari_stair_edges(real_graphics_dat);
        check_real_atari_floor_pit_material(real_graphics_dat);
    check_real_viewport_wall_plan(real_graphics_dat);
    check_real_viewport_planar_roundtrip(real_graphics_dat);
    check_real_teleporter_composition(real_graphics_dat);
    check_floor_decoration_source_stride();
    check_real_floor_decorations(real_graphics_dat, real_dungeon_dat);
    check_atari_door_ornament_coordinate_sets();
    check_atari_door_window_plan();
    check_atari_door_ornaments(real_graphics_dat, real_dungeon_dat);
    check_real_false_wall_material(real_dungeon_dat);
    }

    if (failures) return 1;
    puts("PASS: CSBWin GRAPHICS.DAT 0x232/0x22e layout decode");
    return 0;
}
