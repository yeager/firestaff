/* Real-media verification for the Amiga TITL.DAT title timeline.
 * FIRESTAFF_CSB_AMIGA_TITL may be the original nested ZIP→ADF member. */

#include "csb_test_media_fixture.h"
#include "asset_find_by_hash.h"
#include "csb_v1_amiga_titl_dat.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* F0466 stops at the bitmap boundary even in the middle of a packed
 * literal. The encoded count, rather than the clipped count, determines
 * whether the command's low nibble is a leading pixel. */
static int check_clipped_literal(void)
{
    static const uint8_t stream[] = {
        0x01, 0x40, 0x00, 0xc8, /* 320 x 200 */
        0xc1, 0xf9, 0xfe,       /* 63999 pixels of colour 1 */
        0x95, 0x01, 0xab        /* two literals, only high nibble fits */
    };
    uint8_t *pixels = (uint8_t *)malloc(64001u);
    int ok;
    if (!pixels) return 0;
    memset(pixels, 0, 64001u);
    pixels[64000u] = 0x7eu;
    ok = csb_v1_amiga_grf1_decode_base(stream, sizeof(stream), pixels,
                                       64000u, NULL) &&
         pixels[63998u] == 1u && pixels[63999u] == 10u &&
         pixels[64000u] == 0x7eu;
    memset(pixels, 0, 64000u);
    ok = ok && csb_v1_amiga_grf1_apply_delta(stream, sizeof(stream), pixels,
                                             64000u, NULL) &&
         pixels[63998u] == 1u && pixels[63999u] == 10u &&
         pixels[64000u] == 0x7eu;
    free(pixels);
    return ok;
}

/* F0466 copy-from-previous-row emits the low-nibble colour after
 * the copied run. Transparent A? advances retain the existing DL bitmap.
 * ReDMCSB EXPAND.C F0466, copy paths 10DE2/10E0A and F10EF2. */
static int check_copy_and_transparency(void)
{
    static const uint8_t stream[] = {
        0x01, 0x40, 0x00, 0xc8, /* 320 x 200 */
        0x01, 0x02, 0xc3, 0x01, 0x3d, /* first row: 1, 2, then 318 x 3 */
        0xba, 0x02,             /* copy 3 pixels, then colour 10 */
        0xa1,                   /* leave 2 pixels unchanged */
        0xc4, 0xf8, 0xb9        /* fill remaining 63674 pixels */
    };
    uint8_t *pixels = (uint8_t *)malloc(64000u);
    int ok;
    if (!pixels) return 0;
    memset(pixels, 7, 64000u);
    ok = csb_v1_amiga_grf1_apply_delta(stream, sizeof(stream), pixels,
                                      64000u, NULL) &&
         pixels[320] == 1u && pixels[321] == 2u &&
         pixels[322] == 3u && pixels[323] == 10u &&
         pixels[324] == 7u && pixels[325] == 7u &&
         pixels[326] == 4u && pixels[63999] == 4u;
    free(pixels);
    return ok;
}

int main(void)
{
    const char *path = getenv("FIRESTAFF_CSB_AMIGA_TITL");
    char md5[33];
    CSB_V1_AmigaTitlPalette palette;
    CSB_V1_AmigaTitlDeltaReceipt delta;
    CSB_V1_AmigaTitlFrameReceipt frame;
    CSB_V1_AmigaTitlSchedule schedule;
    uint8_t *data;
    uint8_t *pixels;
    size_t size;
    uint16_t delta_index;
    uint64_t frame_hash = UINT64_C(1469598103934665603);
    size_t pixel_index;

    if (!check_copy_and_transparency()) {
        fputs("FAIL: F0466 previous-row copy or transparent pixels\n", stderr);
        return 1;
    }
    if (!check_clipped_literal()) {
        fputs("FAIL: F0466 clipped literal order or destination boundary\n", stderr);
        return 1;
    }
    if (!csb_test_media_container_present(path)) {
        puts("skip: FIRESTAFF_CSB_AMIGA_TITL original media is unavailable");
        return 77;
    }
    /* Greatstone's CSB Amiga 3.1 catalogue identifies this exact TITL.DAT
     * member.  Do not let a same-shaped fixture or a renamed title stream
     * turn this real-media regression into a synthetic-data proof. */
    if (!asset_file_md5_hex(path, md5) ||
        strcmp(md5, "5b590ea3a6f5eed513b5678b01468ee4") != 0) {
        fputs("FAIL: FIRESTAFF_CSB_AMIGA_TITL is not the original Amiga TITL.DAT\n",
              stderr);
        return 1;
    }
    if (!(strstr(path, "::") ? asset_read_virtual_path_alloc(path, &data, &size)
                             : asset_read_path_alloc(path, &data, &size)) ||
        csb_v1_amiga_titl_dat_decode(data, size, &schedule) != 0 ||
        csb_v1_amiga_titl_dat_decode_palette(data, size, &palette) != 0) {
        free(data);
        fputs("FAIL: cannot decode real Amiga TITL.DAT\n", stderr);
        return 1;
    }
    if (schedule.width != 320u || schedule.height != 200u ||
        schedule.bit_depth != 4u || schedule.delta_count != 31u ||
        schedule.initial_duration_vbl != 126u ||
        schedule.delta_durations_vbl[9] != 18u ||
        schedule.delta_durations_vbl[25] != 12u ||
        schedule.delta_durations_vbl[30] != 282u ||
        schedule.total_duration_vbl != 606u) {
        fputs("FAIL: unexpected Amiga TITL.DAT schedule\n", stderr);
        return 1;
    }
    if (palette.color_count != 16u || palette.rgb4[0][0] != 0u ||
        palette.rgb4[0][1] != 0u || palette.rgb4[0][2] != 0u ||
        palette.rgb4[1][0] != 15u || palette.rgb4[1][1] != 0u ||
        palette.rgb4[1][2] != 0u) {
        fputs("FAIL: unexpected Amiga TITL.DAT palette\n", stderr);
        return 1;
    }
    pixels = (uint8_t *)malloc(320u * 200u);
    if (!pixels || !csb_v1_amiga_titl_dat_decode_initial_frame(
            data, size, pixels, 320u * 200u, &frame) ||
        frame.width != 320u || frame.height != 200u ||
        frame.decoded_pixel_count != 320u * 200u ||
        frame.source_bytes_consumed != 247u ||
        pixels[89u * 320u + 186u] != 7u) {
        free(pixels);
        free(data);
        fprintf(stderr, "FAIL: cannot decode real Amiga TITL.DAT EN frame (%u x %u, %zu bytes, %zu pixels)\n",
                (unsigned)frame.width, (unsigned)frame.height,
                frame.source_bytes_consumed, frame.decoded_pixel_count);
        return 1;
    }
    /* F1205 expands all 31 DL records against the previous frame. F0466
     * consumes through the record boundary where required, within the file. */
    for (delta_index = 0u; delta_index < 31u; ++delta_index) {
        if (!csb_v1_amiga_titl_dat_apply_delta(
                data, size, delta_index, pixels, 320u * 200u, &delta) ||
            delta.width != 320u || delta.height != 200u ||
            delta.delta_index != delta_index || delta.duration_vbl == 0u ||
            delta.decoded_pixel_count != 320u * 200u) {
            free(pixels);
            free(data);
            fputs("FAIL: cannot apply real Amiga TITL.DAT DL frame\n", stderr);
            return 1;
        }
    }
    for (pixel_index = 0u; pixel_index < 320u * 200u; ++pixel_index) {
        frame_hash ^= pixels[pixel_index];
        frame_hash *= UINT64_C(1099511628211);
    }
    if (pixels[0] != 12u || pixels[28666u] != 1u ||
        pixels[100u * 320u + 160u] != 9u ||
        frame_hash != UINT64_C(0x52a7cf9f546fa842)) {
        free(pixels);
        free(data);
        fputs("FAIL: unexpected real Amiga TITL.DAT DL pixels\n", stderr);
        return 1;
    }
    free(pixels);
    free(data);
    puts("ok: real Amiga TITL.DAT has 32 title frames over 606 VBL");
    return 0;
}
