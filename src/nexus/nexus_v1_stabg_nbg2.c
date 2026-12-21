#include "nexus_v1_stabg_nbg2.h"

#include <string.h>

static unsigned stabg_word(const uint8_t *p)
{
    return ((unsigned)p[0] << 8U) | p[1];
}

static uint32_t stabg_long(const uint8_t *p)
{
    return ((uint32_t)stabg_word(p) << 16) | stabg_word(p + 2);
}

int nexus_v1_stabg_nbg2_initialize_names(const uint8_t *dm, size_t size,
    int verified, uint8_t *vram, size_t vram_size)
{
    const uint32_t vdp2_base = UINT32_C(0x25e00000);
    uint32_t destination, name;
    size_t offset, i;
    /* 060380bc selects layer two. 060380d4 clears its first 64 bytes,
     * then 060380f8..06038104 fills 0x1000 bytes with the name at
     * 0604b948 through the 06027ce0 longword fill routine. */
    if (!verified || !dm || size < 0x3b94cu || !vram || vram_size != 0x80000u ||
        stabg_word(dm + 0x280d4) != 0xd336u ||
        stabg_word(dm + 0x280d6) != 0xe540u ||
        stabg_word(dm + 0x280f8) != 0x954fu ||
        stabg_word(dm + 0x28104) != 0x422bu ||
        stabg_word(dm + 0x2819a) != 0x1000u ||
        stabg_word(dm + 0x17ce8) != 0x2762u ||
        stabg_word(dm + 0x17cee) != 0x8ffbu) return 0;
    destination = stabg_long(dm + 0x3b90c);
    name = stabg_long(dm + 0x3b948);
    if (destination < vdp2_base || destination - vdp2_base > vram_size - 0x1000u)
        return 0;
    offset = destination - vdp2_base;
    if (offset != 0x60000u) return 0;
    for (i = 0; i < 0x1000u; i += 4) {
        vram[offset + i] = (uint8_t)(name >> 24);
        vram[offset + i + 1] = (uint8_t)(name >> 16);
        vram[offset + i + 2] = (uint8_t)(name >> 8);
        vram[offset + i + 3] = (uint8_t)name;
    }
    return 1;
}

int nexus_v1_stabg_nbg2_rebuild_names(const uint8_t *dm, size_t size,
    int verified, size_t count, uint8_t *vram, size_t vram_size)
{
    uint32_t name;
    size_t i;
    if (!verified || !dm || size < 0x3b94cu || !vram || vram_size != 0x80000u ||
        count > NEXUS_STABG_NBG2_MAX_SLOTS) return 0;
    name = stabg_long(dm + 0x3b948);
    for (i = 0; i < 0x1000u / 4u; ++i) {
        size_t row = i / 64u, column = i % 64u;
        if (row < 6u && column >= 1u && column < 1u + count * 8u) continue;
        if (stabg_long(vram + 0x60000u + i * 4u) != name) return 0;
    }
    return nexus_v1_stabg_nbg2_initialize_names(dm, size, verified, vram, vram_size);
}

const uint8_t *nexus_v1_stabg_nbg2_tiles(const Nexus_UI_Manager *manager)
{
    const Nexus_UI_Surface *surface;
    if (!manager || !manager->stabg_tiles) return NULL;
    surface = &manager->surfaces[NEXUS_SURFACE_STABG];
    if (!surface->source_palette_loaded || surface->source_bytes_size != 53744U ||
        surface->source_bytes_fnv1a64 != UINT64_C(0xe6db639420cb1033)) return NULL;
    return manager->stabg_tiles->tiles;
}

int nexus_v1_stabg_nbg2_initialize_tiles(const Nexus_UI_Manager *manager,
    uint8_t *vram, size_t vram_size)
{
    const uint8_t *tiles = nexus_v1_stabg_nbg2_tiles(manager);
    if (!tiles || !vram || vram_size != 0x80000U) return 0;
    memcpy(vram + 0x64000U, tiles, 791U * 64U);
    return 1;
}

int nexus_v1_stabg_nbg2_initialize_stat_palette(const Nexus_UI_Manager *manager,
    uint8_t *cram, size_t cram_size)
{
    const Nexus_UI_Surface *surface;
    unsigned slot, entry;
    if (!nexus_v1_stabg_nbg2_tiles(manager) || !cram || cram_size != 4096U)
        return 0;
    surface = &manager->surfaces[NEXUS_SURFACE_STABG];
    for (slot = 1; slot <= 4; ++slot) for (entry = 1; entry <= 3; entry += 2) {
        unsigned index = slot * 16U + entry;
        uint16_t color = surface->source_palette_bgr555[index];
        cram[index * 2U] = (uint8_t)(color >> 8);
        cram[index * 2U + 1U] = (uint8_t)color;
    }
    return 1;
}

int nexus_v1_stabg_nbg2_upload_retail(const Nexus_UI_Manager *manager,
    const int *maps, size_t count, uint8_t *vram, size_t vram_size,
    uint8_t *cram, size_t cram_size, uint32_t page)
{
    const uint32_t base = 0x64000u;
    const Nexus_UI_StabgTiles *tiles;
    const Nexus_UI_Surface *surface;
    uint8_t used[256] = {0};
    size_t slot, cell, pixel;
    if (!manager || !(tiles = manager->stabg_tiles) || !maps || !count || count > 4U ||
        !vram || vram_size != 0x80000U || !cram || cram_size != 4096U ||
        page != 0x60000U || stabg_long(vram + page) != 0x00003200u ||
        memcmp(vram + base, tiles->tiles, sizeof(tiles->tiles))) return 0;
    surface = &manager->surfaces[NEXUS_SURFACE_STABG];
    if (!surface->source_palette_loaded || surface->source_bytes_size != 53744U ||
        surface->source_bytes_fnv1a64 != UINT64_C(0xe6db639420cb1033)) return 0;
    for (slot = 0; slot < count; ++slot) {
        if (maps[slot] < 1 || maps[slot] > 8) return 0;
        for (cell = 0; cell < 48U; ++cell) {
            unsigned tile = (tiles->cells[maps[slot] - 1][cell] >> 1U) & 0x7ffU;
            if (tile >= 791U) return 0;
            for (pixel = 0; pixel < 64U; ++pixel) used[tiles->tiles[tile * 64U + pixel]] = 1;
        }
    }
    for (slot = 0; slot < count; ++slot) for (cell = 0; cell < 48U; ++cell) {
        unsigned source = tiles->cells[maps[slot] - 1][cell];
        unsigned tile = (source >> 1U) & 0x7ffU;
        unsigned address = (base + tile * 64U) >> 5U;
        size_t offset = page + ((cell / 8U) * 64U + 1U + slot * 8U + cell % 8U) * 4U;
        vram[offset] = source & 0x4000U ? 0x40U : 0U;
        vram[offset + 1U] = 0;
        vram[offset + 2U] = (uint8_t)(address >> 8U);
        vram[offset + 3U] = (uint8_t)address;
    }
    for (pixel = 1; pixel < 256U; ++pixel) if (used[pixel]) {
        uint16_t color = surface->source_palette_bgr555[pixel];
        cram[pixel * 2U] = (uint8_t)(color >> 8U);
        cram[pixel * 2U + 1U] = (uint8_t)color;
    }
    return 1;
}

int nexus_v1_stabg_nbg2_detect_panels(const Nexus_UI_Manager *manager,
    const uint8_t *vram, size_t vram_size, const uint8_t *cram, size_t cram_size,
    uint32_t page, size_t *count, int *leader)
{
    const Nexus_UI_Surface *surface;
    size_t slot, x, y, found = 0;
    int selected = -1, empty_seen = 0;
    if (!manager || !vram || vram_size != 0x80000U || !cram || cram_size != 4096U ||
        !count || !leader || (page & 0x3fffU) || page > 0x80000U - 0x4000U) return 0;
    surface = &manager->surfaces[NEXUS_SURFACE_STABG];
    if (!surface->source_palette_loaded || surface->source_bytes_size != 53744U ||
        surface->source_bytes_fnv1a64 != UINT64_C(0xe6db639420cb1033)) return 0;
    for (slot = 0; slot < 4U; ++slot) {
        const uint8_t *leader_panel = nexus_ui_stabg_panel_pixels(manager, (int)slot + 1);
        const uint8_t *other_panel = nexus_ui_stabg_panel_pixels(manager, (int)slot + 5);
        int matches_leader = 1, matches_other = 1, empty = 1;
        if (!leader_panel || !other_panel) return 0;
        for (y = 0; y < 48U; ++y) for (x = 0; x < 64U; ++x) {
            size_t name = page + ((y / 8U) * 64U + 1U + slot * 8U + x / 8U) * 4U;
            unsigned attr = stabg_word(vram + name);
            unsigned address = (stabg_word(vram + name + 2U) & 0x7fffU) * 32U;
            unsigned py = attr & 0x8000U ? 7U - y % 8U : y % 8U;
            unsigned px = attr & 0x4000U ? 7U - x % 8U : x % 8U;
            uint8_t pixel = vram[(address + py * 8U + px) & 0x7ffffU];
            if (attr & 0x70U) return 0;
            if (pixel) {
                unsigned color = surface->source_palette_bgr555[pixel];
                if (stabg_word(cram + (unsigned)pixel * 2U) != color) {
                    matches_leader = matches_other = 0;
                }
                empty = 0;
            }
            if (pixel != leader_panel[y * 64U + x]) matches_leader = 0;
            if (pixel != other_panel[y * 64U + x]) matches_other = 0;
        }
        if (empty) {
            empty_seen = 1;
        } else {
            if (empty_seen || matches_leader == matches_other) return 0;
            if (matches_leader) {
                if (selected >= 0) return 0;
                selected = (int)slot;
            }
            ++found;
        }
    }
    if (found && selected < 0) return 0;
    *count = found;
    *leader = selected;
    return 1;
}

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
