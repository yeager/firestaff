#include "theron_v1_scene_bat.h"

typedef struct {
    uint16_t tile;
    uint8_t x, y, width, height;
} BatSurface;

static bool decode(const TheronV1SceneSurfaces *surfaces, unsigned index,
                   unsigned y_offset, unsigned palette, BatSurface *out)
{
    const uint8_t *header = surfaces->entries[index - 1u] + 4u;
    const uint8_t *entry = surfaces->entries[index];
    unsigned width = entry[0], height = entry[1], x = header[2];
    unsigned y = (header[3] + y_offset) & 255u;
    if (!width || !height || x >= 64u || width > 64u - x || height > 64u)
        return false;
    out->tile = (uint16_t)(((unsigned)header[0] | ((unsigned)header[1] << 8u))
                           & 0x0fffu);
    out->tile |= (uint16_t)(palette << 12u);
    out->x = (uint8_t)x;
    out->y = (uint8_t)y;
    out->width = (uint8_t)width;
    out->height = (uint8_t)height;
    return true;
}

static void draw(Theron_V1_VdcDevice *device, const BatSurface *surface)
{
    uint16_t tile = surface->tile;
    for (unsigned row = 0; row < surface->height; ++row) {
        /* $D8CD converts the encoded destination to a 64-word BAT row.
         * $D900 increments its high byte before the next row. */
        unsigned y = ((unsigned)surface->y + row) & 255u;
        uint16_t address = (uint16_t)(y * 64u + surface->x);
        theron_v1_vdc_device_write(device, 0, 0, NULL);
        theron_v1_vdc_device_write(device, 2, (uint8_t)address, NULL);
        theron_v1_vdc_device_write(device, 3, (uint8_t)(address >> 8u), NULL);
        theron_v1_vdc_device_write(device, 0, 2, NULL);
        for (unsigned column = 0; column < surface->width; ++column) {
            theron_v1_vdc_device_write(device, 2, (uint8_t)tile, NULL);
            theron_v1_vdc_device_write(device, 3, (uint8_t)(tile >> 8u), NULL);
            ++tile;
        }
    }
}

bool theron_v1_scene_bat_pair_to_vdc(Theron_V1_VdcDevice *device,
    const TheronV1SceneSurfaces *surfaces, uint8_t index, uint8_t palette)
{
    BatSurface first, second;
    if (!device || !surfaces || index < 3u || index > 9u || palette > 15u ||
        (device->ports.registers[5] & 0x1800u) ||
        !decode(surfaces, index, 0, palette, &first) ||
        !decode(surfaces, (unsigned)index + 1u, 25u, palette, &second))
        return false;
    draw(device, &first);
    draw(device, &second);
    return true;
}
