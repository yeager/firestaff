#include "theron_v1_scene_initial_bands.h"
#include "theron_v1_scene_live_stages.h"
#include "theron_v1_scene_case1_vdc.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static Theron_V1_VdcDevice actual, expected, before;
typedef struct { uint64_t hash; size_t count; } Writes;

static void observe(void *context, uint16_t address, uint16_t word)
{
    Writes *writes = context;
    writes->hash = (writes->hash ^ (((uint32_t)address << 16) | word)) *
                   UINT64_C(1099511628211);
    ++writes->count;
}

int main(int argc, char **argv)
{
    TheronV1SceneAssets assets, invalid;
    assert(argc == 3);
    FILE *f = fopen(argv[1], "rb");
    assert(f && !fseek(f, 0, SEEK_END));
    long length = ftell(f);
    assert(length > 0 && !fseek(f, 0, SEEK_SET));
    uint8_t *raw = malloc((size_t)length);
    assert(raw && fread(raw, 1, (size_t)length, f) == (size_t)length);
    fclose(f);
    assert(theron_v1_scene_assets_read(raw, (size_t)length, argv[2], &assets));
    free(raw);
    const uint8_t (*surfaces)[8] = (const uint8_t (*)[8])assets.surfaces.entries;
    for (unsigned stage = 0; stage < 4; ++stage) {
        for (unsigned mask = 0; mask < 16; ++mask) {
            uint8_t visible[4], a_flags[6], e_flags[6], previous = 0xff;
            for (unsigned i = 0; i < 4; ++i) visible[i] = (mask >> i) & 1u;
            memcpy(a_flags, assets.neighbors.initial_flags, sizeof a_flags);
            memcpy(e_flags, a_flags, sizeof e_flags);
            theron_v1_vdc_device_init(&actual);
            theron_v1_vdc_device_init(&expected);
            Writes a = {0, 0}, e = {0, 0};
            theron_v1_vdc_device_set_vwr_observer(&actual, observe, &a);
            theron_v1_vdc_device_set_vwr_observer(&expected, observe, &e);
            assert(theron_v1_scene_initial_to_vdc(&expected, 0xff, (uint8_t)stage,
                0xaf, surfaces, THERON_V1_SCENE_SURFACE_ENTRIES, &assets.initial));
            assert(theron_v1_scene_stage_bands_to_vdc(&expected, (uint8_t)stage,
                surfaces, THERON_V1_SCENE_SURFACE_ENTRIES, &assets.stage_bands));
            assert(theron_v1_scene_neighbors_to_vdc(&expected, (uint8_t)stage, visible,
                e_flags, surfaces, THERON_V1_SCENE_SURFACE_ENTRIES, &assets.neighbors));
            assert(theron_v1_scene_initial_bands_to_vdc(&actual, &assets, &previous,
                (uint8_t)stage, 0xaf, visible, a_flags));
            assert(previous == stage && a.count && a.count == e.count && a.hash == e.hash);
            assert(!memcmp(actual.vram, expected.vram, sizeof actual.vram));
            assert(!memcmp(a_flags, e_flags, sizeof a_flags));
            before = actual;
            previous = 0xff;
            invalid = assets;
            invalid.stage_bands.width[stage + 1] = 0;
            assert(!theron_v1_scene_initial_bands_to_vdc(&actual, &invalid, &previous,
                (uint8_t)stage, 0xaf, visible, a_flags));
            assert(previous == 0xff && !memcmp(&before, &actual, sizeof actual));
            assert(a.count == e.count && !memcmp(a_flags, e_flags, sizeof a_flags));
        }
    }
    /* Compare the live-slot bridge with the explicit source snapshots. */
    for (unsigned count = 1; count <= 4; ++count) {
        for (unsigned stage = 0; stage < count; ++stage) {
            TheronV1SceneStageSlot slots[4] = {{0}};
            uint8_t visible[4], af[6], ef[6], ap = 0xff, ep = 0xff;
            for (unsigned i = 0; i < 4; ++i) {
                slots[i].bound_2977 = (uint8_t)(i == stage ? 0xaf : i & 1u);
                slots[i].bound_297b = (uint8_t)(i == stage ? 1 : 0);
                visible[i] = (uint8_t)(i < count && (slots[i].bound_2977 || slots[i].bound_297b));
            }
            memcpy(af, assets.neighbors.initial_flags, sizeof af);
            memcpy(ef, af, sizeof ef);
            theron_v1_vdc_device_init(&actual);
            theron_v1_vdc_device_init(&expected);
            assert(theron_v1_scene_initial_bands_to_vdc(&expected, &assets, &ep,
                (uint8_t)stage, 0x1af, visible, ef));
            assert(theron_v1_scene_live_initial_bands_to_vdc(&actual, &assets,
                slots, (uint8_t)count, &ap, (uint8_t)stage, af));
            assert(ap == ep && !memcmp(af, ef, sizeof af));
            assert(!memcmp(actual.vram, expected.vram, sizeof actual.vram));
            before = actual;
            assert(!theron_v1_scene_live_initial_bands_to_vdc(&actual, &assets,
                slots, (uint8_t)count, &ap, (uint8_t)count, af));
            assert(!memcmp(&actual, &before, sizeof actual));
        }
    }
    {
        TheronV1SceneStageSlot slots[4] = {{0}};
        TheronV1SceneDispatch dispatch;
        slots[0].flags = 0x5f;
        slots[0].bound_2977 = 0xaf;
        theron_v1_vdc_device_init(&actual);
        theron_v1_vdc_device_init(&expected);
        assert(theron_v1_scene_case1_to_vdc(&expected, 0x5f, 0xaf, 0, 4, 1,
            surfaces, THERON_V1_SCENE_SURFACE_ENTRIES));
        assert(theron_v1_scene_live_case1_to_vdc(&actual, &assets, slots,
            4, 0, 1, 1, &dispatch));
        assert(dispatch.action == THERON_SCENE_DISPATCH_CASE1);
        assert(!memcmp(actual.vram, expected.vram, sizeof actual.vram));
        before = actual;
        slots[0].flags = 0x0f;
        assert(!theron_v1_scene_live_case1_to_vdc(&actual, &assets, slots,
            4, 0, 1, 1, &dispatch));
        assert(!memcmp(&actual, &before, sizeof actual));
    }
    puts("PASS: ordered initial scene bands");
    return 0;
}
