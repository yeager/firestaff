#include "theron_v1_scene_initial_draw.h"
#include "theron_v1_scene_intervening_draw.h"
#include "theron_v1_scene_live_stages.h"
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
    TheronV1SceneStageTextSource text_source;
    assert(theron_v1_scene_stage_text_source_read(raw, (size_t)length, argv[2], &text_source));
    TheronV1SceneStageTextNamesJP names;
    bool jp = !strcmp(argv[2], "b7afb338ad31be1025b53f9aff12d73a") ||
              !strcmp(argv[2], "62a39bbf43415c9739c41c2481080a49");
    if (jp) assert(theron_v1_scene_stage_text_names_read_jp(raw, (size_t)length, argv[2], &names));
    if (!jp) {
        TheronV1SceneStageTextNamesUS us_names;
        assert(theron_v1_scene_stage_text_names_read_us(raw, (size_t)length, argv[2], &us_names));
        unsigned index = 0;
        while (index < 17u && !us_names.valid[index]) ++index;
        assert(index < 17u);
        for (unsigned stage = 0; stage < 4u; ++stage) {
            TheronV1SceneRecordPayload receipt = {0};
            TheronV1SceneStageTextRamUS ram = {{0}};
            TheronV1SceneStageSlot slots[4] = {{0}};
            uint8_t rows[16] = {0}, af[6], ef[6], ap = 0xff, ep = 0xff;
            receipt.stage = (uint8_t)stage;
            receipt.record.selected_handle = (uint16_t)(0x0800u + index);
            receipt.record.packed = us_names.packed[index];
            assert(theron_v1_scene_stage_text_ram_write_us(&us_names, &receipt, &ram));
            slots[stage].bound_2977 = 0xaf;
            memcpy(af, assets.neighbors.initial_flags, sizeof af);
            memcpy(ef, af, sizeof ef);
            theron_v1_vdc_device_init(&actual);
            theron_v1_vdc_device_init(&expected);
            Writes a = {0, 0}, e = {0, 0};
            theron_v1_vdc_device_set_vwr_observer(&actual, observe, &a);
            theron_v1_vdc_device_set_vwr_observer(&expected, observe, &e);
            assert(theron_v1_scene_initial_draw_with_text_to_vdc(&expected, &assets,
                &font, &text_source, ram.bytes + 8u * stage, 8u, slots,
                (uint8_t)(stage + 1u), &ep, (uint8_t)stage, ef, 0, rows));
            assert(theron_v1_scene_initial_draw_with_ram_us(&actual, &assets, &font,
                &text_source, &ram, slots, (uint8_t)(stage + 1u), &ap,
                (uint8_t)stage, af, 0, rows));
            assert(a.count && a.count == e.count && a.hash == e.hash && ap == ep);
            assert(!memcmp(af, ef, sizeof af));
            assert(!memcmp(actual.vram, expected.vram, sizeof actual.vram));
            before = actual;
            memset(ram.bytes + 8u * stage, 0x41, 8u);
            assert(!theron_v1_scene_initial_draw_with_ram_us(&actual, &assets, &font,
                &text_source, &ram, slots, (uint8_t)(stage + 1u), &ap,
                (uint8_t)stage, af, 0, rows));
            assert(!memcmp(&before, &actual, sizeof actual));
        }
    }
    free(raw);

    /* The cold JP trace supplies the live text for stage zero. */
    if (!strcmp(argv[2], "b7afb338ad31be1025b53f9aff12d73a") ||
        !strcmp(argv[2], "62a39bbf43415c9739c41c2481080a49")) {
        static const uint8_t text[] = "THERON";
        TheronV1SceneStageSlot slots[4] = {{0}};
        uint8_t rows[16] = {0}, visible[4], af[6], ef[6], ap = 0xff, ep = 0xff;
        const uint8_t (*surfaces)[8] = (const uint8_t (*)[8])assets.surfaces.entries;
        size_t surface_count = sizeof assets.surfaces.entries / sizeof surfaces[0];
        slots[0].bound_2977 = 0xaf;
        slots[1].bound_2977 = 1;
        memcpy(af, assets.neighbors.initial_flags, sizeof af);
        memcpy(ef, af, sizeof ef);
        theron_v1_vdc_device_init(&actual);
        theron_v1_vdc_device_init(&expected);
        Writes a = {0, 0}, e = {0, 0};
        theron_v1_vdc_device_set_vwr_observer(&actual, observe, &a);
        theron_v1_vdc_device_set_vwr_observer(&expected, observe, &e);
        assert(theron_v1_scene_stage_visibility(slots, 2, visible));
        assert(theron_v1_scene_initial_to_vdc(&expected, ep, 0, 0xaf, surfaces,
                                              surface_count, &assets.initial));
        ep = 0;
        assert(theron_v1_scene_stage_bands_to_vdc(&expected, 0, surfaces,
                                                 surface_count, &assets.stage_bands));
        assert(theron_v1_scene_stage_text_draw(&expected, &text_source,
            &assets.surfaces, &font, 0, text, sizeof text));
        assert(theron_v1_scene_neighbors_to_vdc(&expected, 0, visible, ef,
            surfaces, surface_count, &assets.neighbors));
        assert(theron_v1_scene_intervening_draw_to_vdc(&expected, &assets,
            &font, 0, 0, rows));
        assert(theron_v1_scene_initial_draw_with_text_to_vdc(&actual, &assets,
            &font, &text_source, text, sizeof text, slots, 2, &ap, 0, af, 0, rows));
        assert(a.count == e.count && a.hash == e.hash && ap == ep);
        assert(!memcmp(af, ef, sizeof af));
        assert(!memcmp(actual.vram, expected.vram, sizeof actual.vram));
        /* Bind the same captured name through the authenticated RAM projection. */
        TheronV1SceneRecordPayload receipt = {0};
        TheronV1SceneStageTextRamJP ram = {{0}};
        receipt.record.selected_handle = 0x0800;
        receipt.record.packed = names.packed[0];
        assert(theron_v1_scene_stage_text_ram_write_jp(&names, &receipt, &ram));
        theron_v1_vdc_device_init(&actual);
        a = (Writes){0, 0};
        theron_v1_vdc_device_set_vwr_observer(&actual, observe, &a);
        memcpy(af, assets.neighbors.initial_flags, sizeof af);
        ap = 0xff;
        assert(theron_v1_scene_initial_draw_with_ram_jp(&actual, &assets, &font,
            &text_source, &ram, slots, 2, &ap, 0, af, 0, rows));
        assert(a.count == e.count && a.hash == e.hash && ap == ep);
        assert(!memcmp(actual.vram, expected.vram, sizeof actual.vram));
        before = actual;
        ap = 0xff;
        assert(!theron_v1_scene_initial_draw_with_text_to_vdc(&actual, &assets,
            &font, &text_source, text, sizeof text - 1u, slots, 2, &ap, 0, af, 0, rows));
        assert(ap == 0xff && !memcmp(&before, &actual, sizeof actual));
    }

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
