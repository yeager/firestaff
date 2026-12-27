#include "csb_v22_fmtowns_material.h"
#include "csb_v1_fmtowns_graphics_dat.h"

#include <string.h>

int csb_v22_fmtowns_base_palette_rgb6(const uint8_t *executable,
                                        size_t executable_size, int light,
                                        uint8_t output[256][3])
{
    static const uint8_t light0[17u * 4u] = {
        /* ReDMCSB VIDEODRV.C G8151; same source signature as
         * csb_v1_fmtowns_game_bind_dungeon_palettes(). */
        0x10,0x00,0x00,0x00, 0x11,0x1b,0x1b,0x1b,
        0x12,0x24,0x24,0x24, 0x13,0x1b,0x09,0x00,
        0x14,0x00,0x36,0x36, 0x15,0x24,0x12,0x00,
        0x16,0x00,0x24,0x00, 0x17,0x00,0x36,0x00,
        0x18,0x3f,0x00,0x00, 0x19,0x3f,0x2d,0x00,
        0x1a,0x36,0x24,0x1b, 0x1b,0x3f,0x3f,0x00,
        0x1c,0x12,0x12,0x12, 0x1d,0x2d,0x2d,0x2d,
        0x1e,0x00,0x00,0x3f, 0x1f,0x3f,0x3f,0x3f,
        0xff,0x00,0x00,0x00
    };
    enum { ROW_BYTES = 17 * 4, CORPUS_BYTES = 6 * ROW_BYTES };
    size_t offset;
    if (!executable || !output || light < 0 || light >= 6 ||
        executable_size < CORPUS_BYTES || executable_size > 16u * 1024u * 1024u)
        return 0;
    for (offset = 0; offset <= executable_size - CORPUS_BYTES; ++offset) {
        int row, color;
        if (memcmp(executable + offset, light0, sizeof(light0)) != 0)
            continue;
        for (row = 0; row < 6; ++row) {
            const uint8_t *bytes = executable + offset + row * ROW_BYTES;
            for (color = 0; color < 16; ++color) {
                uint8_t index = (uint8_t)(0x10 + color);
                if (row == 3 && color == 7) index = 0x18;
                if (bytes[color * 4] != index ||
                    bytes[color * 4 + 1] > 63 ||
                    bytes[color * 4 + 2] > 63 ||
                    bytes[color * 4 + 3] > 63) break;
            }
            if (color != 16 || bytes[64] != 0xff || bytes[65] ||
                bytes[66] || bytes[67]) break;
        }
        if (row == 6) {
            const uint8_t *bytes = executable + offset + light * ROW_BYTES;
            memset(output, 0, 256u * 3u);
            for (color = 0; color < 16; ++color) {
                /* ReDMCSB VIDEODRV.C G8154_LIGHT3:342-343 writes
                 * register 0x18 twice and omits 0x17. F0694 applies
                 * entries in order, so the final 0x18 entry wins. This
                 * standalone base row leaves unwritten registers zero;
                 * the live M11 F0097 path retains their prior values. */
                unsigned index = bytes[color * 4] - 0x10u;
                memcpy(output[index], bytes + color * 4 + 1, 3u);
            }
            return 1;
        }
    }
    return 0;
}

int csb_v22_fmtowns_material_from_graphics(
    const uint8_t *graphics, size_t graphics_size, CSB_V22_F31Surface surface,
    const uint8_t palette_rgb6[256][3], CSB_V22_MaterialPixel *output,
    size_t output_count, int *out_width, int *out_height)
{
    static const uint16_t items[] = {78u, 79u, 97u, 248u, 55u, 61u, 76u, 248u,
                                     251u, 254u, 257u, 251u, 254u, 257u};
    uint8_t indexed[224u * 136u];
    CSB_V1_FmtownsItemDecodeReceipt receipt;
    size_t count;
    if (!graphics || !palette_rgb6 || !output || !out_width || !out_height ||
        (int)surface < 0 || (int)surface >= (int)(sizeof(items) / sizeof(items[0])) ||
        !csb_v1_fmtowns_graphics_probe(graphics, graphics_size) ||
        !csb_v1_fmtowns_graphics_decode_item(graphics, graphics_size,
                                              items[surface], indexed,
                                              sizeof(indexed), &receipt))
        return 0;
    count = (size_t)receipt.width * receipt.height;
    if (count > output_count || count > sizeof(indexed) ||
        !csb_v22_material_from_indexed(indexed, receipt.width,
                                        receipt.height, palette_rgb6,
                                        output, output_count)) return 0;
    *out_width = receipt.width;
    *out_height = receipt.height;
    return 1;
}
