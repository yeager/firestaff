#include "nexus_v1_stabg_capture_compositor.h"
#include "nexus_v1_ui_surfaces.h"
#include "nexus_v1_viewport.h"
#include "nexus_v1_engine.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define DIR_SIZE (8U + 4U + 2U * 40U * 21U)
#define PALETTE_SIZE 512U
#define TILE_SIZE (791U * 64U)
#define PART2_OFFSET (32U + DIR_SIZE)
#define PART3_OFFSET (PART2_OFFSET + PALETTE_SIZE)
#define ARCHIVE_SIZE (PART3_OFFSET + TILE_SIZE)

static void wb32(uint8_t *p, uint32_t value)
{
    p[0] = (uint8_t)(value >> 24U);
    p[1] = (uint8_t)(value >> 16U);
    p[2] = (uint8_t)(value >> 8U);
    p[3] = (uint8_t)value;
}

static void wb16(uint8_t *p, uint16_t value)
{
    p[0] = (uint8_t)(value >> 8U);
    p[1] = (uint8_t)value;
}

static uint8_t *make_stabg(void)
{
    uint8_t *data = (uint8_t *)calloc(1U, ARCHIVE_SIZE);
    size_t i;
    if (!data) return NULL;
    memcpy(data, "STMP", 4);
    wb32(data + 4, ARCHIVE_SIZE);
    wb32(data + 8, 32U);
    wb32(data + 12, DIR_SIZE);
    wb32(data + 16, PART2_OFFSET);
    wb32(data + 20, PALETTE_SIZE);
    wb32(data + 24, PART3_OFFSET);
    wb32(data + 28, TILE_SIZE);
    wb32(data + 32, 48U);
    wb32(data + 36, 0U);
    wb16(data + 40, 40U);
    wb16(data + 42, 21U);
    for (i = 0U; i < 40U * 21U; ++i)
        wb16(data + 44U + i * 2U, 0U);
    for (i = 0U; i < 256U; ++i) {
        /* The source palette is little-endian BGR555. */
        data[PART2_OFFSET + i * 2U] = 0U;
        data[PART2_OFFSET + i * 2U + 1U] = (uint8_t)i;
    }
    for (i = 0U; i < 64U; ++i)
        data[PART3_OFFSET + i] = 1U;
    return data;
}

static int test_retail_maps(void)
{
    static const uint64_t expected[] = {
        UINT64_C(0xdd6dcd8ab343a21f), UINT64_C(0xeff0729785954875),
        UINT64_C(0x2db71f8f45968825), UINT64_C(0x469edcb4b1e2ff45),
        UINT64_C(0x936c6921488cc6f5), UINT64_C(0xb7c904a9ddbbd9ef),
        UINT64_C(0xd671fec1ba7124ef), UINT64_C(0x2eabb6ae5bac672f),
        UINT64_C(0xa90f1717fbbb0f4f), UINT64_C(0x5989f5a334b0cd23),
        UINT64_C(0x996a4f5199d775c1)
    };
    const char *path = getenv("FIRESTAFF_NEXUS_STABG_FILE");
    uint8_t source[ARCHIVE_SIZE + 4096U], pixels[320U * 168U];
    uint16_t palette[256];
    Nexus_UI_StabgPixelDecodeReceipt receipt;
    FILE *file;
    size_t size, map;
    if (!path || !*path) return 1;
    file = fopen(path, "rb");
    if (!file) { perror(path); return 0; }
    size = fread(source, 1, sizeof(source), file);
    if (ferror(file) || !feof(file)) {
        fprintf(stderr, "STABG read size=%zu capacity=%zu\n", size, sizeof(source));
        fclose(file); return 0;
    }
    fclose(file);
    if (!nexus_v1_dgn_bytes_match_canonical_md5(source, (int)size,
            "e77d4dd48dd280ec299cfc8ee8851114")) {
        fprintf(stderr, "STABG retail hash mismatch, size=%zu\n", size);
        return 0;
    }
    for (map = 0; map < sizeof(expected) / sizeof(expected[0]); ++map) {
        uint64_t hash = UINT64_C(1469598103934665603);
        size_t i, count;
        if (nexus_ui_stabg_decode_map(source, (int)size, (int)map, pixels,
                sizeof(pixels), palette, &receipt) != 0 || !receipt.valid) {
            fprintf(stderr, "STABG map %zu decode failed\n", map);
            return 0;
        }
        count = (size_t)receipt.width * (size_t)receipt.height;
        for (i = 0; i < count; ++i) {
            hash ^= pixels[i];
            hash *= UINT64_C(1099511628211);
        }
        if (hash != expected[map]) {
            fprintf(stderr, "STABG map %zu hash=%llx expected=%llx\n", map,
                    (unsigned long long)hash, (unsigned long long)expected[map]);
            return 0;
        }
    }
    if (nexus_ui_stabg_decode_map(source, (int)size, -1, pixels,
            sizeof(pixels), palette, &receipt) == 0 ||
        nexus_ui_stabg_decode_map(source, (int)size, 11, pixels,
            sizeof(pixels), palette, &receipt) == 0) {
        fprintf(stderr, "STABG invalid map index accepted\n");
        return 0;
    }
    {
        Nexus_UI_Manager manager;
        int ok = 1;
        nexus_ui_manager_init(&manager);
        if (nexus_ui_load_stabg(&manager, source, (int)size, NULL) <= 0)
            ok = 0;
        for (map = 1; ok && map <= 8; ++map) {
            const uint8_t *cached = nexus_ui_stabg_panel_pixels(&manager, (int)map);
            ok = cached && nexus_ui_stabg_decode_map(source, (int)size, (int)map,
                pixels, sizeof(pixels), palette, &receipt) == 0 &&
                memcmp(cached, pixels, 64U * 48U) == 0;
        }
        if (ok) {
            uint8_t rgba[320U * 224U * 4U];
            uint32_t palette_offset = ((uint32_t)source[16] << 24U) |
                ((uint32_t)source[17] << 16U) |
                ((uint32_t)source[18] << 8U) | source[19];
            size_t row, col;
            for (row = 0; ok && row < 256U; ++row) {
                uint16_t color = (uint16_t)source[palette_offset + row * 2U] |
                    ((uint16_t)source[palette_offset + row * 2U + 1U] << 8U);
                uint32_t expected = 0xff000000U |
                    ((uint32_t)(color & 31U) << 19U) |
                    ((uint32_t)((color >> 5U) & 31U) << 11U) |
                    ((uint32_t)((color >> 10U) & 31U) << 3U);
                ok = manager.surfaces[NEXUS_SURFACE_STABG].source_palette_rgba[row] == expected;
            }
            memset(rgba, 0x5a, sizeof(rgba));
            ok = !nexus_ui_stabg_composite_panel_rgba(&manager, 1, rgba,
                    sizeof(rgba) - 1U, 320U, 224U, 8U, 0U) &&
                 !nexus_ui_stabg_composite_panel_rgba(&manager, 1, rgba,
                    sizeof(rgba), 320U, 224U, 257U, 0U) && rgba[0] == 0x5a &&
                 nexus_ui_stabg_composite_panel_rgba(&manager, 1, rgba,
                    sizeof(rgba), 320U, 224U, 8U, 0U);
            for (row = 0; ok && row < 48U; ++row) {
                for (col = 0; ok && col < 64U; ++col) {
                    uint8_t index = nexus_ui_stabg_panel_pixels(&manager, 1)[row * 64U + col];
                    const uint8_t *dst = rgba + (row * 320U + col + 8U) * 4U;
                    uint16_t color = (uint16_t)source[palette_offset + index * 2U] |
                        ((uint16_t)source[palette_offset + index * 2U + 1U] << 8U);
                    ok = index ? dst[0] == ((color & 31U) << 3U) &&
                        dst[1] == (((color >> 5U) & 31U) << 3U) &&
                        dst[2] == (((color >> 10U) & 31U) << 3U) && dst[3] == 255U :
                        dst[0] == 0x5a && dst[1] == 0x5a &&
                        dst[2] == 0x5a && dst[3] == 0x5a;
                }
            }
            if (rgba[0] != 0x5a) ok = 0;
            if (ok) {
                const int maps[4] = {1, 6, 7, 8};
                const int invalid[4] = {1, 6, 7, 9};
                size_t slot;
                memset(rgba, 0x5a, sizeof(rgba));
                ok = !nexus_ui_stabg_composite_slots_rgba(&manager, invalid, 4,
                        rgba, sizeof(rgba), 320U, 224U) &&
                     !nexus_ui_stabg_composite_slots_rgba(&manager, maps, 4,
                        rgba, sizeof(rgba), 263U, 224U) && rgba[32] == 0x5a &&
                     nexus_ui_stabg_composite_slots_rgba(&manager, maps, 4,
                        rgba, sizeof(rgba), 320U, 224U);
                for (slot = 0; ok && slot < 4U; ++slot) {
                    const uint8_t *panel = nexus_ui_stabg_panel_pixels(&manager, maps[slot]);
                    for (row = 0; ok && row < 48U; ++row) {
                        for (col = 0; ok && col < 64U; ++col) {
                            uint8_t index = panel[row * 64U + col];
                            const uint8_t *dst = rgba +
                                (row * 320U + 8U + slot * 64U + col) * 4U;
                            uint16_t color = (uint16_t)source[palette_offset + index * 2U] |
                                ((uint16_t)source[palette_offset + index * 2U + 1U] << 8U);
                            ok = index ? dst[0] == ((color & 31U) << 3U) &&
                                dst[1] == (((color >> 5U) & 31U) << 3U) &&
                                dst[2] == (((color >> 10U) & 31U) << 3U) && dst[3] == 255U :
                                dst[0] == 0x5a && dst[1] == 0x5a &&
                                dst[2] == 0x5a && dst[3] == 0x5a;
                        }
                    }
                }
                if (rgba[0] != 0x5a || rgba[(48U * 320U + 8U) * 4U] != 0x5a) ok = 0;
            }
            if (ok) {
                Nexus_Viewport *viewport = calloc(1, sizeof(*viewport));
                const int maps[4] = {5, 6, 3, 8};
                size_t pixel;
                ok = viewport != NULL;
                if (ok) {
                    /* A diagnostic colour pattern tests the compositor's
                     * preservation of all source rows and both palettes. */
                    viewport->fb.palette[1] = UINT32_C(0xff123456);
                    viewport->fb.palette[2] = UINT32_C(0xffabcdef);
                    for (pixel = 0; pixel < 320U * 224U; ++pixel)
                        viewport->fb.color_buffer[pixel] = (uint8_t)(1U + pixel % 2U);
                    memset(rgba, 0x5a, sizeof(rgba));
                    ok = !nexus_viewport_compose_native_rgba(viewport, &manager,
                            4, 4, rgba, sizeof(rgba)) &&
                        !nexus_viewport_compose_native_rgba(viewport, &manager,
                            4, 2, rgba, sizeof(rgba) - 1U) && rgba[0] == 0x5a &&
                        nexus_viewport_compose_native_rgba(viewport, &manager,
                            4, 2, rgba, sizeof(rgba));
                    for (pixel = 0; ok && pixel < 320U * 224U; ++pixel) {
                        size_t x = pixel % 320U, y = pixel / 320U;
                        unsigned index = 0;
                        if (y < 48U && x >= 8U && x < 264U) {
                            size_t slot = (x - 8U) / 64U;
                            const uint8_t *panel = nexus_ui_stabg_panel_pixels(&manager, maps[slot]);
                            index = panel[y * 64U + (x - 8U) % 64U];
                        }
                        if (index) {
                            uint16_t color = (uint16_t)source[palette_offset + index * 2U] |
                                ((uint16_t)source[palette_offset + index * 2U + 1U] << 8U);
                            ok = rgba[pixel * 4U] == ((color & 31U) << 3U) &&
                                rgba[pixel * 4U + 1U] == (((color >> 5U) & 31U) << 3U) &&
                                rgba[pixel * 4U + 2U] == (((color >> 10U) & 31U) << 3U);
                        } else {
                            uint32_t color = viewport->fb.palette[1U + pixel % 2U];
                            ok = rgba[pixel * 4U] == (uint8_t)(color >> 16U) &&
                                rgba[pixel * 4U + 1U] == (uint8_t)(color >> 8U) &&
                                rgba[pixel * 4U + 2U] == (uint8_t)color;
                        }
                        ok = ok && rgba[pixel * 4U + 3U] == 255U;
                    }
                }
                free(viewport);
            }
            if (ok) {
                uint8_t indexed[320U * 224U], saved[320U * 224U];
                uint8_t palette_rgb[256][3], saved_palette[256][3];
                /* Native Ymir captures of each leader establish these maps. */
                static const int captured_maps[4][4] = {
                    {1, 6, 7, 8}, {5, 2, 7, 8}, {5, 6, 3, 8}, {5, 6, 7, 4}
                };
                int maps[4], leader;
                size_t slot, p;
                for (leader = 0; ok && leader < 4; ++leader) {
                    ok = nexus_ui_stabg_party_panel_maps(4, leader, maps, 4);
                    for (slot = 0; ok && slot < 4; ++slot)
                        ok = maps[slot] == captured_maps[leader][slot];
                    for (p = 0; p < sizeof(indexed); ++p) indexed[p] = (uint8_t)(p & 1U);
                    for (p = 0; p < 256; ++p) {
                        palette_rgb[p][0] = 1;
                        palette_rgb[p][1] = 2;
                        palette_rgb[p][2] = 3;
                    }
                    ok = ok && nexus_ui_stabg_composite_slots_indexed(&manager,
                        maps, 4, indexed, sizeof(indexed), 320, 224, palette_rgb);
                    if (indexed[0] != 0 || indexed[1] != 1 ||
                        palette_rgb[0][0] != 1 || palette_rgb[1][2] != 3) ok = 0;
                    for (slot = 0; ok && slot < 4; ++slot) {
                        const uint8_t *panel = nexus_ui_stabg_panel_pixels(&manager, maps[slot]);
                        for (row = 0; ok && row < 48U; ++row) {
                            for (col = 0; ok && col < 64U; ++col) {
                                unsigned index = panel[row * 64U + col];
                                unsigned target = indexed[row * 320U + 8U + slot * 64U + col];
                                uint16_t color = (uint16_t)source[palette_offset + index * 2U] |
                                    ((uint16_t)source[palette_offset + index * 2U + 1U] << 8U);
                                if (index) ok = palette_rgb[target][0] == ((color & 31U) << 3U) &&
                                    palette_rgb[target][1] == (((color >> 5U) & 31U) << 3U) &&
                                    palette_rgb[target][2] == (((color >> 10U) & 31U) << 3U);
                                else ok = target == ((row * 320U + 8U + slot * 64U + col) & 1U);
                            }
                        }
                    }
                }
                for (p = 0; p < sizeof(indexed); ++p) indexed[p] = (uint8_t)p;
                memset(palette_rgb, 1, sizeof(palette_rgb));
                memcpy(saved, indexed, sizeof(saved));
                memcpy(saved_palette, palette_rgb, sizeof(saved_palette));
                ok = ok && !nexus_ui_stabg_party_panel_maps(4, 4, maps, 4) &&
                    !nexus_ui_stabg_composite_slots_indexed(&manager, maps, 4,
                        indexed, sizeof(indexed), 320, 224, palette_rgb) &&
                    memcmp(saved, indexed, sizeof(saved)) == 0 &&
                    memcmp(saved_palette, palette_rgb, sizeof(saved_palette)) == 0;
            }
        }
        nexus_ui_surface_free(&manager, NEXUS_SURFACE_STABG);
        if (nexus_ui_stabg_panel_pixels(&manager, 1)) ok = 0;
        source[size - 1U] ^= 1U;
        if (nexus_ui_load_stabg(&manager, source, (int)size, NULL) <= 0 ||
            nexus_ui_stabg_panel_pixels(&manager, 1)) ok = 0;
        source[size - 1U] ^= 1U;
        nexus_ui_manager_free(&manager);
        if (!ok) { fprintf(stderr, "STABG panel cache mismatch\n"); return 0; }
    }
    puts("PASS: all eleven retail STABG maps");
    return 1;
}

int main(void)
{
    uint8_t *stabg = make_stabg();
    uint8_t pixels[320U * 168U];
    uint8_t palette[PALETTE_SIZE];
    uint16_t decoded_palette[256];
    Nexus_UI_StabgPixelDecodeReceipt decoded;
    Nexus_V1_StabgCaptureInput input;
    Nexus_V1_StabgCaptureReceipt receipt;
    Nexus_Framebuffer framebuffer;
    Nexus_UI_StabgDmwebReceipt directory;

    if (!test_retail_maps() || !stabg) {
        fprintf(stderr, "FAIL: retail STABG map decode or allocation\n");
        free(stabg);
        return 1;
    }
    /* Reject overflowing directory offsets and cell counts before reading. */
    wb32(stabg + 32, UINT32_C(0xfffffffe));
    if (nexus_ui_stabg_dmweb_decode_receipt(stabg, ARCHIVE_SIZE, &directory) == 0)
        return 1;
    wb32(stabg + 32, 48U);
    wb16(stabg + 40, UINT16_MAX);
    wb16(stabg + 42, UINT16_MAX);
    if (nexus_ui_stabg_dmweb_decode_receipt(stabg, ARCHIVE_SIZE, &directory) == 0)
        return 1;
    wb16(stabg + 40, 40U);
    wb16(stabg + 42, 21U);
    if (nexus_ui_stabg_decode_first_map(stabg, ARCHIVE_SIZE, pixels,
                                        sizeof(pixels), decoded_palette,
                                        &decoded) != 0 || !decoded.valid) {
        free(stabg);
        return 1;
    }
    memcpy(palette, stabg + PART2_OFFSET, sizeof(palette));
    memset(&input, 0, sizeof(input));
    input.stabg = stabg;
    input.stabg_size = ARCHIVE_SIZE;
    input.capture_pixels = pixels;
    input.capture_pixels_size = sizeof(pixels);
    input.capture_width = 320;
    input.capture_height = 168;
    input.capture_stride = 320;
    input.capture_palette = palette;
    input.capture_palette_size = sizeof(palette);
    input.destination_x = 0;
    input.destination_y = 0;
    input.source_hash_verified = 1;
    input.original_saturn_capture_verified = 1;
    input.transparent_index_zero_verified = 1;

    nexus_fb_init(&framebuffer);
    if (!nexus_v1_stabg_capture_composite(&framebuffer, &input, &receipt) ||
        !receipt.valid || !receipt.capture_only ||
        !receipt.dmweb_decode_verified || !receipt.pixel_join_verified ||
        !receipt.palette_join_verified || !receipt.explicit_placement_verified ||
        receipt.vdp2_layer_owner_proven || receipt.renderer_permitted ||
        receipt.written_pixels <= 0) {
        fprintf(stderr, "FAIL: exact STABG capture surface replay\n");
        free(stabg);
        return 1;
    }

    pixels[0] = 2U;
    if (nexus_v1_stabg_capture_composite(&framebuffer, &input, &receipt) != 0 ||
        receipt.valid) {
        fprintf(stderr, "FAIL: mismatched STABG crop was admitted\n");
        free(stabg);
        return 1;
    }
    free(stabg);
    puts("test_nexus_v1_stabg_capture_compositor: PASS");
    return 0;
}
