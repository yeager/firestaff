#include "theron_v1_scene_sprite_irq_source.h"

static void port(Theron_V1_VdcDevice *vdc, uint8_t p, uint8_t v)
{
    (void)theron_v1_vdc_device_write(vdc, p, v, NULL);
}

static void word(Theron_V1_VdcDevice *vdc, uint16_t value)
{
    port(vdc, 2, (uint8_t)value);
    port(vdc, 3, (uint8_t)(value >> 8u));
}

static void sprite(TheronV1SceneSpriteIrq *s, Theron_V1_VdcDevice *vdc,
                   unsigned x)
{
    /* $D65F..$D6C1: $2E7A is the SAT Y coordinate, while
     * $2E3A and bit 0 of $2EBA form SAT X. The historical field names
     * x_low/y_low follow the source aliases, not the hardware axes. */
    if ((s->flags[x] & 0xfeu) == 2u) {
        s->x_low[x] = 0xffu;
        if (s->gate_2924 && !s->gate_2922) {
            unsigned next = (unsigned)s->y_low[0] + 2u;
            s->y_low[x] = (uint8_t)next;
            s->flags[x] = (uint8_t)(((s->flags[0] + (next >> 8u)) & 1u) | 2u);
            s->x_low[x] = (uint8_t)(s->x_low[0] + 2u);
        }
    }
    uint8_t y = x == 0u && s->gate_2922 ? 0xffu : s->x_low[x];
    word(vdc, (uint16_t)(y + 0x40u));
    unsigned horizontal = (unsigned)s->y_low[x] + 0x20u;
    word(vdc, (uint16_t)((horizontal & 0xffu) |
        (((s->flags[x] & 1u) + (horizontal >> 8u)) << 8u)));
    word(vdc, (uint16_t)(0x0378u + 2u*x));
    uint8_t kind = s->flags[x] & 0xfeu;
    word(vdc, (uint16_t)(kind == 2u || kind == 0x0eu ? 0x82u : 0x80u));
}

bool theron_v1_scene_sprite_irq_source(TheronV1SceneSpriteIrq *s,
    Theron_V1_VdcDevice *vdc, bool decimal_mode)
{
    if (!s || !vdc || decimal_mode) return false;
    if (!s->dirty_2926 && !s->partial_2927) return true;
    if (vdc->dma.running) return false;
    unsigned count = s->dirty_2926 ? 64u : 2u;
    /* $D6FA or $D657, then $D64D. */
    s->dirty_2926 = 0;
    s->partial_2927 = 0;
    port(vdc, 0, 0);
    word(vdc, 0x7f00);
    port(vdc, 0, 2);
    for (unsigned x = 0; x < count; ++x) sprite(s, vdc, x);
    return true;
}
