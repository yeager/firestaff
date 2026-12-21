/* Runtime-family admission from the supplied CSB Amiga preservation media.
 *
 * This is deliberately separate from the PC3.4 IMG3 startup decoder: the
 * Amiga retail file is a big-endian DMCSB2 container whose source records
 * are decoded by the native IMG1 consumer.  ZIP and ADF members are held in
 * RAM for their complete lifetime; no game member is materialized on disk. */

#include "csb_v1_amiga_graphics_dat.h"
#include "csb_v1_inscription_presentation.h"
#include "firestaff_amiga_adf.h"
#include "firestaff_zip_extract.h"

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    unsigned char *bytes;
    size_t size;
} GraphicsCapture;

static int capture_graphics_dat(const char *name, const uint8_t *bytes,
                                size_t size, void *user_data)
{
    GraphicsCapture *capture = (GraphicsCapture *)user_data;
    if (!capture || !name || !bytes || strcmp(name, "Graphics.DAT") != 0)
        return 77;
    capture->bytes = (unsigned char *)malloc(size);
    if (!capture->bytes) return -1;
    memcpy(capture->bytes, bytes, size);
    capture->size = size;
    return 1;
}

static int decode_range(const unsigned char *graphics, size_t size,
                        unsigned int first, unsigned int last,
                        const char *family)
{
    unsigned char pixels[640u * 400u];
    unsigned int index;
    for (index = first; index <= last; ++index) {
        uint16_t width = 0u, height = 0u;
        if (!csb_v1_amiga_graphics_decode_item(graphics, size,
                                                (uint16_t)index, pixels,
                                                sizeof(pixels), &width,
                                                &height) || width == 0u ||
            height == 0u || width > 640u || height > 400u) {
            fprintf(stderr, "FAIL: Amiga %s C%03u did not decode\n",
                    family, index);
            return 0;
        }
    }
    return 1;
}

static int decode_m648_font(const unsigned char *graphics, size_t size)
{
    unsigned char pixels[640u * 400u];
    uint16_t width = 0u, height = 0u;
    size_t pixel;
    if (!csb_v1_amiga_graphics_decode_item(graphics, size, 258u, pixels,
            sizeof(pixels), &width, &height) || width < 288u || width > 640u ||
        height != 8u) {
        fputs("FAIL: original Amiga M648 inscription font dimensions\n", stderr);
        return 0;
    }
    for (pixel = 0u; pixel < (size_t)width * height; ++pixel) {
        if (pixels[pixel] > 15u) {
            fputs("FAIL: original Amiga M648 index outside four-bit palette\n",
                  stderr);
            return 0;
        }
    }
    return 1;
}

static int verify_original_unreadable_inscription_clip(
    const unsigned char *graphics, size_t size)
{
    CSB_V1_AmigaGraphicsItem layout_item;
    unsigned char wall_pixels[640u * 400u];
    uint16_t source_width = 0u, source_height = 0u;
    int shift_x, shift_y;
    int full_x, full_y, clipped_x, clipped_y;
    int width, height;
    int line_x[4], line_y[4];
    if (!csb_v1_amiga_graphics_item(graphics, size, 696u, &layout_item) ||
        layout_item.compressedByteCount != layout_item.decompressedByteCount ||
        (size_t)layout_item.dataOffset > size ||
        (size_t)layout_item.decompressedByteCount >
            size - (size_t)layout_item.dataOffset ||
        !csb_v1_amiga_graphics_decode_item(graphics, size, 259u,
            wall_pixels, sizeof(wall_pixels), &source_width, &source_height))
        return 0;
    /* ReDMCSB DUNVIEW.C F0107:3878-3901 sets G2155 from G0204 for
     * a one-line D3L side inscription. COORD.C F0635 then resolves the
     * authentic C696 row using that clipped height. */
    width = (source_width * 14 + 7) >> 5;
    height = (source_height * 14 + 7) >> 5;
    if (width <= 0 || height <= 0 ||
        !csb_v1_unreadable_inscription_shift(
            2, 1, width, &shift_x, &shift_y) ||
        shift_x != width || shift_y != 5 || height <= shift_y ||
        !csb_v1_inscription_media720_f0635_wall_ornament_anchor(
            graphics + layout_item.dataOffset,
            layout_item.decompressedByteCount, 1, 0, 2,
            width, height, &full_x, &full_y) ||
        !csb_v1_inscription_media720_f0635_wall_ornament_anchor(
            graphics + layout_item.dataOffset,
            layout_item.decompressedByteCount, 1, 0, 2,
            width, shift_y, &clipped_x, &clipped_y) ||
        full_x != clipped_x || full_y == clipped_y) {
        fputs("FAIL: authentic Amiga C696 did not resolve clipped F0107 geometry\n",
              stderr);
        return 0;
    }
    if (!csb_v1_inscription_media720_f0635_lines(
            graphics + layout_item.dataOffset,
            layout_item.decompressedByteCount, 1, line_x, line_y) ||
        line_x[0] != 112 || line_x[1] != 112 ||
        line_x[2] != 112 || line_x[3] != 112) {
        fputs("FAIL: authentic Amiga C696 inscription line centers\n", stderr);
        return 0;
    }
    printf("PASS: authentic Amiga C696 anchors a one-line M615 plaque at clipped height %d\n",
           shift_y);
    return 1;
}

static int verify_original_door_frame_dimensions(
    const unsigned char *graphics, size_t size)
{
    /* ReDMCSB DUNVIEW.C F0096 binds M655-M660 to the native
     * MEDIA720 A33 wall-set-zero door-frame records (indices 87-92).
     * These dimensions are the decoded bitmap dimensions, before blitting. */
    static const uint16_t dimensions[6][2] = {
        {25u, 94u}, {18u, 65u}, {10u, 42u},
        {16u, 43u}, {102u, 4u}, {70u, 3u}
    };
    unsigned char pixels[640u * 400u];
    for (unsigned int i = 0u; i < 6u; ++i) {
        uint16_t width = 0u, height = 0u;
        if (!csb_v1_amiga_graphics_decode_item(graphics, size,
                (uint16_t)(87u + i), pixels, sizeof(pixels),
                &width, &height) ||
            width != dimensions[i][0] || height != dimensions[i][1]) {
            fprintf(stderr, "FAIL: original Amiga M%u frame %ux%u\n",
                    655u + i, (unsigned int)width, (unsigned int)height);
            return 0;
        }
    }
    puts("PASS: original Amiga M655-M660 door-frame dimensions");
    return 1;
}

static int verify_original_front_door_anchors(
    const unsigned char *graphics, size_t size)
{
    /* DUNVIEW.C F0118/F0119/F0124 select these MEDIA720 C696
     * zones for M657/M660/M655/M659. The expected origins are the
     * native runtime frame origins, before viewport clipping. */
    static const struct {
        unsigned int graphic;
        int zone, x, y;
    } frames[] = {
        {89u, 722, 82, 27}, {89u, 723, 132, 27},
        {92u, 730, 77, 21}, {88u, 724, 65, 21},
        {88u, 725, 141, 21}, {91u, 733, 61, 12},
        {87u, 726, 44, 13}, {87u, 727, 155, 13}
    };
    CSB_V1_AmigaGraphicsItem layout;
    unsigned char pixels[640u * 400u];
    if (!csb_v1_amiga_graphics_item(graphics, size, 696u, &layout) ||
        layout.compressedByteCount != layout.decompressedByteCount ||
        (size_t)layout.dataOffset > size ||
        (size_t)layout.decompressedByteCount > size - (size_t)layout.dataOffset)
        return 0;
    for (size_t i = 0u; i < sizeof(frames) / sizeof(frames[0]); ++i) {
        uint16_t width = 0u, height = 0u;
        int x = 0, y = 0;
        if (!csb_v1_amiga_graphics_decode_item(graphics, size,
                (uint16_t)frames[i].graphic, pixels, sizeof(pixels),
                &width, &height) ||
            !csb_v1_media720_f0635_amiga_object_origin(
                graphics + layout.dataOffset, layout.decompressedByteCount,
                frames[i].zone, width, height, 0, 0, &x, &y) ||
            x != frames[i].x || y != frames[i].y) {
            fprintf(stderr, "FAIL: Amiga C696 zone %d origin (%d,%d)\n",
                    frames[i].zone, x, y);
            return 0;
        }
    }
    puts("PASS: original Amiga C696 D3C/D2C/D1C door-frame anchors");
    return 1;
}

static int verify_original_stair_zones(const unsigned char *graphics, size_t size)
{
    static const int zones[] = {811, 812, 824, 825};
    /* ReDMCSB DUNVIEW.C F0127:8241-8273 uses C06/C13 for the
     * two D0C halves, rather than the D1L bitmaps C04/C11. */
    static const int offsets[] = {6, 6, 13, 13};
    CSB_V1_AmigaGraphicsItem layout;
    unsigned char pixels[640u * 400u];
    if (!csb_v1_amiga_graphics_item(graphics, size, 696u, &layout) ||
        layout.compressedByteCount != layout.decompressedByteCount ||
        (size_t)layout.dataOffset > size ||
        (size_t)layout.decompressedByteCount > size - (size_t)layout.dataOffset)
        return 0;
    for (unsigned int wall_set = 0u; wall_set < 4u; ++wall_set) {
        for (size_t i = 0u; i < sizeof(zones) / sizeof(zones[0]); ++i) {
            uint16_t width = 0u, height = 0u;
            int x = 0, y = 0;
            unsigned int graphic = 108u + wall_set * 40u + (unsigned int)offsets[i];
            if (!csb_v1_amiga_graphics_decode_item(graphics, size,
                    (uint16_t)graphic, pixels, sizeof(pixels), &width, &height) ||
                !csb_v1_media720_f0635_amiga_object_origin(
                    graphics + layout.dataOffset, layout.decompressedByteCount,
                    zones[i], width, height, 0, 0, &x, &y)) {
                fprintf(stderr, "FAIL: Amiga C696 stair set %u zone %d\n",
                        wall_set, zones[i]);
                return 0;
            }
        }
    }
    puts("PASS: original Amiga C696 resolves D0C C06/C13 stair halves");
    return 1;
}

static int verify_original_floor_ornament_zones(
    const unsigned char *graphics, size_t size)
{
    static const int increments[11] = { 0, 0, 0, 1, 0, 2, 3, 2, 4, 5, 4 };
    CSB_V1_AmigaGraphicsItem layout;
    unsigned char pixels[640u * 400u];
    unsigned int placements = 0u, source_null = 0u;
    if (!csb_v1_amiga_graphics_item(graphics, size, 696u, &layout) ||
        layout.compressedByteCount != layout.decompressedByteCount ||
        (size_t)layout.dataOffset > size ||
        (size_t)layout.decompressedByteCount > size - (size_t)layout.dataOffset)
        return 0;
    for (int selector = 0; selector < 9; ++selector) {
        for (int view = 0; view < 11; ++view) {
            const int graphic = 385 + selector * 6 + increments[view];
            const int zone = 1500 + view;
            uint16_t width = 0u, height = 0u;
            int x = 0, y = 0;
            const int resolved =
                csb_v1_amiga_graphics_decode_item(graphics, size,
                    (uint16_t)graphic, pixels, sizeof(pixels), &width, &height) &&
                csb_v1_media720_f0635_amiga_floor_ornament_origin(
                    graphics + layout.dataOffset,
                    layout.decompressedByteCount, graphic, zone,
                    (int)width, (int)height, &x, &y);
            if (!resolved) {
                /* C1500/C1501 are centered outside C4. F0635 retains a
                 * one-pixel sliver for the two 40-pixel source graphics;
                 * narrower graphics in these far lanes are fully clipped. */
                if (view > 1) {
                    fprintf(stderr,
                        "FAIL: Amiga C696 missing F0108 selector %d view %d\n",
                        selector, view);
                    return 0;
                }
                ++source_null;
            } else {
                if (view < 2 &&
                    (selector > 1 || width != 40u || height != 6u ||
                     x != (view == 0 ? -39 : 223) || y != 66)) {
                    fputs("FAIL: unexpected clipped Amiga floor ornament\n", stderr);
                    return 0;
                }
                ++placements;
            }
        }
    }
    printf("PASS: original Amiga C696 resolves %u F0108 placements; "
           "%u far-lane placements match source NULL\n", placements, source_null);
    if (placements != 85u || source_null != 14u) return 0;

    /* ReDMCSB DEFS.H MEDIA720 M639/M749-M753 binds the C15 recursive
     * footprint layer to graphics 379-384. G0102[15] remains zero-initialized
     * in this media branch, so it uses the default F0635 floor zones. */
    placements = 0u;
    source_null = 0u;
    for (int view = 0; view < 11; ++view) {
        const int graphic = 379 + increments[view];
        const int zone = 1500 + view;
        uint16_t width = 0u, height = 0u;
        int x = 0, y = 0;
        const int decoded = csb_v1_amiga_graphics_decode_item(graphics, size,
                (uint16_t)graphic, pixels, sizeof(pixels), &width, &height);
        const int resolved = decoded &&
            csb_v1_media720_f0635_amiga_floor_ornament_origin(
                graphics + layout.dataOffset,
                layout.decompressedByteCount, graphic, zone,
                (int)width, (int)height, &x, &y);
        if (!resolved) {
            if (view > 1) {
                fprintf(stderr,
                    "FAIL: Amiga C696 missing C15 footprint view %d\n",
                    view);
                return 0;
            }
            ++source_null;
        } else {
            ++placements;
        }
    }
    printf("PASS: original Amiga C696 resolves %u C15 footprint placements; "
           "%u far-lane placements match source NULL\n", placements, source_null);
    return placements == 11u && source_null == 0u;
}

static int verify_original_object_zones(
    const unsigned char *graphics, size_t size)
{
    CSB_V1_AmigaGraphicsItem layout;
    unsigned char pixels[640u * 400u];
    uint16_t width = 0u, height = 0u;
    unsigned int placements = 0u, source_null = 0u;
    if (!csb_v1_amiga_graphics_item(graphics, size, 696u, &layout) ||
        layout.compressedByteCount != layout.decompressedByteCount ||
        (size_t)layout.dataOffset > size ||
        (size_t)layout.decompressedByteCount > size - layout.dataOffset ||
        !csb_v1_amiga_graphics_decode_item(graphics, size, 498u, pixels,
            sizeof(pixels), &width, &height) || !width || !height)
        return 0;
    for (int row = 0; row < 100; ++row) {
        for (int cell = 0; cell < 4; ++cell) {
            int x = 0, y = 0;
            if (csb_v1_media720_f0635_amiga_object_origin(
                    graphics + layout.dataOffset,
                    layout.decompressedByteCount, 2500 + row * 4 + cell,
                    (int)width, (int)height, 0, 0, &x, &y)) {
                ++placements;
                /* C2500 is bottom-center aligned. F0635 retains the
                 * last source row at viewport y=0 after clipping. */
                if (row == 0 && cell == 0 &&
                    (width != 47u || height != 27u || x != -24 || y != -26)) {
                    fputs("FAIL: unexpected clipped Amiga object\n", stderr);
                    return 0;
                }
                if (x < -640 || x > 224 || y < -400 || y > 136) {
                    fputs("FAIL: authentic Amiga C696 object anchor escaped viewport bounds\n",
                          stderr);
                    return 0;
                }
            } else {
                ++source_null;
            }
        }
    }
    printf("PASS: original Amiga C696 resolves %u C2500 object placements; "
           "%u source-null zones\n", placements, source_null);
    return placements == 63u && source_null == 337u;
}

/* F0107 draws C026 into C737 after the wall ornament. Check the actual
 * native atlas and C696 placement without storing any original pixels. */
static int verify_original_wall_portraits(const unsigned char *graphics, size_t size)
{
    CSB_V1_AmigaGraphicsItem layout;
    unsigned char atlas[256u * 87u], viewport[224u * 136u];
    uint16_t width = 0u, height = 0u;
    int x = 0, y = 0;
    unsigned int opaque = 0u, transparent = 0u;
    if (!csb_v1_amiga_graphics_item(graphics, size, 696u, &layout) ||
        layout.compressedByteCount != layout.decompressedByteCount ||
        (size_t)layout.dataOffset > size ||
        (size_t)layout.decompressedByteCount > size - layout.dataOffset ||
        !csb_v1_amiga_graphics_decode_item(graphics, size, 26u, atlas,
            sizeof(atlas), &width, &height) || width != 256u || height != 87u ||
        !csb_v1_media720_f0635_amiga_object_origin(graphics + layout.dataOffset,
            layout.decompressedByteCount, 737, 32, 29, 0, 0, &x, &y) ||
        x != 96 || y != 35) {
        fputs("FAIL: original Amiga C026/C737 geometry\n", stderr);
        return 0;
    }
    for (int portrait = 0; portrait < 24; ++portrait) {
        int expected = 0;
        memset(viewport, 0xee, sizeof(viewport));
        int written = csb_v1_amiga_f0107_wall_portrait_blit(
            graphics + layout.dataOffset, layout.decompressedByteCount,
            portrait, atlas, width, height, width, viewport, 224, 136, 224);
        for (int row = 0; row < 29; ++row) {
            for (int col = 0; col < 32; ++col) {
                unsigned char pixel = atlas[((portrait >> 3) * 29 + row) *
                                             width + (portrait & 7) * 32 + col];
                unsigned char actual = viewport[(y + row) * 224 + x + col];
                if (pixel > 15u || actual != (pixel == 1u ? 0xee : pixel)) {
                    fputs("FAIL: original Amiga C026 portrait raster\n", stderr);
                    return 0;
                }
                if (pixel == 1u) ++transparent;
                else { ++opaque; ++expected; }
            }
        }
        if (written != expected) {
            fputs("FAIL: original Amiga C026 portrait pixel count\n", stderr);
            return 0;
        }
    }
    printf("PASS: original Amiga C026/C737, 24 portraits, %u opaque and %u transparent pixels\n",
           opaque, transparent);
    return 1;
}

/* PANEL.C F0345/F0344 and COORD.C F0635/F0637. Resolve against the
 * authentic C696 and decoded C020/C030..032, including the zero-width
 * interval and warning-color boundaries. No native pixels are stored. */
static int verify_original_food_water_panel(const unsigned char *graphics,
                                            size_t size)
{
    static const unsigned int indices[4] = {20u, 30u, 31u, 32u};
    static const uint16_t dimensions[4][2] = {
        {144u, 73u}, {34u, 9u}, {46u, 9u}, {96u, 15u}
    };
    static const int amounts[] = {-1024, -1023, -513, -512, -1, 0, 512, 2047, 2048};
    static const int widths[] = {0, 0, 15, 15, 31, 31, 47, 94, 95};
    CSB_V1_AmigaGraphicsItem item;
    CSB_V1_F31FoodWaterLayout layout;
    unsigned char pixels[144u * 73u];
    int label_width[3], label_height[3];
    if (!csb_v1_amiga_graphics_item(graphics, size, 696u, &item) ||
        item.compressedByteCount != item.decompressedByteCount ||
        (size_t)item.dataOffset > size ||
        (size_t)item.decompressedByteCount > size - item.dataOffset)
        return 0;
    for (unsigned int i = 0u; i < 4u; ++i) {
        uint16_t width = 0u, height = 0u;
        if (!csb_v1_amiga_graphics_decode_item(graphics, size, (uint16_t)indices[i],
                pixels, sizeof(pixels), &width, &height) ||
            width != dimensions[i][0] || height != dimensions[i][1]) {
            fputs("FAIL: original Amiga C020/C030..032 dimensions\n", stderr);
            return 0;
        }
        if (i) { label_width[i - 1u] = width; label_height[i - 1u] = height; }
    }
    if (!csb_v1_media720_f0345_food_water_layout(graphics + item.dataOffset,
            item.decompressedByteCount, 1, label_width, label_height, &layout) ||
        layout.panel_x != 80 || layout.panel_y != 52 ||
        layout.label_x[0] != 112 || layout.label_y[0] != 60 ||
        layout.label_x[1] != 112 || layout.label_y[1] != 83 ||
        layout.label_x[2] != 112 || layout.label_y[2] != 102 ||
        layout.bar_x[0] != 113 || layout.bar_y[0] != 69 ||
        layout.bar_x[1] != 113 || layout.bar_y[1] != 92 ||
        layout.bar_width != 95 || layout.bar_height != 6) {
        fputs("FAIL: original Amiga C696 food/water panel geometry\n", stderr);
        return 0;
    }
    for (int bar = 0; bar < 2; ++bar) {
        for (size_t i = 0u; i < sizeof(amounts) / sizeof(amounts[0]); ++i) {
            CSB_V1_F31FoodWaterBar result;
            int drawn = csb_v1_media720_f0344_food_water_bar(&layout, bar,
                                                            amounts[i], 2, &result);
            int color = amounts[i] < -512 ? 8 : amounts[i] < 0 ? 11 : bar ? 14 : 5;
            if (drawn != (widths[i] != 0) ||
                (drawn && (result.x != 113 || result.y != (bar ? 92 : 69) ||
                 result.shadow_x != 115 || result.shadow_y != (bar ? 94 : 71) ||
                 result.width != widths[i] || result.height != 6 ||
                 result.color != color))) {
                fputs("FAIL: original Amiga F0344 food/water bar\n", stderr);
                return 0;
            }
        }
    }
    puts("PASS: original Amiga C020/C030..032/C696 food/water geometry and bars");
    return 1;
}

int main(void)
{
    const char *archive = getenv("FIRESTAFF_CSB_AMIGA_ADF_ARCHIVE");
    unsigned char *adf = NULL;
    size_t adf_size = 0u;
    GraphicsCapture graphics;
    CSB_V1_AmigaGraphicsReceipt receipt;
    int visited;

    if (!archive || !archive[0]) {
        puts("SKIP: CSB Amiga archive is not configured");
        return 77;
    }
    {
        FILE *media = fopen(archive, "rb");
        if (!media) {
            if (errno == ENOENT || errno == ENOTDIR) {
                puts("SKIP: CSB Amiga archive does not exist");
                return 77;
            }
            perror("FAIL: cannot open CSB Amiga archive");
            return 1;
        }
        fclose(media);
    }
    memset(&graphics, 0, sizeof(graphics));
    if (firestaff_zip_extract_by_suffix(archive, "Chaos Strikes Back (FTL) A.adf",
                                        &adf, &adf_size) != 0 || !adf) {
        fputs("FAIL: supplied CSB Amiga archive lacks disk A\n", stderr);
        return 1;
    }
    visited = firestaff_amiga_adf_visit_ofs_files(adf, adf_size,
                                                   capture_graphics_dat,
                                                   &graphics);
    free(adf);
    if (visited < 0 || !graphics.bytes ||
        csb_v1_amiga_graphics_receipt(graphics.bytes, graphics.size,
                                      &receipt) != 0 || !receipt.is_amiga) {
        free(graphics.bytes);
        fputs("FAIL: supplied CSB Amiga GRAPHICS.DAT was not admitted\n", stderr);
        return 1;
    }

    /* CHEST.C F0333:47 and DATA.C G0032:314 bind C025's 144x73
     * panel; do not accept arbitrary positive dimensions as admission. */
    {
        unsigned char panel[144u * 73u];
        uint16_t width = 0, height = 0;
        if (!csb_v1_amiga_graphics_decode_item(graphics.bytes, graphics.size,
                25u, panel, sizeof(panel), &width, &height) ||
            width != 144u || height != 73u) {
            fputs("FAIL: original Amiga C025 chest panel dimensions\n", stderr);
            free(graphics.bytes);
            return 1;
        }
        for (size_t pixel = 0; pixel < sizeof(panel); ++pixel) {
            if (panel[pixel] > 15u) {
                fputs("FAIL: original Amiga C025 index outside four-bit palette\n", stderr);
                free(graphics.bytes);
                return 1;
            }
        }
    }
    if (!decode_range(graphics.bytes, graphics.size, 1u, 4u, "title/entrance") ||
        !decode_range(graphics.bytes, graphics.size, 17u, 17u, "inventory") ||
        !decode_range(graphics.bytes, graphics.size, 40u, 41u, "panel") ||
        !decode_m648_font(graphics.bytes, graphics.size) ||
        !decode_range(graphics.bytes, graphics.size, 49u, 77u, "pit/field") ||
        !decode_range(graphics.bytes, graphics.size, 108u, 245u, "stairs") ||
        !decode_range(graphics.bytes, graphics.size, 259u, 384u, "wall") ||
        !verify_original_unreadable_inscription_clip(graphics.bytes,
                                                      graphics.size) ||
        !verify_original_door_frame_dimensions(graphics.bytes, graphics.size) ||
        !verify_original_front_door_anchors(graphics.bytes, graphics.size) ||
        !verify_original_stair_zones(graphics.bytes, graphics.size) ||
        !verify_original_floor_ornament_zones(graphics.bytes,
                                               graphics.size) ||
        !verify_original_object_zones(graphics.bytes, graphics.size) ||
        !verify_original_wall_portraits(graphics.bytes, graphics.size) ||
        !verify_original_food_water_panel(graphics.bytes, graphics.size) ||
        !decode_range(graphics.bytes, graphics.size, 385u, 438u, "floor") ||
        !decode_range(graphics.bytes, graphics.size, 439u, 453u, "door")) {
        free(graphics.bytes);
        return 1;
    }
    free(graphics.bytes);
    puts("PASS: CSB Amiga runtime graphics decode from ZIP/ADF in memory");
    return 0;
}
