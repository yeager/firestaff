#include "csb_v22_fmtowns_material.h"
#include "csb_v22_fmtowns_mummy_material.h"
#include "csb_v22_bob_creature.h"
#include "csb_v22_tripo_skeleton.h"
#include "csb_v22_fmtowns_atlas.h"
#include "csb_v1_fmtowns_graphics_dat.h"
#include "csb_v1_fmtowns_f0093_viewport_palette.h"
#include "csb_v22_live_material_f31.h"
#include "csb_v22_source_environment.h"
#include "csb_v1_boot.h"

#include <stdio.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>

static uint8_t *read_bounded(const char *path, size_t *out_size)
{
    FILE *file;
    long length;
    uint8_t *bytes;
    if (!path || !out_size || !(file = fopen(path, "rb"))) return NULL;
    if (fseek(file, 0, SEEK_END) != 0 ||
        (length = ftell(file)) <= 0 || length > 16 * 1024 * 1024 ||
        fseek(file, 0, SEEK_SET) != 0 ||
        !(bytes = (uint8_t *)malloc((size_t)length))) {
        fclose(file);
        return NULL;
    }
    if (fread(bytes, 1, (size_t)length, file) != (size_t)length) {
        free(bytes);
        fclose(file);
        return NULL;
    }
    fclose(file);
    *out_size = (size_t)length;
    return bytes;
}

/* The asset catalogue uses the executable's base colours. In a dungeon,
 * F0093 replaces registers 9 and 10 before the same indexed image is drawn. */
static int check_dragon_palette(const uint8_t *graphics, size_t graphics_size,
                                const uint8_t base[256][3])
{
    static const unsigned expected[4][3] = {
        {386,3481,1990}, {900,5169,2318},
        {980,4253,1616}, {399,2532,2099}
    };
    uint8_t active[256][3], indexed[160*112];
    uint8_t rgba[CSB_V22_F31_MUMMY_MAX_RGBA_BYTES];
    for (int light=0; light<=4; light+=4) {
        memcpy(active,base,sizeof(active));
        csb_v1_fmtowns_f0093_viewport_palette(active,light,10,11);
        if (active[9][0]!=(light ? 0 : 32) || active[9][1] || active[9][2] ||
            active[10][0]!=(light ? 0 : 24) || active[10][1] || active[10][2])
            return 0;
        for (int aspect=0; aspect<4; ++aspect) {
            CSB_V1_FmtownsItemDecodeReceipt receipt;
            unsigned counts[16]={0};
            int width=0,height=0;
            if (!csb_v1_fmtowns_graphics_decode_item(graphics,graphics_size,
                    (uint16_t)(665+aspect),indexed,sizeof(indexed),&receipt) ||
                !csb_v22_fmtowns_red_dragon_aspect_build(graphics,graphics_size,
                    (const uint8_t (*)[3])active,(CSB_V22_F31_RedDragonAspect)aspect,
                    rgba,sizeof(rgba),&width,&height) ||
                width!=receipt.width || height!=receipt.height) return 0;
            for (size_t i=0;i<receipt.pixel_count;++i) {
                unsigned index=indexed[i];
                if (index>=16 || rgba[4*i+3]!=(index==4 ? 0 : 255)) return 0;
                ++counts[index];
                for (int c=0;c<3;++c) {
                    int expected_channel=(active[index][c]*255+31)/63;
                    if (abs((int)rgba[4*i+c]-expected_channel)>1) return 0;
                }
            }
            if (counts[8]!=expected[aspect][0] || counts[9]!=expected[aspect][1] ||
                counts[10]!=expected[aspect][2]) return 0;
        }
    }
    return 1;
}

/* Exercise the exact four source aspects used by the Modern projection.
 * The bitmap owns the wrap edges, so relief must follow those same edges. */
static int check_mummy_surface(const uint8_t *graphics, size_t graphics_size,
                               const uint8_t palette[256][3])
{
    static const int direction[4] = {2, 3, 0, 2};
    uint8_t source[CSB_V22_F31_MUMMY_MAX_RGBA_BYTES];
    uint8_t albedo[CSB_V22_BOB_TEXTURE_BYTES], detail[CSB_V22_BOB_TEXTURE_BYTES];
    CSB_V22_MummyMesh *mesh = malloc(sizeof(*mesh));
    int ok = mesh != NULL;
    for (int aspect = 0; aspect < 4 && ok; ++aspect) {
        int w = 0, h = 0, matches = 0, edges = 0, projected = 0;
        ok = csb_v22_fmtowns_mummy_aspect_build(graphics, graphics_size,
            palette, (CSB_V22_F31_MummyAspect)aspect, source, sizeof(source), &w, &h);
        for (int mirror = 0; mirror < 2 && ok; ++mirror) {
            ok = csb_v22_bob_creature_build(10, direction[aspect], aspect == 3,
                palette, albedo, sizeof(albedo), source, w, h, mirror, mesh) &&
                csb_v22_bob_mummy_surface_detail(albedo, sizeof(albedo),
                                                  detail, sizeof(detail));
            if (!ok) break;
            for (int q = 0; q < mesh->quad_count; ++q)
                projected += mesh->quads[q].vertices[0].u < 0.5f;
            for (int y = 2; y < 94; ++y) for (int x = 2; x < 70; ++x) {
                float sx = x*(w-1)/71.0f, sy = y*(h-1)/95.0f;
                int ix = (int)sx, iy = (int)sy;
                float fx = sx-ix, fy = sy-iy, sum = 0, expected = 0;
                for (int j = 0; j < 2; ++j) for (int i = 0; i < 2; ++i) {
                    int xx = ix+i, yy = iy+j;
                    float weight = (i ? fx : 1-fx)*(j ? fy : 1-fy);
                    if (xx >= w || yy >= h || weight <= 0) continue;
                    const uint8_t *p = source + 4*(yy*w+xx);
                    if (!p[3] || (yy > h/4 && p[0]+p[1]+p[2] < 90)) continue;
                    sum += weight;
                    expected += weight*p[0];
                }
                size_t at = 4u*((size_t)y*144+x);
                if (sum > 0) {
                    int d = (int)albedo[at] - (int)(expected/sum+0.5f);
                    if (d < -9 || d > 1) ok = 0;
                    ++matches;
                }
                int dy = (int)albedo[at+2*144*4] - albedo[at-2*144*4];
                int ny = (int)detail[at+1] - 128;
                if (dy > 40 || dy < -40) {
                    if (dy*ny >= 0) ok = 0;
                    ++edges;
                }
            }
        }
        if (matches < 1000 || edges < 100 || projected < 10) ok = 0;
    }
    free(mesh);
    return ok;
}

/* G643-G646 own the visible steel shading and weapon colors. Check the
 * source-to-atlas projection without changing the fitted mesh positions. */
static int check_armour_surface(const uint8_t *graphics, size_t graphics_size,
                                const uint8_t palette[256][3])
{
    static const int direction[4] = {2, 3, 0, 2};
    static const int widths[4] = {60, 63, 55, 60};
    uint8_t source[CSB_V22_F31_MUMMY_MAX_RGBA_BYTES];
    uint8_t albedo[CSB_V22_BOB_TEXTURE_BYTES], detail[CSB_V22_BOB_TEXTURE_BYTES];
    CSB_V22_MummyMesh *mesh = malloc(sizeof(*mesh));
    CSB_V22_MummyMesh *plain = malloc(sizeof(*plain));
    int ok = mesh && plain;
    for (int aspect = 0; aspect < 4 && ok; ++aspect) {
        int w = 0, h = 0;
        ok = csb_v22_fmtowns_animated_armour_aspect_build(graphics, graphics_size,
            palette, (CSB_V22_F31_AnimatedArmourAspect)aspect,
            source, sizeof(source), &w, &h) && w == widths[aspect] &&
            h == (aspect == 1 ? 88 : 89);
        for (int mirror = 0; mirror < 2 && ok; ++mirror) {
            ok = csb_v22_bob_creature_build(18, direction[aspect], aspect == 3,
                palette, albedo, sizeof(albedo), source, w, h, mirror, mesh) &&
                csb_v22_bob_armour_surface_detail(albedo, sizeof(albedo),
                                                  detail, sizeof(detail)) &&
                csb_v22_bob_creature_build(18, direction[aspect], aspect == 3,
                    palette, albedo + 0, sizeof(albedo), NULL, 0, 0, mirror, plain);
            if (!ok) break;
            /* Build the source atlas again after the geometry-only control. */
            ok = csb_v22_bob_creature_build(18, direction[aspect], aspect == 3,
                palette, albedo, sizeof(albedo), source, w, h, mirror, mesh);
            if (!ok || mesh->quad_count != plain->quad_count) { ok = 0; break; }
            int projected = 0, matches = 0, edges = 0;
            for (int q = 0; q < mesh->quad_count; ++q) {
                projected += mesh->quads[q].vertices[0].u < 0.5f;
                for (int k = 0; k < 4; ++k) {
                    const CSB_V22_MummyMeshVertex *a = &mesh->quads[q].vertices[k];
                    const CSB_V22_MummyMeshVertex *b = &plain->quads[q].vertices[k];
                    if (a->x != b->x || a->y != b->y || a->z != b->z) ok = 0;
                }
            }
            for (int y = 2; y < 94; ++y) for (int x = 2; x < 70; ++x) {
                float sx = x*(w-1)/71.0f, sy = y*(h-1)/95.0f;
                int ix = (int)sx, iy = (int)sy;
                float fx = sx-ix, fy = sy-iy, sum = 0, expected[3] = {0};
                for (int j = 0; j < 2; ++j) for (int i = 0; i < 2; ++i) {
                    int xx = ix+i, yy = iy+j;
                    float weight = (i ? fx : 1-fx)*(j ? fy : 1-fy);
                    if (xx >= w || yy >= h || weight <= 0) continue;
                    const uint8_t *p = source + 4*(yy*w+xx);
                    if (!p[3]) continue;
                    sum += weight;
                    for (int c = 0; c < 3; ++c) expected[c] += weight*p[c];
                }
                size_t at = 4u*((size_t)y*144+x);
                if (sum > 0) {
                    for (int c = 0; c < 3; ++c) {
                        int d = (int)albedo[at+c] - (int)(expected[c]/sum+0.5f);
                        if (d < -1 || d > 1) ok = 0;
                    }
                    ++matches;
                }
                float dy = 0;
                static const float weight[3] = {0.2126f, 0.7152f, 0.0722f};
                for (int c = 0; c < 3; ++c)
                    dy += weight[c]*((int)albedo[at+2*144*4+c] -
                                     albedo[at-2*144*4+c]);
                int ny = (int)detail[at+1] - 128;
                if (fabsf(dy) > 40) {
                    if (dy*ny >= 0) ok = 0;
                    ++edges;
                }
            }
            if (projected < 10 || matches < 1000 || edges < 100) ok = 0;
        }
    }
    free(plain);
    free(mesh);
    return ok;
}

int main(int argc, char **argv)
{
    static const int expected_width[] = {224, 224, 160, 96, 139, 144, 32, 96, 96, 96, 96, 96, 96, 96};
    static const int expected_height[] = {97, 39, 111, 88, 24, 24, 32, 88, 88, 88, 88, 88, 88, 88};
    uint8_t *graphics, *executable;
    uint8_t palette[256][3];
    uint8_t light3[256][3];
    CSB_V22_MaterialPixel *pixels;
    CSB_V22_AtlasRect rects[CSB_V22_F31_SURFACE_COUNT];
    uint8_t *atlas;
    uint8_t *detail;
    size_t graphics_size = 0, executable_size = 0;
    int surface;
    if (argc != 3) {
        fputs("usage: test original-GRAPHICS.DAT original-CHTW.EXP\n", stderr);
        return 2;
    }
    for (int i = 1; i <= 2; ++i) {
        FILE *media = fopen(argv[i], "rb");
        if (!media) return 77;
        fclose(media);
    }
    graphics = read_bounded(argv[1], &graphics_size);
    executable = read_bounded(argv[2], &executable_size);
    pixels = (CSB_V22_MaterialPixel *)malloc(
        224u * 136u * sizeof(CSB_V22_MaterialPixel));
    atlas = (uint8_t *)malloc(CSB_V22_F31_ATLAS_RGBA_BYTES);
    detail = (uint8_t *)malloc(CSB_V22_F31_ATLAS_RGBA_BYTES);
    if (!graphics || !executable || !pixels || !atlas || !detail ||
        !csb_v22_fmtowns_base_palette_rgb6(
            executable, executable_size, 0, palette) ||
        !csb_v22_fmtowns_base_palette_rgb6(
            executable, executable_size, 3, light3) ||
        !check_dragon_palette(graphics,graphics_size,(const uint8_t (*)[3])palette) ||
        !csb_v22_fmtowns_lord_order_placeholder_valid(graphics,graphics_size) ||
        csb_v22_fmtowns_lord_order_placeholder_valid(graphics,8) ||
        palette[1][0] != 27 || palette[1][1] != 27 ||
        palette[1][2] != 27 ||
        light3[7][0] != 0 || light3[7][1] != 0 ||
        light3[7][2] != 0 || light3[8][0] != 36 ||
        light3[8][1] != 0 || light3[8][2] != 0) {
        fputs("FAIL: original source palette or media\n", stderr);
        free(graphics); free(executable); free(pixels); free(atlas); free(detail);
        return 1;
    }
    {
        /* G619 supplies the source color evidence for the Modern Skeleton
         * surface. Decode indices before any material conversion. */
        uint8_t indexed[160u*112u];
        CSB_V1_FmtownsItemDecodeReceipt receipt;
        unsigned inks[16] = {0};
        size_t bytes = CSB_V22_SKELETON_SURFACE_BYTES;
        uint8_t *base = malloc(bytes), *normal = malloc(bytes);
        int valid = base && normal &&
            csb_v1_fmtowns_graphics_decode_item(graphics, graphics_size, 619u,
                indexed, sizeof(indexed), &receipt) &&
            csb_v22_skeleton_surface(palette, base, normal, bytes);
        if (valid) {
            for (size_t k = 0; k < receipt.pixel_count; ++k)
                if (indexed[k] < 16) ++inks[indexed[k]];
            valid = inks[0] > 100 && inks[3] > 100 &&
                    inks[13] > 0 && inks[15] > 100;
            for (int band = 0; band < 4 && valid; ++band) {
                size_t p = 4u*(CSB_V22_SKELETON_SURFACE_WIDTH/8u +
                    band*(CSB_V22_SKELETON_SURFACE_WIDTH/4u));
                valid = base[p+3] == 255 &&
                    (band == 3 ? normal[p+3] < 80 : normal[p+3] > 110);
            }
        }
        free(normal);
        free(base);
        if (!valid) {
            fputs("FAIL: original F31 Skeleton surface evidence\n", stderr);
            free(graphics); free(executable); free(pixels); free(atlas); free(detail);
            return 1;
        }
    }
    uint8_t dim_palette[256][3];
    if (!csb_v22_fmtowns_base_palette_rgb6(executable, executable_size, 4,
                                          dim_palette) ||
        !check_armour_surface(graphics, graphics_size, palette) ||
        !check_armour_surface(graphics, graphics_size, dim_palette) ||
        !check_mummy_surface(graphics, graphics_size, palette) ||
        !check_mummy_surface(graphics, graphics_size, dim_palette)) {
        fputs("FAIL: original F31 creature surface projection\n", stderr);
        free(graphics); free(executable); free(pixels); free(atlas); free(detail);
        return 1;
    }
    for (surface = 0; surface < CSB_V22_F31_SURFACE_COUNT; ++surface) {
        int width = 0, height = 0;
        size_t i, count;
        float min_luma = 3.0f, max_luma = 0.0f;
        if (!csb_v22_fmtowns_material_from_graphics(
                graphics, graphics_size, (CSB_V22_F31Surface)surface,
                palette, pixels, 224u * 136u, &width, &height) ||
            width != expected_width[surface] ||
            height != expected_height[surface]) {
            fprintf(stderr, "FAIL: original F31 material %d\n", surface);
            free(graphics); free(executable); free(pixels); free(atlas); free(detail);
            return 1;
        }
        count = (size_t)width * height;
        for (i = 0; i < count; ++i) {
            float luma = pixels[i].albedo_linear[0] * 0.2126f +
                         pixels[i].albedo_linear[1] * 0.7152f +
                         pixels[i].albedo_linear[2] * 0.0722f;
            if (luma < min_luma) min_luma = luma;
            if (luma > max_luma) max_luma = luma;
            if (pixels[i].normal[2] != 1.0f ||
                pixels[i].roughness != 1.0f ||
                pixels[i].metallic != 0.0f) {
                fputs("FAIL: default material parameters changed\n", stderr);
                free(graphics); free(executable); free(pixels); free(atlas); free(detail);
                return 1;
            }
        }
        if (max_luma - min_luma < 0.01f) {
            fputs("FAIL: original material lacks color variation\n", stderr);
            free(graphics); free(executable); free(pixels); free(atlas); free(detail);
            return 1;
        }
        printf("original F31 material item %d: %dx%d luma %.3f..%.3f\n",
               surface, width, height, min_luma, max_luma);
    }
    if (!csb_v22_fmtowns_build_albedo_atlas(
            graphics, graphics_size, palette, atlas,
            CSB_V22_F31_ATLAS_RGBA_BYTES, rects)) {
        fputs("FAIL: original source atlas\n", stderr);
        free(graphics); free(executable); free(pixels); free(atlas); free(detail);
        return 1;
    }
    {
        size_t index;
        size_t opaque = 0;
        for (index = 3; index < CSB_V22_F31_ATLAS_RGBA_BYTES; index += 4) {
            opaque += atlas[index] == 255;
        }
        /* The original eight rectangles retain their previous 61634 opaque
         * pixels. Each additional door uses its own source transparency. */
        size_t expected_opaque = 61634u;
        static const int dx[3] = {1, 99, 197};
        for (int set = 0; set < 3; ++set) {
            uint8_t door[96u * 88u], mask[96u * 88u];
            CSB_V1_FmtownsItemDecodeReceipt receipt;
            if (!csb_v1_fmtowns_graphics_decode_item(graphics, graphics_size,
                    251u + 3u * (unsigned)set, door, sizeof(door), &receipt) ||
                receipt.width != 96 || receipt.height != 88 ||
                !csb_v1_fmtowns_graphics_decode_item(graphics, graphics_size,
                    439u, mask, sizeof(mask), &receipt) ||
                receipt.width != 96 || receipt.height != 88) return 1;
            for (int y = 0; y < 88; ++y) {
                for (int x = 0; x < 96; ++x) {
                    size_t src = (size_t)(87 - y) * 96u + (unsigned)x;
                    int a = atlas[((size_t)(257 + y) * CSB_V22_F31_ATLAS_WIDTH +
                                   dx[set] + x) * 4u + 3u] != 0;
                    int b = atlas[((size_t)(346 + y) * CSB_V22_F31_ATLAS_WIDTH +
                                   dx[set] + x) * 4u + 3u] != 0;
                    if (a != (door[src] != 10u) ||
                        b != (door[src] != 10u && mask[src] != 10u)) {
                        fputs("FAIL: additional door source alpha\n", stderr);
                        return 1;
                    }
                    expected_opaque += (size_t)(a + b);
                }
            }
        }
        if (opaque != expected_opaque) {
            fprintf(stderr, "FAIL: original atlas opaque count %zu\n", opaque);
            free(graphics); free(executable); free(pixels); free(atlas); free(detail);
            return 1;
        }
        {
            size_t transparent = 0;
            size_t door_transparent = 0;
            size_t destroyed_transparent = 0;
            uint8_t door_indexed[96u * 88u];
            uint8_t mask_indexed[96u * 88u];
            CSB_V1_FmtownsItemDecodeReceipt receipt;
            size_t x;
            size_t y;
            if (!csb_v1_fmtowns_graphics_decode_item(
                    graphics, graphics_size, 248u, door_indexed,
                    sizeof(door_indexed), &receipt) ||
                receipt.width != 96 || receipt.height != 88 ||
                !csb_v1_fmtowns_graphics_decode_item(
                    graphics, graphics_size, 439u, mask_indexed,
                    sizeof(mask_indexed), &receipt) ||
                receipt.width != 96 || receipt.height != 88) {
                fputs("FAIL: original source door and C15 mask\n", stderr);
                free(graphics); free(executable); free(pixels); free(atlas); free(detail);
                return 1;
            }
            for (y = 100; y < 132; ++y) {
                for (x = 410; x < 442; ++x) {
                    transparent += atlas[(y * CSB_V22_F31_ATLAS_WIDTH + x) * 4u + 3u] == 0;
                }
            }
            if (transparent != 930u) {
                fprintf(stderr, "FAIL: original field transparency %zu\n", transparent);
                free(graphics); free(executable); free(pixels); free(atlas); free(detail);
                return 1;
            }
            for (y = 0; y < 88; ++y) {
                for (x = 0; x < 96; ++x) {
                    size_t source = (87u - y) * 96u + x;
                    int door_alpha = atlas[((y + 100u) *
                        CSB_V22_F31_ATLAS_WIDTH + x + 163u) * 4u + 3u];
                    int destroyed_alpha = atlas[((y + 134u) *
                        CSB_V22_F31_ATLAS_WIDTH + x + 410u) * 4u + 3u];
                    door_transparent += door_alpha == 0;
                    destroyed_transparent += destroyed_alpha == 0;
                    if ((door_alpha == 0) != (door_indexed[source] == 10u) ||
                        (destroyed_alpha == 0) !=
                            (door_indexed[source] == 10u ||
                             mask_indexed[source] == 10u)) {
                        fputs("FAIL: C15 mask differs from source pixels\n",
                              stderr);
                        free(graphics); free(executable); free(pixels); free(atlas); free(detail);
                        return 1;
                    }
                }
            }
            if (door_transparent != 3974u ||
                destroyed_transparent != 6398u) {
                fputs("FAIL: original door or destroyed mask transparency\n",
                      stderr);
                free(graphics); free(executable); free(pixels); free(atlas); free(detail);
                return 1;
            }
        }
        for (surface = 0; surface < CSB_V22_F31_SURFACE_COUNT; ++surface) {
            if (rects[surface].width != expected_width[surface] ||
                rects[surface].height != expected_height[surface] ||
                rects[surface].u0 >= rects[surface].u1 ||
                rects[surface].v0 >= rects[surface].v1) {
                fputs("FAIL: original atlas rectangle\n", stderr);
                free(graphics); free(executable); free(pixels); free(atlas);
                return 1;
            }
        }
        printf("original F31 atlas: 512x512 opaque=%zu\n", opaque);
    }
    if (!csb_v22_fmtowns_estimate_detail_atlas(
            atlas, CSB_V22_F31_ATLAS_RGBA_BYTES, rects, detail,
            CSB_V22_F31_ATLAS_RGBA_BYTES)) {
        fputs("FAIL: original source detail estimate\n", stderr);
        free(graphics); free(executable); free(pixels); free(atlas); free(detail);
        return 1;
    }
    {
        size_t index;
        size_t estimated = 0;
        size_t changed_normal = 0;
        size_t changed_roughness = 0;
        for (index = 0; index < CSB_V22_F31_ATLAS_RGBA_BYTES; index += 4) {
            if (atlas[index + 3u] == 0) {
                if (detail[index] || detail[index + 1u] ||
                    detail[index + 2u] || detail[index + 3u]) {
                    fputs("FAIL: detail outside source images\n", stderr);
                    return 1;
                }
                continue;
            }
            ++estimated;
            changed_normal += detail[index] != 128u ||
                              detail[index + 1u] != 128u;
            changed_roughness += detail[index + 3u] != 230u;
            if (detail[index + 2u] < 128u || detail[index + 3u] < 127u ||
                detail[index + 3u] > 230u) {
                fputs("FAIL: detail estimate range\n", stderr);
                return 1;
            }
        }
        size_t opaque_count = 0;
        for (index = 3; index < CSB_V22_F31_ATLAS_RGBA_BYTES; index += 4)
            opaque_count += atlas[index] == 255u;
        if (estimated != opaque_count || changed_normal < 1000u ||
            changed_roughness < 1000u) {
            fputs("FAIL: original source detail lacks variation\n", stderr);
            return 1;
        }
        printf("original F31 detail: estimated=%zu normals=%zu roughness=%zu\n",
               estimated, changed_normal, changed_roughness);
    }
    {
        float environment[CSB_V22_ENV_FLOATS];
        float before[CSB_V22_ENV_FLOATS];
        CSB_V22_AtlasRect invalid[CSB_V22_F31_SURFACE_COUNT];
        size_t index;
        if (!csb_v22_source_environment_build(
                atlas, CSB_V22_F31_ATLAS_RGBA_BYTES, rects,
                environment, CSB_V22_ENV_FLOATS) ||
            environment[0] == environment[
                (CSB_V22_ENV_HEIGHT / 2) * CSB_V22_ENV_WIDTH * 3] ||
            environment[0] == environment[
                (CSB_V22_ENV_HEIGHT - 1) * CSB_V22_ENV_WIDTH * 3]) {
            fputs("FAIL: source ceiling/wall/floor environment\n", stderr);
            return 1;
        }
        for (index = 0; index < CSB_V22_ENV_FLOATS; ++index) {
            if (environment[index] < 0.0f || environment[index] > 1.0f) {
                fputs("FAIL: source environment linear range\n", stderr);
                return 1;
            }
        }
        memcpy(before, environment, sizeof(before));
        memcpy(invalid, rects, sizeof(invalid));
        invalid[CSB_V22_F31_WALL_D1C_SET0].width = 0;
        if (csb_v22_source_environment_build(
                atlas, CSB_V22_F31_ATLAS_RGBA_BYTES, invalid,
                environment, CSB_V22_ENV_FLOATS) ||
            memcmp(before, environment, sizeof(before)) != 0) {
            fputs("FAIL: invalid source environment changed output\n", stderr);
            return 1;
        }
        puts("original F31 environment: ceiling/wall/floor image admitted");
    }
    {
        CSB_V1_BootProfile *profile =
            (CSB_V1_BootProfile *)calloc(1, sizeof(*profile));
        CSB_V22_LiveMaterialF31 *live = NULL;
        CSB_V22_LiveMaterialF31 *recolored = NULL;
        CSB_V22_LiveMaterialF31 *saved;
        uint8_t active[16][3];
        size_t index, changed = 0;
        int color, channel;
        if (!profile) return 1;
        profile->fmtowns_graphics_bytes = graphics;
        profile->fmtowns_graphics_size = graphics_size;
        profile->fmtowns_executable_bytes = executable;
        profile->fmtowns_executable_size = executable_size;
        memcpy(active, palette, sizeof(active));
        if (!csb_v22_live_material_build_f31(profile, active, &live) ||
            memcmp(live->albedo_rgba, atlas,
                   CSB_V22_F31_ATLAS_RGBA_BYTES) != 0 ||
            memcmp(live->detail_rgba, detail,
                   CSB_V22_F31_ATLAS_RGBA_BYTES) != 0 ||
            memcmp(live->rects, rects, sizeof(rects)) != 0) {
            fputs("FAIL: active F31 material differs from original atlas\n",
                  stderr);
            return 1;
        }
        saved = live;
        profile->media_graphics_bytes = graphics;
        profile->media_graphics_size = graphics_size;
        profile->fmtowns_graphics_bytes = NULL;
        profile->fmtowns_graphics_size = 0;
        if (!csb_v22_live_material_build_f31(
                profile, active, &recolored) ||
            memcmp(recolored->albedo_rgba, atlas,
                   CSB_V22_F31_ATLAS_RGBA_BYTES) != 0) {
            fputs("FAIL: active loose-media graphics material\n", stderr);
            return 1;
        }
        csb_v22_live_material_free_f31(recolored);
        recolored = NULL;
        profile->fmtowns_graphics_bytes = graphics;
        profile->fmtowns_graphics_size = graphics_size;
        active[0][0] = 64;
        if (csb_v22_live_material_build_f31(profile, active, &live) ||
            live != saved) {
            fputs("FAIL: invalid active palette changed material\n", stderr);
            return 1;
        }
        active[0][0] = palette[0][0];
        for (color = 0; color < 16; ++color) {
            for (channel = 0; channel < 3; ++channel)
                active[color][channel] = 63u - active[color][channel];
        }
        if (!csb_v22_live_material_build_f31(
                profile, active, &recolored)) {
            fputs("FAIL: source material palette update\n", stderr);
            return 1;
        }
        for (index = 0; index < CSB_V22_F31_ATLAS_RGBA_BYTES; index += 4) {
            changed += memcmp(live->albedo_rgba + index,
                              recolored->albedo_rgba + index, 3u) != 0;
            if (live->albedo_rgba[index + 3u] !=
                recolored->albedo_rgba[index + 3u]) {
                fputs("FAIL: palette changed source transparency\n", stderr);
                return 1;
            }
        }
        if (changed < 1000u) {
            fputs("FAIL: active palette did not change original material\n",
                  stderr);
            return 1;
        }
        if (memcmp(live->detail_rgba, recolored->detail_rgba,
                   CSB_V22_F31_ATLAS_RGBA_BYTES) != 0) {
            fputs("FAIL: palette changed physical detail estimate\n", stderr);
            return 1;
        }
        {
            float source_env[CSB_V22_ENV_FLOATS];
            float changed_env[CSB_V22_ENV_FLOATS];
            if (!csb_v22_source_environment_build(
                    live->albedo_rgba, sizeof(live->albedo_rgba),
                    live->rects, source_env, CSB_V22_ENV_FLOATS) ||
                !csb_v22_source_environment_build(
                    recolored->albedo_rgba, sizeof(recolored->albedo_rgba),
                    recolored->rects, changed_env, CSB_V22_ENV_FLOATS) ||
                memcmp(source_env, changed_env, sizeof(source_env)) == 0) {
                fputs("FAIL: active palette did not change environment\n",
                      stderr);
                return 1;
            }
        }
        csb_v22_live_material_free_f31(recolored);
        recolored = NULL;
        if (!csb_v22_fmtowns_base_palette_rgb6(
                executable, executable_size, 5, light3)) return 1;
        memcpy(active, light3, sizeof(active));
        if (!csb_v22_live_material_build_f31(profile, active, &recolored) ||
            memcmp(live->detail_rgba, recolored->detail_rgba,
                   CSB_V22_F31_ATLAS_RGBA_BYTES) != 0 ||
            memcmp(live->albedo_rgba, recolored->albedo_rgba,
                   CSB_V22_F31_ATLAS_RGBA_BYTES) == 0) {
            fputs("FAIL: original dark row changed detail or not albedo\n", stderr);
            return 1;
        }
        printf("original F31 live palette: changed=%zu alpha/detail-stable\n",
               changed);
        csb_v22_live_material_free_f31(recolored);
        csb_v22_live_material_free_f31(live);
        free(profile);
    }
    free(graphics); free(executable); free(pixels); free(atlas); free(detail);
    return 0;
}
