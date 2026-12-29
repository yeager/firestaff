/* F31 MINI map 2. At (6,16) facing west, F0115 shows Black Flame
 * 0x107f while the side wall at (4,17) owns potion 0xa004.
 * On map 9 the original C24 at 0x106a has edition-specific placement.
 * Map 5 also places C01 at 0x1092 in both editions. */
#include "csb_v1_dungeon_loader_pc34_compat.h"
#include "csb_v1_fmtowns_cd.h"
#include "csb_v1_f0093_replacement_palette_pc34_compat.h"
#include "csb_v1_fmtowns_f0093_viewport_palette.h"
#include "csb_v1_fmtowns_graphics_dat.h"
#include "csb_v22_fmtowns_material.h"
#include "csb_v22_source_projection.h"
#include "csb_v22_gl_viewport.h"
#include "firestaff_zip_extract.h"
#include <SDL3/SDL.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { W = 640, H = 400, TAIL = 10092 };
static uint8_t frames[2][W * H * 4];

/* CJDATA/MINI.DAT ends at 1579. PORTRAIT is the last directory at 1580.
 * Read just this prefix and validate the individual members in memory. */
static const size_t prefix = 1581u * CSB_FMTOWNS_CD_RAW_SECTOR_SIZE;

/* Map a crop from the doubled 448x272 source viewport to this render. */
static float source_crop_mean(const uint8_t *frame, int x0, int y0, int x1, int y1)
{
    float scale = H / 272.0f;
    int sum = 0, count = 0;
    for (int y = (int)(y0*scale); y < (int)(y1*scale); ++y)
        for (int x = (int)(W*0.5f + (x0-224)*scale);
             x < (int)(W*0.5f + (x1-224)*scale); ++x) {
            const uint8_t *c = frame + 4*(y*W+x);
            sum += c[0] + c[1] + c[2];
            count += 3;
        }
    return count ? (float)sum / count : 0.0f;
}

/* Brown indices in G113/G120/G118 identify the source rails. The projection
 * preserves their scale at a wider aspect ratio and shifts them about center.
 * Distances 0, -2 and -3 denote front-up views, 1 and 2 front-down views. */
static int check_stair_rails(const uint8_t *frame, int width,
                             const uint8_t *pixels, int distance,
                             int matched[2], int samples[2])
{
    int w = distance == -2 ? 100 : distance == -3 ? 68 : distance == 0 ? 160 : distance == 1 ? 152 : 98;
    int h = distance == -2 ? 63 : distance == -3 ? 46 : distance == 0 ? 100 : distance == 1 ? 92 : 61;
    int ox = distance == -2 ? 62 : distance == -3 ? 78 : distance == 0 ? 32 : distance == 1 ? 35 : 63;
    int oy = distance == -2 ? 20 : distance == -3 ? 25 : distance == 0 ? 9 : distance == 1 ? 17 : 24;
    for (int y = 0; y < h; ++y) for (int x = 0; x < w; ++x) {
        int index = pixels[y*w+x];
        if (index != 3 && index != 5) continue;
        int side = x >= w/2;
        int px = (int)(width*0.5f + (ox+x-112)*(H/136.0f));
        int py = (int)((oy+y)*(H/136.0f));
        int found = 0;
        ++samples[side];
        for (int dy = -5; dy <= 5 && !found; ++dy)
            for (int dx = -5; dx <= 5 && !found; ++dx) {
                if (px+dx < 0 || px+dx >= width || py+dy < 0 || py+dy >= H) continue;
                const uint8_t *c = frame + 4*((py+dy)*width+px+dx);
                found = c[0] > 45 && 4*c[0] > 5*c[1] && 5*c[1] > 6*c[2];
            }
        matched[side] += found;
    }
    int divisor = distance <= 0 ? 5 : 3;
    int multiplier = distance <= 0 ? 4 : 1;
    int minimum = distance == -3 ? 30 : 100;
    return samples[0] > minimum && samples[1] > minimum &&
           matched[0]*divisor > samples[0]*multiplier &&
           matched[1]*divisor > samples[1]*multiplier;
}

/* F31 G121 is a left-edge painting mirrored by F0127 at the right edge. */
static int check_landing_rails(const uint8_t *frame, int width,
                               const uint8_t *pixels, int matched[2], int samples[2])
{
    for (int y = 0; y < 60; ++y) for (int x = 0; x < 30; ++x) {
        int index = pixels[y*30+x];
        if (index != 3 && index != 5) continue;
        for (int side = 0; side < 2; ++side) {
            int sx = side ? 223-x : x;
            int px = (int)(width*0.5f + (sx-112)*(H/136.0f));
            int py = (int)((76+y)*(H/136.0f));
            int found = 0;
            if (px < 0 || px >= width || py < 0 || py >= H) continue;
            ++samples[side];
            for (int dy = -5; dy <= 5 && !found; ++dy)
                for (int dx = -5; dx <= 5 && !found; ++dx) {
                    if (px+dx < 0 || px+dx >= width || py+dy < 0 || py+dy >= H) continue;
                    const uint8_t *c = frame + 4*((py+dy)*width+px+dx);
                    found = c[0] > 45 && 4*c[0] > 5*c[1] && 5*c[1] > 6*c[2];
                }
            matched[side] += found;
        }
    }
    return samples[0] > 100 && samples[1] > 100 &&
           5*matched[0] > 4*samples[0] && 5*matched[1] > 4*samples[1];
}

/* G119's outer D1 down slice starts at (0,17) on the left and
 * (192,18) on the right, with a horizontal flip.
 * Compare broad row bands with the source palette, allowing the Modern
 * material and lighting to vary within each band. */
static float down_edge_error(const uint8_t *frame, int width,
                             const uint8_t *pixels, const uint8_t palette[256][3], int right)
{
    float error = 0;
    for (int band = 0; band < 6; ++band) {
        float source = 0, rendered = 0;
        int n = 0;
        int y0 = 2 + band*14, y1 = y0 + 14;
        for (int y = y0; y < y1; ++y) for (int x = 8; x < 26; ++x) {
            int index = pixels[y*32+x];
            int sx = right ? 447-(2*x+1) : 2*x+1;
            int px = (int)(width*0.5f + (sx-224)*(H/272.0f));
            int py = (int)((2*(17+right+y)+1)*(H/272.0f));
            if (px < 0 || px >= width || py < 0 || py >= H) continue;
            const uint8_t *c = frame + 4*(py*width+px);
            source += (palette[index][0]+palette[index][1]+palette[index][2])*255.0f/189.0f;
            rendered += (c[0]+c[1]+c[2])/3.0f;
            ++n;
        }
        if (!n) return 1000;
        error += fabsf(source-rendered)/n;
    }
    return error/6;
}

/* G112 is the central 32-column crop of G113, drawn at C808/C810.
 * Compare changes in row brightness to retain the source step bands while
 * allowing the Modern stone material to have a different average value. */
static float up_edge_correlation(const uint8_t *frame, int width,
                                 const uint8_t *pixels, const uint8_t palette[256][3],
                                 int right)
{
    float source[100], rendered[100], sx = 0, sy = 0, xx = 0, yy = 0, xy = 0;
    for (int y = 0; y < 100; ++y) {
        float a = 0, b = 0;
        for (int x = 8; x < 26; ++x) {
            int index = pixels[y*32+x];
            int native_x = right ? 447-(2*x+1) : 2*x+1;
            int px = (int)(width*0.5f + (native_x-224)*(H/272.0f));
            int py = (int)((2*(9+y)+1)*(H/272.0f));
            if (px < 0 || px >= width || py < 0 || py >= H) return -1;
            const uint8_t *c = frame + 4*(py*width+px);
            a += (palette[index][0]+palette[index][1]+palette[index][2])*255.0f/189.0f;
            b += (c[0]+c[1]+c[2])/3.0f;
        }
        source[y] = a/18; rendered[y] = b/18;
    }
    for (int y = 2; y < 100; ++y) {
        float x = source[y]-source[y-2], z = rendered[y]-rendered[y-2];
        sx += x; sy += z; xx += x*x; yy += z*z; xy += x*z;
    }
    float denominator = sqrtf((xx-sx*sx/98)*(yy-sy*sy/98));
    return denominator > 0 ? (xy-sx*sy/98)/denominator : -1;
}

/* G125 at C832/C833 supplies the near side-stair timber. */
static int check_side_edge_rail(const uint8_t *frame, int width,
                                const uint8_t *pixels, int right, int *matched, int *samples)
{
    *matched = *samples = 0;
    for (int y = 0; y < 13; ++y) for (int x = 0; x < 16; ++x) {
        int index = pixels[y*16 + (right ? 15-x : x)];
        if (index != 3 && index != 5) continue;
        int px = (int)(width*0.5f + ((right ? 208 : 0)+x-112)*(H/136.0f));
        int py = (int)((73+y)*(H/136.0f));
        int found = 0;
        if (px < 0 || px >= width || py < 0 || py >= H) continue;
        ++*samples;
        for (int dy = -5; dy <= 5 && !found; ++dy)
            for (int dx = -5; dx <= 5 && !found; ++dx) {
                if (px+dx < 0 || px+dx >= width || py+dy < 0 || py+dy >= H) continue;
                const uint8_t *c = frame + 4*((py+dy)*width+px+dx);
                found = c[0] > 45 && 4*c[0] > 5*c[1] && 5*c[1] > 6*c[2];
            }
        *matched += found;
    }
    return *samples > 35 && 5*(*matched) > 3*(*samples);
}

static int member(const uint8_t *image, const CSB_V1_FmtownsCdLayout *cd,
                  const char *dir, const char *name, uint8_t *out, size_t size,
                  uint32_t expected)
{
    const CSB_V1_FmtownsCdFile *entry = csb_v1_fmtowns_cd_find(cd, dir, name);
    uint32_t hash = 2166136261u;
    if (!entry || entry->size != size ||
        csb_v1_fmtowns_cd_extract(image, prefix, entry, out, size)) return 0;
    for (size_t i = 0; i < size; ++i) hash = (hash ^ out[i]) * 16777619u;
    return hash == expected;
}

/* Read the ordered owners as M11 does in m11_csb_runtime_f0093_map.
 * DUNVIEW.C G0219:1651, F0093:2805-2815 and DRAWVIEW.C F0695:682-697. */
static int creature_palette(const CSB_V1_DungeonData *d, uint8_t rgb[256][3],
                            int slime, int light, int level)
{
    struct DungeonMapDesc_Compat map = {0};
    CSB_V1_F0093Graphics558ReceiptPc34 graphics;
    CSB_V1_F0093ReplacementPaletteReceiptPc34 owners;
    const uint8_t dragon_order[] = {2, 15, 24}, slime_order[] = {2, 1, 8, 13};
    const uint8_t dragon_map3_order[] = {12, 10, 2, 24};
    const uint8_t *order = slime ? slime_order :
        level == 3 ? dragon_map3_order : dragon_order;
    size_t count = slime ? sizeof(slime_order) :
        level == 3 ? sizeof(dragon_map3_order) : sizeof(dragon_order);
    if (d->level_count <= level || d->map_creature_type_count[level] != count ||
        d->level_offsets[level] < 0 || d->raw_size < count) return 0;
    size_t offset = (size_t)d->level_offsets[level] +
                    (size_t)d->level_widths[level]*d->level_heights[level];
    if (offset > (size_t)d->raw_size - count ||
        memcmp(d->raw_data + offset, order, count)) return 0;
    map.creatureTypeCount = count;
    memcpy(map.allowedCreatureTypes, d->raw_data + offset, count);
    if (!csb_v1_f0093_pc34_graphics558_receipt(&graphics) ||
        !csb_v1_f0093_build_replacement_palette_receipt_pc34(&map, &graphics, &owners) ||
        owners.palette_9.source_creature_type != (slime ? 0 : 24) ||
        owners.palette_10.source_creature_type != (slime ? 13 : 24)) return 0;
    csb_v1_fmtowns_f0093_viewport_palette(rgb, light,
        owners.palette_9.replacement_set_index, owners.palette_10.replacement_set_index);
    static const uint8_t reds[2][3] = {{32,0,0}, {24,0,0}};
    return slime ? owners.palette_9.replacement_set_index == 0 &&
                   owners.palette_10.replacement_set_index == 1 :
                   !memcmp(rgb+9, reds, sizeof(reds));
}

static int draw(const uint8_t *image, const CSB_V1_FmtownsCdLayout *cd,
                int ja, int scene, int light)
{
    static uint8_t mini[43208], graphics[402676], exe[284416], layout[10000];
    const char *dir = ja ? "CJDATA" : "CDATA";
    size_t size = ja ? 43208 : 42776;
    CSB_V1_DungeonData dungeon = {0};
    CSB_V1_BootProfile *p = calloc(1, sizeof(*p));
    CSB_V22_GLViewport viewport = {0};
    CSB_V1_FmtownsItemDecodeReceipt receipt = {0};
    uint8_t palette[256][3];
    static uint8_t stair_pixels[160*100];
    float projection[16];
    int ok = 0, quads = 0, red = 0, yellow = 0, yellow_x = 0;
    if (!p) return 0;
    CSB_V1_RuntimeProfile *r = &p->runtime;
    p->fmtowns_graphics_size = ja ? 402676 : 402274;
    p->fmtowns_executable_size = ja ? 284416 : 283936;
    if (!member(image, cd, dir, "MINI.DAT", mini, size,
                ja ? 0x284799d1u : 0x494999c9u) ||
        !member(image, cd, dir, "GRAPHICS.DAT", graphics, p->fmtowns_graphics_size,
                ja ? 0x41dbd726u : 0x7d5a5e41u) ||
        !member(image, cd, NULL, ja ? "CHTWJ.EXP" : "CHTWE.EXP", exe,
                p->fmtowns_executable_size, ja ? 0xf937db45u : 0x3da136f6u) ||
        !csb_v1_fmtowns_graphics_copy_raw_item(graphics, p->fmtowns_graphics_size,
            696, layout, sizeof(layout), &receipt) || !receipt.valid ||
        !csb_v22_fmtowns_base_palette_rgb6(exe, p->fmtowns_executable_size, light, palette))
        goto done;
    p->fmtowns_graphics_bytes = graphics;
    p->fmtowns_executable_bytes = exe;
    p->fmtowns_layout696_bytes = layout;
    p->fmtowns_layout696_size = receipt.stream_byte_count;
    /* Exclude the two-byte tail checksum. */
    if (csb_v1_dungeon_load_source_bytes(&dungeon, mini + TAIL, size - TAIL - 2))
        goto done;
    if (scene == 2) {
        static uint8_t pixels[64*67];
        CSB_V1_FmtownsItemDecodeReceipt rest, attack;
        const uint8_t *group = csb_v1_dungeon_get_thing_record(
            &dungeon, 0x1092, NULL, NULL, NULL);
        if (!csb_v1_fmtowns_graphics_decode_item(graphics, p->fmtowns_graphics_size,
                588, pixels, sizeof(pixels), &rest) ||
            !csb_v1_fmtowns_graphics_decode_item(graphics, p->fmtowns_graphics_size,
                589, pixels, sizeof(pixels), &attack) ||
            rest.width != 53 || rest.height != 64 ||
            attack.width != 64 || attack.height != 67 ||
            !group || group[4] != 1 || !creature_palette(&dungeon, palette, 1, light, 5) ||
            csb_v1_dungeon_f0162_get_square_first_object_pc34(
                &dungeon, 5, 10, 16) != 0x1092) goto done;
    } else if (scene == 1) {
        const uint8_t *group = csb_v1_dungeon_get_thing_record(
            &dungeon, 0x106a, NULL, NULL, NULL);
        if (!group || group[4] != 24 || !creature_palette(&dungeon, palette, 0, light, 9) ||
            csb_v1_dungeon_f0162_get_square_first_object_pc34(
                &dungeon, 9, ja ? 4 : 6, 18) != 0x106a) goto done;
    } else if (scene == 18) {
        /* F31 MINI map 3 has a different allowed-creature order from map 9.
         * F0093 still leaves C24 as the final writer of both registers. */
        const uint8_t *group = csb_v1_dungeon_get_thing_record(
            &dungeon, 0x1030, NULL, NULL, NULL);
        if (!group || group[4] != 24 || !creature_palette(&dungeon, palette, 0, light, 3) ||
            csb_v1_dungeon_f0162_get_square_first_object_pc34(
                &dungeon, 3, 12, 6) != 0x1030) goto done;
    } else if (scene == 3 || scene == 4 || scene == 6 || scene == 8 || scene == 9) {
        CSB_V1_FmtownsItemDecodeReceipt stairs, timber;
        static uint8_t wood[96*88];
        /* G251's index 10 is transparent in door cutouts. The Modern
         * rail samples x=32..44, bottom-up y=10..74, so its native
         * top-down source rows 13..77 must remain opaque. */
        if (!csb_v1_fmtowns_graphics_decode_item(graphics, p->fmtowns_graphics_size,
                251, wood, sizeof(wood), &timber) ||
            timber.width != 96 || timber.height != 88) goto done;
        for (int y = 13; y <= 77; ++y)
            for (int x = 32; x <= 44; ++x)
                if (wood[y*96+x] == 10) goto done;
        /* ReDMCSB F0172/F0124 select G120 for D1C down, G118 for D2C
         * down and G113 for D1C up. Both squares are unmodified. */
        int up = scene == 6 || scene == 8 || scene == 9;
        int square = up ? csb_v1_dungeon_f0151_get_square_pc34(&dungeon, 1, 12, 29) :
                                  csb_v1_dungeon_f0151_get_square_pc34(&dungeon, 0, 12, 2);
        if (square != (up ? 0x6c : 0x68) ||
            !csb_v1_fmtowns_graphics_decode_item(graphics, p->fmtowns_graphics_size,
                scene == 6 ? 113 : scene == 8 ? 111 : scene == 9 ? 109 : scene == 3 ? 120 : 118,
                stair_pixels, sizeof(stair_pixels), &stairs) ||
            stairs.width != (scene == 6 ? 160 : scene == 8 ? 100 : scene == 9 ? 68 : scene == 3 ? 152 : 98) ||
            stairs.height != (scene == 6 ? 100 : scene == 8 ? 63 : scene == 9 ? 46 : scene == 3 ? 92 : 61)) {
            fprintf(stderr, "F31%c stair source square=%x\n", ja ? 'J' : 'E', square);
            goto done;
        }
        csb_v1_fmtowns_f0093_viewport_palette(palette, 0, 10, 11);
    } else if (scene == 16 || scene == 17) {
        CSB_V1_FmtownsItemDecodeReceipt stairs;
        if (csb_v1_dungeon_f0151_get_square_pc34(&dungeon, 1, 12, 29) != 0x6c ||
            !csb_v1_fmtowns_graphics_decode_item(graphics, p->fmtowns_graphics_size,
                112, stair_pixels, sizeof(stair_pixels), &stairs) ||
            stairs.width != 32 || stairs.height != 100) goto done;
        csb_v1_fmtowns_f0093_viewport_palette(palette, 0, 10, 11);
    } else if (scene == 14 || scene == 15) {
        CSB_V1_FmtownsItemDecodeReceipt stairs;
        if (csb_v1_dungeon_f0151_get_square_pc34(&dungeon, scene == 15 ? 7 : 0,
                scene == 15 ? 10 : 5, scene == 15 ? 15 : 11) != (scene == 15 ? 0x60 : 0x70) ||
            !csb_v1_fmtowns_graphics_decode_item(graphics, p->fmtowns_graphics_size,
                119, stair_pixels, sizeof(stair_pixels), &stairs) ||
            stairs.width != 32 || stairs.height != 91) goto done;
        csb_v1_fmtowns_f0093_viewport_palette(palette, 0, 10, 11);
    } else if (scene == 12 || scene == 13) {
        CSB_V1_FmtownsItemDecodeReceipt stairs;
        if (csb_v1_dungeon_f0151_get_square_pc34(&dungeon, 0,
                scene == 12 ? 12 : 7, scene == 12 ? 2 : 6) !=
                (scene == 12 ? 0x68 : 0x70) ||
            !csb_v1_fmtowns_graphics_decode_item(graphics, p->fmtowns_graphics_size,
                125, stair_pixels, sizeof(stair_pixels), &stairs) ||
            stairs.width != 16 || stairs.height != 13) goto done;
        csb_v1_fmtowns_f0093_viewport_palette(palette, 0, 10, 11);
    } else if (scene == 11) {
        /* F0127 has no side-stair painting in D0C. The original
         * map-0 square is a down stair viewed across its orientation. */
        if (csb_v1_dungeon_f0151_get_square_pc34(&dungeon, 0, 12, 2) != 0x68)
            goto done;
        csb_v1_fmtowns_f0093_viewport_palette(palette, 0, 10, 11);
    } else if (scene == 10) {
        CSB_V1_FmtownsItemDecodeReceipt stairs;
        if (csb_v1_dungeon_f0151_get_square_pc34(&dungeon, 0, 12, 2) != 0x68 ||
            !csb_v1_fmtowns_graphics_decode_item(graphics, p->fmtowns_graphics_size,
                121, stair_pixels, sizeof(stair_pixels), &stairs) ||
            stairs.width != 30 || stairs.height != 60) goto done;
        csb_v1_fmtowns_f0093_viewport_palette(palette, 0, 10, 11);
    } else if (scene == 5 || scene == 7) {
        /* F31 MINI map 0 beside the down stair.
         * The unobstructed left wall uses the D2 front masonry painting. */
        csb_v1_fmtowns_f0093_viewport_palette(palette, 0, 10, 11);
    } else {
        csb_v1_fmtowns_f0093_viewport_palette(palette, 0, 10, 11);
        if (csb_v1_dungeon_f0162_get_square_first_object_pc34(&dungeon, 2, 5, 16) != 0x107f ||
            csb_v1_dungeon_f0162_get_square_first_object_pc34(&dungeon, 2, 4, 17) != 0xa004)
            goto done;
    }
    csb_v1_runtime_init(r, NULL);
    if (csb_v1_runtime_set_dungeon_view_palette_index(r, light) != 0) goto done;
    r->variant_id = p->variant_id = ja ? CSB_V1_VARIANT_FMTOWNS_JA : CSB_V1_VARIANT_FMTOWNS_EN;
    r->dungeon_handle = &dungeon;
    /* Face the placed scene from one square away without changing it. */
    r->current_level = (scene == 16 || scene == 17) ? 1 : scene == 15 ? 7 : (scene == 6 || scene == 8 || scene == 9) ? 1 : scene >= 3 ? 0 : scene == 2 ? 5 : scene ? 9 : 2;
    r->party_x = r->party_state.PartyMapX = scene == 16 ? 11 : scene == 17 ? 13 : scene == 15 ? 11 : scene == 14 ? 4 : scene == 13 ? 6 : scene == 5 ? 18 : scene == 7 ? 9 : scene >= 3 ? 12 : scene == 2 ? 10 : scene && ja ? 3 : 6;
    r->party_y = r->party_state.PartyMapY = (scene == 16 || scene == 17) ? 28 : scene == 15 ? 16 : scene == 14 ? 12 : scene == 13 ? 6 : scene == 12 ? 1 : (scene == 10 || scene == 11) ? 2 : scene == 6 ? 28 : scene == 8 ? 27 : scene == 9 ? 26 : scene == 5 ? 12 : scene == 7 ? 5 : scene == 4 ? 0 : scene == 3 ? 1 : scene == 2 ? 15 : scene ? (ja ? 18 : 19) : 16;
    r->party_dir = r->party_state.PartyDirection = (scene == 16 || scene == 17) ? 2 : scene == 15 ? 3 : scene == 14 ? 1 : scene == 13 ? 2 : (scene == 5 || scene == 11 || scene == 12) ? 1 : scene == 7 ? 0 : scene >= 2 ? 2 : scene ? (ja ? 1 : 0) : 3;
    if (scene == 18) {
        r->current_level = 3;
        r->party_x = r->party_state.PartyMapX = 12;
        r->party_y = r->party_state.PartyMapY = 7;
        r->party_dir = r->party_state.PartyDirection = 0;
    }
    if (csb_v1_runtime_f0195_group_add_all_active_groups(r) <= 0 ||
        !csb_v22_source_projection(W, H, projection) ||
        !csb_v22_gl_viewport_open(&viewport, W, H, p, palette) ||
        !csb_v22_gl_viewport_draw(&viewport, p, r, palette, projection, frames[ja],
                                  sizeof(frames[ja]), W*4, &quads) || quads <= 0)
        goto done;
    if (scene == 18 && light == 0) {
        static uint8_t roundtrip[sizeof(frames[0])];
        uint8_t base[256][3];
        int count;
        /* The same map-3 dragon must change with the active F0093
         * registers and return to red when the source owners are restored. */
        if (!csb_v22_fmtowns_base_palette_rgb6(exe,p->fmtowns_executable_size,0,base) ||
            !csb_v22_gl_viewport_draw_wide_contents(&viewport,p,r,base,projection,roundtrip,
                sizeof(roundtrip),W*4,&count) ||
            count!=quads || !memcmp(roundtrip,frames[ja],sizeof(roundtrip)) ||
            !csb_v22_gl_viewport_draw_wide_contents(&viewport,p,r,palette,projection,roundtrip,
                sizeof(roundtrip),W*4,&count) ||
            count!=quads || memcmp(roundtrip,frames[ja],sizeof(roundtrip))) goto done;
        printf("F31%c C24 live F0093 palette round trip restored\n",ja ? 'J' : 'E');
    }
    if (scene == 5) {
        /* Tsugaru F31E at (18,12,E) has mean grey 145.7 in this
         * unobstructed D2 wall crop. F31J shares the same wall graphics.
         * The front fill should preserve the wall without lighting rails. */
        float wall = source_crop_mean(frames[ja], 10, 45, 55, 75);
        printf("F31%c D2 front wall mean=%.2f\n", ja ? 'J' : 'E', wall);
        ok = wall > 132 && wall < 160;
        goto done;
    }
    if (scene == 7) {
        /* Tsugaru F31E at (9,5,N) has mean grey 134.4 in this
         * unobstructed side-wall strip. The F31J wall art is identical. */
        float wall = source_crop_mean(frames[ja], 105, 65, 120, 90);
        printf("F31%c D2 side wall mean=%.2f\n", ja ? 'J' : 'E', wall);
        ok = wall > 115 && wall < 150;
        goto done;
    }
    if (scene == 16 || scene == 17) {
        int right = scene == 17;
        float correlation = up_edge_correlation(frames[ja], W, stair_pixels, palette, right);
        enum { WIDE = 1422 };
        static uint8_t wide_frame[WIDE*H*4];
        CSB_V22_GLViewport wide = {0};
        int wide_quads = 0;
        printf("F31%c D1%c up band correlation=%.3f\n", ja ? 'J' : 'E', right ? 'R' : 'L', correlation);
        ok = correlation > 0.13f && csb_v22_source_projection(WIDE, H, projection) &&
             csb_v22_gl_viewport_open(&wide, WIDE, H, p, palette) &&
             csb_v22_gl_viewport_draw(&wide, p, r, palette, projection,
                 wide_frame, sizeof(wide_frame), WIDE*4, &wide_quads) && wide_quads > 0;
        if (ok) {
            float wide_correlation = up_edge_correlation(wide_frame, WIDE, stair_pixels, palette, right);
            printf("F31%c 32:9 D1%c up band correlation=%.3f\n",
                   ja ? 'J' : 'E', right ? 'R' : 'L', wide_correlation);
            ok = wide_correlation > 0.13f;
        }
        csb_v22_gl_viewport_close(&wide);
        goto done;
    }
    if (scene == 14 || scene == 15) {
        int right = scene == 15;
        float error = down_edge_error(frames[ja], W, stair_pixels, palette, right);
        enum { WIDE = 1422 };
        static uint8_t wide_frame[WIDE*H*4];
        CSB_V22_GLViewport wide = {0};
        int wide_quads = 0;
        printf("F31%c D1%c down band error=%.2f\n", ja ? 'J' : 'E', right ? 'R' : 'L', error);
        ok = error < 20 && csb_v22_source_projection(WIDE, H, projection) &&
             csb_v22_gl_viewport_open(&wide, WIDE, H, p, palette) &&
             csb_v22_gl_viewport_draw(&wide, p, r, palette, projection,
                 wide_frame, sizeof(wide_frame), WIDE*4, &wide_quads) && wide_quads > 0;
        if (ok) {
            float wide_error = down_edge_error(wide_frame, WIDE, stair_pixels, palette, right);
            printf("F31%c 32:9 D1%c down band error=%.2f\n", ja ? 'J' : 'E', right ? 'R' : 'L', wide_error);
            ok = wide_error < 20;
        }
        csb_v22_gl_viewport_close(&wide);
        goto done;
    }
    if (scene == 12 || scene == 13) {
        int matched = 0, samples = 0, right = scene == 12;
        ok = check_side_edge_rail(frames[ja], W, stair_pixels, right, &matched, &samples);
        printf("F31%c D0%c side rail=%d/%d\n", ja ? 'J' : 'E', right ? 'R' : 'L', matched, samples);
        if (ok) {
            enum { WIDE = 1422 };
            static uint8_t wide_frame[WIDE*H*4];
            CSB_V22_GLViewport wide = {0};
            int wide_quads = 0;
            ok = csb_v22_source_projection(WIDE, H, projection) &&
                 csb_v22_gl_viewport_open(&wide, WIDE, H, p, palette) &&
                 csb_v22_gl_viewport_draw(&wide, p, r, palette, projection,
                     wide_frame, sizeof(wide_frame), WIDE*4, &wide_quads) &&
                 check_side_edge_rail(wide_frame, WIDE, stair_pixels, right, &matched, &samples);
            csb_v22_gl_viewport_close(&wide);
            printf("F31%c 32:9 D0%c side rail=%d/%d\n", ja ? 'J' : 'E', right ? 'R' : 'L', matched, samples);
        }
        goto done;
    }
    if (scene == 11) {
        /* Tsugaru F31E at (12,2,E) has continuous floor in this crop.
         * Check the near floor separately from the wall above it. */
        float floor = source_crop_mean(frames[ja], 80, 250, 330, 268);
        float wall = source_crop_mean(frames[ja], 80, 144, 330, 214);
        printf("F31%c D0C side stair floor=%.2f wall=%.2f\n",
               ja ? 'J' : 'E', floor, wall);
        /* Source E crop means are 188.5 and 183.8 respectively.
         * Geometry and lighting differ, so allow a bounded deviation. */
        ok = floor > 158 && floor < 219 && wall > 149 && wall < 219;
        goto done;
    }
    if (scene == 10) {
        int samples[2] = {0}, matched[2] = {0};
        ok = check_landing_rails(frames[ja], W, stair_pixels, matched, samples);
        printf("F31%c D0C down rail matches=%d/%d,%d/%d\n", ja ? 'J' : 'E',
               matched[0], samples[0], matched[1], samples[1]);
        if (ok) {
            enum { WIDE = 1422 };
            static uint8_t wide_frame[WIDE*H*4];
            CSB_V22_GLViewport wide = {0};
            int quads = 0, ws[2] = {0}, wm[2] = {0};
            ok = csb_v22_source_projection(WIDE, H, projection) &&
                 csb_v22_gl_viewport_open(&wide, WIDE, H, p, palette) &&
                 csb_v22_gl_viewport_draw(&wide, p, r, palette, projection,
                     wide_frame, sizeof(wide_frame), WIDE*4, &quads) && quads > 0 &&
                 check_landing_rails(wide_frame, WIDE, stair_pixels, wm, ws);
            csb_v22_gl_viewport_close(&wide);
        }
        goto done;
    }
    if (scene >= 3 && scene != 18) {
        int samples[2] = {0}, matched[2] = {0};
        int distance = scene == 6 ? 0 : scene == 8 ? -2 : scene == 9 ? -3 : scene - 2;
        int rails = check_stair_rails(frames[ja], W, stair_pixels, distance, matched, samples);
        float bottom = distance == 1 ? source_crop_mean(frames[ja], 200, 190, 248, 210) :
                                       source_crop_mean(frames[ja], 204, 148, 244, 166);
        printf("F31%c D%dC %s stair bottom=%.2f rail matches=%d/%d,%d/%d quads=%d\n",
               ja ? 'J' : 'E', distance < 0 ? -distance : distance ? distance : 1, distance <= 0 ? "up" : "down",
               bottom, matched[0], samples[0], matched[1], samples[1], quads);
        ok = bottom > 40 && rails;
        if (ok) {
            enum { WIDE = 1422 };
            static uint8_t wide_frame[WIDE*H*4];
            CSB_V22_GLViewport wide = {0};
            int wide_quads = 0, wide_samples[2] = {0}, wide_matched[2] = {0};
            ok = csb_v22_source_projection(WIDE, H, projection) &&
                 csb_v22_gl_viewport_open(&wide, WIDE, H, p, palette) &&
                 csb_v22_gl_viewport_draw(&wide, p, r, palette, projection,
                     wide_frame, sizeof(wide_frame), WIDE*4, &wide_quads) &&
                 wide_quads > 0 &&
                 check_stair_rails(wide_frame, WIDE, stair_pixels, distance,
                                   wide_matched, wide_samples);
            printf("F31%c 32:9 D%dC %s rail matches=%d/%d,%d/%d quads=%d\n",
                   ja ? 'J' : 'E', distance < 0 ? -distance : distance ? distance : 1, distance <= 0 ? "up" : "down",
                   wide_matched[0], wide_samples[0],
                   wide_matched[1], wide_samples[1], wide_quads);
            csb_v22_gl_viewport_close(&wide);
        }
        goto done;
    }
    if (scene == 2) {
        int left = W, right = 0, top = H, bottom = 0, green = 0;
        for (int y = 0; y < H; ++y) for (int x = W/3; x < 3*W/4; ++x) {
            const uint8_t *c = frames[ja] + 4*(y*W+x);
            if (c[1] > 35 && 100*c[1] > 118*c[0] && 100*c[1] > 115*c[2]) {
                if (x < left) left = x;
                if (x > right) right = x;
                if (y < top) top = y;
                if (y > bottom) bottom = y;
                ++green;
            }
        }
        if (light == 0)
            printf("F31%c C01 green=%d bounds=%d,%d-%d,%d\n",
                   ja ? 'J' : 'E', green, left, top, right, bottom);
        /* Tsugaru at (10,15,S) shows G588 green bounds 172..273,
         * 94..221 in F31E and 174..275, 98..225 in F31J, after cropping
         * the respective 448x272 viewports. Scale by viewport height. */
        float scale = H / 272.0f;
        int dx = ja ? 2 : 0, dy = ja ? 4 : 0;
        /* The same source captures give mean grey 97.69 in the
         * unobstructed wall crop (80,45)-(140,110). */
        float wall_mean = source_crop_mean(frames[ja], 80, 45, 140, 110);
        float floor_far = source_crop_mean(frames[ja], 80, 180, 140, 215);
        float floor_near = source_crop_mean(frames[ja], 80, 250, 140, 270);
        float floor_middle = source_crop_mean(frames[ja], 80, 215, 140, 235);
        float ceiling_near = source_crop_mean(frames[ja], 80, 2, 140, 12);
        float ceiling_mid = source_crop_mean(frames[ja], 80, 12, 140, 24);
        float ceiling_far = source_crop_mean(frames[ja], 80, 24, 140, 36);
        printf("F31%c C01 light=%d wall mean=%.2f\n", ja ? 'J' : 'E', light, wall_mean);
        if (light == 5) {
            printf("F31%c dark floor far=%.2f near=%.2f\n",
                   ja ? 'J' : 'E', floor_far, floor_near);
            ok = wall_mean < 40 && floor_far < 55 && floor_near < 65;
            goto done;
        }
        /* The unmodified F31E/J map-5 view in Tsugaru has ceiling means
         * 195, 173 and 125 in these source-coordinate crops. The wider
         * bounds allow Modern relief and perspective lighting. */
        printf("F31%c ceiling near=%.2f mid=%.2f far=%.2f\n",
               ja ? 'J' : 'E', ceiling_near, ceiling_mid, ceiling_far);
        /* Source floor means are 152.2, 171.2 and 179.9 in the
         * far, middle and near crops. Modern retains a darker middle. */
        printf("F31%c floor middle=%.2f\n", ja ? 'J' : 'E', floor_middle);
        printf("F31%c floor far=%.2f near=%.2f\n", ja ? 'J' : 'E', floor_far, floor_near);
        ok = green > 10000 &&
             wall_mean > 85 && wall_mean < 112 &&
             floor_far > 125 && floor_far < 170 &&
             floor_near > 155 && floor_near < 200 &&
             floor_middle > 148 && floor_middle < 180 &&
             ceiling_near > 185 && ceiling_near < 220 &&
             ceiling_mid > 150 && ceiling_mid < 190 &&
             ceiling_far > 95 && ceiling_far < 150 &&
             fabsf(left - (W*0.5f + (172+dx-224)*scale)) < 8 &&
             fabsf(right - (W*0.5f + (273+dx-224)*scale)) < 8 &&
             fabsf(top - (94+dy)*scale) < 8 &&
             fabsf(bottom - (221+dy)*scale) < 10;
        goto done;
    }
    /* Check the coals or the scene's lower jaw and chest. */
    for (int y = H/2; y < H; ++y) for (int x = W/3; x < 2*W/3; ++x) {
        const uint8_t *rgb = frames[ja] + 4*(y*W+x);
        red += rgb[0] > 100 && rgb[0] > 2*rgb[1] && rgb[0] > 2*rgb[2];
        if (rgb[0] > 100 && rgb[1] > 100 &&
            rgb[0] > 2*rgb[2] && rgb[1] > 2*rgb[2] &&
            2*rgb[0] > rgb[1] && 2*rgb[1] > rgb[0]) {
            ++yellow;
            yellow_x += x;
        }
    }
    printf("F31%c MINI map %d (%d,%d,%c) quads=%d red=%d yellow=%d yellowX=%d\n", ja ? 'J' : 'E',
           r->current_level, r->party_x, r->party_y, "NESW"[r->party_dir],
           quads, red, yellow, yellow ? yellow_x/yellow : -1);
    /* Map 9 selects G665 with its eye left of centre. Map 3 uses a
     * separate group and may show a different direction. */
    ok = red > (scene ? 5000 : 100) &&
         (scene == 18 || !scene || (yellow > 10 && yellow_x < (W/2)*yellow));
done:
    if (!ok) fprintf(stderr, "F31%c MINI scene %d failed\n", ja ? 'J' : 'E', scene == 18 ? 3 : scene >= 3 ? 0 : scene ? 9 : 2);
    csb_v22_gl_viewport_close(&viewport);
    csb_v1_dungeon_free(&dungeon);
    free(p);
    return ok;
}

int main(int argc, char **argv)
{
    const char *name = "Dungeon Master Chaos Strikes Back (1990)(Victor)(Jp-En).img";
    CSB_V1_FmtownsCdLayout cd;
    SDL_GLContext context = NULL;
    SDL_Window *window = NULL;
    uint8_t *image = NULL;
    size_t size = 0;
    int result = 77;
    if (argc != 2) return 1;
    FILE *file = fopen(argv[1], "rb");
    if (!file) return 77;
    fclose(file);
    if (!SDL_Init(SDL_INIT_VIDEO)) return 77;
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
    window = SDL_CreateWindow("CSB MINI wall", W, H, SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN);
    if (!window || !(context = SDL_GL_CreateContext(window))) goto done;
    result = firestaff_zip_extract_range_by_name(argv[1], name, 0, prefix, &image, &size) ||
             size != prefix || csb_v1_fmtowns_cd_parse(image, size, &cd) ||
             !draw(image, &cd, 0, 0, 0) || !draw(image, &cd, 1, 0, 0) ||
             memcmp(frames[0], frames[1], sizeof(frames[0])) != 0 ||
             !draw(image, &cd, 0, 1, 0) || !draw(image, &cd, 1, 1, 0) ||
             !draw(image, &cd, 0, 2, 0) || !draw(image, &cd, 1, 2, 0) ||
             !draw(image, &cd, 0, 3, 0) || !draw(image, &cd, 1, 3, 0) ||
             !draw(image, &cd, 0, 4, 0) || !draw(image, &cd, 1, 4, 0) ||
             !draw(image, &cd, 0, 5, 0) || !draw(image, &cd, 1, 5, 0) ||
             !draw(image, &cd, 0, 6, 0) || !draw(image, &cd, 1, 6, 0) ||
             !draw(image, &cd, 0, 7, 0) || !draw(image, &cd, 1, 7, 0) ||
             !draw(image, &cd, 0, 8, 0) || !draw(image, &cd, 1, 8, 0) ||
             !draw(image, &cd, 0, 9, 0) || !draw(image, &cd, 1, 9, 0) ||
             !draw(image, &cd, 0, 10, 0) || !draw(image, &cd, 1, 10, 0) ||
             !draw(image, &cd, 0, 11, 0) || !draw(image, &cd, 1, 11, 0) ||
             !draw(image, &cd, 0, 12, 0) || !draw(image, &cd, 1, 12, 0) ||
             !draw(image, &cd, 0, 13, 0) || !draw(image, &cd, 1, 13, 0) ||
             !draw(image, &cd, 0, 14, 0) || !draw(image, &cd, 1, 14, 0) ||
             !draw(image, &cd, 0, 15, 0) || !draw(image, &cd, 1, 15, 0) ||
             !draw(image, &cd, 0, 16, 0) || !draw(image, &cd, 1, 16, 0) ||
             !draw(image, &cd, 0, 17, 0) || !draw(image, &cd, 1, 17, 0) ||
             !draw(image, &cd, 0, 18, 0) || !draw(image, &cd, 1, 18, 0) ||
             !draw(image, &cd, 0, 2, 5) || !draw(image, &cd, 1, 2, 5);
    if (result) fprintf(stderr, "F31 MINI wall, creature or stair check failed\n");
done:
    free(image);
    if (context) SDL_GL_DestroyContext(context);
    if (window) SDL_DestroyWindow(window);
    SDL_Quit();
    return result;
}
