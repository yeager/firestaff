#include "csb_v22_fmtowns_material.h"
#include "csb_v22_fmtowns_mummy_material.h"
#include "csb_v1_fmtowns_graphics_dat.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static uint8_t *read_bounded(const char *path, size_t *size)
{
    FILE *file;
    long length;
    uint8_t *bytes;
    if (!path || !size || !(file = fopen(path, "rb"))) return NULL;
    if (fseek(file, 0, SEEK_END) != 0 ||
        (length = ftell(file)) <= 0 || length > 16 * 1024 * 1024 ||
        fseek(file, 0, SEEK_SET) != 0 ||
        !(bytes = (uint8_t *)malloc((size_t)length))) {
        fclose(file);
        return NULL;
    }
    if (fread(bytes, 1, (size_t)length, file) != (size_t)length) {
        free(bytes); fclose(file); return NULL;
    }
    fclose(file);
    *size = (size_t)length;
    return bytes;
}

static int check_field(const uint8_t *graphics, size_t graphics_size,
                       const uint8_t palette[256][3], int graphic, int d1c)
{
    enum { BYTES = 224 * 136 * 4 };
    uint8_t field[32 * 32], overlay[BYTES];
    CSB_V1_FmtownsItemDecodeReceipt receipt;
    if (!csb_v1_fmtowns_graphics_decode_item(graphics, graphics_size,
            (uint16_t)graphic, field, sizeof(field), &receipt) ||
        receipt.width != 32 || receipt.height != 32) return 0;
    for (int delta = 0; delta < 2; ++delta)
        for (int first = 0; first < 32; ++first) {
            size_t visible = 0;
            if (!(d1c == 2 ? csb_v22_fmtowns_d2c_field_fill(
                    graphics, graphics_size, palette, graphic == 77, delta, first,
                    overlay, sizeof(overlay)) : d1c && graphic == 77 ? csb_v22_fmtowns_fluxcage_d1c_fill(
                    graphics, graphics_size, palette, delta, first,
                    overlay, sizeof(overlay)) : d1c ? csb_v22_fmtowns_teleporter_d1c_fill(
                    graphics, graphics_size, palette, delta, first,
                    overlay, sizeof(overlay)) : graphic == 77 ? csb_v22_fmtowns_fluxcage_fill(
                    graphics, graphics_size, palette, delta, first,
                    overlay, sizeof(overlay)) : csb_v22_fmtowns_teleporter_fill(
                    graphics, graphics_size, palette, delta, first,
                    overlay, sizeof(overlay)))) return 0;
            for (int p = 0; p < 224 * 136; ++p) {
                int x = p % 224, y = p / 224;
                int left = d1c == 2 ? 59 : 32, top = d1c == 2 ? 19 : 9;
                int width = d1c == 2 ? 106 : 160, height = d1c == 2 ? 74 : 111;
                if (d1c && (x < left || x >= left + width ||
                            y < top || y >= top + height)) {
                    if (overlay[p * 4 + 3] != 0) return 0;
                    continue;
                }
                int position = d1c ? (y - top) * ((width + 31) & ~31) + x - left : p;
                unsigned index = field[(first * 16 + position) %
                    (((d1c == 2 ? 60 : d1c ? 61 : 59) + delta) * 16)];
                unsigned alpha = index == 0 || index == 10 ? 0u : 255u;
                if (index >= 16 || overlay[p * 4 + 3] != alpha) return 0;
                for (int c = 0; c < 3; ++c) {
                    int expected = (palette[index][c] * 255 + 31) / 63;
                    if (overlay[p * 4 + c] != expected) return 0;
                }
                visible += alpha != 0;
            }
            if (!visible || visible == 224u * 136u) return 0;
        }
    memset(overlay, 0x55, sizeof(overlay));
    if (csb_v22_fmtowns_fluxcage_fill(graphics, graphics_size, palette,
                                     2, 0, overlay, sizeof(overlay)) ||
        csb_v22_fmtowns_fluxcage_fill(graphics, graphics_size, palette,
                                     0, 0, overlay, sizeof(overlay) - 1u))
        return 0;
    for (size_t p = 0; p < sizeof(overlay); ++p)
        if (overlay[p] != 0x55u) return 0;
    return 1;
}

static int check_side_field(const uint8_t *graphics, size_t graphics_size,
                            const uint8_t palette[256][3], int graphic, int depth)
{
    uint8_t field[32 * 32], mask[78 * 74 + 60 * 111], overlay[224 * 136 * 4];
    CSB_V1_FmtownsItemDecodeReceipt receipt;
    int width = depth == 2 ? 78 : depth == 1 ? 60 : 33;
    int height = depth == 2 ? 74 : depth == 1 ? 111 : 136;
    int top = depth == 2 ? 19 : depth == 1 ? 9 : 0;
    if (!csb_v1_fmtowns_graphics_decode_item(graphics, graphics_size,
            (uint16_t)graphic, field, sizeof(field), &receipt) ||
        !csb_v1_fmtowns_graphics_decode_item(graphics, graphics_size,
            (uint16_t)(depth == 2 ? 73 : depth == 1 ? 74 : 75), mask, sizeof(mask), &receipt) ||
        receipt.width != width || receipt.height != height) return 0;
    for (int side = -1; side <= 1; side += 2)
        for (int delta = 0; delta < 2; ++delta)
            for (int first = 0; first < 32; ++first) {
                if (!(depth == 2 ? csb_v22_fmtowns_d2_side_field_fill(
                        graphics, graphics_size, palette, graphic == 77, side, delta, first,
                        overlay, sizeof(overlay)) : depth == 0 ? (graphic == 76 ?
                        csb_v22_fmtowns_teleporter_d0_side_fill(
                            graphics, graphics_size, palette, side, delta, first,
                            overlay, sizeof(overlay)) :
                        csb_v22_fmtowns_fluxcage_d0_side_fill(
                            graphics, graphics_size, palette, side, delta, first,
                            overlay, sizeof(overlay))) :
                    graphic == 76 ? csb_v22_fmtowns_teleporter_d1_side_fill(
                        graphics, graphics_size, palette, side, delta, first,
                        overlay, sizeof(overlay)) : csb_v22_fmtowns_fluxcage_d1_side_fill(
                        graphics, graphics_size, palette, side, delta, first,
                        overlay, sizeof(overlay)))) return 0;
                for (int y = 0; y < 136; ++y)
                    for (int x = 0; x < 224; ++x) {
                        size_t p = ((size_t)y * 224u + (size_t)x) * 4u;
                        int lx = x - (side < 0 ? 0 : 224 - width), ly = y - top;
                        if (lx < 0 || lx >= width || ly < 0 || ly >= height) {
                            if (overlay[p + 3u]) return 0;
                            continue;
                        }
                        unsigned index = field[(first * 16 + ly * ((width + 31) & ~31) + lx) %
                            ((63 + delta) * 16)];
                        unsigned m = mask[ly * width + (side < 0 ? lx : width - 1 - lx)];
                        unsigned alpha = m == 15 && index != 0 && index != 10
                            ? 255u : 0u;
                        if (overlay[p + 3u] != alpha) return 0;
                        if (alpha) for (int c = 0; c < 3; ++c)
                            if (overlay[p + c] !=
                                (palette[index][c] * 255 + 31) / 63) return 0;
                    }
            }
    return 1;
}

static int check_d3_field(const uint8_t *graphics, size_t graphics_size,
                          const uint8_t palette[256][3], int graphic)
{
    uint8_t field[32 * 32], mask[83 * 49], overlay[224 * 136 * 4];
    CSB_V1_FmtownsItemDecodeReceipt receipt;
    if (!csb_v1_fmtowns_graphics_decode_item(graphics, graphics_size,
            (uint16_t)graphic, field, sizeof(field), &receipt) ||
        !csb_v1_fmtowns_graphics_decode_item(graphics, graphics_size, 71u,
            mask, sizeof(mask), &receipt) || receipt.width != 83 || receipt.height != 49)
        return 0;
    for (int side = -1; side <= 1; ++side)
        for (int delta = 0; delta < 2; ++delta)
            for (int first = 0; first < 32; ++first) {
                int width = side ? 83 : 70;
                int left = side < 0 ? 7 : side > 0 ? 134 : 77;
                if (!csb_v22_fmtowns_d3_field_fill(graphics, graphics_size, palette,
                        graphic == 77, side, delta, first, overlay, sizeof(overlay))) return 0;
                for (int y = 0; y < 136; ++y)
                    for (int x = 0; x < 224; ++x) {
                        size_t p = ((size_t)y * 224u + (size_t)x) * 4u;
                        int lx = x - left, ly = y - 25;
                        unsigned alpha = 0, index = 0;
                        if (lx >= 0 && lx < width && ly >= 0 && ly < 49) {
                            index = field[(first * 16 + ly * ((width + 31) & ~31) + lx) %
                                          ((63 + delta) * 16)];
                            if (index >= 16) return 0;
                            int mask_x = side < 0 ? width - 1 - lx : lx;
                            if ((!side || mask[ly * width + mask_x] == 15) &&
                                index != 0 && index != 10) alpha = 255;
                        }
                        if (overlay[p + 3u] != alpha) return 0;
                        if (alpha) for (int c = 0; c < 3; ++c)
                            if (overlay[p + c] != (palette[index][c] * 255 + 31) / 63)
                                return 0;
                    }
            }
    return 1;
}

static int check_outer_field(const uint8_t *graphics, size_t graphics_size,
                             const uint8_t palette[256][3], int graphic)
{
    uint8_t field[32 * 32], mask[36 * 49], overlay[224 * 136 * 4];
    CSB_V1_FmtownsItemDecodeReceipt receipt;
    if (!csb_v1_fmtowns_graphics_decode_item(graphics, graphics_size,
            (uint16_t)graphic, field, sizeof(field), &receipt)) return 0;
    for (int depth = 2; depth <= 3; ++depth) {
        if (depth == 2 && graphic == 77) continue;
        int width = depth == 2 ? 8 : 36;
        int height = depth == 2 ? 52 : 49;
        int top = depth == 2 ? 24 : 25;
        if (!csb_v1_fmtowns_graphics_decode_item(graphics, graphics_size,
                (uint16_t)(depth == 2 ? 72 : 70), mask, sizeof(mask), &receipt) ||
            receipt.width != width || receipt.height != height) return 0;
        for (int side = -1; side <= 1; side += 2)
            for (int delta = 0; delta < 2; ++delta)
                for (int first = 0; first < 32; ++first) {
                    if (!csb_v22_fmtowns_outer_field_fill(graphics, graphics_size,
                            palette, depth, graphic == 77, side, delta, first,
                            overlay, sizeof(overlay))) return 0;
                    for (int y = 0; y < 136; ++y)
                        for (int x = 0; x < 224; ++x) {
                            size_t p = ((size_t)y * 224u + (size_t)x) * 4u;
                            int lx = x - (side < 0 ? 0 : 224 - width), ly = y - top;
                            unsigned alpha = 0, index = 0;
                            if (lx >= 0 && lx < width && ly >= 0 && ly < height) {
                                index = field[(first * 16 + ly * ((width + 31) & ~31) + lx) %
                                              ((63 + delta) * 16)];
                                unsigned m = mask[ly * width + (side < 0 ? lx : width - 1 - lx)];
                                if (index >= 16) return 0;
                                if (m == 15 && index != 0 && index != 10) alpha = 255;
                            }
                            if (overlay[p + 3u] != alpha) return 0;
                            if (alpha) for (int c = 0; c < 3; ++c)
                                if (overlay[p + c] != (palette[index][c] * 255 + 31) / 63)
                                    return 0;
                        }
                }
    }
    return 1;
}

static int build_edition(const char *graphics_path, const char *executable_path,
                         int japanese,
                         uint8_t output[4][CSB_V22_F31_MUMMY_MAX_RGBA_BYTES],
                         uint8_t rock[2][CSB_V22_F31_MUMMY_MAX_RGBA_BYTES],
                         uint8_t screamer[2][CSB_V22_F31_MUMMY_MAX_RGBA_BYTES],
                         uint8_t ghost[2][CSB_V22_F31_MUMMY_MAX_RGBA_BYTES],
                         uint8_t skeleton[4][CSB_V22_F31_MUMMY_MAX_RGBA_BYTES],
                         uint8_t golem[4][CSB_V22_F31_MUMMY_MAX_RGBA_BYTES],
                         uint8_t flame[2][CSB_V22_F31_MUMMY_MAX_RGBA_BYTES],
                         uint8_t couatl[4][CSB_V22_F31_MUMMY_MAX_RGBA_BYTES],
                         uint8_t vexirk[4][CSB_V22_F31_MUMMY_MAX_RGBA_BYTES],
                         uint8_t worm[4][CSB_V22_F31_MUMMY_MAX_RGBA_BYTES],
                         uint8_t trolin[4][CSB_V22_F31_MUMMY_MAX_RGBA_BYTES],
                         uint8_t wasp[4][CSB_V22_F31_MUMMY_MAX_RGBA_BYTES],
                         uint8_t armour[4][CSB_V22_F31_MUMMY_MAX_RGBA_BYTES],
                         uint8_t water[2][CSB_V22_F31_MUMMY_MAX_RGBA_BYTES])
{
    static const int widths[2][4] = {{49,44,36,53},{49,44,36,54}};
    static const int heights[2][4] = {{81,79,80,83},{81,79,80,82}};
    static const size_t opaque_expected[2][4] = {
        {1880,1635,1747,2072}, {1880,1635,1747,2076}
    };
    uint8_t *graphics = NULL, *executable = NULL;
    uint8_t palette[256][3];
    uint8_t before[CSB_V22_F31_MUMMY_FRONT_RGBA_BYTES];
    uint8_t front[CSB_V22_F31_MUMMY_FRONT_RGBA_BYTES];
    size_t graphics_size = 0, executable_size = 0;
    size_t i, opaque, shades;
    uint8_t seen[256] = {0};
    int ok = 0, aspect, width, height;
    graphics = read_bounded(graphics_path, &graphics_size);
    executable = read_bounded(executable_path, &executable_size);
    if (!graphics || !executable ||
        !csb_v22_fmtowns_base_palette_rgb6(
            executable, executable_size, 0, palette) ||
        !check_field(graphics, graphics_size, palette, 77, 0) ||
        !check_field(graphics, graphics_size, palette, 76, 0) ||
        !check_field(graphics, graphics_size, palette, 76, 1) ||
        !check_field(graphics, graphics_size, palette, 77, 1) ||
        !check_field(graphics, graphics_size, palette, 76, 2) ||
        !check_field(graphics, graphics_size, palette, 77, 2) ||
        !check_side_field(graphics, graphics_size, palette, 76, 1) ||
        !check_side_field(graphics, graphics_size, palette, 77, 1) ||
        !check_side_field(graphics, graphics_size, palette, 76, 0) ||
        !check_side_field(graphics, graphics_size, palette, 77, 0) ||
        !check_side_field(graphics, graphics_size, palette, 76, 2) ||
        !check_side_field(graphics, graphics_size, palette, 77, 2) ||
        !check_d3_field(graphics, graphics_size, palette, 76) ||
        !check_d3_field(graphics, graphics_size, palette, 77) ||
        !check_outer_field(graphics, graphics_size, palette, 76) ||
        !check_outer_field(graphics, graphics_size, palette, 77)) goto cleanup;
    memset(output, 0, 4u * CSB_V22_F31_MUMMY_MAX_RGBA_BYTES);
    for (aspect = 0; aspect < 4; ++aspect) {
        opaque = 0;
        if (!csb_v22_fmtowns_mummy_aspect_build(
                graphics, graphics_size, palette,
                (CSB_V22_F31_MummyAspect)aspect, output[aspect],
                CSB_V22_F31_MUMMY_MAX_RGBA_BYTES, &width, &height) ||
            width != widths[japanese][aspect] ||
            height != heights[japanese][aspect]) goto cleanup;
        for (i = 0; i < (size_t)width * height * 4u; i += 4)
            opaque += output[aspect][i + 3u] == 255u;
        if (opaque != opaque_expected[japanese][aspect]) goto cleanup;
    }
    memset(rock, 0, 2u * CSB_V22_F31_MUMMY_MAX_RGBA_BYTES);
    for (aspect = 0; aspect < 2; ++aspect) {
        opaque = 0;
        if (!csb_v22_fmtowns_rockpile_aspect_build(
                graphics, graphics_size, palette,
                (CSB_V22_F31_RockpileAspect)aspect, rock[aspect],
                CSB_V22_F31_MUMMY_MAX_RGBA_BYTES, &width, &height) ||
            width != 64 || height != (aspect ? 64 : 43)) goto cleanup;
        for (i = 0; i < (size_t)width * height * 4u; i += 4)
            opaque += rock[aspect][i + 3u] == 255u;
        if (opaque != (aspect ? 1998u : 1790u)) goto cleanup;
    }
    memset(screamer, 0, 2u * CSB_V22_F31_MUMMY_MAX_RGBA_BYTES);
    for (aspect = 0; aspect < 2; ++aspect) {
        opaque = 0;
        if (!csb_v22_fmtowns_screamer_aspect_build(
                graphics, graphics_size, palette,
                (CSB_V22_F31_ScreamerAspect)aspect, screamer[aspect],
                CSB_V22_F31_MUMMY_MAX_RGBA_BYTES, &width, &height) ||
            width != (aspect ? 60 : 61) || height != 60) goto cleanup;
        for (i = 0; i < (size_t)width * height * 4u; i += 4)
            opaque += screamer[aspect][i + 3u] == 255u;
        if (opaque < 100u || opaque >= (size_t)width * height) goto cleanup;
    }
    memset(ghost, 0, 2u * CSB_V22_F31_MUMMY_MAX_RGBA_BYTES);
    for (aspect = 0; aspect < 2; ++aspect) {
        opaque = 0;
        if (!csb_v22_fmtowns_ghost_aspect_build(
                graphics, graphics_size, palette,
                (CSB_V22_F31_GhostAspect)aspect, ghost[aspect],
                CSB_V22_F31_MUMMY_MAX_RGBA_BYTES, &width, &height) ||
            width != 64 || height != (aspect ? 93 : 13)) goto cleanup;
        for (i = 0; i < (size_t)width * height * 4u; i += 4)
            opaque += ghost[aspect][i + 3u] == 255u;
        if (opaque != (aspect ? 2240u : 72u)) goto cleanup;
    }
    memset(skeleton, 0, 4u * CSB_V22_F31_MUMMY_MAX_RGBA_BYTES);
    for (aspect = 0; aspect < 4; ++aspect) {
        static const int skeleton_widths[4] = {61, 60, 56, 38};
        static const int skeleton_heights[4] = {80, 80, 80, 76};
        opaque = 0;
        if (!csb_v22_fmtowns_skeleton_aspect_build(
                graphics, graphics_size, palette,
                (CSB_V22_F31_SkeletonAspect)aspect, skeleton[aspect],
                CSB_V22_F31_MUMMY_MAX_RGBA_BYTES, &width, &height) ||
            width != skeleton_widths[aspect] ||
            height != skeleton_heights[aspect])
            goto cleanup;
        for (i = 0; i < (size_t)width * height * 4u; i += 4)
            opaque += skeleton[aspect][i + 3u] == 255u;
        if (opaque < 100u || opaque >= (size_t)width * height) goto cleanup;
    }
    memset(golem, 0, 4u * CSB_V22_F31_MUMMY_MAX_RGBA_BYTES);
    for (aspect = 0; aspect < 4; ++aspect) {
        static const int golem_widths[4] = {61, 51, 63, 57};
        static const int golem_heights[4] = {101, 101, 101, 100};
        opaque = 0;
        if (!csb_v22_fmtowns_stone_golem_aspect_build(
                graphics, graphics_size, palette,
                (CSB_V22_F31_StoneGolemAspect)aspect, golem[aspect],
                CSB_V22_F31_MUMMY_MAX_RGBA_BYTES, &width, &height)) {
            goto cleanup;
        }
        if (
            width != golem_widths[aspect] ||
            height != golem_heights[aspect]) goto cleanup;
        for (i = 0; i < (size_t)width * height * 4u; i += 4)
            opaque += golem[aspect][i + 3u] == 255u;
        if (opaque < 100u || opaque >= (size_t)width * height) goto cleanup;
    }
    memset(flame, 0, 2u * CSB_V22_F31_MUMMY_MAX_RGBA_BYTES);
    for (aspect = 0; aspect < 2; ++aspect) {
        opaque = 0;
        if (!csb_v22_fmtowns_black_flame_aspect_build(
                graphics, graphics_size, palette,
                (CSB_V22_F31_BlackFlameAspect)aspect, flame[aspect],
                CSB_V22_F31_MUMMY_MAX_RGBA_BYTES, &width, &height) ||
            width != (aspect ? 64 : 53) ||
            height != (aspect ? 99 : 80)) goto cleanup;
        for (i = 0; i < (size_t)width * height * 4u; i += 4)
            opaque += flame[aspect][i + 3u] == 255u;
        if (opaque < 50u || opaque >= (size_t)width * height) goto cleanup;
    }
    memset(couatl, 0, 4u * CSB_V22_F31_MUMMY_MAX_RGBA_BYTES);
    for (aspect = 0; aspect < 4; ++aspect) {
        static const int couatl_widths[4] = {64, 111, 64, 64};
        static const int couatl_heights[4] = {96, 93, 96, 90};
        opaque = 0;
        if (!csb_v22_fmtowns_couatl_aspect_build(
                graphics, graphics_size, palette,
                (CSB_V22_F31_CouatlAspect)aspect, couatl[aspect],
                CSB_V22_F31_MUMMY_MAX_RGBA_BYTES, &width, &height) ||
            width != couatl_widths[aspect] ||
            height != couatl_heights[aspect]) goto cleanup;
        for (i = 0; i < (size_t)width * height * 4u; i += 4)
            opaque += couatl[aspect][i + 3u] == 255u;
        if (opaque < 100u || opaque >= (size_t)width * height) goto cleanup;
    }
    memset(vexirk, 0, 4u * CSB_V22_F31_MUMMY_MAX_RGBA_BYTES);
    for (aspect = 0; aspect < 4; ++aspect) {
        static const int vexirk_widths[4] = {30, 29, 30, 64};
        static const int vexirk_heights[4] = {49, 49, 49, 56};
        opaque = 0;
        if (!csb_v22_fmtowns_vexirk_aspect_build(
                graphics, graphics_size, palette,
                (CSB_V22_F31_VexirkAspect)aspect, vexirk[aspect],
                CSB_V22_F31_MUMMY_MAX_RGBA_BYTES, &width, &height) ||
            width != vexirk_widths[aspect] ||
            height != vexirk_heights[aspect]) goto cleanup;
        for (i = 0; i < (size_t)width * height * 4u; i += 4)
            opaque += vexirk[aspect][i + 3u] == 255u;
        if (opaque < 50u || opaque >= (size_t)width * height) goto cleanup;
    }
    memset(worm, 0, 4u * CSB_V22_F31_MUMMY_MAX_RGBA_BYTES);
    for (aspect = 0; aspect < 4; ++aspect) {
        static const int worm_widths[4] = {62, 112, 57, 64};
        static const int worm_heights[4] = {59, 43, 58, 67};
        opaque = 0;
        if (!csb_v22_fmtowns_magenta_worm_aspect_build(
                graphics, graphics_size, palette,
                (CSB_V22_F31_MagentaWormAspect)aspect, worm[aspect],
                CSB_V22_F31_MUMMY_MAX_RGBA_BYTES, &width, &height) ||
            width != worm_widths[aspect] ||
            height != worm_heights[aspect]) goto cleanup;
        for (i = 0; i < (size_t)width * height * 4u; i += 4)
            opaque += worm[aspect][i + 3u] == 255u;
        if (opaque < 50u || opaque >= (size_t)width * height) goto cleanup;
    }
    memset(trolin, 0, 4u * CSB_V22_F31_MUMMY_MAX_RGBA_BYTES);
    for (aspect = 0; aspect < 4; ++aspect) {
        static const int trolin_widths[4] = {63, 56, 62, 49};
        static const int trolin_heights[4] = {80, 74, 80, 74};
        opaque = 0;
        if (!csb_v22_fmtowns_trolin_aspect_build(
                graphics, graphics_size, palette,
                (CSB_V22_F31_TrolinAspect)aspect, trolin[aspect],
                CSB_V22_F31_MUMMY_MAX_RGBA_BYTES, &width, &height) ||
            width != trolin_widths[aspect] ||
            height != trolin_heights[aspect]) goto cleanup;
        for (i = 0; i < (size_t)width * height * 4u; i += 4)
            opaque += trolin[aspect][i + 3u] == 255u;
        if (opaque < 50u || opaque >= (size_t)width * height) goto cleanup;
    }
    memset(wasp, 0, 4u * CSB_V22_F31_MUMMY_MAX_RGBA_BYTES);
    for (aspect = 0; aspect < 4; ++aspect) {
        static const int wasp_widths[4] = {46, 42, 41, 48};
        static const int wasp_heights[4] = {34, 35, 35, 48};
        opaque = 0;
        if (!csb_v22_fmtowns_giant_wasp_aspect_build(
                graphics, graphics_size, palette,
                (CSB_V22_F31_GiantWaspAspect)aspect, wasp[aspect],
                CSB_V22_F31_MUMMY_MAX_RGBA_BYTES, &width, &height) ||
            width != wasp_widths[aspect] ||
            height != wasp_heights[aspect]) goto cleanup;
        for (i = 0; i < (size_t)width * height * 4u; i += 4)
            opaque += wasp[aspect][i + 3u] == 255u;
        if (opaque < 50u || opaque >= (size_t)width * height) goto cleanup;
    }
    memset(armour, 0, 4u * CSB_V22_F31_MUMMY_MAX_RGBA_BYTES);
    for (aspect = 0; aspect < 4; ++aspect) {
        static const int armour_widths[4] = {60, 63, 55, 60};
        static const int armour_heights[4] = {89, 88, 89, 89};
        opaque = 0;
        if (!csb_v22_fmtowns_animated_armour_aspect_build(
                graphics, graphics_size, palette,
                (CSB_V22_F31_AnimatedArmourAspect)aspect, armour[aspect],
                CSB_V22_F31_MUMMY_MAX_RGBA_BYTES, &width, &height) ||
            width != armour_widths[aspect] ||
            height != armour_heights[aspect]) goto cleanup;
        for (i = 0; i < (size_t)width * height * 4u; i += 4)
            opaque += armour[aspect][i + 3u] == 255u;
        if (opaque < 50u || opaque >= (size_t)width * height) goto cleanup;
    }
    memset(water, 0, 2u * CSB_V22_F31_MUMMY_MAX_RGBA_BYTES);
    for (aspect = 0; aspect < 2; ++aspect) {
        opaque = 0;
        if (!csb_v22_fmtowns_water_elemental_aspect_build(
                graphics, graphics_size, palette,
                (CSB_V22_F31_WaterElementalAspect)aspect, water[aspect],
                CSB_V22_F31_MUMMY_MAX_RGBA_BYTES, &width, &height) ||
            width != (aspect ? 85 : 95) ||
            height != (aspect ? 80 : 26)) goto cleanup;
        for (i = 0; i < (size_t)width * height * 4u; i += 4)
            opaque += water[aspect][i + 3u] == 255u;
        if (opaque < 50u || opaque >= (size_t)width * height) goto cleanup;
    }
    {
        uint8_t oitu[CSB_V22_F31_MUMMY_MAX_RGBA_BYTES];
        static const int oitu_widths[4] = {103, 94, 105, 106};
        static const int oitu_heights[4] = {77, 81, 77, 77};
        for (aspect = 0; aspect < 4; ++aspect) {
            opaque = 0;
            if (!csb_v22_fmtowns_oitu_aspect_build(
                    graphics, graphics_size, palette,
                    (CSB_V22_F31_OituAspect)aspect, oitu,
                    sizeof(oitu), &width, &height) ||
                width != oitu_widths[aspect] ||
                height != oitu_heights[aspect]) goto cleanup;
            for (i = 0; i < (size_t)width * height * 4u; i += 4)
                opaque += oitu[i + 3u] == 255u;
            if (opaque < 50u || opaque >= (size_t)width * height)
                goto cleanup;
        }
    }
    {
        uint8_t demon[CSB_V22_F31_MUMMY_MAX_RGBA_BYTES];
        static const int demon_widths[4] = {64, 62, 64, 64};
        static const int demon_heights[4] = {87, 90, 87, 88};
        for (aspect = 0; aspect < 4; ++aspect) {
            opaque = 0;
            if (!csb_v22_fmtowns_demon_aspect_build(
                    graphics, graphics_size, palette,
                    (CSB_V22_F31_DemonAspect)aspect, demon,
                    sizeof(demon), &width, &height) ||
                width != demon_widths[aspect] ||
                height != demon_heights[aspect]) goto cleanup;
            for (i = 0; i < (size_t)width * height * 4u; i += 4)
                opaque += demon[i + 3u] == 255u;
            if (opaque < 50u || opaque >= (size_t)width * height)
                goto cleanup;
        }
    }
    {
        uint8_t chaos[CSB_V22_F31_MUMMY_MAX_RGBA_BYTES];
        static const int chaos_widths[4] = {54, 64, 64, 59};
        static const int chaos_heights[4] = {97, 94, 96, 95};
        for (aspect = 0; aspect < 4; ++aspect) {
            opaque = 0;
            if (!csb_v22_fmtowns_lord_chaos_aspect_build(
                    graphics, graphics_size, palette,
                    (CSB_V22_F31_LordChaosAspect)aspect, chaos,
                    sizeof(chaos), &width, &height) ||
                width != chaos_widths[aspect] ||
                height != chaos_heights[aspect]) goto cleanup;
            for (i = 0; i < (size_t)width * height * 4u; i += 4)
                opaque += chaos[i + 3u] == 255u;
            if (opaque < 50u || opaque >= (size_t)width * height)
                goto cleanup;
        }
    }
    {
        uint8_t dragon[CSB_V22_F31_MUMMY_MAX_RGBA_BYTES];
        static const int dragon_widths[4] = {118, 144, 115, 120};
        static const int dragon_heights[4] = {94, 94, 93, 94};
        for (aspect = 0; aspect < 4; ++aspect) {
            opaque = 0;
            if (!csb_v22_fmtowns_red_dragon_aspect_build(
                    graphics, graphics_size, palette,
                    (CSB_V22_F31_RedDragonAspect)aspect, dragon,
                    sizeof(dragon), &width, &height) ||
                width != dragon_widths[aspect] ||
                height != dragon_heights[aspect]) goto cleanup;
            for (i = 0; i < (size_t)width * height * 4u; i += 4)
                opaque += dragon[i + 3u] == 255u;
            if (opaque < 50u || opaque >= (size_t)width * height)
                goto cleanup;
        }
    }
    {
        uint8_t grey[CSB_V22_F31_MUMMY_MAX_RGBA_BYTES];
        opaque = 0;
        if (!csb_v22_fmtowns_grey_lord_aspect_build(
                graphics, graphics_size, palette,
                CSB_V22_F31_GREY_LORD_FRONT, grey,
                sizeof(grey), &width, &height) ||
            width != 64 || height != 90) goto cleanup;
        for (i = 0; i < (size_t)width * height * 4u; i += 4)
            opaque += grey[i + 3u] == 255u;
        if (opaque < 50u || opaque >= (size_t)width * height)
            goto cleanup;
    }
    {
        uint8_t scorpion[CSB_V22_F31_MUMMY_MAX_RGBA_BYTES];
        static const int widths[4] = {100, 105, 104, 110};
        static const int heights[4] = {84, 84, 70, 83};
        for (aspect = 0; aspect < 4; ++aspect) {
            opaque = 0;
            if (!csb_v22_fmtowns_giant_scorpion_aspect_build(
                    graphics, graphics_size, palette,
                    (CSB_V22_F31_GiantScorpionAspect)aspect, scorpion,
                    sizeof(scorpion), &width, &height) ||
                width != widths[aspect] || height != heights[aspect])
                goto cleanup;
            for (i = 0; i < (size_t)width * height * 4u; i += 4)
                opaque += scorpion[i + 3u] == 255u;
            if (opaque < 50u || opaque >= (size_t)width * height)
                goto cleanup;
        }
    }
    {
        uint8_t slime[CSB_V22_F31_MUMMY_MAX_RGBA_BYTES];
        for (aspect = 0; aspect < 2; ++aspect) {
            opaque = 0;
            if (!csb_v22_fmtowns_swamp_slime_aspect_build(
                    graphics, graphics_size, palette,
                    (CSB_V22_F31_SwampSlimeAspect)aspect, slime,
                    sizeof(slime), &width, &height) ||
                width != (aspect ? 64 : 53) ||
                height != (aspect ? 67 : 64)) goto cleanup;
            for (i = 0; i < (size_t)width * height * 4u; i += 4)
                opaque += slime[i + 3u] == 255u;
            if (opaque < 50u || opaque >= (size_t)width * height)
                goto cleanup;
        }
    }
    {
        uint8_t giggler[CSB_V22_F31_MUMMY_MAX_RGBA_BYTES];
        for (aspect = 0; aspect < 3; ++aspect) {
            opaque = 0;
            if (!csb_v22_fmtowns_giggler_aspect_build(
                    graphics, graphics_size, palette,
                    (CSB_V22_F31_GigglerAspect)aspect, giggler,
                    sizeof(giggler), &width, &height) ||
                width != (aspect ? 48 : 47) || height != 48)
                goto cleanup;
            for (i = 0; i < (size_t)width * height * 4u; i += 4)
                opaque += giggler[i + 3u] == 255u;
            if (opaque < 50u || opaque >= (size_t)width * height)
                goto cleanup;
        }
    }
    {
        uint8_t eye[CSB_V22_F31_MUMMY_MAX_RGBA_BYTES];
        for (aspect = 0; aspect < 2; ++aspect) {
            opaque = 0;
            if (!csb_v22_fmtowns_wizard_eye_aspect_build(
                    graphics, graphics_size, palette,
                    (CSB_V22_F31_WizardEyeAspect)aspect, eye,
                    sizeof(eye), &width, &height) ||
                width != (aspect ? 63 : 64) || height != 61)
                goto cleanup;
            for (i = 0; i < (size_t)width * height * 4u; i += 4)
                opaque += eye[i + 3u] == 255u;
            if (opaque < 50u || opaque >= (size_t)width * height)
                goto cleanup;
        }
    }
    {
        uint8_t rat[CSB_V22_F31_MUMMY_MAX_RGBA_BYTES];
        static const int widths[4] = {62, 109, 64, 64};
        for (aspect = 0; aspect < 4; ++aspect) {
            opaque = 0;
            if (!csb_v22_fmtowns_pain_rat_aspect_build(
                    graphics, graphics_size, palette,
                    (CSB_V22_F31_PainRatAspect)aspect, rat,
                    sizeof(rat), &width, &height) ||
                width != widths[aspect] || height != 64)
                goto cleanup;
            for (i = 0; i < (size_t)width * height * 4u; i += 4)
                opaque += rat[i + 3u] == 255u;
            if (opaque < 50u || opaque >= (size_t)width * height)
                goto cleanup;
        }
    }
    if (!csb_v22_fmtowns_mummy_front_build(
            graphics, graphics_size, palette, front, sizeof(front)) ||
        memcmp(front, output[0], sizeof(front)) != 0) goto cleanup;
    shades = 0;
    for (i = 0; i < sizeof(front); i += 4)
        if (front[i + 3u] == 255u) seen[front[i]] = 1u;
    for (i = 0; i < sizeof(seen); ++i) shades += seen[i] != 0u;
    if (shades < 3u) goto cleanup;
    memcpy(before, output[0], sizeof(before));
    palette[4][0] = 64;
    if (csb_v22_fmtowns_mummy_front_build(
            graphics, graphics_size, palette, output[0],
            CSB_V22_F31_MUMMY_FRONT_RGBA_BYTES) ||
        memcmp(before, output[0], sizeof(before)) != 0) goto cleanup;
    ok = 1;
cleanup:
    free(graphics); free(executable);
    return ok;
}

int main(int argc, char **argv)
{
    uint8_t english[4][CSB_V22_F31_MUMMY_MAX_RGBA_BYTES];
    uint8_t japanese[4][CSB_V22_F31_MUMMY_MAX_RGBA_BYTES];
    uint8_t english_rock[2][CSB_V22_F31_MUMMY_MAX_RGBA_BYTES];
    uint8_t japanese_rock[2][CSB_V22_F31_MUMMY_MAX_RGBA_BYTES];
    uint8_t english_screamer[2][CSB_V22_F31_MUMMY_MAX_RGBA_BYTES];
    uint8_t japanese_screamer[2][CSB_V22_F31_MUMMY_MAX_RGBA_BYTES];
    uint8_t english_ghost[2][CSB_V22_F31_MUMMY_MAX_RGBA_BYTES];
    uint8_t japanese_ghost[2][CSB_V22_F31_MUMMY_MAX_RGBA_BYTES];
    uint8_t english_skeleton[4][CSB_V22_F31_MUMMY_MAX_RGBA_BYTES];
    uint8_t japanese_skeleton[4][CSB_V22_F31_MUMMY_MAX_RGBA_BYTES];
    uint8_t english_golem[4][CSB_V22_F31_MUMMY_MAX_RGBA_BYTES];
    uint8_t japanese_golem[4][CSB_V22_F31_MUMMY_MAX_RGBA_BYTES];
    uint8_t english_flame[2][CSB_V22_F31_MUMMY_MAX_RGBA_BYTES];
    uint8_t japanese_flame[2][CSB_V22_F31_MUMMY_MAX_RGBA_BYTES];
    uint8_t english_couatl[4][CSB_V22_F31_MUMMY_MAX_RGBA_BYTES];
    uint8_t japanese_couatl[4][CSB_V22_F31_MUMMY_MAX_RGBA_BYTES];
    uint8_t english_vexirk[4][CSB_V22_F31_MUMMY_MAX_RGBA_BYTES];
    uint8_t japanese_vexirk[4][CSB_V22_F31_MUMMY_MAX_RGBA_BYTES];
    uint8_t english_worm[4][CSB_V22_F31_MUMMY_MAX_RGBA_BYTES];
    uint8_t japanese_worm[4][CSB_V22_F31_MUMMY_MAX_RGBA_BYTES];
    uint8_t english_trolin[4][CSB_V22_F31_MUMMY_MAX_RGBA_BYTES];
    uint8_t japanese_trolin[4][CSB_V22_F31_MUMMY_MAX_RGBA_BYTES];
    uint8_t english_wasp[4][CSB_V22_F31_MUMMY_MAX_RGBA_BYTES];
    uint8_t japanese_wasp[4][CSB_V22_F31_MUMMY_MAX_RGBA_BYTES];
    uint8_t english_armour[4][CSB_V22_F31_MUMMY_MAX_RGBA_BYTES];
    uint8_t japanese_armour[4][CSB_V22_F31_MUMMY_MAX_RGBA_BYTES];
    uint8_t english_water[2][CSB_V22_F31_MUMMY_MAX_RGBA_BYTES];
    uint8_t japanese_water[2][CSB_V22_F31_MUMMY_MAX_RGBA_BYTES];
    if (argc != 5 || !build_edition(argv[1], argv[2], 0, english,
                                    english_rock, english_screamer,
                                    english_ghost, english_skeleton,
                                    english_golem, english_flame,
                                    english_couatl, english_vexirk,
                                    english_worm, english_trolin,
                                    english_wasp, english_armour,
                                    english_water) ||
        !build_edition(argv[3], argv[4], 1, japanese, japanese_rock,
                       japanese_screamer, japanese_ghost,
                       japanese_skeleton, japanese_golem,
                       japanese_flame, japanese_couatl,
                       japanese_vexirk, japanese_worm,
                       japanese_trolin, japanese_wasp,
                       japanese_armour, japanese_water) ||
        memcmp(english, japanese,
               3u * CSB_V22_F31_MUMMY_MAX_RGBA_BYTES) != 0 ||
        memcmp(english_rock, japanese_rock, sizeof(english_rock)) != 0 ||
        memcmp(english_screamer, japanese_screamer,
               sizeof(english_screamer)) != 0 ||
        memcmp(english_ghost, japanese_ghost,
               sizeof(english_ghost)) != 0 ||
        memcmp(english_skeleton, japanese_skeleton,
               sizeof(english_skeleton)) != 0 ||
        memcmp(english_golem, japanese_golem,
               sizeof(english_golem)) != 0 ||
        memcmp(english_flame, japanese_flame,
               sizeof(english_flame)) != 0 ||
        memcmp(english_couatl, japanese_couatl,
               sizeof(english_couatl)) != 0 ||
        memcmp(english_vexirk, japanese_vexirk,
               sizeof(english_vexirk)) != 0 ||
        memcmp(english_worm, japanese_worm,
               sizeof(english_worm)) != 0 ||
        memcmp(english_trolin, japanese_trolin,
               sizeof(english_trolin)) != 0 ||
        memcmp(english_wasp, japanese_wasp,
               sizeof(english_wasp)) != 0 ||
        memcmp(english_armour, japanese_armour,
               sizeof(english_armour)) != 0 ||
        memcmp(english_water, japanese_water,
               sizeof(english_water)) != 0 ||
        memcmp(english[3], japanese[3],
               CSB_V22_F31_MUMMY_MAX_RGBA_BYTES) == 0) {
        fputs("FAIL: CSB V2.2 original F31 mummy aspect materials\n", stderr);
        return 1;
    }
    puts("CSB V2.2 original F31 creatures: scorpion=584-587, slime=588-589, giggler=590-592, eye=594-595, rat=596-599, mummy=613-616, rockpile=605-606, screamer=603-604, ghost=607-608, skeleton=619-622, golem=609-612, flame=617-618, couatl=623-626, vexirk=627-630, worm=631-634, trolin=635-638, wasp=639-642, armour=643-646, water=651-652, oitu=653-656, demon=657-660, chaos=661-664, dragon=665-668, grey=670 (EN/JP identical)");
    return 0;
}
