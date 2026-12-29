#ifndef DM1_MODERN_VEXIRK_PALETTE_H
#define DM1_MODERN_VEXIRK_PALETTE_H

#include <math.h>
#include <stdint.h>
#include "dm1_modern_scene.h"

/* G627/G630 robe and sash use source indices 3/5 and 5/8 respectively.
 * remap is the F0115 D2/D3 table with F0093's active slots 9/10 restored
 * to identity, since the palette bank already contains their RGB values. */
static inline int dm1_modern_bind_vexirk_palette(
    Dm1ModernPrimitive *p, const uint8_t rgb6[256][3],
    const uint8_t remap[16])
{
    if (!p) return 0;
    p->sourceVexirkPaletteValid = 0;
    if (!rgb6 || !remap || p->kind != DM1_MODERN_CREATURE ||
        !p->sourceCreatureMesh || p->sourceCreatureType != 14) return 0;
    const unsigned indices[2] = {p->creatureAttack >= 0.5f ? 5u : 3u,
                                 p->creatureAttack >= 0.5f ? 8u : 5u};
    for (unsigned i = 0; i < 2; ++i) {
        unsigned mapped = remap[indices[i]];
        if (mapped >= 16u) return 0;
        for (unsigned c = 0; c < 3; ++c) {
            uint8_t value = rgb6[16u + mapped][c];
            if (value > 63u) return 0;
            p->sourceVexirkRobeRgb6[i][c] = value;
        }
    }
    p->sourceVexirkPaletteValid = 1;
    return 1;
}

/* Source RGB is an albedo proxy. Geometry relief, roughness, metallic,
 * scene lighting and shadowing remain owned by the Modern renderer. */
static inline float dm1_modern_rgb6_linear(uint8_t value)
{
    float s = (float)value / 63.0f;
    return s <= 0.04045f ? s / 12.92f : powf((s + 0.055f) / 1.055f, 2.4f);
}

static inline void dm1_modern_vexirk_robe_color(
    const Dm1ModernPrimitive *p, unsigned region, float color[3])
{
    if (!p || !color || !p->sourceVexirkPaletteValid || region > 1u) return;
    for (unsigned c = 0; c < 3; ++c)
        color[c] = dm1_modern_rgb6_linear(p->sourceVexirkRobeRgb6[region][c]);
}

#endif
