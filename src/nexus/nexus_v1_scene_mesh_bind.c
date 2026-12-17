#include "nexus_v1_scene_mesh_bind.h"
#include <string.h>

static uint16_t read16(const uint8_t *p)
{
    return (uint16_t)(((unsigned)p[0] << 8) | p[1]);
}

static uint32_t read32(const uint8_t *p)
{
    return ((uint32_t)read16(p) << 16) | read16(p + 2);
}

static const uint8_t *memory_span(const uint8_t *memory, size_t size,
                                  uint32_t base, uint32_t address, size_t length)
{
    size_t offset;
    if (address < base) return NULL;
    offset = address - base;
    if (offset > size || length > size - offset) return NULL;
    return memory + offset;
}

static int payload_span(size_t size, uint32_t offset, size_t count, size_t stride)
{
    return offset <= size && count <= (size - offset) / stride;
}

int nexus_v1_scene_mesh_match(const uint8_t *memory, size_t memory_size,
                              uint32_t memory_base, uint32_t mesh_address,
                              const uint8_t *payload, size_t payload_size,
                              Nexus_V1_SceneMeshMatch *output)
{
    Nexus_V1_SceneMeshMatch match = {0, UINT32_MAX};
    const uint8_t *header, *vertices, *faces;
    uint16_t nv, nf;
    uint32_t count, i;
    if (!memory || !payload || !output || payload_size < 4 || (mesh_address & 3u)) return 0;
    header = memory_span(memory, memory_size, memory_base, mesh_address, 24);
    if (!header) return 0;
    nv = read16(header + 4);
    nf = read16(header + 6);
    if (!nv || !nf) return 0;
    vertices = memory_span(memory, memory_size, memory_base, read32(header + 8), (size_t)nv * 12);
    faces = memory_span(memory, memory_size, memory_base, read32(header + 16), (size_t)nf * 12);
    if (!vertices || !faces) return 0;
    count = read32(payload);
    if (count > (payload_size - 4) / 4) return 0;
    for (i = 0; i < count; ++i) {
        uint32_t h = read32(payload + 4 + (size_t)i * 4), v, f;
        const uint8_t *entry;
        size_t j;
        if (!payload_span(payload_size, h, 1, 40)) return 0;
        entry = payload + h;
        v = read32(entry + 8);
        f = read32(entry + 16);
        if (!payload_span(payload_size, v, read16(entry + 4), 12) ||
            !payload_span(payload_size, f, read16(entry + 6), 12)) return 0;
        if (read16(entry + 4) != nv || read16(entry + 6) != nf ||
            memcmp(vertices, payload + v, (size_t)nv * 12)) continue;
        for (j = 0; j < nf; ++j)
            if (memcmp(faces + j * 12, payload + f + j * 12, 8)) break;
        if (j != nf) continue;
        ++match.match_count;
        match.unique_entry = match.match_count == 1 ? i : UINT32_MAX;
    }
    *output = match;
    return 1;
}
