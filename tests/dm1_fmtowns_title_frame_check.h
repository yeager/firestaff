#ifndef DM1_FMTOWNS_TITLE_FRAME_CHECK_H
#define DM1_FMTOWNS_TITLE_FRAME_CHECK_H

#include "dm1_v1_fmtowns_startup.h"
#include "dm1_v1_fmtowns_pic_library.h"
#include "dm1_v1_fmtowns_title.h"
#include <string.h>

/* Compare the live title compositor against the original packed picture.
 * The program receipt supplies the palette and the source coordinates. */
static int check_title_frames(const uint8_t *graphics, size_t size,
                              const DM1_V1_FmtownsStartupReceipt *startup)
{
    static uint8_t packed[320u * 200u / 2u], pixels[320u * 200u];
    static uint8_t frame[320u * 200u], expected[320u * 200u];
    dm1_v1_fmtowns_pic_library_view_t library;
    dm1_v1_fmtowns_pic_library_gfx_header_t header;
    const uint8_t *span = NULL;
    uint16_t span_size = 0u;
    size_t written = 0u, consumed = 0u;
    unsigned waits = 0u, elapsed = 0u;
    if (dm1_v1_fmtowns_pic_library_open_pc34(graphics, size, &library) !=
            DM1_V1_FMTOWNS_PIC_LIB_OK ||
        dm1_v1_fmtowns_pic_library_asset_bytes_pc34(&library,
            startup->game_title_graphic_index, &span, &span_size) !=
            DM1_V1_FMTOWNS_PIC_LIB_OK ||
        dm1_v1_fmtowns_pic_library_decode_asset_pc34(span, span_size, packed,
            sizeof(packed), &written, &consumed, &header) !=
            DM1_V1_FMTOWNS_PIC_LIB_OK ||
        header.width_pixels != 320u || header.height_pixels != 200u ||
        header.row_bytes != 160u || written != sizeof(packed) ||
        consumed != span_size) return 0;
    for (size_t i = 0; i < sizeof(pixels); ++i) {
        uint8_t byte = packed[i / 2u];
        pixels[i] = (uint8_t)((i & 1u) ? byte & 15u : byte >> 4);
    }
    for (unsigned f = 0; f <= DM1_FMTOWNS_TITLE_FINAL_FRAME; ++f) {
        uint8_t palette[16][3];
        const uint8_t (*source_palette)[3] =
            f == 0 ? startup->game_title_presents_palette_rgb6 :
            f == DM1_FMTOWNS_TITLE_FINAL_FRAME
                ? startup->game_title_master_palette_rgb6 :
                  startup->game_title_zoom_palette_rgb6;
        if (!dm1_v1_fmtowns_title_compose_frame(startup, pixels, 320u, 200u,
                f, frame, sizeof(frame)) ||
            !dm1_v1_fmtowns_title_palette_for_frame(startup, f, palette) ||
            memcmp(palette, source_palette, sizeof(palette))) return 0;
        memset(expected, 0, sizeof(expected));
        memcpy(expected + 90u * 320u,
               pixels + (size_t)startup->game_title_presents_source_y * 320u,
               16u * 320u);
        if (f > 0u && f < DM1_FMTOWNS_TITLE_FINAL_FRAME) {
            unsigned w = 48u + (f - 1u) * 16u;
            unsigned h = 12u + (f - 1u) * 4u;
            unsigned dx = (320u - w) / 2u, dy = 40u + (80u - h) / 2u;
            unsigned xs = (320u << 6) / w, ys = (80u << 6) / h;
            for (unsigned y = 0; y < h; ++y)
                for (unsigned x = 0; x < w; ++x)
                    expected[(dy + y) * 320u + dx + x] =
                        pixels[(((ys >> 1) + y * ys) >> 6) * 320u +
                               (((xs >> 1) + x * xs) >> 6)];
        } else if (f == DM1_FMTOWNS_TITLE_FINAL_FRAME) {
            memcpy(expected + 118u * 320u,
                pixels + (size_t)startup->game_title_master_source_y * 320u,
                57u * 320u);
        }
        if (memcmp(frame, expected, sizeof(frame))) return 0;
        waits += dm1_v1_fmtowns_title_frame_wait_vblanks(f);
    }
    for (unsigned i = 1u; i <= waits; ++i)
        elapsed += dm1_v1_fmtowns_title_vblank_delay_ms(i);
    return waits == 18u && elapsed == 300u;
}

#endif
