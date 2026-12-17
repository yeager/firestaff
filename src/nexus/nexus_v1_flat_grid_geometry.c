#include "nexus_v1_flat_grid_geometry.h"
#include <string.h>

static uint32_t word(const uint8_t *p)
{
    return ((uint32_t)p[0] << 8) | p[1];
}

static uint32_t longword(const uint8_t *p)
{
    return (word(p) << 16) | word(p + 2);
}

static int32_t cell_height(const uint8_t *cell)
{
    int32_t value = (int32_t)(word(cell + 2) & 0x3ffu);
    if (value & 0x200) value -= 0x400;
    return value * 4096;
}

int nexus_v1_grid_cell_vertices(const uint8_t *d, size_t size,
    uint32_t x, uint32_t z, Nexus_V1_GridVertex out[4])
{
    uint64_t start, bytes, offset;
    const uint8_t *grid, *cell;
    Nexus_V1_GridVertex v[4];
    int32_t h, next, xx, zz;
    if (!d || size < 20 || !out || x >= 64 || z >= 64) return 0;
    start = (uint64_t)word(d + 12) * 2048;
    bytes = longword(d + 16);
    if (!start || start > size || bytes > size - start || bytes < 0x38 ||
        d[start + 2] != 64 || d[start + 3] != 64) return 0;
    offset = longword(d + start + 0x14);
    if (offset > bytes || 64u * 64u * 8u > bytes - offset) return 0;
    grid = d + start + offset;
    cell = grid + 8u * (z * 64u + x);
    h = cell_height(cell);
    next = h;
    /* SH-2 06012d78..06012e5c chooses the adjacent row when
     * bit 4 is set, otherwise the adjacent column. At the edge it
     * retains the current height. Bit 5 enables the step. */
    if (cell[1] & 0x20u) {
        if (cell[1] & 0x10u) {
            if (z + 1u < 64u) next = cell_height(cell + 64u * 8u);
        } else if (x + 1u < 64u) next = cell_height(cell + 8u);
    }
    xx = (int32_t)(x * 0x14000u);
    zz = (int32_t)(z * 0x14000u);
    v[0] = (Nexus_V1_GridVertex){xx, h, zz};
    v[1] = (Nexus_V1_GridVertex){xx + 0x14000,
        (cell[1] & 0x20u) && !(cell[1] & 0x10u) ? next : h, zz};
    v[2] = (Nexus_V1_GridVertex){xx + 0x14000, next, zz + 0x14000};
    v[3] = (Nexus_V1_GridVertex){xx,
        (cell[1] & 0x20u) && (cell[1] & 0x10u) ? next : h, zz + 0x14000};
    for (unsigned i = 0; i < 4; ++i) out[i] = v[i];
    return 1;
}

int nexus_v1_flat_grid_geometry(const uint8_t *d, size_t size,
    uint32_t x0, uint32_t z0, uint32_t width, uint32_t height,
    Nexus_V1_GridVertex *vertices, size_t vc, Nexus_V1_GridFace *faces, size_t fc)
{
    uint64_t start, bytes, offset;
    uint32_t x, z, k = 0;
    int32_t elevation;
    const uint8_t *grid;
    if (!d || size < 20 || !vertices || !faces || !width || !height ||
        x0 >= 63 || z0 >= 63 || width > 63 - x0 || height > 63 - z0 ||
        (uint64_t)width * height > 16383 || vc < (uint64_t)width * height * 4 ||
        fc < (uint64_t)width * height) return 0;
    start = (uint64_t)word(d + 12) * 2048;
    bytes = longword(d + 16);
    if (!start || start > size || bytes > size - start || bytes < 0x38 ||
        d[start + 2] != 64 || d[start + 3] != 64) return 0;
    offset = longword(d + start + 0x14);
    if (offset > bytes || 64u * 64u * 8u > bytes - offset) return 0;
    grid = d + start + offset;
    /* SH-2 06012d4c extracts a signed ten-bit height and shifts it
     * left by 12. Uniform cells share the flat face normal. */
    elevation = (int32_t)(word(grid + 8u * (z0 * 64u + x0) + 2) & 0x3ffu);
    if (elevation & 0x200) elevation -= 0x400;
    elevation *= 4096;
    for (z = z0; z <= z0 + height; ++z) {
        for (x = x0; x <= x0 + width; ++x) {
            const uint8_t *cell = grid + 8u * (z * 64u + x);
            int32_t sample = (int32_t)(word(cell + 2) & 0x3ffu);
            if (sample & 0x200) sample -= 0x400;
            if (sample * 4096 != elevation || (cell[1] & 0x30u)) return 0;
        }
    }
    for (z = z0; z < z0 + height; ++z) {
        for (x = x0; x < x0 + width; ++x, ++k) {
            int32_t xx = (int32_t)(x * 0x14000u), zz = (int32_t)(z * 0x14000u);
            Nexus_V1_GridVertex quad[4] = {
                {xx,elevation,zz}, {xx+0x14000,elevation,zz},
                {xx+0x14000,elevation,zz+0x14000}, {xx,elevation,zz+0x14000}
            };
            unsigned j, rotation = grid[8u * (z * 64u + x)] >> 6;
            memcpy(vertices + 4u*k, quad, sizeof(quad));
            for (j = 0; j < 4; ++j)
                faces[k].vertex[j] = (uint16_t)(4u*k + ((j + 4u - rotation) & 3u));
            faces[k].normal[0] = 0;
            faces[k].normal[1] = 65536;
            faces[k].normal[2] = 0;
        }
    }
    return 1;
}

int nexus_v1_flat_grid_material(const uint8_t *cell, size_t cell_size,
    uint16_t selector_base, const uint16_t render_flags[32],
    Nexus_V1_GridMaterial *output)
{
    Nexus_V1_GridMaterial result;
    unsigned index;
    uint16_t selector;
    if (!cell || cell_size < 8 || !render_flags || !output ||
        (cell[1] & 0x36u)) return 0;
    /* SH-2 0x06012eac..0x06012f14 selects the texture slot and
     * adds the two source control bits to the selector. */
    index = ((unsigned)(cell[0] & 15u) << 1) | (cell[1] >> 7);
    selector = (uint16_t)((cell[4] & 2u) ? (0x0800u | index) : (selector_base + index));
    if (cell[0] & 0x20u) selector |= 0x8000u;
    if (cell[0] & 0x10u) selector |= 0x4000u;
    result.flags = render_flags[index];
    result.selector = selector;
    *output = result;
    return 1;
}

int nexus_v1_flat_grid_empty_ceiling(const uint8_t *d, size_t size,
    uint32_t x0, uint32_t z0, uint32_t width, uint32_t height)
{
    uint64_t start, bytes, offset;
    uint32_t x, z;
    const uint8_t *grid;
    if (!d || size < 20 || !width || !height || x0 >= 63 || z0 >= 63 ||
        width > 63 - x0 || height > 63 - z0) return 0;
    start = (uint64_t)word(d + 12) * 2048;
    bytes = longword(d + 16);
    if (!start || start > size || bytes > size - start || bytes < 0x38 ||
        d[start + 2] != 64 || d[start + 3] != 64) return 0;
    offset = longword(d + start + 0x14);
    if (offset > bytes || 64u * 64u * 8u > bytes - offset) return 0;
    grid = d + start + offset;
    /* Include the corner cells used by the adjoining face tests. */
    for (z = z0; z <= z0 + height; ++z) {
        for (x = x0; x <= x0 + width; ++x) {
            const uint8_t *cell = grid + 8u * (z * 64u + x);
            if ((cell[2] & 3u) || cell[3] || (cell[1] & 0x38u)) return 0;
        }
    }
    return 1;
}
