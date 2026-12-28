#include "csb_v22_fmtowns_mummy_material.h"
#include "csb_v22_fmtowns_material.h"
#include "csb_v22_mummy_mesh.h"
#include "csb_v1_viewport_pc34_compat.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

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
        free(bytes);
        fclose(file);
        return NULL;
    }
    fclose(file);
    *size = (size_t)length;
    return bytes;
}

static int check_edition(const char *graphics_path, const char *executable_path)
{
    uint8_t rgba[CSB_V22_F31_MUMMY_MAX_RGBA_BYTES];
    uint8_t palette[256][3];
    uint8_t *graphics = NULL, *executable = NULL;
    size_t graphics_size = 0, executable_size = 0;
    size_t transparent = 0, opaque = 0, i;
    int width, height, ok = 0;
    graphics = read_bounded(graphics_path, &graphics_size);
    executable = read_bounded(executable_path, &executable_size);
    if (!graphics || !executable ||
        !csb_v22_fmtowns_base_palette_rgb6(
            executable, executable_size, 0, palette) ||
        !csb_v22_fmtowns_scroll_build(
            graphics, graphics_size, palette, rgba, sizeof(rgba),
            &width, &height) || width != 39 || height != 8)
        goto cleanup;
    for (i = 0; i < (size_t)width * height; ++i) {
        if (rgba[i * 4u + 3u] == 0u) ++transparent;
        else if (rgba[i * 4u + 3u] == 255u) ++opaque;
        else goto cleanup;
    }
    if (!transparent || !opaque || transparent + opaque != 312u) goto cleanup;
    printf("original F31 scroll: 39x8 opaque=%zu transparent=%zu\n",
           opaque, transparent);
    for (int subtype = 0; subtype <= 20; ++subtype) {
        transparent = opaque = 0;
        if (!csb_v22_fmtowns_potion_build(
                graphics, graphics_size, palette, subtype, rgba,
                sizeof(rgba), &width, &height) || width < 1 || height < 1)
            goto cleanup;
        if (width != 16 || height != (subtype >= 16 && subtype <= 19 ? 17 : 18))
            goto cleanup;
        for (i = 0; i < (size_t)width * height; ++i) {
            if (rgba[i * 4u + 3u] == 0u) ++transparent;
            else if (rgba[i * 4u + 3u] == 255u) ++opaque;
            else goto cleanup;
        }
        if (!transparent || !opaque ||
            transparent + opaque != (size_t)width * height) goto cleanup;
        if (subtype == 0 || subtype == 6)
            printf("potion subtype=%d size=%dx%d opaque=%zu transparent=%zu\n",
                   subtype, width, height, opaque, transparent);
    }
    if (csb_v22_fmtowns_potion_build(
            graphics, graphics_size, palette, 21, rgba,
            sizeof(rgba), &width, &height)) goto cleanup;
    puts("original F31 potion aspects: all 21 source subtypes decoded");
    if (!csb_v22_fmtowns_chest_build(
            graphics, graphics_size, palette, rgba, sizeof(rgba),
            &width, &height)) goto cleanup;
    transparent = opaque = 0;
    for (i = 0; i < (size_t)width * height; ++i) {
        if (rgba[i * 4u + 3u] == 0u) ++transparent;
        else if (rgba[i * 4u + 3u] == 255u) ++opaque;
        else goto cleanup;
    }
    if (!transparent || !opaque ||
        transparent + opaque != (size_t)width * height) goto cleanup;
    printf("original F31 chest: %dx%d opaque=%zu transparent=%zu\n",
           width, height, opaque, transparent);
    {
        uint8_t leather[CSB_V22_F31_MUMMY_MAX_RGBA_BYTES];
        int leather_width, leather_height, green_pixels = 0;
        if (!csb_v22_fmtowns_floor_object_build(graphics, graphics_size,
                palette, 6, 0, leather, sizeof(leather), &leather_width, &leather_height) ||
            !csb_v22_fmtowns_floor_object_build(graphics, graphics_size,
                palette, 6, 13, rgba, sizeof(rgba), &width, &height) ||
            width != 64 || height != 16 || width != leather_width ||
            height != leather_height ||
            csb_v1_viewport_f0115_first_object_native_graphic_pc34(6, 13) != 506)
            goto cleanup;
        for (i = 0; i < (size_t)width*height; ++i) {
            if (leather[4*i+3] != rgba[4*i+3]) goto cleanup;
            if (rgba[4*i+3] && rgba[4*i+1] > rgba[4*i] &&
                rgba[4*i+1] > rgba[4*i+2]) ++green_pixels;
        }
        if (!green_pixels) goto cleanup;
        printf("original F31 leather/elf: equal alpha, green pixels=%d\n", green_pixels);
    }
    if (!csb_v22_fmtowns_floor_object_build(graphics, graphics_size,
            palette, 6, 9, rgba, sizeof(rgba), &width, &height) ||
        width != 61 || height != 18 ||
        csb_v1_viewport_f0115_first_object_native_graphic_pc34(6, 9) != 568)
        goto cleanup;
    {
        int blue_pixels = 0;
        for (i = 0; i < (size_t)width*height; ++i)
            if (rgba[4*i+3] && rgba[4*i+2] > rgba[4*i] &&
                rgba[4*i+2] > rgba[4*i+1]) ++blue_pixels;
        if (!blue_pixels) goto cleanup;
        printf("original F31 blue robe: %dx%d blue pixels=%d\n",
               width, height, blue_pixels);
    }
    for (int white = 0; white <= 1; ++white) {
        int subtype = white ? 56 : 15;
        if (!csb_v22_fmtowns_floor_object_build(graphics, graphics_size,
                palette, 6, subtype, rgba, sizeof(rgba), &width, &height) ||
            width != 48 || height != (white ? 28 : 25) ||
            csb_v1_viewport_f0115_first_object_native_graphic_pc34(6, subtype) !=
                (white ? 580 : 556)) goto cleanup;
    }
    puts("original F31 upright boots: 48x25 and 48x28");
    {
        static const int family_count[11] = {
            0, 0, 0, 0, 0, 46, 58, 1, 21, 1, 53
        };
        CSB_V22_MummyMesh *mesh = malloc(sizeof(*mesh));
        int decoded = 0, widest = 0, widest_type = -1, widest_subtype = -1;
        if (!mesh) goto cleanup;
        for (int type = 5; type <= 10; ++type) {
            for (int subtype = 0; subtype < family_count[type]; ++subtype) {
                if (!csb_v22_fmtowns_floor_object_build(
                        graphics, graphics_size, palette, type, subtype,
                        rgba, sizeof(rgba), &width, &height)) {
                    fprintf(stderr, "floor mapping failed type=%d subtype=%d\n",
                            type, subtype);
                    goto cleanup;
                }
                if (type == 6 && subtype == 30 && (width != 70 || height != 20)) {
                    free(mesh);
                    goto cleanup;
                }
                if (type == 5 && subtype == 2 &&
                    (width != 61 || height != 7 ||
                     csb_v1_viewport_f0115_first_object_native_graphic_pc34(
                         type, subtype) != 534)) {
                    free(mesh);
                    goto cleanup;
                }
                if (type == 5 && subtype == 7 &&
                    (width != 71 || height != 9 ||
                     csb_v1_viewport_f0115_first_object_native_graphic_pc34(
                         type, subtype) != 538)) {
                    free(mesh);
                    goto cleanup;
                }
                if (type == 10 && (subtype == 2 || subtype == 3 || subtype == 37 || subtype == 38) &&
                    (width != 32 || height != 9 ||
                     csb_v1_viewport_f0115_first_object_native_graphic_pc34(
                         type, subtype) != 514)) {
                    free(mesh);
                    goto cleanup;
                }
                if (type == 10 && subtype == 0 &&
                    (width != 16 || height != 7 ||
                     csb_v1_viewport_f0115_first_object_native_graphic_pc34(
                         type, subtype) != 533)) {
                    free(mesh);
                    goto cleanup;
                }
                if (type == 10 && subtype == 25 &&
                    (width != 23 || height != 14 ||
                     csb_v1_viewport_f0115_first_object_native_graphic_pc34(
                         type, subtype) != 575)) {
                    free(mesh);
                    goto cleanup;
                }
                if (type == 10 && subtype >= 26 && subtype <= 36) {
                    static const int graphics[] = {502,559,560,526,527,524,525,570,569,504,565};
                    static const int widths[] = {11,11,11,19,27,27,29,21,30,23,25};
                    static const int heights[] = {8,8,8,13,10,16,15,24,23,11,10};
                    int index = subtype - 26;
                    if (csb_v1_viewport_f0115_first_object_native_graphic_pc34(
                            type, subtype) != graphics[index] ||
                        width != widths[index] || height != heights[index]) {
                        fprintf(stderr, "F31 junk subtype %d: %dx%d\n",
                                subtype, width, height);
                        free(mesh);
                        goto cleanup;
                    }
                }
                if (type == 10 && subtype == 1 &&
                    (width != 40 || height != 13 ||
                     csb_v1_viewport_f0115_first_object_native_graphic_pc34(
                         type, subtype) != 505)) {
                    free(mesh);
                    goto cleanup;
                }
                if (type == 10 && subtype >= 6 && subtype <= 8 &&
                    (width != (subtype == 7 ? 9 : 10) || height != 4 ||
                     csb_v1_viewport_f0115_first_object_native_graphic_pc34(
                         type, subtype) != (subtype == 7 ? 582 : 503))) {
                    free(mesh);
                    goto cleanup;
                }
                if (type == 5 && (subtype == 18 || subtype == 19) &&
                    (width != 64 || height != 17 ||
                     csb_v1_viewport_f0115_first_object_native_graphic_pc34(
                         type, subtype) != 512)) {
                    fprintf(stderr, "FAIL: F31 axe subtype=%d size=%dx%d graphic=%d\n",
                            subtype, width, height,
                            csb_v1_viewport_f0115_first_object_native_graphic_pc34(type, subtype));
                    free(mesh);
                    goto cleanup;
                }
                if (type == 5 && subtype == 24 &&
                    (width != 63 || height != 19 ||
                     csb_v1_viewport_f0115_first_object_native_graphic_pc34(
                         type, subtype) != 543)) {
                    free(mesh);
                    goto cleanup;
                }
                if (type == 5 && subtype == 23 &&
                    (width != 64 || height != 10 ||
                     csb_v1_viewport_f0115_first_object_native_graphic_pc34(
                         type, subtype) != 542)) {
                    free(mesh);
                    goto cleanup;
                }
                if (type == 5 && subtype == 25 &&
                    (width != 80 || height != 17 ||
                     csb_v1_viewport_f0115_first_object_native_graphic_pc34(
                         type, subtype) != 513)) {
                    free(mesh);
                    goto cleanup;
                }
                if (type == 5 && (subtype == 26 || subtype == 44) &&
                    (width != 73 || height != 25 ||
                     csb_v1_viewport_f0115_first_object_native_graphic_pc34(
                         type, subtype) != 544)) {
                    free(mesh);
                    goto cleanup;
                }
                if (type == 5 && subtype == 27 &&
                    (width != 46 || height != 5 ||
                     csb_v1_viewport_f0115_first_object_native_graphic_pc34(
                         type, subtype) != 515)) {
                    free(mesh);
                    goto cleanup;
                }
                if (type == 5 && subtype == 28 &&
                    (width != 47 || height != 7 ||
                     csb_v1_viewport_f0115_first_object_native_graphic_pc34(
                         type, subtype) != 545)) {
                    free(mesh);
                    goto cleanup;
                }
                if (type == 5 && (subtype == 4 || subtype == 29 ||
                    subtype == 34 || (subtype >= 37 && subtype <= 39)) &&
                    (width != 64 || height != 4 ||
                     csb_v1_viewport_f0115_first_object_native_graphic_pc34(
                         type, subtype) != 510)) {
                    free(mesh);
                    goto cleanup;
                }
                if (type == 5 && subtype == 40 &&
                    (width != 62 || height != 14 ||
                     csb_v1_viewport_f0115_first_object_native_graphic_pc34(
                         type, subtype) != 550)) {
                    free(mesh);
                    goto cleanup;
                }
                if (type == 5 && subtype == 42 &&
                    (width != 73 || height != 9 ||
                     csb_v1_viewport_f0115_first_object_native_graphic_pc34(
                         type, subtype) != 529)) {
                    free(mesh);
                    goto cleanup;
                }
                if (type == 5 && subtype == 41 &&
                    (width != 49 || height != 4 ||
                     csb_v1_viewport_f0115_first_object_native_graphic_pc34(
                         type, subtype) != 531)) {
                    free(mesh);
                    goto cleanup;
                }
                if (type == 5 && subtype == 43 &&
                    (width != 32 || height != 14 ||
                     csb_v1_viewport_f0115_first_object_native_graphic_pc34(
                         type, subtype) != 564)) {
                    free(mesh);
                    goto cleanup;
                }
                if (type == 5 && (subtype == 35 || subtype == 36) &&
                    (width != 22 || height != 3 ||
                     csb_v1_viewport_f0115_first_object_native_graphic_pc34(
                         type, subtype) != 530)) {
                    free(mesh);
                    goto cleanup;
                }
                if (type == 5 && (subtype == 0 || subtype == 1) &&
                    (width != 6 || height != 3 ||
                     csb_v1_viewport_f0115_first_object_native_graphic_pc34(
                         type, subtype) != 537)) {
                    free(mesh);
                    goto cleanup;
                }
                if (type == 5 && subtype == 45 &&
                    (width != 73 || height != 13 ||
                     csb_v1_viewport_f0115_first_object_native_graphic_pc34(
                         type, subtype) != 581)) {
                    free(mesh);
                    goto cleanup;
                }
                if (type == 10 && subtype == 50 &&
                    (width != 17 || height != 9 ||
                     csb_v1_viewport_f0115_first_object_native_graphic_pc34(
                         type, subtype) != 577)) {
                    free(mesh);
                    goto cleanup;
                }
                if (type == 10 && subtype == 49 &&
                    (width != 15 || height != 8 ||
                     csb_v1_viewport_f0115_first_object_native_graphic_pc34(
                         type, subtype) != 576)) {
                    free(mesh);
                    goto cleanup;
                }
                if (type == 10 && subtype == 48 &&
                    (width != 15 || height != 9 ||
                     csb_v1_viewport_f0115_first_object_native_graphic_pc34(
                         type, subtype) != 574)) {
                    free(mesh);
                    goto cleanup;
                }
                if (type == 10 && subtype == 46 &&
                    (width != 16 || height != 7 ||
                     csb_v1_viewport_f0115_first_object_native_graphic_pc34(
                         type, subtype) != 572)) {
                    free(mesh);
                    goto cleanup;
                }
                if (type == 10 && subtype == 45 &&
                    (width != 32 || height != 15 ||
                     csb_v1_viewport_f0115_first_object_native_graphic_pc34(
                         type, subtype) != 571)) {
                    free(mesh);
                    goto cleanup;
                }
                if (type == 10 && subtype == 44 &&
                    (width != 30 || height != 13 ||
                     csb_v1_viewport_f0115_first_object_native_graphic_pc34(
                         type, subtype) != 563)) {
                    free(mesh);
                    goto cleanup;
                }
                if (type == 10 && subtype == 39 &&
                    (width != 16 || height != 8 ||
                     csb_v1_viewport_f0115_first_object_native_graphic_pc34(
                         type, subtype) != 557)) {
                    free(mesh);
                    goto cleanup;
                }
                if (type == 10 && (subtype == 40 || subtype == 41) &&
                    (width != 16 || height != 7 ||
                     csb_v1_viewport_f0115_first_object_native_graphic_pc34(
                         type, subtype) != 558)) {
                    free(mesh);
                    goto cleanup;
                }
                if (type == 10 && (subtype == 42 || subtype == 43)) {
                    int box = csb_v1_viewport_f0115_first_object_native_graphic_pc34(
                        type, subtype);
                    if (width != 15 || height != 13 || box != (subtype == 42 ? 578 : 562) ||
                        csb_v1_viewport_f0115_native_floor_mirror_pc34(box, 2500, 0, 0) != 0 ||
                        csb_v1_viewport_f0115_native_floor_mirror_pc34(box, 2500, 0, 1) != 1) {
                        free(mesh);
                        goto cleanup;
                    }
                }
                if (type == 10 && subtype == 4 &&
                    (width != 48 || height != 14 ||
                     csb_v1_viewport_f0115_first_object_native_graphic_pc34(
                         type, subtype) != 539)) {
                    free(mesh);
                    goto cleanup;
                }
                if (type == 10 && (subtype == 5 || subtype == 52) &&
                    (width != 80 || height != 20 ||
                     csb_v1_viewport_f0115_first_object_native_graphic_pc34(
                         type, subtype) != 540)) {
                    free(mesh);
                    goto cleanup;
                }
                if (type == 10 && (subtype == 47 || subtype == 51) &&
                    (width != 16 || height != 15 ||
                     csb_v1_viewport_f0115_first_object_native_graphic_pc34(
                         type, subtype) != 573)) {
                    free(mesh);
                    goto cleanup;
                }
                if (type == 5 && subtype == 16 &&
                    (width != 80 || height != 15 ||
                     csb_v1_viewport_f0115_first_object_native_graphic_pc34(
                         type, subtype) != 541)) {
                    free(mesh);
                    goto cleanup;
                }
                if (type == 5 && (subtype == 20 || subtype == 21) &&
                    (width != 64 || height != 14 ||
                     csb_v1_viewport_f0115_first_object_native_graphic_pc34(
                         type, subtype) != 520)) {
                    free(mesh);
                    goto cleanup;
                }
                if (type == 5 && subtype == 22 &&
                    (width != 77 || height != 16 ||
                     csb_v1_viewport_f0115_first_object_native_graphic_pc34(
                         type, subtype) != 532)) {
                    free(mesh);
                    goto cleanup;
                }
                if (type == 10 && subtype >= 9 && subtype <= 24 &&
                    (width != 16 || height != (subtype <= 16 ? 4 : 5) ||
                     csb_v1_viewport_f0115_first_object_native_graphic_pc34(
                         type, subtype) != (subtype <= 16 ? 517 : 561))) {
                    free(mesh);
                    goto cleanup;
                }
                if (!csb_v22_mummy_mesh_build(
                        rgba, (size_t)width * height * 4u,
                        width, height, mesh)) {
                    fprintf(stderr, "floor mesh failed type=%d subtype=%d\n",
                            type, subtype);
                    free(mesh);
                    goto cleanup;
                }
                if (width > widest) {
                    widest = width;
                    widest_type = type;
                    widest_subtype = subtype;
                }
                ++decoded;
            }
            if (csb_v22_fmtowns_floor_object_build(
                    graphics, graphics_size, palette, type,
                    family_count[type], rgba, sizeof(rgba),
                    &width, &height)) {
                free(mesh);
                goto cleanup;
            }
        }
        free(mesh);
        if (widest <= 64) goto cleanup;
        printf("original F31 floor object mappings decoded=%d widest=%d type=%d subtype=%d\n",
               decoded, widest, widest_type, widest_subtype);
    }
    ok = 1;
cleanup:
    free(graphics);
    free(executable);
    return ok;
}

int main(int argc, char **argv)
{
    if (argc != 5) return 2;
    for (int i = 1; i < argc; ++i) {
        FILE *file = fopen(argv[i], "rb");
        if (!file) return 77;
        fclose(file);
    }
    if (!check_edition(argv[1], argv[2]) ||
        !check_edition(argv[3], argv[4])) {
        fputs("FAIL: original F31 floor object aspects\n", stderr);
        return 1;
    }
    return 0;
}
