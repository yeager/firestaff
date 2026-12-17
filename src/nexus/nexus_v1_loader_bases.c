#include "nexus_v1_loader_bases.h"

static uint16_t read_word(const uint8_t *p)
{
    return (uint16_t)(((uint16_t)p[0] << 8) | p[1]);
}

int nexus_v1_loader_bases(const uint8_t *header, size_t size,
                            uint32_t descriptor_count, uint32_t palette_count,
                            Nexus_V1_LoaderBases *output)
{
    Nexus_V1_LoaderBases result;
    if (!header || size < 10 || !output || descriptor_count > UINT16_MAX ||
        palette_count > descriptor_count) return 0;
    result.palette_base = read_word(header + 4);
    result.material_base = read_word(header + 8);
    result.palette_count = (uint16_t)palette_count;
    result.descriptor_count = (uint16_t)descriptor_count;
    result.next_material = (uint16_t)(result.material_base + result.descriptor_count);
    *output = result;
    return 1;
}
