#include "theron_v1_scene_ground_plain.h"
#include "theron_v1_scene_media_internal.h"
#include "theron_v1_bitmap_lookup_flow.h"

#define PLAIN_TAG UINT32_C(0x47504c31)

static const uint8_t code_c6ec[] = {
    0x03,0x01,0xa5,0x21,0x18,0x65,0x92,0xa6,0x22,0x8d,0x02,0x00,
    0x8e,0x03,0x00,0x03,0x00,0x8d,0x02,0x00,0x8e,0x03,0x00,0x03,
    0x02,0x18,0x69,0x08,0x85,0x99,0x86,0x9a,0x82,0x0f,0x9b,0x07,
    0x20,0xa5,0xc5,0x82,0x4c,0x99,0xc7,0x4c,0x56,0xc9,0xa5,
};

static const uint8_t code_c956[] = {
    0x82,0xb4,0x62,0xb9,0x00,0xa0,0x8d,0x02,0x00,0xb4,0x6a,0xb9,
    0x00,0xa0,0x8d,0x03,0x00,0xe8,0xe0,0x08,0xd0,0xeb,0x82,0xb4,
    0x72,0xb9,0x00,0xa0,0x8d,0x02,0x00,0xb4,0x7a,0xb9,0x00,0xa0,
    0x8d,0x03,0x00,0xe8,0xe0,0x08,0xd0,0xeb,0x4c,0x1a,0xc7,
};

bool theron_v1_scene_ground_plain_read(const uint8_t *track, size_t size,
    const char *md5, TheronV1SceneGroundPlainSource *out)
{
    uint8_t bytes[sizeof code_c6ec];
    if (!out || !md5 || strlen(md5) != 32u ||
        !theron_v1_track02_raw_bytes_match_md5(track, size, md5)) return false;
    bool jp = scene_media_jp(md5);
    bool us = !strcmp(md5, THERON_TRACK02_MD5_US_BIN) ||
              !strcmp(md5, THERON_TRACK02_MD5_US_ISO);
    if (!jp && !us) return false;
    size_t base = (jp ? 0x81800u : 0x82000u) + 8192u;
    if (!scene_media_copy_user(track, size, md5, base + 0x6ecu,
                               bytes, sizeof code_c6ec) ||
        memcmp(bytes, code_c6ec, sizeof code_c6ec) ||
        !scene_media_copy_user(track, size, md5, base + 0x956u,
                               bytes, sizeof code_c956) ||
        memcmp(bytes, code_c956, sizeof code_c956)) return false;
    *out = (TheronV1SceneGroundPlainSource){.tag = PLAIN_TAG};
    return true;
}

typedef struct {
    uint8_t *zp;
    const uint8_t *window;
} PlainBus;

static uint8_t plain_read(void *context, uint16_t address)
{
    const PlainBus *bus = context;
    if (address >= 0x2000u && address <= 0x20ffu) return bus->zp[address & 255u];
    if (address >= 0xa000u && address <= 0xa0ffu) return bus->window[address & 255u];
    return 0;
}

static void plain_write(void *context, uint16_t address, uint8_t value)
{
    PlainBus *bus = context;
    if (address >= 0x2000u && address <= 0x20ffu) bus->zp[address & 255u] = value;
}

bool theron_v1_scene_ground_plain_execute(
    const TheronV1SceneGroundPlainSource *source,
    uint8_t *zp, size_t zp_size, const uint8_t *window, size_t window_size,
    uint8_t cpu_status, Theron_V1_VdcDevice *device,
    TheronV1SceneGroundPlainResult *out)
{
    if (!source || source->tag != PLAIN_TAG || !zp || zp_size < 256u ||
        !window || window_size < 256u || !device || !out ||
        device->ports.selected >= THERON_V1_VDC_REGISTER_COUNT ||
        (cpu_status & 0x08u) || zp[0x92] || (zp[0x9b] & 1u)) return false;
    PlainBus context = {zp, window};
    TheronV1BitmapBlockBus bus = {&context, plain_read, plain_write, NULL};
    if (!theron_v1_bitmap_lookup_plain(device, &bus, false)) return false;
    uint8_t y = zp[0x81];
    *out = (TheronV1SceneGroundPlainResult){.next_pc = 0xc71a,
        .x = 8, .y = y, .a = window[y], .vwr_writes = 16};
    return true;
}
