#include "theron_v1_scene_stage_bands.h"
#include "theron_v1_rect_vdc.h"
#include "theron_v1_scene_surfaces_source.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static Theron_V1_VdcDevice actual, expected, before;
static TheronV1SceneSurfaces surfaces;
typedef struct { uint64_t hash; size_t count; } Writes;
static void observe(void *context, uint16_t address, uint16_t word)
{
    Writes *w = context;
    w->hash = (w->hash ^ (((uint32_t)address << 16) | word)) * UINT64_C(1099511628211);
    ++w->count;
}

int main(int argc, char **argv)
{
    TheronV1SceneStageBandsSource source, unchanged;
    assert(argc == 3);
    FILE *f = fopen(argv[1], "rb");
    assert(f && !fseek(f, 0, SEEK_END));
    long length = ftell(f);
    assert(length > 0 && !fseek(f, 0, SEEK_SET));
    uint8_t *raw = malloc((size_t)length);
    assert(raw && fread(raw, 1, (size_t)length, f) == (size_t)length);
    fclose(f);
    assert(theron_v1_scene_stage_bands_read(raw, (size_t)length, argv[2], &source));
    assert(theron_v1_scene_read_surfaces(raw, (size_t)length, argv[2], &surfaces));
    unchanged = source;
    assert(!theron_v1_scene_stage_bands_read(raw, (size_t)length, "unknown", &source));
    assert(!memcmp(&source, &unchanged, sizeof source));
    free(raw);
    assert(source.x[0] == 9 && source.width[0] == 0x57);
    for (unsigned stage = 0; stage < 4; ++stage) {
        TheronV1RectSurface surface;
        assert(theron_v1_rect_surface_decode(surfaces.entries[8], &surface));
        theron_v1_vdc_device_init(&actual);
        theron_v1_vdc_device_init(&expected);
        for (unsigned i = 0; i < sizeof actual.vram; ++i)
            actual.vram[i] = expected.vram[i] = (uint8_t)(i * 193u);
        Writes a = {0, 0}, e = {0, 0};
        theron_v1_vdc_device_set_vwr_observer(&actual, observe, &a);
        theron_v1_vdc_device_set_vwr_observer(&expected, observe, &e);
        const uint8_t background[5] = {0,source.x[0],0,source.width[0],8};
        const uint8_t band[5] = {8,source.x[stage+1],0,source.width[stage+1],8};
        assert(theron_v1_rect_draw_to_vdc(&expected, &surface, background));
        assert(theron_v1_rect_draw_to_vdc(&expected, &surface, band));
        assert(theron_v1_scene_stage_bands_to_vdc(&actual, (uint8_t)stage,
            (const uint8_t (*)[8])surfaces.entries, 11, &source));
        assert(a.count && a.count == e.count && a.hash == e.hash);
        assert(!memcmp(actual.vram, expected.vram, sizeof actual.vram));
        before = actual;
        assert(!theron_v1_scene_stage_bands_to_vdc(&actual, 4,
            (const uint8_t (*)[8])surfaces.entries, 11, &source));
        assert(!theron_v1_scene_stage_bands_to_vdc(&actual, (uint8_t)stage,
            (const uint8_t (*)[8])surfaces.entries, 8, &source));
        source.width[stage+1] = 0;
        assert(!theron_v1_scene_stage_bands_to_vdc(&actual, (uint8_t)stage,
            (const uint8_t (*)[8])surfaces.entries, 11, &source));
        source = unchanged;
        assert(!memcmp(&before, &actual, sizeof actual) && a.count == e.count);
    }
    puts("PASS: authenticated stage-band commands through native VDC");
    return 0;
}
