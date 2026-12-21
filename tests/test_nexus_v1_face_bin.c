#include "nexus_v1_face_bin.h"
#include "nexus_v1_hud_scene.h"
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

static int test_slot_upload(const uint8_t *data, int size,
                            const Nexus_V1_FaceBinHeader *header) {
    static uint8_t vram[0x80000], cram[0x800];
    const char *capture = getenv("FIRESTAFF_NEXUS_FACE_CAPTURE_DIR");
    memset(vram, 0xa5, sizeof(vram));
    memset(cram, 0xa5, sizeof(cram));
    if (nexus_v1_face_bin_upload_slot(data, size, header, 2, 0, vram,
            NEXUS_FACE_VDP2_TILE_BASE + 0xc3fU, cram, sizeof(cram)) ||
        nexus_v1_face_bin_upload_slot(data, size, header, 2, 0, vram,
            sizeof(vram), cram, NEXUS_FACE_VDP2_PALETTE_BASE + 0x7fU) ||
        nexus_v1_face_bin_upload_slot(data, size, header, 2, 4, vram,
            sizeof(vram), cram, sizeof(cram))) return 1;
    for (unsigned i = 0; i < sizeof(vram); ++i) if (vram[i] != 0xa5) return 1;
    for (unsigned i = 0; i < sizeof(cram); ++i) if (cram[i] != 0xa5) return 1;
    for (unsigned slot = 0; slot < 4; ++slot) {
        Nexus_V1_FaceBinSlot prepared;
        unsigned tile = NEXUS_FACE_VDP2_TILE_BASE + slot * NEXUS_FACE_VDP2_TILE_STRIDE;
        unsigned pal = NEXUS_FACE_VDP2_PALETTE_BASE + slot * NEXUS_FACE_VDP2_PALETTE_STRIDE;
        if (!nexus_v1_face_bin_prepare_slot(data, size, header, (int)slot + 2, slot, &prepared) ||
            !nexus_v1_face_bin_upload_slot(data, size, header, (int)slot + 2, slot,
                vram, sizeof(vram), cram, sizeof(cram)) ||
            memcmp(vram + tile, prepared.tiles, sizeof(prepared.tiles))) return 1;
        for (unsigned i = 0; i < 64; ++i)
            if (cram[pal + 2 * i] != (uint8_t)(prepared.palette[i] >> 8) ||
                cram[pal + 2 * i + 1] != (uint8_t)prepared.palette[i]) return 1;
    }
    if (capture && *capture) {
        char path[1024];
        uint8_t *raw;
        int raw_size;
        snprintf(path, sizeof(path), "%s/vdp2-vram.bin", capture);
        raw = load_file(path, &raw_size);
        if (!raw) return 1;
        if (raw_size < (int)(NEXUS_FACE_VDP2_TILE_BASE + 0xc40U) ||
            memcmp(raw + NEXUS_FACE_VDP2_TILE_BASE, vram + NEXUS_FACE_VDP2_TILE_BASE, 0xc40U)) {
            free(raw); return 1;
        }
        free(raw);
        snprintf(path, sizeof(path), "%s/vdp2-cram.bin", capture);
        raw = load_file(path, &raw_size);
        if (!raw) return 1;
        /* This accepted-save capture has two champions. */
        if (raw_size < 0x500 || memcmp(raw + 0x400, cram + 0x400, 0x100)) {
            free(raw); return 1;
        }
        free(raw);
        printf("  PASS capture_upload: portrait 02 tiles and two palettes\n");
    }
    printf("  PASS slot_upload: bounded four-slot staging\n");
    return 0;
}

static int test_party_upload(const uint8_t *data, int size, const char *directory)
{
    static uint8_t vram[0x80000], cram[0x800], old_vram[0x80000], old_cram[0x800];
    Nexus_V1_ChampionPool pool;
    Nexus_V1_FaceBinHeader header;
    Nexus_V1_FaceBinSlot prepared;
    char path[1024];
    uint8_t *roster;
    int roster_size, ok;
    if (!directory) return 1;
    snprintf(path, sizeof(path), "%s/RLOWFIX.BIN", directory);
    roster = load_file(path, &roster_size);
    if (!roster) { printf("  SKIP party_upload (no RLOWFIX.BIN)\n"); return 0; }
    ok = (asset_file_matches_md5(path, "14c3a7e6fed2dc9e53a727640d4c9348") ||
          asset_file_matches_md5(path, "ecbecff383d6ee8330e68e38417be9c8") ||
          asset_file_matches_md5(path, "bb650a4e6f7b6374ba8aa86a61f8f523")) &&
         nexus_v1_champions_init_from_rlowfix(&pool, roster, (size_t)roster_size) &&
         nexus_v1_face_bin_parse_header(data, size, &header);
    free(roster);
    if (!ok) return 1;
    pool.party_count = 2; pool.party[0] = 2; pool.party[1] = 3; pool.leader_index = 0;
    memset(vram, 0xa5, sizeof(vram)); memset(cram, 0xa5, sizeof(cram));
    memcpy(old_vram, vram, sizeof(vram)); memcpy(old_cram, cram, sizeof(cram));
    pool.champions[3].portrait_index = NEXUS_FACE_BIN_PORTRAIT_COUNT;
    if (nexus_v1_hud_scene_upload_party_faces(&pool, data, size, vram, sizeof(vram),
            cram, sizeof(cram)) || memcmp(vram, old_vram, sizeof(vram)) ||
        memcmp(cram, old_cram, sizeof(cram))) return 1;
    pool.champions[3].portrait_index = 3;
    if (!nexus_v1_hud_scene_upload_party_faces(&pool, data, size, vram, sizeof(vram),
            cram, sizeof(cram))) return 1;
    for (unsigned slot = 0; slot < 2; ++slot) {
        unsigned tile = NEXUS_FACE_VDP2_TILE_BASE + slot * NEXUS_FACE_VDP2_TILE_STRIDE;
        if (!nexus_v1_face_bin_prepare_slot(data, size, &header, (int)slot + 2, slot,
                &prepared) || memcmp(vram + tile, prepared.tiles, sizeof(prepared.tiles))) return 1;
    }
    pool.party[1] = 2;
    if (nexus_v1_hud_scene_upload_party_faces(&pool, data, size, vram, sizeof(vram),
            cram, sizeof(cram))) return 1;
    printf("  PASS party_upload: roster selection and atomic failure\n");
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
        for (unsigned j = 0; j < NEXUS_FACE_BIN_PALETTE_COLORS; ++j) {
            const uint8_t *word = data + hdr.offsets[i] + j * 2U;
            uint16_t cram = (uint16_t)((word[0] << 8U) | word[1]);
            uint32_t expected = UINT32_C(0xff000000) |
                ((uint32_t)(cram & 0x001fU) << 19U) |
                ((uint32_t)(cram & 0x03e0U) << 6U) |
                ((uint32_t)(cram & 0x7c00U) >> 7U);
            if (p->palette_rgba[j] != expected) {
                printf("  FAIL portrait %d: CRAM color %u\n", i, j);
                free(data); return 1;
            }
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

    if (test_slot_upload(data, size, &hdr)) {
        printf("  FAIL slot_upload\n");
        free(data); return 1;
    }
    if (data_dir && test_party_upload(data, size, data_dir)) {
        printf("  FAIL party_upload\n");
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
