#ifndef NEXUS_V1_LOADER_BASES_H
#define NEXUS_V1_LOADER_BASES_H

#include <stddef.h>
#include <stdint.h>

typedef struct {
    uint16_t palette_base, material_base;
    uint16_t palette_count, descriptor_count, next_material;
} Nexus_V1_LoaderBases;

/* Bind the live loader header and the grid-flag builder's counts.
 * Header words at +4 and +8 are the palette and material bases.
 * The next material selector follows SH-2 16-bit addition.
 * The caller owns header provenance, VRAM and allocation lifetime.
 */
int nexus_v1_loader_bases(const uint8_t *header, size_t size,
                            uint32_t descriptor_count, uint32_t palette_count,
                            Nexus_V1_LoaderBases *output);
#endif
