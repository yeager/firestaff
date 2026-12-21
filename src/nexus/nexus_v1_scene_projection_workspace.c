#include "nexus_v1_scene_projection_workspace.h"
#include <limits.h>
#include <string.h>

typedef struct { size_t start, length; } Span;

static uint32_t read32(const uint8_t *p)
{
    return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) | ((uint32_t)p[2] << 8) | p[3];
}

static uint16_t read16(const uint8_t *p) { return (uint16_t)(((uint16_t)p[0] << 8) | p[1]); }

static void write32(uint8_t *p, uint32_t v)
{
    p[0] = (uint8_t)(v >> 24); p[1] = (uint8_t)(v >> 16);
    p[2] = (uint8_t)(v >> 8); p[3] = (uint8_t)v;
}

static void write16(uint8_t *p, uint16_t v) { p[0] = (uint8_t)(v >> 8); p[1] = (uint8_t)v; }

static int span(uint32_t address, size_t count, size_t stride, size_t alignment, Span *out)
{
    if (address < UINT32_C(0x06000000) || address >= UINT32_C(0x06100000) ||
        address % alignment || count > 0x100000u / stride) return 0;
    out->start = address - UINT32_C(0x06000000);
    out->length = count * stride;
    return out->length <= 0x100000u - out->start;
}

static int overlap(Span a, Span b)
{
    return a.start < b.start + b.length && b.start < a.start + a.length;
}

/* Camera and screen pointers come from the renderer context. The face and
 * visibility pointers belong to the processing node. */
static int layout(const uint8_t *ram, size_t size, int verified, uint32_t address,
    size_t vertices, size_t faces, const Nexus_V1_SceneNodeProjectionBuffers *b, Span spans[6])
{
    if (!verified || !ram || size != 0x100000u || !b || !vertices || !faces ||
        !b->camera || !b->screen || !b->masks || !b->flags || !b->faces ||
        vertices > b->projected_vertex_capacity || faces > b->projected_face_capacity ||
        b->face_capacity < 0 || faces > (size_t)b->face_capacity ||
        !span(address, 1, 48, 4, &spans[0])) return 0;
    spans[1] = (Span){0x96880, 64};
    if (read32(ram + spans[0].start) != faces ||
        !span(read32(ram + 0x96880 + 40), vertices, 12, 4, &spans[2]) ||
        !span(read32(ram + 0x96880 + 44), vertices, 4, 4, &spans[3]) ||
        !span(read32(ram + spans[0].start + 8), faces, 4, 4, &spans[4]) ||
        !span(read32(ram + spans[0].start + 4), faces, 12, 2, &spans[5])) return 0;
    for (unsigned i = 0; i < 6; ++i)
        for (unsigned j = i + 1; j < 6; ++j)
            if (overlap(spans[i], spans[j])) return 0;
    return 1;
}

int nexus_v1_scene_projection_workspace_load(const uint8_t *ram, size_t size, int verified,
    uint32_t address, size_t vertices, size_t faces, Nexus_V1_SceneNodeProjectionBuffers *b)
{
    Span s[6];
    if (!layout(ram, size, verified, address, vertices, faces, b, s)) return 0;
    for (size_t i = 0; i < vertices; ++i) {
        const uint8_t *p = ram + s[2].start + i * 12;
        uint32_t xyz[3] = {read32(p), read32(p + 4), read32(p + 8)};
        /* Preserve the source's two's-complement bit patterns. */
        memcpy(&b->camera[i].x, &xyz[0], 4);
        memcpy(&b->camera[i].y, &xyz[1], 4);
        memcpy(&b->camera[i].z, &xyz[2], 4);
        b->screen[i][0] = read16(ram + s[3].start + i * 4);
        b->screen[i][1] = read16(ram + s[3].start + i * 4 + 2);
    }
    for (size_t i = 0; i < faces; ++i) b->flags[i] = read32(ram + s[4].start + i * 4);
    return 1;
}

int nexus_v1_scene_projection_workspace_store(uint8_t *ram, size_t size, int verified,
    uint32_t address, size_t vertices, size_t faces, const Nexus_V1_SceneNodeProjectionBuffers *b)
{
    Span s[6];
    if (!layout(ram, size, verified, address, vertices, faces, b, s)) return 0;
    for (size_t i = 0; i < vertices; ++i) {
        unsigned mask = b->masks[i];
        const uint8_t *p = ram + s[2].start + i * 12;
        /* Unwritten components must still match the loaded workspace. */
        if (mask & ~31u || (!(mask & 1u) && read32(p) != (uint32_t)b->camera[i].x) ||
            (!(mask & 2u) && read32(p + 4) != (uint32_t)b->camera[i].y) ||
            (!(mask & 4u) && read32(p + 8) != (uint32_t)b->camera[i].z) ||
            (!(mask & 8u) && read16(ram + s[3].start + i * 4) != b->screen[i][0]) ||
            (!(mask & 16u) && read16(ram + s[3].start + i * 4 + 2) != b->screen[i][1])) return 0;
    }
    for (size_t i = 0; i < faces; ++i)
        for (unsigned c = 0; c < 4; ++c)
            if (b->faces[i].vertex_indexes[c] >= vertices ||
                b->faces[i].vertex_indexes[c] != read16(ram + s[5].start + i * 12 + c * 2)) return 0;
    for (size_t i = 0; i < vertices; ++i) {
        unsigned mask = b->masks[i];
        uint8_t *p = ram + s[2].start + i * 12;
        if (mask & 1u) write32(p, (uint32_t)b->camera[i].x);
        if (mask & 2u) write32(p + 4, (uint32_t)b->camera[i].y);
        if (mask & 4u) write32(p + 8, (uint32_t)b->camera[i].z);
        p = ram + s[3].start + i * 4;
        if (mask & 8u) write16(p, b->screen[i][0]);
        if (mask & 16u) write16(p + 2, b->screen[i][1]);
    }
    for (size_t i = 0; i < faces; ++i) write32(ram + s[4].start + i * 4, b->flags[i]);
    return 1;
}

int nexus_v1_scene_project_bound_workspace(
    const Nexus_V1_SceneTransform *node, const uint8_t *source_memory, size_t source_size,
    uint32_t directory_address, const Nexus_V1_Level *level, const uint8_t *dgn, int dgn_size,
    uint8_t *renderer_ram, size_t renderer_size, int verified, uint32_t renderer_node,
    size_t vertices, size_t faces, const int32_t direction[3],
    int32_t depth_min, int32_t depth_max, int32_t scale_x, int32_t scale_y,
    int32_t dividend_x, int32_t dividend_y, Nexus_V1_SceneNodeProjectionBuffers *buffers,
    Nexus_V1_DgnStructure3MeshEntryReceipt *receipt)
{
    Nexus_V1_DgnStructure3MeshEntryReceipt projected;
    Nexus_V1_SceneNodeProjectionBuffers bounded;
    if (!receipt || !node || !buffers || !source_memory || source_size != 0x100000u ||
        !nexus_v1_scene_projection_workspace_load(renderer_ram, renderer_size, verified,
            renderer_node, vertices, faces, buffers)) return 0;
    bounded = *buffers;
    bounded.projected_vertex_capacity = vertices;
    bounded.projected_face_capacity = faces;
    if (!nexus_v1_scene_project_bound_node(node, source_memory, source_size,
            UINT32_C(0x06000000), directory_address, level, dgn, dgn_size, direction,
            depth_min, depth_max, scale_x, scale_y, dividend_x, dividend_y, &bounded, &projected) ||
        projected.vertex_count <= 0 || (size_t)projected.vertex_count != vertices ||
        projected.face_count <= 0 || (size_t)projected.face_count != faces ||
        !nexus_v1_scene_projection_workspace_store(renderer_ram, renderer_size, verified,
            renderer_node, vertices, faces, buffers)) return 0;
    *receipt = projected;
    return 1;
}
