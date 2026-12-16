#include "theron_v1_scene_intervening_glyph.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static Theron_V1_VdcDevice device, before;
static uint8_t expected[65536], surfaces[9][8];
static uint16_t addresses[4096], words[4096];
static size_t commits;

static void observe(void *context, uint16_t address, uint16_t word)
{
    (void)context;
    assert(commits < 4096);
    addresses[commits] = address;
    words[commits++] = word;
}

/* Read user data from the authenticated JP raw Track 02. */
static void read_user(FILE *f, size_t offset, uint8_t *out, size_t n)
{
    while (n) {
        size_t sector = offset / 2048u, within = offset % 2048u;
        size_t take = 2048u - within;
        if (take > n) take = n;
        assert(!fseek(f, (long)(sector * 2352u + 16u + within), SEEK_SET));
        assert(fread(out, 1, take, f) == take);
        out += take; offset += take; n -= take;
    }
}

static void snapshot(const char *prefix, const char *suffix, uint8_t *out)
{
    char path[4096];
    int n = snprintf(path, sizeof path, "%s.%s.vram", prefix, suffix);
    assert(n > 0 && (size_t)n < sizeof path);
    FILE *f = fopen(path, "rb"); assert(f);
    assert(fread(out, 1, 65536, f) == 65536 && fgetc(f) == EOF);
    fclose(f);
}

static void verify_commits(const char *prefix)
{
    char path[4096];
    int n = snprintf(path, sizeof path, "%s.vwr", prefix);
    assert(n > 0 && (size_t)n < sizeof path);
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
    assert(feof(f) && i == commits && i == 352u);
    fclose(f);
}

int main(int argc, char **argv)
{
    TheronV1CompactFont font = {0};
    TheronV1SceneInterveningCommand commands[THERON_SCENE_INTERVENING_MAX];
    uint8_t rows[16] = {0};
    size_t count = 0;
    assert(theron_v1_scene_intervening_plan(THERON_SCENE_COMMAND_JP, 0, 0,
                                            rows, commands, &count));
    assert(count >= 6);
    theron_v1_vdc_device_init(&device);
    before = device;
    assert(!theron_v1_scene_intervening_glyph_to_vdc(&device, THERON_SCENE_COMMAND_JP,
        commands, &font, (const uint8_t (*)[8])surfaces, 9));
    assert(!memcmp(&before, &device, sizeof device));
    if (argc != 3) return 77;
    FILE *raw = fopen(argv[1], "rb"); assert(raw);
    read_user(raw, 0x99800u, (uint8_t *)font.rows, sizeof font.rows);
    read_user(raw, 0x81800u + 0x882u, surfaces[8], 8);
    fclose(raw);
    font.ready = true;
    snapshot(argv[2], "before", device.vram);
    snapshot(argv[2], "after", expected);
    theron_v1_vdc_device_set_vwr_observer(&device, observe, NULL);
    for (unsigned i = 0; i < 6; ++i)
        assert(theron_v1_scene_intervening_glyph_to_vdc(&device,
            THERON_SCENE_COMMAND_JP, &commands[i], &font,
            (const uint8_t (*)[8])surfaces, 9));
    verify_commits(argv[2]);
    for (unsigned i = 0; i < sizeof expected; ++i)
        if (device.vram[i] != expected[i]) {
            fprintf(stderr, "VRAM %04x got %02x expected %02x\n",
                    i, device.vram[i], expected[i]);
            return 1;
        }
    puts("PASS: six source glyphs, ordered VWR and full VRAM");
    return 0;
}
