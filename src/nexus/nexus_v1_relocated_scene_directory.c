#include "nexus_v1_relocated_scene_directory.h"
#include "nexus_v1_scene_material_binding.h"
#include <stdlib.h>
#include <string.h>

/* Japanese LEV00 Structure3 is relocated in WRAM at 0x060d0564 in
 * the frame 8037 capture. Directory entries and mesh header pointers
 * retain the source offsets relative to the relocated payload base.
 * See docs/nexus/nexus_relocated_scene_directory.md. */

static uint32_t read16(const uint8_t *p)
{
    return ((uint32_t)p[0] << 8) | p[1];
}

static uint32_t read32(const uint8_t *p)
{
    return (read16(p) << 16) | read16(p + 2);
}

static const uint8_t *span(const uint8_t *data, size_t size,
                           uint64_t offset, uint64_t length)
{
    if (offset > size || length > (uint64_t)size - offset) return NULL;
    return data + (size_t)offset;
}

static void write32(uint8_t *p, uint32_t value)
{
    p[0] = (uint8_t)(value >> 24);
    p[1] = (uint8_t)(value >> 16);
    p[2] = (uint8_t)(value >> 8);
    p[3] = (uint8_t)value;
}

static void write16(uint8_t *p, uint16_t value)
{
    p[0] = (uint8_t)(value >> 8);
    p[1] = (uint8_t)value;
}

int nexus_v1_scene_directory_relocate_headers(const uint8_t *payload,
    size_t size, uint32_t base, uint8_t *output, size_t capacity)
{
    uint8_t *pending;
    uint32_t count, i;
    if (!payload || !output || size < 4U || capacity < size || !base ||
        (base & 3U) || size - 1U > UINT32_MAX - base) return 0;
    count = read32(payload);
    if (!count || count > 4096U || count > (size - 4U) / 4U) return 0;
    pending = (uint8_t *)malloc(size);
    if (!pending) return 0;
    memcpy(pending, payload, size);
    for (i = 0; i < count; ++i) {
        uint32_t offset = read32(payload + 4U + (size_t)i * 4U);
        const uint8_t *header;
        unsigned field;
        uint32_t j;
        if ((offset & 3U) || offset < 4U + count * 4U ||
            !(header = span(payload, size, offset, 24U))) goto failed;
        for (j = 0; j < i; ++j) {
            uint32_t prior = read32(payload + 4U + (size_t)j * 4U);
            if ((uint64_t)offset < (uint64_t)prior + 24U &&
                (uint64_t)prior < (uint64_t)offset + 24U) goto failed;
        }
        write32(pending + 4U + (size_t)i * 4U, base + offset);
        for (field = 8U; field <= 20U; field += 4U) {
            uint32_t pointer = read32(header + field);
            if (pointer >= size && pointer != 0U) goto failed;
            write32(pending + offset + field, pointer ? base + pointer : 0U);
        }
    }
    memcpy(output, pending, size);
    free(pending);
    return 1;
failed:
    free(pending);
    return 0;
}

int nexus_v1_scene_directory_entry_address(const uint8_t *data, size_t size,
    uint32_t base, uint32_t index, uint32_t *address)
{
    uint32_t count, entry;
    if (!data || !address || size < 4U || !base || (base & 3U) ||
        size - 1U > UINT32_MAX - base) return 0;
    count = read32(data);
    if (!count || count > 4096U || count > (size - 4U) / 4U || index >= count)
        return 0;
    entry = read32(data + 4U + (size_t)index * 4U);
    if ((entry & 3U) || entry < base || entry - base < 4U + count * 4U ||
        entry - base > size || size - (entry - base) < 24U) return 0;
    *address = entry;
    return 1;
}

int nexus_v1_scene_directory_relocate_materials(const uint8_t *payload,
    size_t size, uint32_t base, uint16_t mesh_word_add, uint16_t material_base,
    uint8_t *output, size_t capacity)
{
    uint8_t *pending;
    uint32_t count;
    int ok = 0;
    if (!payload || !output || size < 4 || capacity < size) return 0;
    pending = malloc(size);
    if (!pending) return 0;
    if (!nexus_v1_scene_directory_relocate_headers(payload, size, base, pending, size)) goto done;
    count = read32(payload);
    /* 0601847a adds R7 to each mesh word. 060184ce..060184e6
     * conditionally adds R6 to each face's material selector. */
    for (uint32_t i = 0; i < count; ++i) {
        uint32_t header_offset = read32(payload + 4u + (size_t)i*4u);
        const uint8_t *header = payload + header_offset;
        uint32_t face_offset = read32(header + 16);
        uint32_t faces = read16(header + 6);
        if (faces && (!face_offset || (face_offset & 1u) ||
            !span(payload, size, face_offset, (uint64_t)faces * 12u))) goto done;
        write16(pending + header_offset, (uint16_t)(read16(header) + mesh_word_add));
        for (uint32_t j = 0; j < faces; ++j) {
            size_t offset = face_offset + (size_t)j*12u;
            const uint8_t *face = payload + offset;
            write16(pending + offset + 10u, nexus_v1_scene_material_relocate(
                (uint16_t)read16(face + 8), (uint16_t)read16(face + 10), material_base));
        }
    }
    memcpy(output, pending, size);
    ok = 1;
done:
    free(pending);
    return ok;
}

Nexus_SceneDirectoryResult nexus_v1_relocated_scene_directory_bind(
    const uint8_t *memory, size_t memory_size, uint32_t memory_base,
    uint32_t directory_address, const uint8_t *payload, size_t payload_size,
    uint32_t mesh_address, uint32_t *entry_index)
{
    const uint8_t *src_dir, *dst_dir;
    uint64_t base_offset;
    uint32_t count, i, found = UINT32_MAX;
    if (!memory || !payload || !entry_index || directory_address < memory_base ||
        (directory_address & 3u) || payload_size < 4)
        return NEXUS_SCENE_DIRECTORY_INVALID;
    count = read32(payload);
    if (!count || count > 4096) return NEXUS_SCENE_DIRECTORY_INVALID;
    base_offset = (uint64_t)directory_address - memory_base;
    src_dir = span(payload, payload_size, 0, 4 + (uint64_t)count * 4);
    dst_dir = span(memory, memory_size, base_offset, 4 + (uint64_t)count * 4);
    if (!src_dir || !dst_dir || read32(dst_dir) != count)
        return NEXUS_SCENE_DIRECTORY_INVALID;
    for (i = 0; i < count; ++i) {
        uint32_t offset = read32(src_dir + 4 + (size_t)i * 4);
        uint64_t address = (uint64_t)directory_address + offset;
        const uint8_t *src, *dst;
        uint32_t j;
        if ((offset & 3u) || address > UINT32_MAX ||
            read32(dst_dir + 4 + (size_t)i * 4) != address)
            return NEXUS_SCENE_DIRECTORY_INVALID;
        src = span(payload, payload_size, offset, 24);
        dst = span(memory, memory_size, base_offset + offset, 24);
        if (!src || !dst || read16(src + 2) != read16(dst + 2) ||
            read32(src + 4) != read32(dst + 4))
            return NEXUS_SCENE_DIRECTORY_INVALID;
        /* The first word and face data can be modified by the loader.
         * The four header pointer fields retain the source offsets. */
        for (j = 8; j <= 20; j += 4) {
            uint32_t source_offset = read32(src + j);
            uint64_t relocated = source_offset ? (uint64_t)directory_address + source_offset : 0;
            if (source_offset > payload_size || relocated > UINT32_MAX ||
                read32(dst + j) != relocated)
                return NEXUS_SCENE_DIRECTORY_INVALID;
        }
        if (address == mesh_address) {
            if (found != UINT32_MAX) return NEXUS_SCENE_DIRECTORY_INVALID;
            found = i;
        }
    }
    if (found == UINT32_MAX) return NEXUS_SCENE_DIRECTORY_EXTERNAL;
    {
        uint32_t offset = read32(src_dir + 4 + (size_t)found * 4);
        const uint8_t *header = span(payload, payload_size, offset, 24);
        uint32_t vo = read32(header + 8), fo = read32(header + 16);
        uint32_t nv = read16(header + 4), nf = read16(header + 6), j;
        const uint8_t *sv = span(payload, payload_size, vo, (uint64_t)nv * 12);
        const uint8_t *sf = span(payload, payload_size, fo, (uint64_t)nf * 12);
        const uint8_t *rv = span(memory, memory_size, base_offset + vo, (uint64_t)nv * 12);
        const uint8_t *rf = span(memory, memory_size, base_offset + fo, (uint64_t)nf * 12);
        if (!nv || !nf || !vo || !fo || !sv || !sf || !rv || !rf ||
            memcmp(sv, rv, (size_t)nv * 12)) return NEXUS_SCENE_DIRECTORY_INVALID;
        for (j = 0; j < nf; ++j)
            if (memcmp(sf + (size_t)j * 12, rf + (size_t)j * 12, 8))
                return NEXUS_SCENE_DIRECTORY_INVALID;
    }
    *entry_index = found;
    return NEXUS_SCENE_DIRECTORY_BOUND;
}

Nexus_SceneDirectoryResult nexus_v1_relocated_scene_face_bind(
    const uint8_t *memory, size_t memory_size, uint32_t memory_base,
    uint32_t directory_address, const uint8_t *payload, size_t payload_size,
    uint32_t scene_node, uint32_t face_address, uint16_t material_base,
    Nexus_V1_RelocatedFaceOwner *output)
{
    Nexus_V1_RelocatedFaceOwner result;
    Nexus_SceneDirectoryResult status;
    const uint8_t *node, *entry, *source, *runtime;
    uint32_t mesh, faces, count, entry_offset, face_offset;
    uint64_t relative;
    if (!memory || !payload || !output || scene_node < memory_base || (scene_node & 3u) ||
        !(node = span(memory, memory_size, (uint64_t)scene_node - memory_base, 36)))
        return NEXUS_SCENE_DIRECTORY_INVALID;
    mesh = read32(node + 24);
    status = nexus_v1_relocated_scene_directory_bind(memory, memory_size, memory_base,
        directory_address, payload, payload_size, mesh, &result.entry_index);
    if (status != NEXUS_SCENE_DIRECTORY_BOUND) return status;
    if (mesh < memory_base || !(entry = span(memory, memory_size,
            (uint64_t)mesh - memory_base, 24))) return NEXUS_SCENE_DIRECTORY_INVALID;
    faces = read32(entry + 16);
    count = read16(entry + 6);
    if (face_address < faces || (face_address - faces) % 12u ||
        (face_address - faces) / 12u >= count) return NEXUS_SCENE_DIRECTORY_INVALID;
    result.face_index = (face_address - faces) / 12u;
    entry_offset = read32(payload + 4u + (size_t)result.entry_index * 4u);
    entry = span(payload, payload_size, entry_offset, 24);
    if (!entry) return NEXUS_SCENE_DIRECTORY_INVALID;
    face_offset = read32(entry + 16);
    relative = (uint64_t)face_offset + (uint64_t)result.face_index * 12u;
    source = span(payload, payload_size, relative, 12);
    runtime = face_address >= memory_base ? span(memory, memory_size,
        (uint64_t)face_address - memory_base, 12) : NULL;
    if (!source || !runtime || relative > UINT32_MAX || memcmp(source, runtime, 10) ||
        read16(runtime + 10) != nexus_v1_scene_material_relocate(
            (uint16_t)read16(source + 8), (uint16_t)read16(source + 10), material_base))
        return NEXUS_SCENE_DIRECTORY_INVALID;
    result.payload_face_offset = (uint32_t)relative;
    *output = result;
    return NEXUS_SCENE_DIRECTORY_BOUND;
}
