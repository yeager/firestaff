#include "theron_v1_scene_ground_plain.h"
#include "../src/theron/theron_v1_scene_media_internal.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    uint16_t address[16], word[16];
    unsigned count;
} Writes;

static void observe(void *context, uint16_t address, uint16_t word)
{
    Writes *writes = context;
    assert(writes->count < 16u);
    writes->address[writes->count] = address;
    writes->word[writes->count++] = word;
}

static void exercise(const TheronV1SceneGroundPlainSource *source,
                     const uint8_t seed[256], unsigned increment_mode,
                     uint8_t low, uint8_t add, uint8_t high)
{
    static const unsigned increments[] = {1, 32, 64, 128};
    uint8_t zp[256], original[256];
    memcpy(zp, seed, sizeof zp);
    zp[0x21] = low; zp[0x92] = add; zp[0x22] = high;
    zp[0x9b] &= 0xfeu;
    memcpy(original, zp, sizeof zp);
    Theron_V1_VdcDevice *device = malloc(sizeof *device);
    assert(device);
    theron_v1_vdc_device_init(device);
    device->ports.registers[5] = (uint16_t)(increment_mode << 11);
    Writes writes = {0};
    theron_v1_vdc_device_set_vwr_observer(device, observe, &writes);
    TheronV1SceneGroundPlainResult result;
    assert(theron_v1_scene_ground_plain_execute(source, zp, sizeof zp,
        seed, 256, 0, device, &result));
    uint8_t address_low = (uint8_t)(low + add);
    uint16_t start = (uint16_t)((unsigned)high << 8 | address_low);
    unsigned count = 0;
    for (unsigned i = 0; i < 16; ++i) {
        unsigned x = i & 7u, base = i < 8 ? 0x62u : 0x72u;
        uint16_t word = (uint16_t)(seed[original[base + x]] |
                            (unsigned)seed[original[base + 8u + x]] << 8);
        uint16_t address = (uint16_t)(start + i * increments[increment_mode]);
        if (address < THERON_V1_VDC_VRAM_WORDS) {
            assert(count < writes.count);
            assert(writes.address[count] == address && writes.word[count] == word);
            assert(device->vram[2u * address] == (uint8_t)word);
            assert(device->vram[2u * address + 1u] == (uint8_t)(word >> 8));
            ++count;
        }
    }
    assert(count == writes.count);
    assert(device->ports.selected == 2);
    assert(device->ports.registers[1] == start);
    assert(device->ports.registers[0] == (uint16_t)(start + 16u * increments[increment_mode]));
    assert(zp[0x99] == (uint8_t)(address_low + 8u) && zp[0x9a] == high);
    original[0x99] = zp[0x99]; original[0x9a] = zp[0x9a];
    assert(!memcmp(zp, original, sizeof zp));
    assert(result.next_pc == 0xc71a && result.x == 8 && result.vwr_writes == 16);
    assert(result.y == original[0x81] && result.a == seed[original[0x81]]);
    free(device);
}

static int run(const char *path, const char *md5, bool jp)
{
    FILE *f = fopen(path, "rb");
    if (!f || fseek(f, 0, SEEK_END)) return 1;
    long n = ftell(f);
    if (n <= 0 || fseek(f, 0, SEEK_SET)) return 1;
    uint8_t *media = malloc((size_t)n);
    if (!media || fread(media, 1, (size_t)n, f) != (size_t)n) return 1;
    fclose(f);
    TheronV1SceneGroundPlainSource source, before;
    assert(theron_v1_scene_ground_plain_read(media, (size_t)n, md5, &source));
    before = source;
    media[0] ^= 1;
    assert(!theron_v1_scene_ground_plain_read(media, (size_t)n, md5, &source));
    assert(!memcmp(&source, &before, sizeof source));
    media[0] ^= 1;
    uint8_t seed[256];
    /* Use genuine source bytes as the mapped window and as test indices.
     * Register overrides exercise conditional paths and address boundaries. */
    size_t base = jp ? 0x81800u : 0x82000u;
    assert(scene_media_copy_user(media, (size_t)n, md5,
                                 base + 12u * 8192u, seed, sizeof seed));
    for (unsigned mode = 0; mode < 4; ++mode) {
        exercise(&source, seed, mode, 0x00, 0x00, 0x12);
        exercise(&source, seed, mode, 0xf0, 0x00, 0x7f);
        exercise(&source, seed, mode, 0xf8, 0x00, 0xff);
    }
    Theron_V1_VdcDevice *device = malloc(sizeof *device);
    Theron_V1_VdcDevice *saved = malloc(sizeof *saved);
    assert(device && saved);
    theron_v1_vdc_device_init(device);
    memcpy(saved, device, sizeof *saved);
    uint8_t zp[256], saved_zp[256];
    memcpy(zp, seed, sizeof zp); zp[0x9b] &= 0xfeu; zp[0x92] = 0;
    memcpy(saved_zp, zp, sizeof zp);
    TheronV1SceneGroundPlainResult result, saved_result;
    memset(&result, 0xa5, sizeof result); saved_result = result;
    assert(!theron_v1_scene_ground_plain_execute(&source, zp, 255, seed, 256, 0, device, &result));
    assert(!theron_v1_scene_ground_plain_execute(&source, zp, 256, seed, 255, 0, device, &result));
    assert(!theron_v1_scene_ground_plain_execute(&source, zp, 256, seed, 256, 8, device, &result));
    assert(!memcmp(zp, saved_zp, sizeof zp) && !memcmp(device, saved, sizeof *device));
    assert(!memcmp(&result, &saved_result, sizeof result));
    zp[0x92] = 1u;
    assert(!theron_v1_scene_ground_plain_execute(&source, zp, 256, seed, 256, 0, device, &result));
    zp[0x92] = saved_zp[0x92];
    zp[0x9b] |= 1u;
    assert(!theron_v1_scene_ground_plain_execute(&source, zp, 256, seed, 256, 0, device, &result));
    assert(!memcmp(device, saved, sizeof *device));
    free(saved); free(device); free(media);
    return 0;
}

int main(void)
{
    const char *paths[] = {getenv("FIRESTAFF_THERON_TRACK02_JP_RAW"),
        getenv("FIRESTAFF_THERON_TRACK02_JP_ISO"), getenv("FIRESTAFF_THERON_TRACK02_RAW"),
        getenv("FIRESTAFF_THERON_TRACK02_US_ISO")};
    const char *ids[] = {THERON_TRACK02_MD5_JP_BIN, THERON_TRACK02_MD5_JP_ISO,
                         THERON_TRACK02_MD5_US_BIN, THERON_TRACK02_MD5_US_ISO};
    unsigned tested = 0;
    for (unsigned i = 0; i < 4; ++i) if (paths[i]) {
        if (run(paths[i], ids[i], i < 2)) return 1;
        ++tested;
    }
    if (!tested) { puts("SKIP: private Track 02 media not staged"); return 77; }
    puts("PASS: source unmasked VDC word writes");
    return 0;
}
