#include "theron_v1_scene_neighbors.h"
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
    TheronV1SceneNeighborSource source, unchanged;
    assert(argc == 3);
    FILE *f = fopen(argv[1], "rb");
    assert(f && !fseek(f, 0, SEEK_END));
    long length = ftell(f);
    assert(length > 0 && !fseek(f, 0, SEEK_SET));
    uint8_t *raw = malloc((size_t)length);
    assert(raw && fread(raw, 1, (size_t)length, f) == (size_t)length);
    fclose(f);
    assert(theron_v1_scene_neighbors_read(raw, (size_t)length, argv[2], &source));
    assert(theron_v1_scene_read_surfaces(raw, (size_t)length, argv[2], &surfaces));
    unchanged = source;
    assert(!theron_v1_scene_neighbors_read(raw, (size_t)length, "unknown", &source));
    assert(!memcmp(&source, &unchanged, sizeof source));
    free(raw);

    /* Independent $C772 branch order, expressed as indices into $4958. */
    static const uint8_t order[4][3] = {{8,9,10},{5,9,10},{6,5,10},{6,5,7}};
    static const uint8_t test_bit[4][3] = {{1,2,3},{0,2,3},{1,0,3},{1,0,2}};
    TheronV1RectSurface surface;
    assert(theron_v1_rect_surface_decode(surfaces.entries[8], &surface));
    for (unsigned stage=0; stage<4; ++stage) for (unsigned mask=0; mask<16; ++mask) {
        uint8_t visibility[4], flags[6], expected_flags[6];
        for (unsigned i=0; i<4; ++i) visibility[i] = (mask & (1u<<i)) ? 0x80 : 0;
        for (unsigned i=0; i<6; ++i)
            flags[i] = expected_flags[i] = (uint8_t)(source.initial_flags[i] | (i+1u));
        theron_v1_vdc_device_init(&actual);
        theron_v1_vdc_device_init(&expected);
        for (unsigned i=0; i<sizeof actual.vram; ++i)
            actual.vram[i] = expected.vram[i] = (uint8_t)(i*193u);
        Writes a={0,0}, e={0,0};
        theron_v1_vdc_device_set_vwr_observer(&actual,observe,&a);
        theron_v1_vdc_device_set_vwr_observer(&expected,observe,&e);
        for (unsigned n=0; n<3; ++n) if (visibility[test_bit[stage][n]]) {
            unsigned index=order[stage][n]-5u;
            uint8_t cmd[5]={8,source.x[index],0,source.width[index],7};
            expected_flags[index] &= 0x7f;
            assert(theron_v1_rect_draw_to_vdc(&expected,&surface,cmd));
        }
        assert(theron_v1_scene_neighbors_to_vdc(&actual,(uint8_t)stage,visibility,flags,
            (const uint8_t (*)[8])surfaces.entries,11,&source));
        assert(a.count==e.count && a.hash==e.hash);
        assert(!memcmp(actual.vram,expected.vram,sizeof actual.vram));
        assert(!memcmp(flags,expected_flags,sizeof flags));
    }
    uint8_t flags[6], visibility[4]={1,1,1,1};
    memcpy(flags,source.initial_flags,sizeof flags);
    before=actual;
    source.width[0]=0;
    assert(!theron_v1_scene_neighbors_to_vdc(&actual,3,visibility,flags,
        (const uint8_t (*)[8])surfaces.entries,11,&source));
    assert(!memcmp(&before,&actual,sizeof actual));
    assert(!memcmp(flags,unchanged.initial_flags,sizeof flags));
    assert(!theron_v1_scene_neighbors_to_vdc(&actual,4,visibility,flags,
        (const uint8_t (*)[8])surfaces.entries,11,&unchanged));
    puts("PASS: authenticated neighbor commands, order and flags");
    return 0;
}
