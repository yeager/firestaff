#include "theron_v1_scene_initial_draw.h"
#include "theron_v1_scene_intervening_draw.h"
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
    if (argc != 3) return 77;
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

    for (unsigned count = 1; count <= 4; ++count) {
        for (unsigned stage = 0; stage < count; ++stage) {
            for (unsigned direction = 0; direction < 4; ++direction) {
                TheronV1SceneStageSlot slots[4] = {{0}};
                uint8_t rows[16] = {0}, af[6], ef[6], ap = 0xff, ep = 0xff;
                for (unsigned i = 0; i < count; ++i) {
                    slots[i].bound_2977 = (uint8_t)(i == stage ? 0xaf : i & 1u);
                    slots[i].bound_297b = (uint8_t)(i == stage);
                }
                memcpy(af, assets.neighbors.initial_flags, sizeof af);
                memcpy(ef, af, sizeof ef);
                theron_v1_vdc_device_init(&actual);
                theron_v1_vdc_device_init(&expected);
                Writes a = {0, 0}, e = {0, 0};
                theron_v1_vdc_device_set_vwr_observer(&actual, observe, &a);
                theron_v1_vdc_device_set_vwr_observer(&expected, observe, &e);
                assert(theron_v1_scene_live_initial_bands_to_vdc(&expected,
                    &assets, slots, (uint8_t)count, &ep, (uint8_t)stage, ef));
                assert(theron_v1_scene_intervening_draw_to_vdc(&expected,
                    &assets, &font, (uint8_t)stage, (uint8_t)direction, rows));
                assert(theron_v1_scene_initial_draw_to_vdc(&actual, &assets,
                    &font, slots, (uint8_t)count, &ap, (uint8_t)stage, af,
                    (uint8_t)direction, rows));
                assert(a.count && a.count == e.count && a.hash == e.hash);
                assert(ap == ep && !memcmp(af, ef, sizeof af));
                assert(!memcmp(actual.vram, expected.vram, sizeof actual.vram));
                before = actual;
                rows[stage] = 1;
                assert(!theron_v1_scene_initial_draw_to_vdc(&actual, &assets,
                    &font, slots, (uint8_t)count, &ap, (uint8_t)stage, af,
                    (uint8_t)direction, rows));
                rows[stage] = 0;
                assert(!theron_v1_scene_initial_draw_to_vdc(&actual, &assets,
                    &font, slots, (uint8_t)count, &ap, (uint8_t)stage, af, 4, rows));
                assert(!memcmp(&actual, &before, sizeof actual));
                assert(ap == ep && !memcmp(af, ef, sizeof af) && a.count == e.count);
            }
        }
    }
    puts("PASS: composed initial bands and intervening draw");
    return 0;
}
