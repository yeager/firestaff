#include "nexus_v1_face_bin.h"
#include "nexus_v1_ui_surfaces.h"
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

static int test_synthetic_header(void) {
    Nexus_V1_FaceBinHeader hdr;
    uint8_t bad[32];
    memset(bad, 0, sizeof(bad));
    if (nexus_v1_face_bin_parse_header(bad, 16, &hdr)) return 1;
    memcpy(bad, "FACE", 4);
    bad[7] = 32; /* declared file size */
    bad[9] = 1;  /* one portrait */
    bad[17] = 16; /* offset overlaps the header/table */
    if (nexus_v1_face_bin_parse_header(bad, (int)sizeof(bad), &hdr)) return 1;
    if (nexus_v1_face_bin_parse_header(NULL, 0, &hdr)) return 1;
    printf("  PASS synthetic_header\n");
    return 0;
}

static int test_real_decode(void) {
    const char *data_dir = getenv("FIRESTAFF_NEXUS_DATA_DIR");
    const char *home = getenv("HOME");
    char path[512];
    uint8_t *data;
    int size = 0;
    Nexus_V1_FaceBinHeader hdr;
    Nexus_V1_FaceBinDecodeResult result;
    int i;

    if (data_dir && data_dir[0] != '\0') {
        snprintf(path, sizeof(path), "%s/FACE.BIN", data_dir);
    } else if (home) {
        snprintf(path, sizeof(path), "%s/.firestaff/data/nexus/FACE.BIN", home);
    } else {
        printf("  SKIP real_decode (no data directory)\n");
        return 0;
    }
    data = load_file(path, &size);
    if (!data) { printf("  SKIP real_decode (no FACE.BIN)\n"); return 0; }

    /* Portrait count and PRS3 shape alone do not establish retail identity.
     * Require the exact European FACE.BIN accepted by the production loader
     * before treating the 20 decoded records as source data. */
    if (!asset_file_matches_md5(path,
                                "bd9ca16ea68043984e2804067b6cd66f")) {
        printf("  FAIL FACE.BIN is not the authenticated retail source\n");
        free(data);
        return 1;
    }

    if (!nexus_v1_face_bin_parse_header(data, size, &hdr)) {
        printf("  FAIL real_decode: header parse failed\n");
        free(data); return 1;
    }
    if (hdr.portrait_count != 20) {
        printf("  FAIL real_decode: expected 20 portraits, got %d\n",
               hdr.portrait_count);
        free(data); return 1;
    }
    printf("  PASS header: %d portraits, file_size=%u\n",
           hdr.portrait_count, hdr.file_size);

    if (!nexus_v1_face_bin_decode_all(data, size, &result)) {
        printf("  FAIL real_decode: decode_all failed\n");
        free(data); return 1;
    }
    printf("  decoded=%d failed=%d\n", result.decoded_count,
           result.failed_count);

    for (i = 0; i < result.portrait_count; ++i) {
        const Nexus_V1_FaceBinPortrait *p = &result.portraits[i];
        if (!p->valid) {
            printf("  FAIL portrait %d: not valid\n", i);
            free(data); return 1;
        }
        {
            Nexus_V1_FaceBinSlot prepared, sentinel;
            memset(&sentinel, 0x5a, sizeof(sentinel));
            prepared = sentinel;
            if (nexus_v1_face_bin_prepare_slot(data, size, &hdr, i, 4U, &prepared) ||
                memcmp(&prepared, &sentinel, sizeof(prepared))) {
                free(data); return 1;
            }
            for (unsigned slot = 0; slot < 4U; ++slot) {
                if (!nexus_v1_face_bin_prepare_slot(data, size, &hdr, i, slot, &prepared)) {
                    free(data); return 1;
                }
                for (unsigned j = 0; j < 64U; ++j) {
                    const uint8_t *word = data + hdr.offsets[i] + j * 2U;
                    if (prepared.palette[j] != (uint16_t)((word[0] << 8) | word[1])) {
                        free(data); return 1;
                    }
                }
                for (unsigned y = 0; y < 56U; ++y)
                    for (unsigned x = 0; x < 56U; ++x) {
                        unsigned tile = (y / 8U) * 7U + x / 8U;
                        unsigned offset = tile * 64U + (y % 8U) * 8U + x % 8U;
                        if (prepared.tiles[offset] !=
                            (uint8_t)(p->pixels[y * 56U + x] | (slot << 6U))) {
                            free(data); return 1;
                        }
                    }
            }
        }
        printf("  PASS portrait %2d: hash=0x%08X pal[0]=0x%08X\n",
               i, p->pixel_hash, p->palette_rgba[0]);
    }

    if (result.decoded_count != 20) {
        printf("  FAIL real_decode: expected 20 decoded, got %d\n",
               result.decoded_count);
        free(data); return 1;
    }
    if (result.failed_count != 0) {
        printf("  FAIL real_decode: %d failures\n", result.failed_count);
        free(data); return 1;
    }

    {
        Nexus_UI_Manager ui;
        nexus_ui_manager_init(&ui);
        for (i = 0; i < 20; ++i) {
            Nexus_UI_FaceCompactRecordDescriptor descriptor;
            Nexus_UI_Surface *surface;
            if (!nexus_ui_face_compact_record_descriptor(data, size, i,
                                                         &descriptor) ||
                nexus_ui_load_face_record(
                    &ui, data + descriptor.prefix_offset,
                    (int)descriptor.prefix_size + (int)descriptor.prs3_size,
                    i, 56, 56, NULL) <= 0) {
                printf("  FAIL startup_loader rejected verified portrait %d\n", i);
                nexus_ui_manager_free(&ui);
                free(data);
                return 1;
            }
            surface = &ui.surfaces[NEXUS_SURFACE_FACE0 + i];
            if (!surface->data || surface->w != 56 || surface->h != 56 ||
                surface->pal_count != 64 || !surface->source_palette_loaded ||
                surface->source_palette_fnv1a32 == 0U) {
                printf("  FAIL startup_loader surface contract %d\n", i);
                nexus_ui_manager_free(&ui);
                free(data);
                return 1;
            }
        }
        printf("  PASS startup_loader: 20 verified 56x56 portraits loaded\n");
        nexus_ui_manager_free(&ui);
    }

    printf("  PASS real_decode: all 20 portraits decoded\n");
    free(data);
    return 0;
}

int main(void) {
    int fail = 0;
    printf("=== Nexus V1 FACE.BIN Portrait Decoder ===\n");
    fail += test_synthetic_header();
    fail += test_real_decode();
    printf("summary: fail=%d\n", fail);
    return fail ? 1 : 0;
}
