#include "nexus_v1_scene_load.h"
#include "nexus_v1_scene_texture_bank.h"
#include <stdlib.h>
#include <string.h>

static uint16_t load_word(const uint8_t *p)
{
    return (uint16_t)(((unsigned)p[0] << 8) | p[1]);
}

static uint32_t load_long(const uint8_t *p)
{
    return ((uint32_t)load_word(p) << 16) | load_word(p + 2);
}

static void load_store_word(uint8_t *p, uint16_t value)
{
    p[0] = (uint8_t)(value >> 8);
    p[1] = (uint8_t)value;
}

static int load_separate(const void *a, size_t an, const void *b, size_t bn)
{
    uintptr_t x = (uintptr_t)a, y = (uintptr_t)b;
    return a && b && !((x <= y && y - x < an) || (y < x && x - y < bn));
}

int nexus_v1_scene_load(const uint8_t *dgn, size_t size, int verified,
    const uint8_t *header, size_t header_size, uint32_t palette_vram_base,
    uint8_t *vram, size_t vram_size, uint32_t *head,
    uint8_t *descriptors, size_t descriptor_size,
    Nexus_V1_GridTextureFlags *flags, Nexus_V1_LoaderBases *bases)
{
    Nexus_V1_GridTextureFlags next_flags;
    Nexus_V1_LoaderBases next_bases;
    if (!verified || !flags || !bases) return 0;
    next_flags = *flags;
    if (!nexus_v1_scene_grid_texture_flags(dgn, size, &next_flags) ||
        !nexus_v1_loader_bases(header, header_size, next_flags.descriptor_count,
                               next_flags.allocated_count, &next_bases) ||
        !nexus_v1_scene_texture_bank_load(dgn, size, verified, 0,
            next_bases.descriptor_count, palette_vram_base, next_bases.palette_base,
            vram, vram_size, head, descriptors, descriptor_size)) return 0;
    *flags = next_flags;
    *bases = next_bases;
    return 1;
}

int nexus_v1_scene_load_work_ram(const uint8_t *dgn, size_t dgn_size, int verified,
    uint8_t *ram, size_t ram_size, uint8_t *vram, size_t vram_size)
{
    Nexus_V1_GridTextureFlags flags = {{0}, 0, 0, 0};
    Nexus_V1_LoaderBases bases;
    uint8_t header[10] = {0}, *descriptors;
    uint32_t head, palette, table;
    size_t offset, bytes;
    int ok;
    if (!verified || ram_size != 0x100000u || vram_size != 0x80000u ||
        !load_separate(ram, ram_size, vram, vram_size) ||
        !load_separate(dgn, dgn_size, ram, ram_size) ||
        !load_separate(dgn, dgn_size, vram, vram_size) ||
        !nexus_v1_scene_grid_texture_flags(dgn, dgn_size, &flags) ||
        !flags.descriptor_count || flags.descriptor_count > UINT16_MAX) return 0;
    table = load_long(ram + 0x951b4);
    palette = load_long(ram + 0x95218);
    head = load_long(ram + 0x95248);
    if (table != UINT32_C(0x0604be44) || palette < UINT32_C(0x25c00000) ||
        palette - UINT32_C(0x25c00000) >= vram_size) return 0;
    memcpy(header + 4, ram + 0x49b06, 2);
    memcpy(header + 8, ram + 0x49b0a, 2);
    offset = (table - UINT32_C(0x06000000)) + (size_t)load_word(header + 8) * 10u;
    bytes = (size_t)flags.descriptor_count * 10u;
    if (offset > ram_size || bytes > ram_size - offset) return 0;
    descriptors = malloc(bytes);
    if (!descriptors) return 0;
    ok = nexus_v1_scene_load(dgn, dgn_size, verified, header, sizeof(header),
        palette - UINT32_C(0x25c00000), vram, vram_size, &head,
        descriptors, bytes, &flags, &bases);
    if (ok) {
        /* 06018104..06018126 publishes counts and the next material.
         * 060183a0..060183f4 writes the first 32 grid flags. */
        memcpy(ram + offset, descriptors, bytes);
        load_store_word(ram + 0x49b08, bases.palette_count);
        load_store_word(ram + 0x49b0c, bases.descriptor_count);
        load_store_word(ram + 0x739dc, bases.descriptor_count);
        load_store_word(ram + 0x64622, bases.next_material);
        for (unsigned i = 0; i < 32; ++i)
            if (flags.written_mask & (UINT32_C(1) << i))
                load_store_word(ram + 0x64588 + i * 2u, flags.flags[i]);
        load_store_word(ram + 0x95248, (uint16_t)(head >> 16));
        load_store_word(ram + 0x9524a, (uint16_t)head);
    }
    free(descriptors);
    return ok;
}
