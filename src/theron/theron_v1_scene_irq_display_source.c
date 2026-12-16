#include "theron_v1_scene_irq_display_source.h"

void theron_v1_scene_irq_palette_init(TheronV1SceneIrqPalette *queue)
{
    if (queue) *queue = (TheronV1SceneIrqPalette){0x28bcu, 0u, 16u};
}

bool theron_v1_scene_irq_palette_flush(TheronV1SceneIrqPalette *queue,
    const uint8_t *ram, size_t size, TheronV1VcePalettePorts *vce)
{
    if (!queue || !vce || vce->address >= THERON_V1_VCE_COLORS) return false;
    unsigned count = queue->count;
    if (!count) return true;
    size_t needed = count < 128u ? 2u * count : 256u;
    if (queue->source != 0x28bcu || !ram || size < needed) return false;
    /* $435D clears the queue count before the port writes. Y wraps. */
    queue->count = 0;
    theron_v1_vce_palette_write(vce, 2u, (uint8_t)queue->destination);
    theron_v1_vce_palette_write(vce, 3u, (uint8_t)(queue->destination >> 8u));
    uint8_t y = 0;
    while (count--) {
        theron_v1_vce_palette_write(vce, 4u, ram[y++]);
        theron_v1_vce_palette_write(vce, 5u, ram[y++]);
    }
    return true;
}

static void select_reg(Theron_V1_VdcDevice *vdc, uint8_t reg)
{
    (void)theron_v1_vdc_device_write(vdc, 0u, reg, NULL);
}

static void data_word(Theron_V1_VdcDevice *vdc, uint16_t value)
{
    (void)theron_v1_vdc_device_write(vdc, 2u, (uint8_t)value, NULL);
    (void)theron_v1_vdc_device_write(vdc, 3u, (uint8_t)(value >> 8u), NULL);
}

static void reg_word(Theron_V1_VdcDevice *vdc, uint8_t reg, uint16_t value)
{
    select_reg(vdc, reg);
    data_word(vdc, value);
}

bool theron_v1_scene_irq_vdc_work(Theron_V1_VdcDevice *vdc,
    uint8_t *zp05, uint8_t zp06)
{
    if (!vdc || !zp05 || vdc->dma.running) return false;
    if (*zp05) {
        uint16_t source = (zp06 & 1u) ? 0x1380u : 0x3140u;
        reg_word(vdc, 0u, source);
        select_reg(vdc, 2u);
        data_word(vdc, 0u);
        data_word(vdc, 0u);
        reg_word(vdc, 0x10u, source);
        reg_word(vdc, 0x11u, (uint16_t)(source + 2u));
        reg_word(vdc, 0x12u, 0x06fdu);
        *zp05 = 0;
        reg_word(vdc, 8u, (zp06 & 1u) ? 0x00c8u : 0u);
    }
    /* $4344 selects VWR on both branches. */
    select_reg(vdc, 2u);
    return true;
}

bool theron_v1_scene_irq_display_work(TheronV1SceneIrqPalette *queue,
    const uint8_t *ram, size_t size, TheronV1VcePalettePorts *vce,
    Theron_V1_VdcDevice *vdc, uint8_t *zp05, uint8_t *zp06,
    TheronV1SceneIrqD6ed d6ed, void *context)
{
    if (!vdc || vdc->dma.running || !zp05 || !zp06 || !d6ed)
        return false;
    if (!theron_v1_scene_irq_palette_flush(queue, ram, size, vce))
        return false;
    d6ed(context);
    return theron_v1_scene_irq_vdc_work(vdc, zp05, *zp06);
}
