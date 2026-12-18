#include "nexus_v1_stabg_nbg2.h"

#include <string.h>

int nexus_v1_stabg_nbg2_build(Nexus_V1_StabgNbg2Panels *output,
    const Nexus_UI_Manager *manager, const int *maps, size_t count,
    uint32_t character_base)
{
    Nexus_V1_StabgNbg2Panels result;
    const uint8_t *panels[NEXUS_STABG_NBG2_MAX_SLOTS];
    const Nexus_UI_Surface *surface;
    size_t slot, x, y, row, i;
    if (!output || !manager || !maps || !count ||
        count > NEXUS_STABG_NBG2_MAX_SLOTS || (character_base & 31U) ||
        character_base >= 0x80000U ||
        count * NEXUS_STABG_NBG2_TILES_PER_SLOT * 64U > 0x80000U - character_base)
        return 0;
    surface = &manager->surfaces[NEXUS_SURFACE_STABG];
    if (!surface->source_palette_loaded || surface->source_bytes_size != 53744U ||
        surface->source_bytes_fnv1a64 != UINT64_C(0xe6db639420cb1033)) return 0;
    for (slot = 0; slot < count; ++slot) {
        panels[slot] = nexus_ui_stabg_panel_pixels(manager, maps[slot]);
        if (!panels[slot]) return 0;
    }
    memset(&result, 0, sizeof(result));
    result.slot_count = count;
    for (i = 0; i < 256U; ++i) {
        uint16_t color = surface->source_palette_bgr555[i];
        result.cram[i * 2U] = (uint8_t)(color >> 8U);
        result.cram[i * 2U + 1U] = (uint8_t)color;
    }
    for (slot = 0; slot < count; ++slot) {
        for (y = 0; y < 6U; ++y) for (x = 0; x < 8U; ++x) {
            size_t tile = slot * 48U + y * 8U + x;
            uint32_t address = character_base + (uint32_t)tile * 64U;
            uint16_t name = (uint16_t)(address >> 5U);
            result.names[slot][y][x][2] = (uint8_t)(name >> 8U);
            result.names[slot][y][x][3] = (uint8_t)name;
            for (row = 0; row < 8U; ++row)
                memcpy(result.characters[tile] + row * 8U,
                    panels[slot] + (y * 8U + row) * 64U + x * 8U, 8U);
        }
    }
    *output = result;
    return 1;
}
