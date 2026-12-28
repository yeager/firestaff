#include "csb_v1_fmtowns_graphics_dat.h"
#include "csb_v1_inscription_presentation.h"
#include "font_m11.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int g_pass = 0, g_fail = 0;

#define ASSERT(cond, msg) do { \
    if (cond) { g_pass++; } \
    else { g_fail++; printf("FAIL: %s (line %d)\n", msg, __LINE__); } \
} while (0)

static uint8_t *load_file(const char *path, size_t *out_size) {
    FILE *f = fopen(path, "rb");
    uint8_t *buf;
    long sz;
    if (!f) return NULL;
    fseek(f, 0, SEEK_END);
    sz = ftell(f);
    if (sz <= 0) { fclose(f); return NULL; }
    fseek(f, 0, SEEK_SET);
    buf = (uint8_t *)malloc((size_t)sz);
    if (!buf) { fclose(f); return NULL; }
    if (fread(buf, 1, (size_t)sz, f) != (size_t)sz) {
        free(buf);
        fclose(f);
        return NULL;
    }
    fclose(f);
    *out_size = (size_t)sz;
    return buf;
}

static uint16_t rd16le(const uint8_t *p) {
    return (uint16_t)(p[0] | ((uint16_t)p[1] << 8));
}

/* OBJECT.C F0036 selects C201 from C048 at (144,0).
 * Both retail F31 atlases encode the empty hand in 10 and its backdrop
 * in 12. The unhatched F31J Tsugaru action cell matches this mapping. */
static void assert_real_f31_action_hand(const uint8_t *data, size_t size)
{
    uint8_t atlas[256 * 32];
    CSB_V1_FmtownsItemDecodeReceipt receipt;
    unsigned black = 0, cyan = 0, other = 0;
    if (!csb_v1_fmtowns_graphics_decode_item(data, size, 48, atlas,
            sizeof(atlas), &receipt) || receipt.width != 256 ||
            receipt.height != 32) {
        ASSERT(0, "F31 C048 original action atlas decodes");
        return;
    }
    for (int y = 0; y < 16; ++y) {
        for (int x = 144; x < 160; ++x) {
            uint8_t color = atlas[y * 256 + x];
            uint8_t output = csb_v1_fmtowns_action_icon_color(color);
            black += color == 10 && output == 0;
            cyan += color == 12 && output == 4;
            other += color != 10 && color != 12;
        }
    }
    ASSERT(black == 72 && cyan == 184 && other == 0,
           "F31 C201 preserves the black hand on its cyan backdrop");
}

/* ReDMCSB DUNVIEW.C F0107 and COORD.C F0635: C737 centers the
 * 32x29 C026 portrait in the native wall zone. The F31 C696 records
 * resolve to (96,35); C10 (1 in the F31 bitmap) is transparent.
 * Compare the entire destination, including padding and clipped edges. */
static void assert_real_f31_wall_portraits(const uint8_t *data, size_t size)
{
    uint8_t layout[10000], atlas[256 * 87];
    uint8_t actual[240 * 136], expected[240 * 136];
    CSB_V1_FmtownsItemDecodeReceipt lr, ar;
    int x, y;
    if (!csb_v1_fmtowns_graphics_copy_raw_item(data, size, 696, layout,
            sizeof(layout), &lr) ||
        !csb_v1_fmtowns_graphics_decode_item(data, size, 26, atlas,
            sizeof(atlas), &ar) || ar.width != 256 || ar.height != 87) {
        ASSERT(0, "F31 C696/C026 original records decode");
        return;
    }
    ASSERT(csb_v1_media720_f0635_object_origin(layout, lr.stream_byte_count,
               737, 32, 29, 0, 0, &x, &y) && x == 96 && y == 35,
           "F31 C737 resolves to the native portrait origin");
    for (int p = 0; p < 24; ++p) {
        for (int clipped = 0; clipped < 2; ++clipped) {
            int w = clipped ? 110 : 224, h = clipped ? 48 : 136;
            memset(actual, 0x55, sizeof(actual));
            memset(expected, 0x55, sizeof(expected));
            for (int row = 0; row < 29 && 35 + row < h; ++row)
                for (int col = 0; col < 32 && 96 + col < w; ++col) {
                    uint8_t pixel = atlas[((p / 8) * 29 + row) * 256 +
                                          (p % 8) * 32 + col];
                    if (pixel != 1) expected[(35 + row) * 240 + 96 + col] = pixel;
                }
            csb_v1_fmtowns_f0107_wall_portrait_blit(layout, lr.stream_byte_count,
                p, atlas, 256, 87, 256, actual, w, h, 240);
            ASSERT(memcmp(actual, expected, sizeof(actual)) == 0,
                   "F31 F0107 original portrait matches C737 clipping and mask");
        }
    }
}

static void assert_real_f31_inventory_layout(const uint8_t *data, size_t size,
                                              const char *edition, int japanese)
{
    uint8_t raw[10000];
    CSB_V1_FmtownsItemDecodeReceipt item;
    CSB_V1_F31InventorySlotRectangle rectangles[30];
    int index;
    ASSERT(csb_v1_fmtowns_graphics_copy_raw_item(
               data, size, 696u, raw, sizeof(raw), &item) == 1 &&
           item.valid && item.stream_byte_count == 9160u,
           edition);
    {
        int enter_y = japanese ? 42 : 45;
        int enter_last_y = japanese ? 57 : 58;
        int quit_y = japanese ? 107 : 110;
        int quit_height = japanese ? 17 : 15;
        ASSERT(csb_v1_fmtowns_entrance_primary_command_at_point(
                   raw, item.stream_byte_count, 244, enter_y) == 200 &&
               csb_v1_fmtowns_entrance_primary_command_at_point(
                   raw, item.stream_byte_count, 298, enter_last_y) == 200 &&
               csb_v1_fmtowns_entrance_primary_command_at_point(
                   raw, item.stream_byte_count, 244, enter_y - 1) == 0 &&
               csb_v1_fmtowns_entrance_primary_command_at_point(
                   raw, item.stream_byte_count, 299, enter_y) == 0 &&
               csb_v1_fmtowns_entrance_primary_command_at_point(
                   raw, item.stream_byte_count, 244, enter_last_y + 1) == 0,
               "F31 C407 uses the native language-specific inclusive bounds");
        {
            /* C409 is the native Resume button, M566 = 202 for F31. */
            int resume_y = japanese ? 74 : 76;
            int resume_last_y = japanese ? 91 : 93;
            ASSERT(csb_v1_fmtowns_entrance_primary_command_at_point(
                       raw, item.stream_byte_count, 244, resume_y) == 202 &&
                   csb_v1_fmtowns_entrance_primary_command_at_point(
                       raw, item.stream_byte_count, 298, resume_last_y) == 202 &&
                   csb_v1_fmtowns_entrance_primary_command_at_point(
                       raw, item.stream_byte_count, 244, resume_y - 1) == 0 &&
                   csb_v1_fmtowns_entrance_primary_command_at_point(
                       raw, item.stream_byte_count, 299, resume_y) == 0,
                   "F31 C409 maps to native Resume on both language layouts");
        }
        ASSERT(csb_v1_fmtowns_entrance_primary_command_at_point(
                   raw, item.stream_byte_count, 243, quit_y) == 216 &&
               csb_v1_fmtowns_entrance_primary_command_at_point(
                   raw, item.stream_byte_count, 292, quit_y + quit_height - 1) == 216 &&
               csb_v1_fmtowns_entrance_primary_command_at_point(
                   raw, item.stream_byte_count, 243, quit_y - 1) == 0 &&
               csb_v1_fmtowns_entrance_primary_command_at_point(
                   raw, item.stream_byte_count, 293, quit_y) == 0 &&
               csb_v1_fmtowns_entrance_primary_command_at_point(
                   raw, item.stream_byte_count, 243, quit_y + quit_height) == 0,
               "F31 C434 routes only the native quit box");
    }
    ASSERT(csb_v1_fmtowns_entrance_primary_command_at_point(
               raw, item.stream_byte_count, 248, 186) == 203 &&
           csb_v1_fmtowns_entrance_primary_command_at_point(
               raw, item.stream_byte_count, 293, 199) == 203 &&
           csb_v1_fmtowns_entrance_primary_command_at_point(
               raw, item.stream_byte_count, 248, 185) == 0 &&
           csb_v1_fmtowns_entrance_primary_command_at_point(
               raw, item.stream_byte_count, 294, 199) == 0,
           "F31 C411 uses the native bottom-left credits anchor");
    {
        uint8_t buttons[14 * 39], screen[320 * 200];
        CSB_V1_FmtownsItemDecodeReceipt receipt;
        int decoded = csb_v1_fmtowns_graphics_decode_item(
            data, size, 11u, buttons, sizeof(buttons), &receipt);
        ASSERT(decoded && receipt.width == 14 && receipt.height == 39,
               "F31 C011 contains the three native button rows");
        if (decoded && receipt.width == 14 && receipt.height == 39) {
            ASSERT(memcmp(buttons, buttons + 14 * 13, 14 * 13) != 0,
                   "F31 Enter and Resume button rows have distinct pixels");
            for (int resume = 0; resume <= 1; ++resume) {
                int x0 = 243, y0 = (japanese ? 44 : 46) + 32 * resume;
                int matches = 1;
                memset(screen, 0xff, sizeof(screen));
                if (!csb_v1_fmtowns_entrance_button_blit(
                        raw, item.stream_byte_count, buttons, 14, 39,
                        resume, screen, sizeof(screen))) matches = 0;
                for (int y = 0; matches && y < 200; ++y) {
                    for (int x = 0; x < 320; ++x) {
                        uint8_t expected = 0xff;
                        if (x >= x0 && x < x0 + 14 && y >= y0 && y < y0 + 13)
                            expected = buttons[(resume * 13 + y - y0) * 14 + x - x0];
                        if (screen[y * 320 + x] != expected) {
                            matches = 0;
                            break;
                        }
                    }
                }
                ASSERT(matches, "F31 native C435/C436 blits match original C011 pixels");
            }
        }
    }
    {
        uint8_t credits[320 * 200];
        CSB_V1_FmtownsItemDecodeReceipt receipt;
        ASSERT(csb_v1_fmtowns_graphics_decode_item(
                   data, size, 5u, credits, sizeof(credits), &receipt) &&
               receipt.valid && receipt.is_image &&
               receipt.width == 320 && receipt.height == 200,
               "F31 C005 is the native full-screen credits image");
    }
    ASSERT(csb_v1_media720_f0635_f31_inventory_rectangles(
               raw, item.stream_byte_count, 0, rectangles) == 1,
           "retail F31 C696 resolves all C507..C536 pointer rectangles");
    ASSERT(rectangles[0].x == 6 && rectangles[0].y == 53 &&
           rectangles[1].x == 62 && rectangles[1].y == 53 &&
           rectangles[2].x == 34 && rectangles[2].y == 26 &&
           rectangles[29].x == 202 && rectangles[29].y == 33,
           "retail F31 inventory pointer origins match C696 records");
    for (index = 0; index < 30; ++index) {
        ASSERT(rectangles[index].width == 16 && rectangles[index].height == 16,
               "retail F31 C105 owns each 16x16 inventory pointer box");
    }
    {
        int sx, sy, scale_x, scale_y, x, y;
        ASSERT(csb_v1_fmtowns_media720_wall_ornament_geometry(
                   raw, item.stream_byte_count, 3, 0, 48, 43, 0,
                   &sx, &sy, &scale_x, &scale_y, &x, &y) &&
               sx == 0 && sy == 0 && scale_x == 30 && scale_y == 14 &&
               x == -1 && y == 41,
               "F31 C1049 anchors the outer D3 side with C30/C14");
        ASSERT(csb_v1_fmtowns_media720_wall_ornament_geometry(
                   raw, item.stream_byte_count, 3, 4, 48, 43, 0,
                   &sx, &sy, &scale_x, &scale_y, &x, &y) &&
               scale_x == 14 && scale_y == 14 && x == 33 && y == 46,
               "F31 C1053 anchors D3 front using C14 scaling");
        ASSERT(csb_v1_fmtowns_media720_wall_ornament_geometry(
                   raw, item.stream_byte_count, 3, 14, 48, 43, 0,
                   &sx, &sy, &scale_x, &scale_y, &x, &y) &&
               scale_x == 32 && scale_y == 32 && x == 88 && y == 56,
               "F31 C1063 anchors the native D1 front bitmap");
        ASSERT(csb_v1_fmtowns_media720_wall_ornament_geometry(
                   raw, item.stream_byte_count, 3, 14, 48, 43, 10,
                   &sx, &sy, &scale_x, &scale_y, &x, &y) &&
               x == 88 && y == 73,
               "F31 F0107 anchors the clipped inscription height");
        ASSERT(!csb_v1_fmtowns_media720_wall_ornament_geometry(
                    raw, item.stream_byte_count, 3, 15, 48, 43, 0,
                    &sx, &sy, &scale_x, &scale_y, &x, &y),
               "F31 rejects an invalid wall view");
    }
}

static void test_probe_null(void) {
    ASSERT(csb_v1_fmtowns_graphics_probe(NULL, 0) == 0,
           "probe rejects NULL");
    uint8_t small[4] = {0x01, 0x80, 0xd8, 0x02};
    ASSERT(csb_v1_fmtowns_graphics_probe(small, 4) == 0,
           "probe rejects too-small file");
}

static void test_probe_wrong_marker(void) {
    uint8_t buf[8] = {0x00, 0x00, 0xd8, 0x02, 0, 0, 0, 0};
    ASSERT(csb_v1_fmtowns_graphics_probe(buf, 400000) == 0,
           "probe rejects wrong marker");
}

static void test_probe_wrong_count(void) {
    uint8_t buf[8] = {0x01, 0x80, 0x00, 0x01, 0, 0, 0, 0};
    ASSERT(csb_v1_fmtowns_graphics_probe(buf, 400000) == 0,
           "probe rejects wrong item count");
}

static void test_raw_record_copy(void) {
    enum {
        count = CSB_FMTOWNS_GRAPHICS_ITEM_COUNT,
        item = 695,
        payload_size = 768
    };
    const size_t compressed_table = 4u;
    const size_t decompressed_table = compressed_table + count * 2u;
    const size_t dimensions_table = decompressed_table + count * 2u;
    const size_t payload_start = dimensions_table + count * 4u;
    const size_t size = CSB_FMTOWNS_GRAPHICS_MIN_SIZE;
    uint8_t *data = (uint8_t *)calloc(1u, size);
    uint8_t raw[payload_size];
    CSB_V1_FmtownsItemDecodeReceipt receipt;
    size_t index;

    ASSERT(data != NULL, "raw-record fixture allocates");
    if (!data) return;
    data[0] = 0x01u;
    data[1] = 0x80u;
    data[2] = 0xd8u;
    data[3] = 0x02u;
    data[compressed_table + item * 2u] = 0x00u;
    data[compressed_table + item * 2u + 1u] = 0x03u;
    data[decompressed_table + item * 2u] = 0x00u;
    data[decompressed_table + item * 2u + 1u] = 0x03u;
    for (index = 0u; index < payload_size; ++index) {
        data[payload_start + index] = (uint8_t)(index ^ 0x5au);
    }
    memset(raw, 0, sizeof(raw));
    ASSERT(csb_v1_fmtowns_graphics_copy_raw_item(
               data, size, item, raw, sizeof(raw), &receipt) == 1 &&
               receipt.valid && receipt.is_data_record &&
               receipt.stream_byte_count == payload_size &&
               memcmp(raw, data + payload_start, payload_size) == 0,
           "uncompressed M653-style record remains byte-identical");
    ASSERT(csb_v1_fmtowns_graphics_copy_raw_item(
               data, size, item, raw, payload_size - 1u, &receipt) == 0,
           "raw copy rejects a truncated destination");
    data[decompressed_table + item * 2u] = 0xffu;
    ASSERT(csb_v1_fmtowns_graphics_copy_raw_item(
               data, size, item, raw, sizeof(raw), &receipt) == 0,
           "raw copy rejects compressed source data");
    free(data);
}

static void test_f31_cedt_ascii_font_metrics(void) {
    M11_FontState font;
    uint8_t bitmap[M11_FONT_BITMAP_BYTES];
    uint8_t framebuffer[24 * 24];
    const int glyph_x = ((int)'A' - 0x20) * 8 + 3;
    int row;

    memset(bitmap, 0, sizeof(bitmap));
    for (row = 0; row < 6; ++row) {
        bitmap[row * 128 + glyph_x / 8] |=
            (uint8_t)(0x80u >> (glyph_x & 7));
    }
    M11_Font_Init(&font);
    ASSERT(M11_Font_LoadFromRawBitmap(&font, 695, bitmap, sizeof(bitmap)) == 1,
           "F31 CEDT metric fixture binds raw M653");
    memset(framebuffer, 0x7eu, sizeof(framebuffer));
    ASSERT(M11_Font_DrawF31CEDTAsciiString(
               &font, framebuffer, 24, 24, 4, 12, "A", 15, 0) == 6,
           "F31 CEDT advances six pixels per ASCII glyph");
    ASSERT(framebuffer[8 * 24 + 4] == 15 &&
           framebuffer[13 * 24 + 4] == 15 &&
           framebuffer[8 * 24 + 5] == 0,
           "F31 CEDT uses ASCII-minus-0x20, five pixels and baseline placement");
    ASSERT(M11_Font_DrawF31CEDTAsciiString(
               &font, framebuffer, 24, 24, 0, 8, "\x82", 15, 0) == 0,
           "F31 CEDT ASCII route rejects Japanese bytes");
}

/* Fold a 32-bit value in little-endian order for the source raster receipt. */
static uint32_t f31_batch_hash_word(uint32_t hash, uint32_t value)
{
    for (unsigned i = 0u; i < 4u; ++i) {
        hash = (hash ^ (uint8_t)(value >> (i * 8u))) * 16777619u;
    }
    return hash;
}

/* Exercise the production item lookup and decoder for every image in
 * each retail edition, including the Japanese payload. Data records and
 * empty slots are classified by their native header before decoding. */
static void assert_real_f31_image_batch(const uint8_t *data, size_t size,
                                        uint32_t expected_images,
                                        uint32_t source_hash,
                                        const char *edition)
{
    size_t offset = 4u + 728u * 8u;
    unsigned decoded = 0u, failed = 0u, skipped = 0u;
    uint32_t raster_hash = 2166136261u;
    if (!data || size < offset || !csb_v1_fmtowns_graphics_probe(data, size) ||
        rd16le(data + 2u) != 728u) {
        ASSERT(0, "F31 image batch has a valid container");
        return;
    }
    for (uint16_t i = 0u; i < 728u; ++i) {
        uint16_t comp = rd16le(data + 4u + (size_t)i * 2u);
        uint16_t width = rd16le(data + 4u + 728u * 4u + (size_t)i * 4u);
        uint16_t height = rd16le(data + 4u + 728u * 4u + (size_t)i * 4u + 2u);
        if (offset > size || comp > size - offset) {
            ASSERT(0, "F31 image batch payload stays within container");
            return;
        }
        if (comp < 4u || !width || !height || width > 640u || height > 400u ||
            rd16le(data + offset) != width || rd16le(data + offset + 2u) != height) {
            ++skipped;
        } else {
            size_t capacity = (size_t)width * height;
            uint8_t *pixels = (uint8_t *)malloc(capacity);
            CSB_V1_FmtownsItemDecodeReceipt receipt;
            if (pixels && csb_v1_fmtowns_graphics_decode_item(
                    data, size, i, pixels, capacity, &receipt) &&
                receipt.valid && receipt.width == width && receipt.height == height)
            {
                ++decoded;
                raster_hash = f31_batch_hash_word(raster_hash, i);
                raster_hash = f31_batch_hash_word(raster_hash, width);
                raster_hash = f31_batch_hash_word(raster_hash, height);
                raster_hash = f31_batch_hash_word(raster_hash, receipt.pixel_fnv1a);
            }
            else {
                ++failed;
                printf("FAIL %s image %u: %ux%u\n", edition, i, width, height);
            }
            free(pixels);
        }
        offset += comp;
    }
    printf("  %s batch: %u decoded, %u failed, %u skipped\n",
           edition, decoded, failed, skipped);
    ASSERT(decoded >= 650u, "F31 batch decodes at least 650 images");
    ASSERT(failed == 0u && decoded == expected_images,
           "F31 batch decodes every classified image");
    /* ReDMCSB IMAGE2.C F0689/F0685/F0686/F1003. An independent
     * logical-pixel implementation produced these receipts from the
     * hash-identified retail sets. Fold index, width, height and pixel FNV
     * for each image, in source order. No original pixels are embedded. */
    ASSERT(raster_hash == source_hash, "F31 batch matches source raster receipt");
}

static void test_real_data(void) {
    char path_en[512], path_jp[512];
    const char *data_dir = getenv("FIRESTAFF_CSB_FMTOWNS_GAME_DATA_DIR");
    const char *home = getenv("HOME");
    uint8_t *data;
    size_t size;
    CSB_V1_FmtownsGraphicsReceipt receipt;

    /* Use the same materialized runtime root as the F31 M11 handoff test.
     * The historical ~/.firestaff/data/csb/fmtowns layout remains a local
     * convenience fallback, but must not make the real-media proof silently
     * skip the cache admitted by the scanner. */
    if (data_dir && data_dir[0] != '\0') {
        snprintf(path_en, sizeof(path_en), "%s/CDATA/GRAPHICS.DAT", data_dir);
        snprintf(path_jp, sizeof(path_jp), "%s/CJDATA/GRAPHICS.DAT", data_dir);
    } else if (home) {
        snprintf(path_en, sizeof(path_en),
                 "%s/.firestaff/data/csb/fmtowns/CDATA/GRAPHICS.DAT", home);
        snprintf(path_jp, sizeof(path_jp),
                 "%s/.firestaff/data/csb/fmtowns/CJDATA/GRAPHICS.DAT", home);
    } else {
        printf("SKIP: FIRESTAFF_CSB_FMTOWNS_GAME_DATA_DIR and HOME not set\n");
        return;
    }

    /* English version */
    data = load_file(path_en, &size);
    if (!data) {
        printf("SKIP: FM Towns CSB English GRAPHICS.DAT not available\n");
        return;
    }

    ASSERT(csb_v1_fmtowns_graphics_probe(data, size) == 1,
           "probe accepts FM Towns EN GRAPHICS.DAT");
    ASSERT(size == CSB_FMTOWNS_GRAPHICS_EN_EXPECTED_SIZE,
           "EN file size matches expected");

    ASSERT(csb_v1_fmtowns_graphics_receipt(data, size, &receipt) == 0,
           "receipt succeeds for EN");
    ASSERT(receipt.is_fmtowns == 1, "receipt marks FM Towns");
    ASSERT(receipt.item_count == 728, "receipt has 728 items");
    printf("  EN: %u images, %u empty, %u data records\n",
           receipt.image_item_count, receipt.empty_item_count,
           receipt.data_item_count);
    ASSERT(receipt.image_item_count > 650, "EN has >650 image items");
    ASSERT(receipt.header_fnv1a != 0, "EN header hash non-zero");
    ASSERT(receipt.payload_fnv1a != 0, "EN payload hash non-zero");
    assert_real_f31_inventory_layout(data, size,
                                     "EN retail C696 is a 9160-byte raw record", 0);
    assert_real_f31_wall_portraits(data, size);
    assert_real_f31_action_hand(data, size);

    /* ReDMCSB TEXT.C:2019-2022 opens M653 with NOT_EXPANDED.  Exercise the
     * same raw record path M11 uses rather than accidentally covering it via
     * the IMG2 image decoder above. */
    {
        uint8_t raw_font[768];
        CSB_V1_FmtownsItemDecodeReceipt raw_receipt;
        ASSERT(csb_v1_fmtowns_graphics_copy_raw_item(
                   data, size, 695u, raw_font, sizeof(raw_font),
                   &raw_receipt) == 1 &&
               raw_receipt.valid && raw_receipt.is_data_record &&
               raw_receipt.stream_byte_count == sizeof(raw_font) &&
               raw_receipt.stream_fnv1a != 0,
               "EN M653 is copied as a 768-byte raw font record");
    }

    /* Decode C001 title (item 1: 320x153) */
    {
        uint16_t cw = rd16le(data + 4 + 728*4 + 1*4);
        uint16_t ch = rd16le(data + 4 + 728*4 + 1*4 + 2);
        uint8_t *pixels;
        CSB_V1_FmtownsItemDecodeReceipt irec;
        size_t pixel_count;

        ASSERT(cw == 320 && ch == 153, "C001 container dims 320x153");
        pixel_count = (size_t)cw * ch;
        pixels = (uint8_t *)calloc(1, pixel_count);
        ASSERT(pixels != NULL, "pixel alloc");

        if (pixels) {
            int ok = csb_v1_fmtowns_graphics_decode_item(
                data, size, 1u, pixels, pixel_count, &irec);
            ASSERT(ok == 1, "C001 decode succeeds");
            ASSERT(irec.valid == 1, "C001 receipt valid");
            ASSERT(irec.width == 320, "C001 width 320");
            ASSERT(irec.height == 153, "C001 height 153");
            ASSERT(irec.is_image == 1, "C001 is image");
            ASSERT(irec.pixel_count == pixel_count, "C001 pixel count");
            ASSERT(irec.pixel_fnv1a != 0, "C001 pixel hash non-zero");

            /* Verify non-trivial content (title has visible pixels) */
            {
                size_t nonzero = 0, j;
                for (j = 0; j < pixel_count; j++) {
                    if (pixels[j] != 0) nonzero++;
                }
                ASSERT(nonzero > pixel_count / 4,
                       "C001 has >25% non-zero pixels");
                printf("  C001: %zu/%zu non-zero pixels (%.1f%%)\n",
                       nonzero, pixel_count,
                       100.0 * (double)nonzero / (double)pixel_count);
            }
            free(pixels);
        }
    }

    /* Decode C004 entrance (item 4: 320x200) */
    {
        uint16_t cw = rd16le(data + 4 + 728*4 + 4*4);
        uint16_t ch = rd16le(data + 4 + 728*4 + 4*4 + 2);
        uint8_t *pixels;
        CSB_V1_FmtownsItemDecodeReceipt irec;
        size_t pixel_count;

        ASSERT(cw == 320 && ch == 200, "C004 container dims 320x200");
        pixel_count = (size_t)cw * ch;
        pixels = (uint8_t *)calloc(1, pixel_count);
        if (pixels) {
            int ok = csb_v1_fmtowns_graphics_decode_item(
                data, size, 4u, pixels, pixel_count, &irec);
            ASSERT(ok == 1, "C004 decode succeeds");
            ASSERT(irec.width == 320 && irec.height == 200,
                   "C004 dims 320x200");
            free(pixels);
        }
    }

    assert_real_f31_image_batch(data, size, receipt.image_item_count, 0xe66dabcdU, "EN");

    free(data);

    /* Japanese version */
    data = load_file(path_jp, &size);
    if (data) {
        ASSERT(csb_v1_fmtowns_graphics_probe(data, size) == 1,
               "probe accepts FM Towns JP GRAPHICS.DAT");
        ASSERT(size == CSB_FMTOWNS_GRAPHICS_JP_EXPECTED_SIZE,
               "JP file size matches expected");
        ASSERT(csb_v1_fmtowns_graphics_receipt(data, size, &receipt) == 0,
               "receipt succeeds for JP");
        ASSERT(receipt.item_count == 728, "JP has 728 items");
        assert_real_f31_inventory_layout(data, size,
                                         "JP retail C696 is a 9160-byte raw record", 1);
        assert_real_f31_wall_portraits(data, size);
        assert_real_f31_action_hand(data, size);
        {
            uint8_t raw_font[768];
            CSB_V1_FmtownsItemDecodeReceipt raw_receipt;
            ASSERT(csb_v1_fmtowns_graphics_copy_raw_item(
                       data, size, 695u, raw_font, sizeof(raw_font),
                       &raw_receipt) == 1 &&
                   raw_receipt.valid && raw_receipt.is_data_record &&
                   raw_receipt.stream_byte_count == sizeof(raw_font) &&
                   raw_receipt.stream_fnv1a != 0,
                   "JP M653 is copied as a 768-byte raw font record");
        }
        printf("  JP: %u images, %u empty, %u data records\n",
               receipt.image_item_count, receipt.empty_item_count,
               receipt.data_item_count);
        assert_real_f31_image_batch(data, size, receipt.image_item_count, 0xb54851b3U, "JP");
        free(data);
    } else {
        printf("SKIP: FM Towns CSB Japanese GRAPHICS.DAT not available\n");
    }
}

int main(void) {
    /* F31J original C201 raster and Tsugaru display identify index 12 as the cyan backdrop. */
    for (unsigned int color = 0; color < 256u; ++color) {
        ASSERT(csb_v1_fmtowns_action_icon_color((uint8_t)color) ==
                   (color == 12u ? 4u : 0u),
               "F31 action palette maps the decoded cyan backdrop");
    }
    test_probe_null();
    test_probe_wrong_marker();
    test_probe_wrong_count();
    test_raw_record_copy();
    test_f31_cedt_ascii_font_metrics();
    test_real_data();

    printf("\n%d passed, %d failed\n", g_pass, g_fail);
    return g_fail > 0 ? 1 : 0;
}
