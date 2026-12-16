#include "theron_v1_scene_ground_plain.h"
#include "theron_v1_scene_media_internal.h"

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

static void port(Theron_V1_VdcDevice *device, uint8_t address, uint8_t value)
{
    (void)theron_v1_vdc_device_write(device, address, value, NULL);
}

static void set_address(Theron_V1_VdcDevice *device, uint8_t reg,
                        uint8_t low, uint8_t high)
{
    port(device, 0, reg);
    port(device, 2, low);
    port(device, 3, high);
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
        (cpu_status & 0x08u) || (zp[0x9b] & 1u)) return false;

    /* $C6EC uses ADC only for the low byte. LDX $22 does not propagate
     * the carry into the high byte. Both MARR and MAWR receive this pair. */
    uint8_t low = (uint8_t)(zp[0x21] + zp[0x92]);
    uint8_t high = zp[0x22];
    set_address(device, 1, low, high);
    set_address(device, 0, low, high);
    port(device, 0, 2);
    zp[0x99] = (uint8_t)(low + 8u);
    zp[0x9a] = high;

    /* $C956 and its second loop read two index planes at a time.
     * Each high-byte write commits one word and advances MAWR. */
    TheronV1SceneGroundPlainResult result = {.next_pc = 0xc71a};
    for (unsigned base = 0x62; base <= 0x72; base += 0x10) {
        for (unsigned x = 0; x < 8; ++x) {
            uint8_t y = zp[base + x];
            uint8_t a = window[y];
            port(device, 2, a);
            y = zp[base + 8u + x];
            a = window[y];
            port(device, 3, a);
            result.a = a;
            result.y = y;
            ++result.vwr_writes;
        }
    }
    result.x = 8;
    *out = result;
    return true;
}
