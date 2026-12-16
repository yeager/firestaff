#include "theron_v1_display_geometry.h"

static void select_register(Theron_V1_VdcDevice *vdc, uint8_t reg)
{
    (void)theron_v1_vdc_device_write(vdc, 0, reg, NULL);
}

static void write_word(Theron_V1_VdcDevice *vdc, uint8_t reg, uint16_t word)
{
    select_register(vdc, reg);
    (void)theron_v1_vdc_device_write(vdc, 2, (uint8_t)word, NULL);
    (void)theron_v1_vdc_device_write(vdc, 3, (uint8_t)(word >> 8), NULL);
}

bool theron_v1_display_geometry_mode(Theron_V1_DisplayGeometryShadows *s,
    Theron_V1_VdcDevice *vdc, uint8_t mode)
{
    if (!s || !vdc) return false;
    s->mwr = (uint8_t)((s->mwr & 0x8fu) | ((mode & 7u) << 4u));
    s->selected = 9u;
    select_register(vdc, 9u);
    (void)theron_v1_vdc_device_write(vdc, 2, s->mwr, NULL);
    return true;
}

bool theron_v1_display_geometry_apply(Theron_V1_DisplayGeometryShadows *s,
    Theron_V1_VdcDevice *vdc, uint8_t *vce_control,
    uint8_t mode, uint8_t columns, uint8_t rows)
{
    unsigned lines, hsync, htotal, vsync, vcr;
    if (!s || !vdc || !vce_control || !(mode & 1u) ||
        columns < 16u || columns > 44u || rows < 10u || rows > 30u)
        return false;
    s->mode = mode & 5u;
    s->columns = columns;
    s->rows = rows;
    /* E341-E378. The LSR carry is included in the VCR addition. */
    lines = (unsigned)rows * 8u;
    vsync = ((~(lines >> 1u)) + 0x88u) & 255u;
    vcr = (((lines + 1u) >> 1u) + 0x7eu) & 255u;
    write_word(vdc, 0x0cu, (uint16_t)((vsync << 8u) | 2u));
    write_word(vdc, 0x0du, (uint16_t)(lines - 1u));
    write_word(vdc, 0x0eu, (uint16_t)vcr);
    /* E379-E380 writes VCE control before E30B-E33C horizontal setup. */
    *vce_control = s->mode ^ 4u;
    hsync = ((~((unsigned)columns >> 1u)) + 0x19u) & 255u;
    htotal = ((~(hsync + columns)) + 0x35u) & 255u;
    write_word(vdc, 0x0au, (uint16_t)((hsync << 8u) | 3u));
    write_word(vdc, 0x0bu, (uint16_t)((htotal << 8u) | (columns - 1u)));
    /* E272 preserves bits 4-6 of $2242 and replaces the other bits. */
    s->mwr = (s->mwr & 0x70u) | 0x0au;
    s->selected = 9u;
    select_register(vdc, 9u);
    (void)theron_v1_vdc_device_write(vdc, 2, s->mwr, NULL);
    return true;
}

bool theron_v1_display_geometry_game_finish(Theron_V1_VdcDevice *vdc)
{
    if (!vdc) return false;
    select_register(vdc, 0x0au);
    (void)theron_v1_vdc_device_write(vdc, 3, 5u, NULL);
    select_register(vdc, 0x0bu);
    (void)theron_v1_vdc_device_write(vdc, 3, 3u, NULL);
    return true;
}
