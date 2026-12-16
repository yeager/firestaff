#include "theron_v1_scene_bat_init.h"
#include "theron_v1_scene_media_internal.h"

#include <string.h>

static bool valid_entry(const uint8_t entry[8], unsigned y_offset)
{
    unsigned tile = entry[0] | ((unsigned)entry[1] << 8u);
    unsigned x = entry[2], y = (entry[3] + y_offset) & 255u;
    unsigned width = entry[4], height = entry[5];
    return tile && width && height && x < 64u && width <= 64u - x &&
           height <= 64u && y + height <= 64u;
}

bool theron_v1_scene_bat_init_read(const uint8_t *track, size_t size,
    const char *md5, TheronV1SceneBatInitSource *out)
{
    static const uint8_t loop[] = {
        0xa0,0x10,0x44,0x36,0xf0,0x0a,0x5a,0x44,0x56,0x68,0x18,0x69,
        0x08,0xa8,0x80,0xf2
    };
    TheronV1SceneBatInitSource result;
    uint8_t code[sizeof loop], sentinel[2];
    size_t base, pc, table;
    if (!track || !md5 || !out || !size || size > 128u * 1024u * 1024u ||
        !theron_v1_track02_raw_bytes_match_md5(track, size, md5))
        return false;
    if (scene_media_jp(md5)) {
        base = 0x81800u; pc = 0xd868u; table = 0x483eu;
    } else if (!strcmp(md5, THERON_TRACK02_MD5_US_BIN) || scene_media_us_iso(md5)) {
        base = 0x82000u; pc = 0xd8a3u; table = 0x4844u;
    } else return false;
    if (!scene_media_copy_user(track, size, md5,
            base + 5u * 8192u + (pc & 8191u), code, sizeof code) ||
        memcmp(code, loop, sizeof loop) ||
        !scene_media_copy_user(track, size, md5, base + table - 0x4000u,
            &result.entries[0][0], sizeof result.entries) ||
        !scene_media_copy_user(track, size, md5,
            base + table - 0x4000u + sizeof result.entries, sentinel, 2u) ||
        sentinel[0] || sentinel[1] || !valid_entry(result.entries[0], 25u))
        return false;
    for (unsigned i = 2; i < 13u; ++i)
        if (!valid_entry(result.entries[i], 0u)) return false;
    *out = result;
    return true;
}

static void draw_entry(Theron_V1_VdcDevice *device, const uint8_t entry[8],
                       unsigned y_offset)
{
    uint16_t tile = (uint16_t)(entry[0] | ((uint16_t)entry[1] << 8u));
    unsigned x = entry[2], y = (entry[3] + y_offset) & 255u;
    for (unsigned row = 0; row < entry[5]; ++row) {
        uint16_t address = (uint16_t)((y + row) * 64u + x);
        theron_v1_vdc_device_write(device, 0, 0, NULL);
        theron_v1_vdc_device_write(device, 2, (uint8_t)address, NULL);
        theron_v1_vdc_device_write(device, 3, (uint8_t)(address >> 8u), NULL);
        theron_v1_vdc_device_write(device, 0, 2, NULL);
        for (unsigned column = 0; column < entry[4]; ++column) {
            theron_v1_vdc_device_write(device, 2, (uint8_t)tile, NULL);
            theron_v1_vdc_device_write(device, 3, (uint8_t)(tile >> 8u), NULL);
            ++tile;
        }
    }
}

bool theron_v1_scene_bat_init_main(Theron_V1_VdcDevice *device,
    const TheronV1SceneBatInitSource *source)
{
    if (!device || !source || device->dma.running ||
        (device->ports.registers[5] & 0x1800u)) return false;
    for (unsigned i = 2; i < 13u; ++i)
        if (!valid_entry(source->entries[i], 0u)) return false;
    for (unsigned i = 2; i < 13u; ++i)
        draw_entry(device, source->entries[i], 0u);
    return true;
}

static void set_register(Theron_V1_VdcDevice *device, uint8_t reg, uint16_t value)
{
    theron_v1_vdc_device_write(device, 0, reg, NULL);
    theron_v1_vdc_device_write(device, 2, (uint8_t)value, NULL);
    theron_v1_vdc_device_write(device, 3, (uint8_t)(value >> 8u), NULL);
}

bool theron_v1_scene_bat_init_start_copy(Theron_V1_VdcDevice *device)
{
    if (!device || device->dma.running || (device->ports.registers[0x0f] & 0x0cu))
        return false;
    /* $D87C..$D88E writes SOUR, DESR, LENR and selects VWR. */
    set_register(device, 0x10u, 0u);
    set_register(device, 0x11u, 0x0640u);
    set_register(device, 0x12u, 0x063fu);
    theron_v1_vdc_device_write(device, 0, 2, NULL);
    return true;
}

bool theron_v1_scene_bat_init_finish(Theron_V1_VdcDevice *device,
    const TheronV1SceneBatInitSource *source)
{
    if (!device || !source || device->dma.running ||
        (device->ports.registers[5] & 0x1800u) ||
        device->ports.registers[0x10] != 0x0640u ||
        device->ports.registers[0x11] != 0x0c80u ||
        device->ports.registers[0x12] != 0xffffu ||
        !valid_entry(source->entries[0], 25u))
        return false;
    draw_entry(device, source->entries[0], 25u);
    return true;
}
