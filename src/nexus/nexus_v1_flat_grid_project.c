#include "nexus_v1_flat_grid_project.h"
#include "nexus_v1_flat_grid_geometry.h"
#include <stdlib.h>

static uint32_t word(const uint8_t *p)
{
    return ((uint32_t)p[0] << 8) | p[1];
}

static uint32_t longword(const uint8_t *p)
{
    return (word(p) << 16) | word(p + 2);
}

static int grid_project(int stepped, const uint8_t *dgn, size_t size, const uint8_t *live_grid,
    uint32_t x, uint32_t z, uint32_t width, uint32_t height,
    uint16_t selector_base, const uint16_t render_flags[32],
    const int32_t matrix[12], const int32_t direction[3],
    int32_t zmin, int32_t zmax, int32_t sx, int32_t sy, int32_t dx, int32_t dy,
    Nexus_V1_SceneNodeProjectionBuffers *b, Nexus_V1_FlatGridProjection *receipt)
{
    Nexus_V1_GridVertex *vertices = NULL;
    Nexus_V1_GridFace *faces = NULL;
    size_t nv, nf, i;
    const uint8_t *grid;
    int ok = 0;
    if ((!dgn && !live_grid) || !render_flags || !matrix || !direction || !b || !receipt ||
        !b->vertices || !b->faces || !b->normals || width == 0 || height == 0 ||
        x >= (stepped ? 64u : 63u) || z >= (stepped ? 64u : 63u) ||
        width > (stepped ? 64u : 63u) - x ||
        height > (stepped ? 64u : 63u) - z) return 0;
    nf = (size_t)width * height;
    nv = nf * 4;
    if (b->vertex_capacity < 0 || b->face_capacity < 0 || b->normal_capacity < 0 ||
        (size_t)b->vertex_capacity < nv || (size_t)b->face_capacity < nf ||
        (size_t)b->normal_capacity < nf) return 0;
    vertices = malloc(nv * sizeof(*vertices));
    faces = malloc(nf * sizeof(*faces));
    if (!vertices || !faces ||
        !(live_grid ? nexus_v1_grid_geometry_live(live_grid, size, x, z, width, height,
                                      vertices, nv, faces, nf) :
          stepped ? nexus_v1_grid_geometry(dgn, size, x, z, width, height,
                                      vertices, nv, faces, nf) :
                     nexus_v1_flat_grid_geometry(dgn, size, x, z, width, height,
                                      vertices, nv, faces, nf))) goto done;
    /* Geometry validation has bounded the structure and grid spans. */
    if (live_grid) grid = live_grid;
    else {
        size_t start = (size_t)word(dgn + 12) * 2048u;
        grid = dgn + start + longword(dgn + start + 0x14);
    }
    for (i = 0; i < nv; ++i) {
        b->vertices[i].x = vertices[i].x;
        b->vertices[i].y = vertices[i].y;
        b->vertices[i].z = vertices[i].z;
    }
    for (i = 0; i < nf; ++i) {
        Nexus_V1_GridMaterial material;
        const uint8_t *cell = grid + 8u * ((z + i / width) * 64u + x + i % width);
        unsigned j;
        if (!(stepped ? nexus_v1_grid_material(cell, 8, selector_base, render_flags, &material) :
                         nexus_v1_flat_grid_material(cell, 8, selector_base, render_flags, &material)))
            goto done;
        for (j = 0; j < 4; ++j) b->faces[i].vertex_indexes[j] = faces[i].vertex[j];
        b->faces[i].flags = (uint8_t)(material.flags >> 8);
        b->faces[i].raw_byte_9 = (uint8_t)material.flags;
        b->faces[i].fill_selector = material.selector;
        b->faces[i].triangle = 0;
        b->normals[i].x = faces[i].normal[0];
        b->normals[i].y = faces[i].normal[1];
        b->normals[i].z = faces[i].normal[2];
    }
    if (!nexus_v1_scene_project_geometry(b->vertices, nv, b->faces, nf, b->normals, nf,
            matrix, direction, zmin, zmax, sx, sy, dx, dy, b->camera, b->screen,
            b->masks, b->projected_vertex_capacity, b->flags, b->projected_face_capacity))
        goto done;
    receipt->vertex_count = nv;
    receipt->face_count = nf;
    ok = 1;
done:
    free(faces);
    free(vertices);
    return ok;
}

int nexus_v1_flat_grid_project(const uint8_t *dgn, size_t size,
    uint32_t x, uint32_t z, uint32_t width, uint32_t height,
    uint16_t selector_base, const uint16_t render_flags[32],
    const int32_t matrix[12], const int32_t direction[3],
    int32_t zmin, int32_t zmax, int32_t sx, int32_t sy, int32_t dx, int32_t dy,
    Nexus_V1_SceneNodeProjectionBuffers *b, Nexus_V1_FlatGridProjection *receipt)
{
    return grid_project(0, dgn, size, NULL, x, z, width, height, selector_base, render_flags,
        matrix, direction, zmin, zmax, sx, sy, dx, dy, b, receipt);
}

int nexus_v1_grid_project(const uint8_t *dgn, size_t size,
    uint32_t x, uint32_t z, uint32_t width, uint32_t height,
    uint16_t selector_base, const uint16_t render_flags[32],
    const int32_t matrix[12], const int32_t direction[3],
    int32_t zmin, int32_t zmax, int32_t sx, int32_t sy, int32_t dx, int32_t dy,
    Nexus_V1_SceneNodeProjectionBuffers *b, Nexus_V1_FlatGridProjection *receipt)
{
    return grid_project(1, dgn, size, NULL, x, z, width, height, selector_base, render_flags,
        matrix, direction, zmin, zmax, sx, sy, dx, dy, b, receipt);
}

/* Generate the marked ceiling cells using the same grid vertices as the
 * ground. The ceiling node supplies the vertical translation. */
static int ceiling_project(const uint8_t *dgn, size_t size, const uint8_t *live_grid,
    const uint8_t *live_ids,
    uint32_t x, uint32_t z, uint32_t width, uint32_t height,
    uint16_t selector_base, const uint16_t flags[32],
    const int32_t matrix[12], const int32_t direction[3],
    int32_t zmin, int32_t zmax, int32_t sx, int32_t sy, int32_t dx, int32_t dy,
    Nexus_V1_SceneNodeProjectionBuffers *b, Nexus_V1_FlatGridProjection *receipt)
{
    Nexus_V1_GridVertex *vertices = NULL;
    Nexus_V1_GridFace *faces = NULL;
    const uint8_t *grid;
    size_t cells, nv, i, nf = 0, start, bytes, offset;
    int ok = 0;
    if ((!live_grid && (!dgn || size < 20)) || (live_grid && (!live_ids || size < 32768u)) ||
        !flags || !matrix || !direction || !b || !receipt ||
        !b->vertices || !b->faces || !b->normals || !width || !height ||
        x >= 64 || z >= 64 || width > 64 - x || height > 64 - z ||
        selector_base > 0x7ffu - 31u) return 0;
    cells = (size_t)width * height;
    nv = cells * 4u;
    if (b->vertex_capacity < 0 || (size_t)b->vertex_capacity < nv ||
        b->face_capacity < 0 || (size_t)b->face_capacity < cells ||
        b->normal_capacity < 0 || (size_t)b->normal_capacity < cells ||
        b->projected_vertex_capacity < nv || b->projected_face_capacity < cells)
        return 0;
    if (live_grid) {
        grid = live_grid;
        start = 0;
    } else {
        start = (size_t)word(dgn + 12) * 2048u;
        bytes = longword(dgn + 16);
        if (!start || start > size || bytes > size - start || bytes < 0x38 ||
            dgn[start + 2] != 64 || dgn[start + 3] != 64) return 0;
        offset = longword(dgn + start + 0x14);
        if (offset > bytes || 64u * 64u * 8u > bytes - offset) return 0;
        grid = dgn + start + offset;
    }
    vertices = malloc(nv * sizeof(*vertices));
    faces = malloc(cells * sizeof(*faces));
    if (!vertices || !faces ||
        !(live_grid ? nexus_v1_grid_geometry_live(live_grid, size, x, z, width, height,
            vertices, nv, faces, cells) : nexus_v1_grid_geometry(dgn, size, x, z, width, height,
            vertices, nv, faces, cells)))
        goto done;
    for (i = 0; i < nv; ++i) {
        b->vertices[i].x = vertices[i].x;
        b->vertices[i].y = vertices[i].y;
        b->vertices[i].z = vertices[i].z;
    }
    for (i = 0; i < cells; ++i) {
        const uint8_t *cell = grid + 8u * ((z + i / width) * 64u + x + i % width);
        unsigned choice = (cell[1] >> 1) & 3u, texture, j;
        texture = live_grid ? live_ids[choice] : dgn[start + 8u + choice];
        if (!texture || texture == 0xffu) continue;
        if (texture >= 32u || !flags[texture]) goto done;
        for (j = 0; j < 4; ++j)
            b->faces[nf].vertex_indexes[j] = (uint16_t)(4u * i + ((4u - j) & 3u));
        b->faces[nf].flags = (uint8_t)(flags[texture] >> 8);
        b->faces[nf].raw_byte_9 = (uint8_t)flags[texture];
        b->faces[nf].fill_selector = (uint16_t)(selector_base + texture);
        b->faces[nf].triangle = 0;
        b->normals[nf].x = -faces[i].normal[0];
        b->normals[nf].y = -faces[i].normal[1];
        b->normals[nf].z = -faces[i].normal[2];
        ++nf;
    }
    if (nf && !nexus_v1_scene_project_geometry(b->vertices, nv, b->faces, nf,
            b->normals, nf, matrix, direction, zmin, zmax, sx, sy, dx, dy,
            b->camera, b->screen, b->masks, b->projected_vertex_capacity,
            b->flags, b->projected_face_capacity)) goto done;
    receipt->vertex_count = nv;
    receipt->face_count = nf;
    ok = 1;
done:
    free(faces);
    free(vertices);
    return ok;
}

int nexus_v1_grid_ceiling_project(const uint8_t *dgn, size_t size,
    uint32_t x, uint32_t z, uint32_t width, uint32_t height,
    uint16_t selector_base, const uint16_t flags[32],
    const int32_t matrix[12], const int32_t direction[3],
    int32_t zmin, int32_t zmax, int32_t sx, int32_t sy, int32_t dx, int32_t dy,
    Nexus_V1_SceneNodeProjectionBuffers *b, Nexus_V1_FlatGridProjection *receipt)
{
    return ceiling_project(dgn, size, NULL, NULL, x, z, width, height, selector_base, flags,
        matrix, direction, zmin, zmax, sx, sy, dx, dy, b, receipt);
}

int nexus_v1_grid_project_live(const uint8_t *grid, size_t size,
    const uint8_t ids[4], int ceiling, uint32_t x, uint32_t z, uint32_t width, uint32_t height,
    uint16_t selector, const uint16_t flags[32], const int32_t matrix[12],
    const int32_t direction[3], int32_t zmin, int32_t zmax, int32_t sx, int32_t sy,
    int32_t dx, int32_t dy, Nexus_V1_SceneNodeProjectionBuffers *b,
    Nexus_V1_FlatGridProjection *receipt)
{
    if (!grid || size < 32768u || !ids || (ceiling != 0 && ceiling != 1)) return 0;
    if (ceiling) return ceiling_project(NULL, size, grid, ids, x, z, width, height, selector,
        flags, matrix, direction, zmin, zmax, sx, sy, dx, dy, b, receipt);
    return grid_project(1, NULL, size, grid, x, z, width, height, selector, flags,
        matrix, direction, zmin, zmax, sx, sy, dx, dy, b, receipt);
}
