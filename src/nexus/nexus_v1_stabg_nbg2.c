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
    result.character_base = character_base;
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

int nexus_v1_stabg_nbg2_upload(const Nexus_V1_StabgNbg2Panels *panels,
    uint8_t *vram, size_t vram_size, uint8_t *cram, size_t cram_size,
    uint32_t name_page_base, unsigned first_column, unsigned first_row)
{
    size_t slot, x, y, tile, bytes;
    uint32_t base;
    uint8_t used[256] = {0};
    if (!panels || !vram || !cram || vram_size != 0x80000U ||
        cram_size != 4096U || !panels->slot_count ||
        panels->slot_count > NEXUS_STABG_NBG2_MAX_SLOTS ||
        (name_page_base & 0x3fffU) || name_page_base > 0x80000U - 0x4000U ||
        first_column > 64U - panels->slot_count * 8U || first_row > 64U - 6U)
        return 0;
    base = panels->character_base;
    bytes = panels->slot_count * NEXUS_STABG_NBG2_TILES_PER_SLOT * 64U;
    if ((base & 31U) || base >= 0x80000U || bytes > 0x80000U - base ||
        (base < name_page_base + 0x4000U && name_page_base < base + bytes))
        return 0;
    /* Validate names before writing either destination. */
    for (slot = 0; slot < panels->slot_count; ++slot)
        for (y = 0; y < 6U; ++y) for (x = 0; x < 8U; ++x) {
            const uint8_t *name = panels->names[slot][y][x];
            uint32_t address;
            tile = slot * 48U + y * 8U + x;
            address = (((uint32_t)name[2] << 8U) | name[3]) * 32U;
            if (name[0] || name[1] || address != base + tile * 64U) return 0;
        }
    memcpy(vram + base, panels->characters, bytes);
    /* Preserve palette entries owned by other HUD sprites and layers. */
    for (tile = 0; tile < bytes; ++tile)
        used[((const uint8_t *)panels->characters)[tile]] = 1U;
    for (tile = 1; tile < 256U; ++tile)
        if (used[tile]) memcpy(cram + tile * 2U, panels->cram + tile * 2U, 2U);
    for (slot = 0; slot < panels->slot_count; ++slot)
        for (y = 0; y < 6U; ++y)
            memcpy(vram + name_page_base +
                   ((first_row + y) * 64U + first_column + slot * 8U) * 4U,
                   panels->names[slot][y], 8U * 4U);
    return 1;
}
