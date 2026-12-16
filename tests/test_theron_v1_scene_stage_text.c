#include "theron_v1_scene_stage_text.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static Theron_V1_VdcDevice device, before;
static uint8_t expected[65536];
typedef struct { FILE *stream; unsigned seq, count; } Trace;

static void observe(void *context, uint16_t address, uint16_t word)
{
    Trace *trace = context;
    unsigned seq, a, w;
    assert(fscanf(trace->stream, "%u %x %x", &seq, &a, &w) == 3);
    if (seq != trace->seq || a != address || w != word) {
        fprintf(stderr, "VWR %u got %04x:%04x expected %u %04x:%04x\n",
                trace->seq, address, word, seq, a, w);
        abort();
    }
    ++trace->seq;
    ++trace->count;
}

int main(int argc, char **argv)
{
    if (argc != 3 && argc != 4) return 77;
    FILE *f = fopen(argv[1], "rb");
    assert(f && !fseek(f, 0, SEEK_END));
    long length = ftell(f);
    assert(length > 0 && !fseek(f, 0, SEEK_SET));
    uint8_t *raw = malloc((size_t)length);
    assert(raw && fread(raw, 1, (size_t)length, f) == (size_t)length);
    fclose(f);
    TheronV1CompactFont font;
    assert(theron_v1_compact_font_read(raw, (size_t)length, argv[2], &font));
    free(raw);
    /* Text and cursor were captured at the cold JP $C76B/$A2B6 path. */
    static const uint8_t text[] = "THERON";
    theron_v1_vdc_device_init(&device);
    before = device;
    assert(!theron_v1_scene_stage_text_to_vdc(&device, &font, text,
        sizeof text - 1u, 0x5210, 0xc0, 3, 2, 8));
    assert(!theron_v1_scene_stage_text_to_vdc(&device, &font, text,
        sizeof text, 0xffff, 0xc0, 3, 2, 8));
    assert(!memcmp(&before, &device, sizeof device));
    Trace trace = {0};
    if (argc == 4) {
        char path[4096];
        int n = snprintf(path, sizeof path, "%s.before.vram", argv[3]);
        assert(n > 0 && (size_t)n < sizeof path);
        f = fopen(path, "rb"); assert(f);
        assert(fread(device.vram, 1, sizeof device.vram, f) == sizeof device.vram);
        fclose(f);
        memcpy(expected, device.vram, sizeof expected);
        n = snprintf(path, sizeof path, "%s.vwr", argv[3]);
        assert(n > 0 && (size_t)n < sizeof path);
        trace.stream = fopen(path, "r"); assert(trace.stream);
        /* Replay the source prefix to the first $A2B6 text draw.
         * The intervening SATB writes are independent of this text. */
        for (; trace.seq < 2864u; ++trace.seq) {
            unsigned seq, a, w;
            assert(fscanf(trace.stream, "%u %x %x", &seq, &a, &w) == 3);
            assert(seq == trace.seq && a < 0x8000u);
            device.vram[2u*a] = (uint8_t)w;
            device.vram[2u*a+1u] = (uint8_t)(w >> 8);
        }
        memcpy(expected, device.vram, sizeof expected);
        for (unsigned i = 0; i < 160u; ++i) {
            unsigned seq, a, w;
            assert(fscanf(trace.stream, "%u %x %x", &seq, &a, &w) == 3);
            assert(seq == 2864u+i && a < 0x8000u);
            expected[2u*a] = (uint8_t)w;
            expected[2u*a+1u] = (uint8_t)(w >> 8);
        }
        assert(!fseek(trace.stream, 0, SEEK_SET));
        for (unsigned i = 0; i < 2864u; ++i) {
            unsigned seq, a, w;
            assert(fscanf(trace.stream, "%u %x %x", &seq, &a, &w) == 3 && seq == i);
        }
        theron_v1_vdc_device_set_vwr_observer(&device, observe, &trace);
    }
    assert(theron_v1_scene_stage_text_to_vdc(&device, &font, text,
        sizeof text, 0x5210, 0xc0, 3, 2, 8));
    if (trace.stream) {
        assert(trace.count == 160u);
        assert(!memcmp(device.vram, expected, sizeof expected));
        fclose(trace.stream);
    }
    puts("PASS: bounded compact stage text");
    return 0;
}
