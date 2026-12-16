/* Real-media verification for the Amiga TITL.DAT title timeline.
 * FIRESTAFF_CSB_AMIGA_TITL may be the original nested ZIP→ADF member. */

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
    uint8_t *before_final_delta;
    size_t size;
    uint16_t delta_index;
    uint64_t frame_hash = UINT64_C(1469598103934665603);
    size_t pixel_index;

    if (!check_clipped_literal()) {
        fputs("FAIL: F0466 clipped literal order or destination boundary\n", stderr);
        return 1;
    }
    if (!path || !*path) {
        puts("skip: FIRESTAFF_CSB_AMIGA_TITL is not set");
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
    if (!asset_read_virtual_path_alloc(path, &data, &size) ||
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
        frame.source_bytes_consumed != 254u ||
        pixels[89u * 320u + 186u] != 7u) {
        free(pixels);
        free(data);
        fprintf(stderr, "FAIL: cannot decode real Amiga TITL.DAT EN frame (%u x %u, %zu bytes, %zu pixels)\n",
                (unsigned)frame.width, (unsigned)frame.height,
                frame.source_bytes_consumed, frame.decoded_pixel_count);
        return 1;
    }
    /* The first thirty DL records have complete source-backed command streams.
     * The final record's source read continues beyond the on-disk FTL item and
     * deliberately remains fail-closed until that allocation boundary is
     * independently proven. ReDMCSB ANIM.C F1205 / EXPAND.C F0466. */
    for (delta_index = 0u; delta_index < 30u; ++delta_index) {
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
    if (pixels[0] != 12u || pixels[28666u] != 11u ||
        pixels[100u * 320u + 160u] != 1u ||
        frame_hash != UINT64_C(0xeed602e590f79a0e)) {
        free(pixels);
        free(data);
        fputs("FAIL: unexpected real Amiga TITL.DAT DL pixels\n", stderr);
        return 1;
    }
    before_final_delta = (uint8_t *)malloc(320u * 200u);
    if (!before_final_delta) {
        free(pixels);
        free(data);
        fputs("FAIL: cannot reserve final DL comparison frame\n", stderr);
        return 1;
    }
    memcpy(before_final_delta, pixels, 320u * 200u);
    if (csb_v1_amiga_titl_dat_apply_delta(
            data, size, 30u, pixels, 320u * 200u, &delta) ||
        memcmp(before_final_delta, pixels, 320u * 200u) != 0) {
        free(before_final_delta);
        free(pixels);
        free(data);
        fputs("FAIL: incomplete final Amiga TITL.DAT DL was not fail-closed\n", stderr);
        return 1;
    }
    free(before_final_delta);
    free(pixels);
    free(data);
    puts("ok: real Amiga TITL.DAT has 32 title frames over 606 VBL");
    return 0;
}
