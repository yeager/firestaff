#include "theron_v1_scene_intervening_glyph.h"
#include "theron_v1_rect_vdc.h"

bool theron_v1_scene_intervening_glyph_to_vdc(Theron_V1_VdcDevice *device,
    TheronV1SceneCommandRegion region,
    const TheronV1SceneInterveningCommand *command,
    const TheronV1CompactFont *font, const uint8_t (*surfaces)[8],
    size_t surface_count)
{
    TheronV1RectSurface surface;
    if (!device || !command || !font || !font->ready || !surfaces ||
        surface_count <= 8u || command->kind != THERON_SCENE_COMMAND_5E3A ||
        command->length != 4u || command->inline_bytes[1] != 0x0cu ||
        (region != THERON_SCENE_COMMAND_JP && region != THERON_SCENE_COMMAND_US) ||
        (device->ports.registers[5] & 0x1800u) ||
        !theron_v1_rect_surface_decode(surfaces[8], &surface))
        return false;
    const unsigned pointer = command->inline_bytes[2] |
                             ((unsigned)command->inline_bytes[3] << 8);
    const unsigned x = command->inline_bytes[0], y = 0x0c;
    const unsigned glyph = command->pointed_value;
    if (pointer != (region == THERON_SCENE_COMMAND_JP ? 0xc85bu : 0xc869u) ||
        x < 0x0fu || (x - 0x0fu) % 14u || (x - 0x0fu) / 14u >= 6u ||
        glyph < 0x60u || glyph > 0x77u ||
        (glyph - 0x60u) % 6u != (x - 0x0fu) / 14u ||
        x + 6u > surface.row_stride_words / 2u)
        return false;
    for (unsigned row = 0; row < 6u; ++row)
        if (font->rows[glyph][row] & 3u) return false;
    size_t last = (size_t)surface.base_word +
        ((y + 5u) / 8u) * (size_t)surface.row_stride_words +
        ((x + 5u) / 8u) * 16u + 15u;
    if (last >= THERON_V1_VDC_VRAM_WORDS) return false;

    /* $71:A2B6/$A357/$A33E: the first six bits of each font row
     * replace the six-pixel span. $09=$80 selects foreground plane 3.
     * Each tile is read and written in full, in row-major tile order. */
    for (unsigned ty = y / 8u; ty <= (y + 5u) / 8u; ++ty) {
        for (unsigned tx = x / 8u; tx <= (x + 5u) / 8u; ++tx) {
            uint16_t tile[16];
            size_t base = (size_t)surface.base_word +
                ty * (size_t)surface.row_stride_words + tx * 16u;
            for (unsigned i = 0; i < 16u; ++i)
                tile[i] = (uint16_t)device->vram[2u * (base + i)] |
                    ((uint16_t)device->vram[2u * (base + i) + 1u] << 8);
            for (unsigned row = 0; row < 6u; ++row) {
                unsigned py = y + row;
                if (py / 8u != ty) continue;
                for (unsigned col = 0; col < 6u; ++col) {
                    unsigned px = x + col;
                    if (px / 8u != tx) continue;
                    bool foreground = (font->rows[glyph][row] & (0x80u >> col)) != 0;
                    for (unsigned plane = 0; plane < 4u; ++plane) {
                        unsigned word = (py & 7u) + (plane >= 2u ? 8u : 0u);
                        uint16_t mask = (uint16_t)((0x80u >> (px & 7u)) <<
                                                   ((plane & 1u) * 8u));
                        tile[word] &= (uint16_t)~mask;
                        if (plane == 3u && foreground) tile[word] |= mask;
                    }
                }
            }
            theron_v1_vdc_device_write(device, 0, 0, NULL);
            theron_v1_vdc_device_write(device, 2, (uint8_t)base, NULL);
            theron_v1_vdc_device_write(device, 3, (uint8_t)(base >> 8), NULL);
            theron_v1_vdc_device_write(device, 0, 2, NULL);
            for (unsigned i = 0; i < 16u; ++i) {
                theron_v1_vdc_device_write(device, 2, (uint8_t)tile[i], NULL);
                theron_v1_vdc_device_write(device, 3, (uint8_t)(tile[i] >> 8), NULL);
            }
        }
    }
    return true;
}
