#include "theron_v1_scene_intervening_draw.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static Theron_V1_VdcDevice device, before;
static uint8_t expected[65536], join[65536];
typedef struct { FILE *stream; const char *next; size_t count, total; } Trace;

static FILE *capture(const char *prefix, const char *suffix)
{
    char path[4096];
    int n = snprintf(path, sizeof path, "%s.%s", prefix, suffix);
    assert(n > 0 && (size_t)n < sizeof path);
    FILE *f = fopen(path, "rb");
    assert(f);
    return f;
}

static void snapshot(const char *prefix, const char *suffix, uint8_t *out)
{
    FILE *f = capture(prefix, suffix);
    assert(fread(out, 1, 65536, f) == 65536 && fgetc(f) == EOF);
    fclose(f);
}

static void observe(void *context, uint16_t address, uint16_t word)
{
    Trace *trace = context;
    if (trace->count == 352u && trace->next) {
        unsigned extra;
        assert(fscanf(trace->stream, "%u", &extra) == EOF);
        fclose(trace->stream);
        trace->stream = capture(trace->next, "vwr");
        trace->next = NULL;
        trace->count = 0;
    }
    unsigned seq, a, w;
    assert(fscanf(trace->stream, "%u %x %x", &seq, &a, &w) == 3);
    if (seq != trace->count || a != address || w != word) {
        fprintf(stderr, "VWR %zu got %04x:%04x expected %u %04x:%04x\n",
                trace->count, address, word, seq, a, w);
        abort();
    }
    ++trace->count;
    ++trace->total;
}

int main(int argc, char **argv)
{
    if (argc != 3 && argc != 5) return 77;
    FILE *f = fopen(argv[1], "rb");
    assert(f && !fseek(f, 0, SEEK_END));
    long length = ftell(f);
    assert(length > 0 && !fseek(f, 0, SEEK_SET));
    uint8_t *raw = malloc((size_t)length);
    assert(raw && fread(raw, 1, (size_t)length, f) == (size_t)length);
    fclose(f);
    TheronV1SceneAssets assets;
    TheronV1CompactFont font;
    assert(theron_v1_scene_assets_read(raw, (size_t)length, argv[2], &assets));
    assert(theron_v1_compact_font_read(raw, (size_t)length, argv[2], &font));
    free(raw);
    uint8_t rows[16] = {0};
    theron_v1_vdc_device_init(&device);
    before = device;
    rows[0] = 1;
    assert(!theron_v1_scene_intervening_draw_to_vdc(&device, &assets, &font, 0, 0, rows));
    rows[0] = 0;
    assert(!theron_v1_scene_intervening_draw_to_vdc(&device, &assets, &font, 0, 4, rows));
    assert(!theron_v1_scene_intervening_draw_to_vdc(&device, &assets, &font, 4, 0, rows));
    assert(!memcmp(&before, &device, sizeof device));
    if (argc == 5) {
        /* The two independently captured windows must join in VRAM. */
        snapshot(argv[3], "before.vram", device.vram);
        snapshot(argv[3], "after.vram", expected);
        snapshot(argv[4], "before.vram", join);
        assert(!memcmp(expected, join, sizeof join));
        snapshot(argv[4], "after.vram", expected);
        Trace trace = {capture(argv[3], "vwr"), argv[4], 0, 0};
        theron_v1_vdc_device_set_vwr_observer(&device, observe, &trace);
        assert(theron_v1_scene_intervening_draw_to_vdc(&device, &assets, &font, 0, 0, rows));
        unsigned extra;
        assert(!trace.next && trace.count == 288u && trace.total == 640u);
        assert(fscanf(trace.stream, "%u", &extra) == EOF);
        fclose(trace.stream);
        assert(!memcmp(device.vram, expected, sizeof expected));
        puts("PASS: cold glyph and rectangle, 640 ordered VWR commits and full VRAM");
        return 0;
    }
    assert(theron_v1_scene_intervening_draw_to_vdc(&device, &assets, &font, 0, 0, rows));
    puts("PASS: authenticated intervening draw and rejection");
    return 0;
}
