#include "nexus_v1_scene_load.h"
#include "nexus_v1_scene_texture_bank.h"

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
