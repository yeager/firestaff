#include "theron_v1_scene_initial.h"
#include "theron_v1_outline_vdc.h"
#include "theron_v1_rect_vdc.h"
#include "theron_v1_track02.h"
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
    TheronV1SceneInitialSource source, unchanged;
    assert(argc == 3);
    FILE *f = fopen(argv[1], "rb");
    assert(f && !fseek(f, 0, SEEK_END));
    long length = ftell(f);
    assert(length > 0 && !fseek(f, 0, SEEK_SET));
    uint8_t *raw = malloc((size_t)length);
    assert(raw && fread(raw, 1, (size_t)length, f) == (size_t)length);
    fclose(f);
    assert(theron_v1_scene_initial_read(raw, (size_t)length, argv[2], &source));
    assert(theron_v1_scene_read_surfaces(raw, (size_t)length, argv[2], &surfaces));
    unchanged = source;
    assert(!theron_v1_scene_initial_read(raw, (size_t)length, "unknown", &source));
    assert(!memcmp(&source, &unchanged, sizeof source));
    free(raw);
    TheronV1RectSurface surface;
    assert(theron_v1_rect_surface_decode(surfaces.entries[8], &surface));
    theron_v1_vdc_device_init(&actual);
    theron_v1_vdc_device_init(&expected);
    for (unsigned i = 0; i < sizeof actual.vram; ++i)
        actual.vram[i] = expected.vram[i] = (uint8_t)(i * 193u);
    Writes a = {0, 0}, e = {0, 0};
    theron_v1_vdc_device_set_vwr_observer(&actual, observe, &a);
    theron_v1_vdc_device_set_vwr_observer(&expected, observe, &e);
    assert(theron_v1_rect_draw_to_vdc(&expected, &surface, source.clear));
    for (unsigned i = 0; i < 20; i += 4)
        assert(theron_v1_outline_to_vdc(&expected, &surface, 8, source.outline + i));
    assert(theron_v1_scene_initial_sprite_to_vdc(&expected, &surface, &source.sprite));
    assert(theron_v1_scene_initial_to_vdc(&actual, 0xff, 0, 0xaf,
        (const uint8_t (*)[8])surfaces.entries, 11, &source));
    assert(a.count && a.count == e.count && a.hash == e.hash);
    assert(!memcmp(actual.vram, expected.vram, sizeof actual.vram));
    before = actual;
    assert(!theron_v1_scene_initial_to_vdc(&actual, 0, 0, 0xaf,
        (const uint8_t (*)[8])surfaces.entries, 11, &source));
    assert(!theron_v1_scene_initial_to_vdc(&actual, 0xff, 0, 0,
        (const uint8_t (*)[8])surfaces.entries, 11, &source));
    assert(!theron_v1_scene_initial_to_vdc(&actual, 0xff, 4, 1,
        (const uint8_t (*)[8])surfaces.entries, 11, &source));
    source.outline[19] = 0;
    assert(!theron_v1_scene_initial_to_vdc(&actual, 0xff, 0, 1,
        (const uint8_t (*)[8])surfaces.entries, 11, &source));
    assert(!memcmp(&before, &actual, sizeof actual) && a.count == e.count);
    puts("PASS: authenticated initial canvas through native VDC");
    return 0;
}
