#include "nexus_v1_title.h"
#include "nexus_v1_iso_reader.h"
#include "nexus_v1_vdp2_scene_compositor.h"

#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int failures;

static unsigned long long fnv1a64(const unsigned char *data, size_t size)
{
    unsigned long long hash = 1469598103934665603ULL;
    size_t i;
    for (i = 0; i < size; ++i) {
        hash ^= data[i];
        hash *= 1099511628211ULL;
    }
    return hash;
}

static unsigned char *read_file(const char *root, const char *name,
                                size_t *out_size)
{
    char path[4096];
    FILE *fp;
    long size;
    unsigned char *data;
    if (snprintf(path, sizeof(path), "%s/%s", root, name) >=
        (int)sizeof(path)) return NULL;
    fp = fopen(path, "rb");
    if (!fp || fseek(fp, 0, SEEK_END) != 0) { if (fp) fclose(fp); return NULL; }
    size = ftell(fp);
    if (size <= 0 || fseek(fp, 0, SEEK_SET) != 0) { fclose(fp); return NULL; }
    data = (unsigned char *)malloc((size_t)size);
    if (!data || fread(data, 1, (size_t)size, fp) != (size_t)size) {
        free(data); fclose(fp); return NULL;
    }
    fclose(fp);
    *out_size = (size_t)size;
    return data;
}

/* Retail Nexus normally remains in its CUE/BIN package.  Prefer a loose file
 * only when the user deliberately supplied one; otherwise use the production
 * ISO reader and retain the selected member solely in this bounded buffer. */
static unsigned char *read_retail_file(const char *root, const char *name,
                                       size_t *out_size)
{
    static const char *const cue_names[] = {
        "Dungeon Master Nexus (Japan).cue",
        "Dungeon Master Nexus (English).cue",
        NULL
    };
    Nexus_ISOReader iso;
    const Nexus_ISOFile *member;
    unsigned char *data;
    char path[4096];
    int index;

    if (!root || !name || !out_size) return NULL;
    data = read_file(root, name, out_size);
    if (data) return data;
    memset(&iso, 0, sizeof(iso));
    if (strlen(root) >= 4U && strcmp(root + strlen(root) - 4U, ".cue") == 0) {
        if (nexus_iso_open_cue(&iso, root) <= 0) return NULL;
    } else {
        for (index = 0; cue_names[index]; ++index) {
            if (snprintf(path, sizeof(path), "%s/%s", root,
                         cue_names[index]) >= (int)sizeof(path)) {
                continue;
            }
            if (nexus_iso_open_cue(&iso, path) > 0) break;
        }
        if (!iso.valid) return NULL;
    }
    member = nexus_iso_find(&iso, name);
    if (!member || member->is_dir || member->size == 0U ||
        member->size > (uint32_t)INT_MAX) {
        nexus_iso_close(&iso);
        return NULL;
    }
    data = (unsigned char *)malloc(member->size);
    if (!data || nexus_iso_read_file(&iso, member, data,
                                     (int)member->size) != (int)member->size) {
        free(data);
        data = NULL;
    } else {
        *out_size = member->size;
    }
    nexus_iso_close(&iso);
    return data;
}

static void check(int condition, const char *message)
{
    if (!condition) { fprintf(stderr, "FAIL: %s\n", message); ++failures; }
}

static int rendered_map_matches(const Nexus_Framebuffer *framebuffer,
                                const uint8_t *map_pixels)
{
    int x;
    int y;

    if (!framebuffer || !map_pixels) return 0;
    for (y = 0; y < NEXUS_FB_H; ++y) {
        for (x = 0; x < NEXUS_FB_W; ++x) {
            size_t framebuffer_offset = (size_t)y * NEXUS_FB_W + (size_t)x;
            size_t map_offset = (size_t)y * NEXUS_V1_TITLE_MAP_WIDTH +
                (size_t)x;
            if (framebuffer->color_buffer[framebuffer_offset] !=
                (uint32_t)map_pixels[map_offset]) {
                return 0;
            }
        }
    }
    return 1;
}

static void check_canonical_member_hash(const unsigned char *data,
                                        size_t size,
                                        const char *environment_name,
                                        const char *member_name)
{
    const char *expected = getenv(environment_name);
    char message[160];
    int matches;

    if (!expected || !expected[0]) return;
    snprintf(message, sizeof(message), "retail %s matches canonical MD5",
             member_name);
    matches = size <= (size_t)INT_MAX &&
        nexus_v1_dgn_bytes_match_canonical_md5(data, (int)size, expected);
    check(matches, message);
    if (matches)
        printf("  PASS retail %s md5=%s\n", member_name, expected);
}

int main(void)
{
    const char *root = getenv("FIRESTAFF_NEXUS_DATA_DIR");
    unsigned char *title_bin;
    unsigned char *title_cg;
    size_t bin_size = 0, cg_size = 0;
    Nexus_TitleScreen title;
    int map;
    {
        static Nexus_Framebuffer frame, saved;
        Nexus_TitleScreen empty = {0};
        memset(&frame, 0x5a, sizeof(frame));
        saved = frame;
        check(!nexus_render_boot_title_frame(NULL, &frame, nexus_title_boot_warning_frames()) &&
              !memcmp(&frame, &saved, sizeof(frame)),
              "null title leaves the boot framebuffer unchanged");
        empty.decoded_map_source_bound = 1;
        empty.decoded_map_count = NEXUS_V1_TITLE_MAP_COUNT;
        check(!nexus_render_boot_title_frame(&empty, &frame, nexus_title_boot_warning_frames()) &&
              !memcmp(&frame, &saved, sizeof(frame)),
              "incomplete title leaves the boot framebuffer unchanged");
    }

    if (!root || !*root) root = ".firestaff/data/nexus";
    title_bin = read_retail_file(root, "TITLE.BIN", &bin_size);
    title_cg = read_retail_file(root, "TITLE.CG", &cg_size);
    if (!title_bin || !title_cg || bin_size <= 0x0e278U) {
        free(title_bin); free(title_cg);
        puts("SKIP: Nexus TITLE.BIN/TITLE.CG corpus unavailable");
        return 77;
    }
    check_canonical_member_hash(title_bin, bin_size,
                                "FIRESTAFF_NEXUS_TITLE_BIN_MD5", "TITLE.BIN");
    check_canonical_member_hash(title_cg, cg_size,
                                "FIRESTAFF_NEXUS_TITLE_CG_MD5", "TITLE.CG");
    check(bin_size <= (size_t)INT_MAX &&
              nexus_v1_title_bin_is_retail(title_bin, (int)bin_size),
          "retail TITLE.BIN is admitted for source binding");
    if (bin_size <= (size_t)INT_MAX) {
        title_bin[bin_size - 1U] ^= 1U;
        check(!nexus_v1_title_bin_is_retail(title_bin, (int)bin_size),
              "altered TITLE.BIN is rejected for source binding");
        title_bin[bin_size - 1U] ^= 1U;
    }
    memset(&title, 0, sizeof(title));
    check(nexus_v1_title_decode_mapd(
              title_bin + 0x0e278U, 0x8c70U,
              title_cg, cg_size, &title) == 0,
          "truncated MAPD palette table is rejected before palette reads");
    title_cg[cg_size - 1U] ^= 1U;
    check(nexus_v1_title_decode_mapd(
              title_bin + 0x0e278U, bin_size - 0x0e278U,
              title_cg, cg_size, &title) == 0 &&
          !title.decoded_map_source_bound && title.decoded_map_count == 0,
          "altered TITLE.CG is rejected before source binding");
    title_cg[cg_size - 1U] ^= 1U;
    check(nexus_v1_title_decode_mapd(
              title_bin + 0x0e278U, bin_size - 0x0e278U,
              title_cg, cg_size, &title) == 1,
          "DMWeb MAPD/TIBG decoder accepts retail TITLE.BIN/TITLE.CG");
    check(title.decoded_map_count == NEXUS_V1_TITLE_MAP_COUNT &&
          title.decoded_map_source_bound == 1,
          "all five retail title maps are source-bound");
    for (map = 0; map < NEXUS_V1_TITLE_MAP_COUNT; ++map) {
        static const unsigned long long expected_pixel_fnv[] = {
            0x58181742b519fa49ULL,
            0x9d2997248a8f998fULL,
            0xd11379ef24d10f7eULL,
            0x0311888616d3d656ULL,
            0xe25c8744a702bfcdULL
        };
        size_t i, nonzero = 0;
        check(title.decoded_map_source_offsets[map] ==
                  0x40U + (uint32_t)map * 0x1c04U &&
              title.decoded_map_cell_bytes[map] ==
                  NEXUS_V1_TITLE_MAP_CELL_BYTES &&
              title.decoded_map_tile_min[map] <=
                  title.decoded_map_tile_max[map] &&
              title.decoded_map_tile_max[map] < 5249U &&
              title.decoded_map_cell_fnv1a64[map] != 0U,
              "retail title map retains bounded raw cell provenance");
        check(title.decoded_map_pixels[map] != NULL,
              "retail title map has decoded pixel storage");
        if (!title.decoded_map_pixels[map]) continue;
        for (i = 0; i < (size_t)NEXUS_V1_TITLE_MAP_WIDTH *
                         NEXUS_V1_TITLE_MAP_HEIGHT; ++i) {
            if (title.decoded_map_pixels[map][i] != 0) ++nonzero;
        }
        check(nonzero > 0, "retail title map contains decoded tile pixels");
        check(fnv1a64(title.decoded_map_pixels[map],
                      (size_t)NEXUS_V1_TITLE_MAP_WIDTH *
                          (size_t)NEXUS_V1_TITLE_MAP_HEIGHT) ==
                  expected_pixel_fnv[map],
              "retail title map pixel receipt is stable");
    }
    for (map = 0; map < 16; ++map)
        check(title.decoded_map_palette[map] != 0,
              "retail MAPD palette word is populated");
    {
        static unsigned char vram[0x80000], cram[0x1000];
        const unsigned char *mapd = title_bin + 0x0e278U;
        memset(vram, 0x5a, sizeof(vram));
        memset(cram, 0x5a, sizeof(cram));
        check(!nexus_v1_title_mapd_upload(mapd, 0x8c74U, 5,
                  vram, sizeof(vram), cram, sizeof(cram)) &&
              !nexus_v1_title_mapd_upload(mapd, 0x8c74U, 0,
                  vram, sizeof(vram) - 1U, cram, sizeof(cram)) &&
              !nexus_v1_title_mapd_upload(mapd, 0x8c74U, 0,
                  vram, sizeof(vram), vram + 0x100U, sizeof(cram)) &&
              vram[0x5c000] == 0x5a && cram[0x400] == 0x5a,
              "invalid MAPD transfer leaves both destinations unchanged");
        for (map = 0; map < NEXUS_V1_TITLE_MAP_COUNT; ++map) {
            check(nexus_v1_title_mapd_upload(mapd, 0x8c74U, (unsigned)map,
                      vram, sizeof(vram), cram, sizeof(cram)) &&
                  !memcmp(vram + 0x5c000U, mapd + 0x44U + (size_t)map * 0x1c04U,
                          NEXUS_V1_TITLE_MAP_CELL_BYTES) &&
                  !memcmp(cram + 0x400U, mapd + 0x8c54U, 32U) &&
                  vram[0x5bfff] == 0x5a && vram[0x5dc00] == 0x5a &&
                  cram[0x3ff] == 0x5a && cram[0x420] == 0x5a,
                  "retail MAPD plane and palette transfer to observed VDP2 spans");
        }
        {
            const char *capture = getenv("FIRESTAFF_NEXUS_YMIR_MAPD_COMPOSITION_DIR");
            if (capture && *capture) {
                size_t vram_size = 0, cram_size = 0, registers_size = 0;
                unsigned char *reference_vram = read_file(capture,
                    "mapd-frame891-current-vdp2-vram.bin", &vram_size);
                unsigned char *reference_cram = read_file(capture, "vdp2-cram.bin", &cram_size);
                unsigned char *registers = read_file(capture, "vdp2-registers.bin", &registers_size);
                Nexus_V1_Vdp2CapturePlane *plane = malloc(sizeof(*plane));
                Nexus_Framebuffer *frame = malloc(sizeof(*frame));
                Nexus_V1_Vdp2SceneInput input = {0};
                Nexus_V1_Vdp2Nbg1CapturePlaneReceipt receipt;
                int matches = 0;
                check(reference_vram && reference_cram && vram_size == sizeof(vram) &&
                      cram_size == sizeof(cram) &&
                      nexus_v1_dgn_bytes_match_canonical_md5(reference_vram,
                          (int)vram_size, "6525b2390b5f845e3a2c7d01f0fd029f") &&
                      nexus_v1_dgn_bytes_match_canonical_md5(reference_cram,
                          (int)cram_size, "ff3ad29d230e920a072f9ef358762d77") &&
                      nexus_v1_title_mapd_upload(mapd, 0x8c74U, 0,
                          vram, sizeof(vram), cram, sizeof(cram)) &&
                      !memcmp(vram + 0x5c000U, reference_vram + 0x5c000U,
                              NEXUS_V1_TITLE_MAP_CELL_BYTES) &&
                      !memcmp(cram + 0x400U, reference_cram + 0x400U, 32U),
                      "MAPD transfer matches the pinned Ymir VRAM and CRAM spans");
                if (reference_vram && reference_cram && registers && plane && frame &&
                    vram_size == sizeof(vram) && cram_size == sizeof(cram) &&
                    registers_size == 512U &&
                    nexus_v1_dgn_bytes_match_canonical_md5(registers, 512,
                        "7b00dc049b106de6b5fc24edf8532b58")) {
                    static const int title_frames[NEXUS_V1_TITLE_MAP_COUNT] = {
                        0, 40, 81, 121, 161
                    };
                    size_t x, y;
                    input.vram = reference_vram; input.vram_size = vram_size;
                    input.cram = reference_cram; input.cram_size = cram_size;
                    input.registers = registers; input.registers_size = registers_size;
                    input.display_state_verified = 1;
                    for (map = 0; map < NEXUS_V1_TITLE_MAP_COUNT; ++map) {
                        int plane_matches = 0;
                        /* Keep the captured display state and tile bank. Apply
                         * each retail transfer to a private copy of VRAM. */
                        memcpy(vram, reference_vram, sizeof(vram));
                        memcpy(cram, reference_cram, sizeof(cram));
                        input.vram = vram;
                        input.cram = cram;
                        if (!nexus_v1_title_mapd_upload(mapd, 0x8c74U,
                                (unsigned)map, vram, sizeof(vram),
                                cram, sizeof(cram)) ||
                            !nexus_v1_vdp2_scene_decode_nbg1(plane, &input, &receipt))
                            continue;
                        nexus_fb_init(frame);
                        nexus_render_title(&title, frame, title_frames[map]);
                        plane_matches = 1;
                        for (y = 0; y < NEXUS_FB_H; ++y) for (x = 0; x < NEXUS_FB_W; ++x) {
                            size_t p = y * NEXUS_FB_W + x;
                            unsigned index = frame->color_buffer[p];
                            uint32_t expected = index ? plane->rgba_buffer[p] : UINT32_C(0xff000000);
                            if (index != plane->index_buffer[p] ||
                                frame->palette[index] != expected) plane_matches = 0;
                        }
                        check(plane_matches, "retail MAPD plane matches native NBG1 decoding");
                        if (map == 0) matches = plane_matches;
                        {
                            uint8_t scroll_registers[512];
                            int right_matches = 1;
                            memcpy(scroll_registers, registers, sizeof(scroll_registers));
                            /* Exercise the remaining 192 columns of the 512-wide
                             * source using an integer NBG1 horizontal scroll. */
                            scroll_registers[0x80] = 0;
                            scroll_registers[0x81] = 192;
                            input.registers = scroll_registers;
                            if (!nexus_v1_vdp2_scene_decode_nbg1(plane, &input, &receipt)) {
                                right_matches = 0;
                            } else {
                                for (y = 0; y < NEXUS_FB_H; ++y)
                                    for (x = 0; x < NEXUS_FB_W; ++x) {
                                        size_t p = y * NEXUS_FB_W + x;
                                        unsigned index = title.decoded_map_pixels[map][
                                            y * NEXUS_V1_TITLE_MAP_WIDTH + x + 192U];
                                        uint32_t expected = index ? plane->rgba_buffer[p] :
                                            UINT32_C(0xff000000);
                                        if (index != plane->index_buffer[p] ||
                                            frame->palette[index] != expected) right_matches = 0;
                                    }
                            }
                            input.registers = registers;
                            check(right_matches, "right edge of retail MAPD matches scrolled NBG1");
                        }
                    }
                }
                check(matches, "standalone N map matches the captured unscrolled NBG1 source");
                free(frame);
                free(plane);
                free(registers);
                free(reference_vram);
                free(reference_cram);
            }
        }
    }
    {
        unsigned char *broken_mapd = (unsigned char *)malloc(0x8c74U);
        check(broken_mapd != NULL, "title MAPD regression buffer allocates");
        if (broken_mapd) {
            memcpy(broken_mapd, title_bin + 0x0e278U, 0x8c74U);
            broken_mapd[0x40U + 0x1c04U] = 0;
            broken_mapd[0x40U + 0x1c04U + 1U] = 0;
            check(nexus_v1_title_decode_mapd(
                      broken_mapd, 0x8c74U, title_cg, cg_size, &title) == 0,
                  "corrupt later title map is rejected");
            check(title.decoded_map_count == 0 &&
                      title.decoded_map_source_bound == 0 &&
                      title.decoded_map_pixels[0] == NULL,
                  "failed title decode clears earlier map allocations and metadata");
            memcpy(broken_mapd, title_bin + 0x0e278U, 0x8c74U);
            broken_mapd[0x47U] ^= 1U;
            check(nexus_v1_title_decode_mapd(
                      broken_mapd, 0x8c74U, title_cg, cg_size, &title) == 0 &&
                      !title.decoded_map_source_bound,
                  "changed but in-range title cell is rejected");
            memcpy(broken_mapd, title_bin + 0x0e278U, 0x8c74U);
            broken_mapd[0x8c73U] ^= 1U;
            check(nexus_v1_title_decode_mapd(
                      broken_mapd, 0x8c74U, title_cg, cg_size, &title) == 0 &&
                      !title.decoded_map_source_bound,
                  "changed title palette is rejected");
            check(nexus_v1_title_decode_mapd(
                      broken_mapd, 4U, title_cg, cg_size, &title) == 0 &&
                      title.decoded_map_count == 0 &&
                      title.decoded_map_pixels[0] == NULL,
                  "undersized title input clears stale decoded state");
            free(broken_mapd);
        }
    }
    check(nexus_v1_title_decode_mapd(
              title_bin + 0x0e278U, bin_size - 0x0e278U,
              title_cg, cg_size, &title) == 1,
          "retail MAPD decoder restores the source-bound title after rejection");
    title.pixels = (unsigned char *)malloc(1U);
    check(title.pixels != NULL, "title presentation sentinel allocates");
    title.width = NEXUS_V1_TITLE_MAP_WIDTH;
    title.height = NEXUS_V1_TITLE_MAP_HEIGHT;
    title.loaded = 1;
    {
        Nexus_V1_TitleRenderPlan plan;
        static const int map_start_frames[NEXUS_V1_TITLE_MAP_COUNT] = {
            0, 40, 81, 121, 161
        };
        Nexus_Framebuffer title_frame;
        size_t pixel;
        size_t nonzero = 0U;
        int map;
        int n_rendered;
        check(nexus_v1_title_build_render_plan(&title, 0, &plan) == 1 &&
                  plan.kind == NEXUS_V1_TITLE_RENDER_PLAN_TITLE_ART &&
                  plan.copy_width == NEXUS_FB_W &&
                  plan.copy_height == NEXUS_FB_H,
              "MAPD capture handoff admits the observed 320x224 title crop");
        nexus_fb_init(&title_frame);
        n_rendered = nexus_render_boot_title_frame(
            &title, &title_frame, nexus_title_boot_warning_frames());
        check(n_rendered == 1 && rendered_map_matches(
                  &title_frame, title.decoded_map_pixels[0]),
              "boot-global frame 48 renders the complete authentic N map");
        for (pixel = 0U; pixel < sizeof(title_frame.color_buffer) /
                                  sizeof(title_frame.color_buffer[0]); ++pixel) {
            if (title_frame.color_buffer[pixel] != 0U) ++nonzero;
        }
        check(nonzero > 0U,
              "native title renderer presents the real first MAPD plane");
        for (map = 1; map < NEXUS_V1_TITLE_MAP_COUNT; ++map) {
            int before_frame = nexus_title_boot_warning_frames() +
                map_start_frames[map] - 1;
            int first_frame = nexus_title_boot_warning_frames() +
                map_start_frames[map];
            check(nexus_render_boot_title_frame(
                      &title, &title_frame, before_frame) == 1 &&
                      rendered_map_matches(
                          &title_frame, title.decoded_map_pixels[map - 1]),
                  "retail title letter remains visible through its last frame");
            check(nexus_render_boot_title_frame(
                      &title, &title_frame, first_frame) == 1 &&
                      rendered_map_matches(
                          &title_frame, title.decoded_map_pixels[map]),
                  "boot-global frame selects the next complete retail MAPD letter");
        }
        check(title_frame.palette[1] != 0U && title_frame.palette[15] != 0U,
              "native title renderer uses the real MAPD BGR555 palette");
        check(title.decoded_map_palette[0] == 0x83e0U &&
              title_frame.palette[0] == UINT32_C(0xff000000),
              "transparent NBG1 dots retain the black standalone underlay");
        for (map = 1; map < 16; ++map) {
            uint16_t word = title.decoded_map_palette[map];
            uint32_t expected = 0xff000000U | ((uint32_t)(word & 31U) << 19U) |
                ((uint32_t)((word >> 5U) & 31U) << 11U) |
                ((uint32_t)((word >> 10U) & 31U) << 3U);
            check(title_frame.palette[map] == expected,
                  "title palette uses the VDP2 RGB555 channel expansion");
        }
    }
    free(title.pixels);
    title.pixels = NULL;
    nexus_title_free(&title);
    free(title_bin); free(title_cg);
    if (failures) return 1;
    puts("Nexus TITLE.BIN MAPD/TIBG real-data checks passed");
    return 0;
}
