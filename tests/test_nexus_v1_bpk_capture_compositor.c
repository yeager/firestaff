#include "nexus_v1_bpk_capture_compositor.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void wb32(uint8_t *p, uint32_t value)
{
    p[0] = (uint8_t)(value >> 24U);
    p[1] = (uint8_t)(value >> 16U);
    p[2] = (uint8_t)(value >> 8U);
    p[3] = (uint8_t)value;
}

static void make_archive(uint8_t *data, size_t size)
{
    uint32_t entry = 64U;
    uint32_t palt = (uint32_t)(size - 524U);
    uint32_t i;

    memset(data, 0, size);
    memcpy(data, "BPPK", 4);
    wb32(data + 4, (uint32_t)size);
    memcpy(data + 12, "BMPD", 4);
    wb32(data + 16, (uint32_t)(size - 20U));
    wb32(data + 20, 1U);
    wb32(data + 24, entry);
    data[entry + 12] = 0;
    data[entry + 13] = 2;
    data[entry + 15] = 2;
    data[entry + 19] = NEXUS_V1_BPK_MODE_8BPP;
    data[entry + 20] = 1;
    data[entry + 21] = 2;
    data[entry + 22] = 3;
    data[entry + 23] = 0;
    memcpy(data + palt, "PALT", 4);
    wb32(data + palt + 4, 524U);
    wb32(data + palt + 8, 256U);
    for (i = 0; i < 256U; ++i) {
        data[palt + 12U + i * 2U] = (uint8_t)(i >> 8U);
        data[palt + 13U + i * 2U] = (uint8_t)i;
    }
}

static int verify_retail_load_base(void)
{
    const char *path = getenv("FIRESTAFF_NEXUS_MENU_BPK_FILE");
    const char *capture_path = getenv("FIRESTAFF_NEXUS_LOAD_VRAM_FILE");
    uint8_t archive[89060], plane[320 * 224];
    uint64_t hash = UINT64_C(14695981039346656037);
    FILE *file;
    size_t i;
    int x, y;
    if (!path || !*path) return 1;
    file = fopen(path, "rb");
    if (!file) return 0;
    i = fread(archive, 1, sizeof(archive), file);
    if (i != sizeof(archive) || fgetc(file) != EOF) {
        fclose(file);
        return 0;
    }
    fclose(file);
    memset(plane, 0x7f, sizeof(plane));
    if (nexus_v1_bpk_load_panel_base(archive, sizeof(archive),
                                     plane, sizeof(plane) - 1)) return 0;
    for (i = 0; i < sizeof(plane); ++i) if (plane[i] != 0x7f) return 0;
    memset(plane, 0, sizeof(plane));
    if (!nexus_v1_bpk_load_panel_base(archive, sizeof(archive),
                                      plane, sizeof(plane))) return 0;
    /* Independent Python PRS3 decoder and trace-joined source offsets. */
    for (i = 0; i < sizeof(plane); ++i) {
        hash ^= plane[i];
        hash *= UINT64_C(1099511628211);
    }
    if (hash != UINT64_C(0x011e208fd34ae809)) return 0;
    if (capture_path && *capture_path) {
        uint8_t row[512];
        size_t under_heading = 0;
        file = fopen(capture_path, "rb");
        if (!file) return 0;
        for (y = 0; y < 224; ++y) {
            if (fread(row, 1, sizeof(row), file) != sizeof(row)) {
                fclose(file);
                return 0;
            }
            for (x = 0; x < 320; ++x) {
                uint8_t value = plane[y * 320 + x];
                if (value && value != row[x]) {
                    if (y >= 30 && y < 42 && x >= 111 && x < 183)
                        ++under_heading;
                    else {
                        fclose(file);
                        return 0;
                    }
                }
            }
        }
        fclose(file);
        if (under_heading != 299U) return 0;
    }
    memset(plane, 0x7f, sizeof(plane));
    archive[100] ^= 1U;
    if (nexus_v1_bpk_load_panel_base(archive, sizeof(archive),
                                     plane, sizeof(plane))) return 0;
    for (i = 0; i < sizeof(plane); ++i) if (plane[i] != 0x7f) return 0;
    return 1;
}

static int verify_prs3_length_bounds(void)
{
    uint8_t archive[64U + 20U + 12U + 4U + 5U + 524U];
    uint8_t output[4];
    Nexus_V1_BpkSurfaceEntry surface;
    size_t written = 0;
    make_archive(archive, sizeof(archive));
    memcpy(archive + 84, "PRS3", 4);
    wb32(archive + 88, 1U);
    wb32(archive + 92, 4U);
    wb32(archive + 96, 5U);
    archive[100] = 0x0f;
    archive[101] = 1;
    archive[102] = 2;
    archive[103] = 3;
    archive[104] = 4;
    if (nexus_v1_bpk_archive_decode_surface(archive, sizeof(archive), 0,
            output, sizeof(output), &surface, &written) != NEXUS_V1_BPK_DECODE_OK ||
        written != 4 || memcmp(output, archive + 101, 4) != 0)
        return 0;
    wb32(archive + 96, UINT32_C(0x80000000));
    return nexus_v1_bpk_archive_decode_surface(archive, sizeof(archive), 0,
               output, sizeof(output), &surface, &written) ==
               NEXUS_V1_BPK_DECODE_ERR_STREAM && written == 0;
}

int main(void)
{
    uint8_t archive[64U + 24U + 524U];
    uint8_t pixels[4] = {1, 2, 3, 0};
    uint8_t palette[512];
    Nexus_V1_BpkCaptureSurfaceInput input;
    Nexus_V1_BpkCaptureSurfaceReceipt receipt;
    Nexus_Framebuffer framebuffer;
    uint32_t i;

    make_archive(archive, sizeof(archive));
    for (i = 0; i < 256U; ++i) {
        palette[i * 2U] = (uint8_t)(i >> 8U);
        palette[i * 2U + 1U] = (uint8_t)i;
    }
    memset(&input, 0, sizeof(input));
    input.archive = archive;
    input.archive_size = sizeof(archive);
    input.entry_index = 0U;
    input.capture_pixels = pixels;
    input.capture_pixels_size = sizeof(pixels);
    input.capture_width = 2;
    input.capture_height = 2;
    input.capture_stride = 2;
    input.capture_palette = palette;
    input.capture_palette_size = sizeof(palette);
    input.destination_x = 4;
    input.destination_y = 5;
    input.bpk_hash_verified = 1;
    input.original_saturn_capture_verified = 1;
    input.transparent_index_zero_verified = 1;

    nexus_fb_init(&framebuffer);
    if (!nexus_v1_bpk_capture_surface(&framebuffer, &input, &receipt) ||
        !receipt.valid || !receipt.capture_only ||
        !receipt.prs3_pixel_join_verified ||
        !receipt.palt_cram_join_verified ||
        !receipt.explicit_placement_verified ||
        receipt.menu_semantics_proven || receipt.vdp2_layer_owner_proven ||
        receipt.renderer_permitted ||
        receipt.written_pixels != 3 || framebuffer.color_buffer[5 * 320 + 4] != 1) {
        fprintf(stderr, "FAIL: exact BPK capture surface replay\n");
        return 1;
    }

    input.original_saturn_capture_verified = 0;
    if (nexus_v1_bpk_capture_surface(&framebuffer, &input, &receipt) != 0 ||
        receipt.valid) {
        fprintf(stderr, "FAIL: unauthenticated BPK capture was admitted\n");
        return 1;
    }
    input.original_saturn_capture_verified = 1;
    pixels[1] = 0x7f;
    if (nexus_v1_bpk_capture_surface(&framebuffer, &input, &receipt) != 0 ||
        receipt.valid) {
        fprintf(stderr, "FAIL: mismatched BPK crop was admitted\n");
        return 1;
    }
    if (!verify_prs3_length_bounds()) {
        fprintf(stderr, "FAIL: PRS3 length bounds\n");
        return 1;
    }
    if (!verify_retail_load_base()) {
        fprintf(stderr, "FAIL: authentic Load-panel base\n");
        return 1;
    }
    puts("test_nexus_v1_bpk_capture_compositor: PASS");
    return 0;
}
