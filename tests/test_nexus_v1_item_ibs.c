#include "nexus_v1_item_ibs.h"
#include "nexus_v1_dungeon.h"
#include "asset_find_by_hash.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static uint8_t *load_file(const char *path, int *out_size) {
    FILE *f = fopen(path, "rb");
    uint8_t *buf;
    long sz;
    if (!f) return NULL;
    fseek(f, 0, SEEK_END);
    sz = ftell(f);
    fseek(f, 0, SEEK_SET);
    buf = (uint8_t *)malloc((size_t)sz);
    if (!buf) { fclose(f); return NULL; }
    if ((long)fread(buf, 1, (size_t)sz, f) != sz) {
        free(buf); fclose(f); return NULL;
    }
    fclose(f);
    *out_size = (int)sz;
    return buf;
}

static uint32_t fnv1a_rgba(const uint32_t *pixels, int count) {
    uint32_t hash = 0x811C9DC5U;
    int i;
    for (i = 0; i < count; ++i) {
        uint32_t value = pixels[i];
        hash = (hash ^ (value & 0xffU)) * 0x01000193U;
        hash = (hash ^ ((value >> 8) & 0xffU)) * 0x01000193U;
        hash = (hash ^ ((value >> 16) & 0xffU)) * 0x01000193U;
        hash = (hash ^ ((value >> 24) & 0xffU)) * 0x01000193U;
    }
    return hash;
}

static int test_synthetic(void) {
    Nexus_V1_ItemIbsHeader hdr;
    uint8_t bad[64];
    memset(bad, 0, sizeof(bad));
    if (nexus_v1_item_ibs_parse_header(bad, 64, &hdr)) return 1;
    if (nexus_v1_item_ibs_parse_header(NULL, 0, &hdr)) return 1;
    printf("  PASS synthetic\n");
    return 0;
}

static int test_retail_pause(const uint8_t *data, int size) {
    Nexus_V1_ItemIbsBank *bank = calloc(1, sizeof(*bank));
    uint8_t frame[320 * 224], palette[256][3], before[256][3];
    static uint8_t rgba[320 * 224 * 4];
    int i, x, y, ok = 0;
    if (!bank) return 1;
    if (nexus_v1_item_ibs_parse_verified(data, size, 1, bank) != 0 ||
        bank->floor_images[4].image_offset != 0x1458U ||
        memcmp(bank->floor_images[4].packed_4bpp_texels, data + 0xbc58, 612) != 0)
        goto done;
    for (i = 0; i < 256; ++i) {
        palette[i][0] = (uint8_t)i;
        palette[i][1] = palette[i][2] = 1;
    }
    memcpy(before, palette, sizeof(before));
    for (i = 0; i < (int)sizeof(frame); ++i) frame[i] = (uint8_t)i;
    if (nexus_v1_pause_composite_indexed(bank, frame, 320, 224, palette) ||
        memcmp(before, palette, sizeof(before)) != 0)
        goto done;
    for (i = 0; i < (int)sizeof(frame); ++i)
        if (frame[i] != (uint8_t)i) goto done;
    memset(frame, 0, sizeof(frame));
    if (!nexus_v1_pause_composite_indexed(bank, frame, 320, 224, palette))
        goto done;
    for (i = 0; i < 320 * 224; ++i) {
        memcpy(rgba + i * 4, before[0], 3);
        rgba[i * 4 + 3] = 255;
    }
    if (nexus_v1_pause_composite_rgba(bank, rgba, sizeof(rgba) - 1) ||
        !nexus_v1_pause_composite_rgba(bank, rgba, sizeof(rgba)))
        goto done;
    for (y = 0; y < 224; ++y) {
        for (x = 0; x < 320; ++x) {
            uint8_t nibble = 0;
            const uint8_t *pixel = rgba + (y * 320 + x) * 4;
            if (memcmp(pixel, palette[frame[y * 320 + x]], 3) || pixel[3] != 255)
                goto done;
            if (x >= 124 && x < 196 && y >= 96 && y < 113) {
                int pixel = (y - 96) * 72 + x - 124;
                uint8_t packed = data[0xbc58 + pixel / 2];
                nibble = (pixel & 1) ? packed & 15 : packed >> 4;
            }
            if (!nibble) {
                if (frame[y * 320 + x] != 0) goto done;
            } else {
                uint16_t value = (uint16_t)((data[0xbc38 + 2 * nibble] << 8) |
                                            data[0xbc39 + 2 * nibble]);
                const uint8_t *rgb = palette[frame[y * 320 + x]];
                if (rgb[0] != ((value & 31) << 3) ||
                    rgb[1] != (((value >> 5) & 31) << 3) ||
                    rgb[2] != (((value >> 10) & 31) << 3))
                    goto done;
            }
        }
    }
    ok = 1;
done:
    free(bank);
    printf("  %s retail pause sprite\n", ok ? "PASS" : "FAIL");
    return !ok;
}

static int test_real_decode(void) {
    const char *data_dir = getenv("FIRESTAFF_NEXUS_DATA_DIR");
    const char *home = getenv("HOME");
    char path[512];
    uint8_t *data;
    int size = 0;
    Nexus_V1_ItemIbsDecodeResult result;
    int i, unique_img, unique_floor, renderable_floor;
    int reused_palette_index = -1;
    uint32_t seen[256];
    uint32_t floor_rgba[16384];

    if (data_dir && data_dir[0] != '\0') {
        snprintf(path, sizeof(path), "%s/ITEM.IBS", data_dir);
    } else if (home) {
        snprintf(path, sizeof(path), "%s/.firestaff/data/nexus/ITEM.IBS", home);
    } else {
        printf("  SKIP real_decode (no data directory)\n");
        return 0;
    }
    data = load_file(path, &size);
    if (!data) { printf("  SKIP real_decode (no ITEM.IBS)\n"); return 0; }

    /* The format/size census is not enough to establish retail provenance:
     * a same-sized synthetic IBS could otherwise pass every decoder check. */
    if (!asset_file_matches_md5(path,
                                "be3ea97919c7e802e5b151aad20fd6ec") &&
        !asset_file_matches_md5(path,
                                "309dc91bd14ded1223c72dd6c743f17c")) {
        printf("  FAIL ITEM.IBS is not the authenticated retail source\n");
        free(data);
        return 1;
    }

    if (size != 100352) {
        printf("  FAIL unexpected file size %d (expected 100352)\n", size);
        free(data);
        return 1;
    }

    if (test_retail_pause(data, size)) {
        free(data);
        return 1;
    }

    if (!nexus_v1_item_ibs_decode(data, size, &result)) {
        printf("  FAIL decode failed\n");
        free(data);
        return 1;
    }

    printf("  items=%d images=%d floor=%d\n",
           result.items_decoded, result.images_decoded,
           result.floor_images_decoded);

    for (unsigned pal = 0; pal < result.header.palette_count &&
         pal < NEXUS_ITEM_IBS_MAX_PALETTES; ++pal) {
        for (unsigned color = 0; color < NEXUS_ITEM_IBS_PALETTE_COLORS; ++color) {
            const uint8_t *p = data + result.header.images_section_offset +
                pal * 32U + color * 2U;
            uint16_t word = (uint16_t)((p[0] << 8U) | p[1]);
            uint32_t expected = UINT32_C(0xff000000) |
                ((uint32_t)(word & 0x001fU) << 19U) |
                ((uint32_t)(word & 0x03e0U) << 6U) |
                ((uint32_t)(word & 0x7c00U) >> 7U);
            if (result.palettes[pal][color] != expected) {
                printf("  FAIL Saturn CLUT %u color %u\n", pal, color);
                free(data); return 1;
            }
        }
    }

    if (result.items_decoded != 243) {
        printf("  FAIL expected 243 items, got %d\n", result.items_decoded);
        free(data);
        return 1;
    }
    if (result.images_decoded != 223) {
        printf("  FAIL expected 223 images, got %d\n", result.images_decoded);
        free(data);
        return 1;
    }
    if (result.image_hashes[0] != 0) {
        printf("  FAIL unused FF00 association produced a pixel hash\n");
        free(data);
        return 1;
    }
    if (result.floor_images_decoded != 109) {
        printf("  FAIL expected 109 floor images, got %d\n",
               result.floor_images_decoded);
        free(data);
        return 1;
    }

    for (i = 0; i < result.floor_images_decoded; ++i) {
        if (result.floor_descs[i].palette_offset == 0U) {
            reused_palette_index = i;
            break;
        }
    }
    if (reused_palette_index < 0 ||
        nexus_v1_item_ibs_render_floor_image(
            data, size, reused_palette_index, &result, floor_rgba,
            (int)(sizeof(floor_rgba) / sizeof(floor_rgba[0]))) != 1 ||
        fnv1a_rgba(floor_rgba,
                   result.floor_descs[reused_palette_index].width *
                       result.floor_descs[reused_palette_index].height) !=
            result.floor_image_hashes[reused_palette_index]) {
        fprintf(stderr,
                "  FAIL floor image %d did not resolve DMWeb palette reuse\n",
                reused_palette_index);
        free(data);
        return 1;
    }
    if (nexus_v1_item_ibs_render_floor_image(
            data, size, reused_palette_index, &result, floor_rgba, -1) != 0) {
        fprintf(stderr, "  FAIL negative floor-image capacity was accepted\n");
        free(data);
        return 1;
    }

    /* Exercise the renderer against every renderable retail floor descriptor,
     * not just the first palette-reuse example.  The decode receipt hashes
     * each source image with its declared palette; independently materialize
     * that same authentic descriptor and compare its output hash. */
    renderable_floor = 0;
    for (i = 0; i < result.floor_images_decoded; ++i) {
        const Nexus_V1_ItemIbsFloorDesc *floor = &result.floor_descs[i];
        uint32_t pixel_count = (uint32_t)floor->width * floor->height;
        if (result.floor_image_hashes[i] == 0U) continue;
        if (pixel_count == 0U || pixel_count >
                sizeof(floor_rgba) / sizeof(floor_rgba[0]) ||
            nexus_v1_item_ibs_render_floor_image(
                data, size, i, &result, floor_rgba,
                (int)(sizeof(floor_rgba) / sizeof(floor_rgba[0]))) != 1 ||
            fnv1a_rgba(floor_rgba, (int)pixel_count) !=
                result.floor_image_hashes[i]) {
            fprintf(stderr,
                    "  FAIL authentic floor image %d did not round-trip\n",
                    i);
            free(data);
            return 1;
        }
        renderable_floor++;
    }
    if (renderable_floor == 0) {
        fprintf(stderr, "  FAIL retail corpus had no renderable floor images\n");
        free(data);
        return 1;
    }
    printf("  round-tripped floor images: %d\n", renderable_floor);

    unique_img = 0;
    memset(seen, 0, sizeof(seen));
    for (i = 0; i < result.images_decoded; ++i) {
        int j, dup = 0;
        for (j = 0; j < i; ++j) {
            if (result.image_hashes[i] == result.image_hashes[j]) { dup = 1; break; }
        }
        if (!dup) unique_img++;
    }
    printf("  inventory images: %d unique of %d (hash)\n",
           unique_img, result.images_decoded);

    unique_floor = 0;
    for (i = 0; i < result.floor_images_decoded; ++i) {
        int j, dup = 0;
        if (result.floor_image_hashes[i] == 0) continue;
        for (j = 0; j < i; ++j) {
            if (result.floor_image_hashes[i] == result.floor_image_hashes[j]) {
                dup = 1; break;
            }
        }
        if (!dup) unique_floor++;
    }
    printf("  floor images: %d unique (with hash)\n", unique_floor);

    for (i = 0; i < 5 && i < result.items_decoded; ++i) {
        const Nexus_V1_ItemIbsDecl *d = &result.items[i];
        printf("  item[%d]: cat=%d weight=%d inv_img=%d floor_img=%d name=%d\n",
               i, d->category, d->weight,
               d->inventory_image_index, d->floor_image_index,
               d->name_string);
    }

    printf("  PASS real_decode\n");
    free(data);
    return 0;
}

int main(void) {
    int fail = 0;
    printf("=== Nexus V1 ITEM.IBS Decoder ===\n");
    fail += test_synthetic();
    fail += test_real_decode();
    printf("summary: fail=%d\n", fail);
    return fail ? 1 : 0;
}
