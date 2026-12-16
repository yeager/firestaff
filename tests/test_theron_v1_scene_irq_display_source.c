#include "theron_v1_scene_irq_display_source.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static Theron_V1_VdcDevice vdc;
static TheronV1VcePalettePorts vce;
static unsigned writes;
static uint16_t addresses[2];

static void observe(void *context, uint16_t address, uint16_t word)
{
    (void)context;
    assert(word == 0 && writes < 2);
    addresses[writes++] = address;
}

static uint16_t color(const uint8_t *p)
{
    return (uint16_t)(p[0] | ((p[1] & 1u) << 8u));
}

static void check_palette(const uint8_t ram[256])
{
    static const unsigned counts[] = {0, 1, 16, 127, 128, 129, 255};
    for (unsigned c = 0; c < sizeof counts / sizeof counts[0]; ++c) {
        TheronV1SceneIrqPalette queue;
        theron_v1_scene_irq_palette_init(&queue);
        assert(queue.source == 0x28bc && !queue.destination && queue.count == 16);
        queue.destination = 0x1ff;
        queue.count = (uint8_t)counts[c];
        theron_v1_vce_palette_init(&vce);
        TheronV1VcePalettePorts before = vce;
        TheronV1SceneIrqPalette saved = queue;
        if (queue.count) {
            assert(!theron_v1_scene_irq_palette_flush(&queue, ram, 0, &vce));
            assert(!memcmp(&saved, &queue, sizeof queue));
            assert(!memcmp(&before, &vce, sizeof vce));
            queue.source = 0;
            assert(!theron_v1_scene_irq_palette_flush(&queue, ram, 256, &vce));
            queue = saved;
        }
        assert(theron_v1_scene_irq_palette_flush(&queue, ram, 256, &vce));
        assert(!queue.count);
        assert(vce.address == ((0x1ffu + counts[c]) & 511u) || !counts[c]);
        for (unsigned i = 0; i < counts[c]; ++i)
            assert(vce.colors[(0x1ffu + i) & 511u] == color(ram + ((2u*i) & 255u)));
        if (!counts[c]) assert(!memcmp(&before, &vce, sizeof vce));
    }
}

typedef struct {
    TheronV1SceneIrqPalette *queue;
    uint8_t *flag, *bank;
    const uint8_t *ram;
    bool called;
} Callback;

static void d6ed(void *context)
{
    Callback *c = context;
    assert(!c->queue->count);
    assert(vce.colors[0] == color(c->ram));
    c->called = true;
    *c->flag = 1;
    *c->bank = 1;
}

static void check_order(const uint8_t ram[256])
{
    TheronV1SceneIrqPalette queue;
    theron_v1_scene_irq_palette_init(&queue);
    theron_v1_vce_palette_init(&vce);
    theron_v1_vdc_device_init(&vdc);
    uint8_t flag = 0, bank = 0;
    Callback c = {&queue, &flag, &bank, ram, false};
    assert(!theron_v1_scene_irq_display_work(&queue, ram, 1, &vce, &vdc,
        &flag, &bank, d6ed, &c));
    assert(!c.called && queue.count == 16 && !vdc.dma.running);
    assert(theron_v1_scene_irq_display_work(&queue, ram, 256, &vce, &vdc,
        &flag, &bank, d6ed, &c));
    assert(c.called && !flag && bank && vdc.dma.running);
    assert(vdc.ports.registers[0x10] == 0x1380);
}

static void check_vdc(unsigned bank)
{
    theron_v1_vdc_device_init(&vdc);
    memset(vdc.vram, 0x5a, sizeof vdc.vram);
    theron_v1_vdc_device_set_vwr_observer(&vdc, observe, NULL);
    uint8_t flag = 0x80;
    writes = 0;
    uint16_t source = bank ? 0x1380 : 0x3140;
    assert(theron_v1_scene_irq_vdc_work(&vdc, &flag, (uint8_t)bank));
    assert(!flag && writes == 2 && addresses[0] == source && addresses[1] == source + 1);
    assert(vdc.ports.selected == 2 && vdc.ports.registers[8] == (bank ? 0xc8 : 0));
    assert(vdc.ports.registers[0x10] == source &&
           vdc.ports.registers[0x11] == source + 2 &&
           vdc.ports.registers[0x12] == 0x06fd && vdc.dma.running);
    Theron_V1_VdcDevice before = vdc;
    flag = 1;
    assert(!theron_v1_scene_irq_vdc_work(&vdc, &flag, 0));
    assert(flag == 1 && !memcmp(&before, &vdc, sizeof vdc));
    unsigned cycles = 0;
    for (;;) {
        Theron_V1_VdcDmaStep step = theron_v1_vdc_device_dma_cycle(&vdc);
        ++cycles;
        if (step == THERON_V1_DMA_COMPLETE) break;
        assert(step == THERON_V1_DMA_READ || step == THERON_V1_DMA_WRITE);
    }
    assert(cycles == 2u * 1790u);
    for (unsigned i = 0; i < 1792u * 2u; ++i) assert(!vdc.vram[2u*source + i]);
    assert(vdc.vram[2u*source - 1u] == 0x5a && vdc.vram[2u*(source + 1792u)] == 0x5a);
    flag = 0;
    uint16_t by = vdc.ports.registers[8];
    assert(theron_v1_scene_irq_vdc_work(&vdc, &flag, (uint8_t)!bank));
    assert(!vdc.dma.running && vdc.ports.selected == 2 && vdc.ports.registers[8] == by);
}

int main(int argc, char **argv)
{
    uint8_t ram[256];
    for (unsigned i = 0; i < sizeof ram; ++i) ram[i] = (uint8_t)(i * 13u + 7u);
    if (argc == 3) {
        /* Source palette window used by the existing authenticated scene
         * palette test. The Python verifier checks the complete BIN hash. */
        bool us = !strcmp(argv[1], "us");
        if (!us && strcmp(argv[1], "jp")) return 77;
        FILE *f = fopen(argv[2], "rb");
        assert(f);
        size_t start = (us ? 0x82000u : 0x81800u) + 14u * 8192u + 0xbf7u;
        for (unsigned i = 0; i < sizeof ram; ++i) {
            size_t user = start + i;
            assert(!fseek(f, (long)((user / 2048u) * 2352u + 16u + user % 2048u), SEEK_SET));
            int b = fgetc(f);
            assert(b != EOF);
            ram[i] = (uint8_t)b;
        }
        fclose(f);
        if (!us) assert(color(ram + 2) == 0x92u);
    } else if (argc != 1) return 77;
    check_palette(ram);
    check_order(ram);
    check_vdc(0);
    check_vdc(1);
    puts("PASS: live palette queue and VDC IRQ DMA work");
    return 0;
}
