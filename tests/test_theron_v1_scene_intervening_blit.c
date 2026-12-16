#include "theron_v1_scene_intervening_blit.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static Theron_V1_VdcDevice device, before;
static uint8_t surfaces[9][8], initial[65536], final[65536];
static uint16_t addresses[4096], words[4096];
static size_t commits;

static void observe(void *context, uint16_t address, uint16_t word)
{
    (void)context;
    assert(commits < 4096);
    addresses[commits] = address;
    words[commits++] = word;
}

static void check_commits(const char *prefix)
{
    char path[4096];
    assert(snprintf(path, sizeof path, "%s.vwr", prefix) > 0);
    FILE *f = fopen(path, "r"); assert(f);
    unsigned seq, address, word;
    size_t i = 0;
    while (fscanf(f, "%u %x %x", &seq, &address, &word) == 3) {
        assert(i < commits && seq == i);
        if (addresses[i] != address || words[i] != word) {
            fprintf(stderr, "VWR %zu got %04x:%04x expected %04x:%04x\n",
                i, addresses[i], words[i], address, word);
            assert(0);
        }
        ++i;
    }
    assert(feof(f) && i == commits && i == 288u);
    fclose(f);
}


static void read_snapshot(const char *prefix)
{
    char path[4096], line[1024];
    FILE *f;
    assert(snprintf(path, sizeof path, "%s.before.vram", prefix) > 0);
    f = fopen(path, "rb"); assert(f);
    assert(fread(initial, 1, sizeof initial, f) == sizeof initial);
    assert(fgetc(f) == EOF); fclose(f);
    assert(snprintf(path, sizeof path, "%s.after.vram", prefix) > 0);
    f = fopen(path, "rb"); assert(f);
    assert(fread(final, 1, sizeof final, f) == sizeof final);
    assert(fgetc(f) == EOF); fclose(f);
    assert(snprintf(path, sizeof path, "%s.before.txt", prefix) > 0);
    f = fopen(path, "r"); assert(f);
    assert(fgets(line, sizeof line, f)); fclose(f);
    const char *p = strstr(line, "surface="); assert(p); p += 8;
    for (unsigned i = 0; i < 8; ++i) {
        unsigned value;
        assert(sscanf(p + 2*i, "%2x", &value) == 1);
        surfaces[8][i] = (uint8_t)value;
    }
    p = strstr(line, "cr="); assert(p);
    unsigned cr; assert(sscanf(p + 3, "%x", &cr) == 1);
    assert(!(cr & 0x1800));
    theron_v1_vdc_device_init(&device);
    device.ports.registers[5] = (uint16_t)cr;
    memcpy(device.vram, initial, sizeof initial);
}

int main(int argc, char **argv)
{
    TheronV1SceneInterveningCommand commands[THERON_SCENE_INTERVENING_MAX];
    uint8_t rows[16] = {0};
    size_t count = 0;
    assert(theron_v1_scene_intervening_plan(THERON_SCENE_COMMAND_JP,0,0,
                                            rows,commands,&count));
    assert(count == 7u);
    TheronV1SceneInterveningCommand command = commands[6];
    if (argc == 2) {
        read_snapshot(argv[1]);
        theron_v1_vdc_device_set_vwr_observer(&device, observe, NULL);
        assert(theron_v1_scene_intervening_blit_to_vdc(&device, &command,
            (const uint8_t (*)[8])surfaces, 9));
        check_commits(argv[1]);
        if (memcmp(device.vram, final, sizeof final)) {
            for (unsigned i = 0; i < sizeof final; ++i)
                if (device.vram[i] != final[i]) {
                    fprintf(stderr, "VRAM byte %04x got %02x expected %02x\n",
                        i, device.vram[i], final[i]);
                    break;
                }
            return 1;
        }
    } else {
        /* Isolated preflight and pixel effects without private media. */
        surfaces[8][0] = 12; surfaces[8][2] = 0; surfaces[8][3] = 0x52;
        theron_v1_vdc_device_init(&device);
        memset(device.vram, 0xff, sizeof device.vram);
        before = device;
        assert(!theron_v1_scene_intervening_blit_to_vdc(&device, &command,
            (const uint8_t (*)[8])surfaces, 8));
        assert(!memcmp(&before, &device, sizeof device));
        command.inline_bytes[4] = 0;
        assert(!theron_v1_scene_intervening_blit_to_vdc(&device, &command,
            (const uint8_t (*)[8])surfaces, 9));
        assert(!memcmp(&before, &device, sizeof device));
        command.inline_bytes[4] = 9;
        assert(theron_v1_scene_intervening_blit_to_vdc(&device, &command,
            (const uint8_t (*)[8])surfaces, 9));
        assert(memcmp(before.vram, device.vram, sizeof device.vram));
    }
    puts("PASS: intervening rectangle VDC effect");
    return 0;
}
