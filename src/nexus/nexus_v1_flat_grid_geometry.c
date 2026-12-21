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

static const uint8_t *source_grid(const uint8_t *d, size_t size)
{
    uint64_t start, bytes, offset;
    if (!d || size < 20) return NULL;
    start = (uint64_t)word(d + 12) * 2048;
    bytes = longword(d + 16);
    if (!start || start > size || bytes > size - start || bytes < 0x38 ||
        d[start + 2] != 64 || d[start + 3] != 64) return NULL;
    offset = longword(d + start + 0x14);
    if (offset > bytes || 64u * 64u * 8u > bytes - offset) return NULL;
    return d + start + offset;
}

static int grid_cell_vertices(const uint8_t *grid, uint32_t x, uint32_t z,
    Nexus_V1_GridVertex out[4])
{
    const uint8_t *cell;
    Nexus_V1_GridVertex v[4];
    int32_t h, next, xx, zz;
    if (!grid || !out || x >= 64 || z >= 64) return 0;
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

int nexus_v1_grid_cell_vertices(const uint8_t *d, size_t size,
    uint32_t x, uint32_t z, Nexus_V1_GridVertex out[4])
{
    return grid_cell_vertices(source_grid(d, size), x, z, out);
}

static int grid_center_position(const uint8_t *grid,
    uint32_t x, uint32_t z, int32_t vertical_offset, int32_t position[3])
{
    Nexus_V1_GridVertex corners[4];
    uint32_t y;
    int32_t result[3];
    if (!position || !grid_cell_vertices(grid, x, z, corners))
        return 0;
    /* SH-2 0601ac8c..0601acb4 scales the signed ten-bit actor height
     * by 2048. Terrain vertices use 4096. The interpolation at
     * 0601acbe..0601ad78 averages the two actor heights at zero offset.
     * The vertex decoder retains the current height at the grid edge. */
    result[0] = corners[0].x + 0xa000;
    result[2] = corners[0].z + 0xa000;
    y = (uint32_t)((corners[0].y + corners[2].y) / 4) + (uint32_t)vertical_offset;
    result[1] = y <= INT32_MAX ? (int32_t)y :
        (int32_t)((int64_t)y - INT64_C(4294967296));
    memcpy(position, result, sizeof(result));
    return 1;
}

int nexus_v1_grid_center_position(const uint8_t *d, size_t size,
    uint32_t x, uint32_t z, int32_t vertical_offset, int32_t position[3])
{
    return grid_center_position(source_grid(d, size), x, z, vertical_offset, position);
}

int nexus_v1_grid_center_position_live(const uint8_t *grid, size_t grid_size,
    uint32_t x, uint32_t z, int32_t vertical_offset, int32_t position[3])
{
    if (!grid || grid_size != 32768u) return 0;
    return grid_center_position(grid, x, z, vertical_offset, position);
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

int nexus_v1_grid_material(const uint8_t *cell, size_t cell_size,
    uint16_t selector_base, const uint16_t render_flags[32],
    Nexus_V1_GridMaterial *output)
{
    Nexus_V1_GridMaterial result;
    unsigned index;
    uint16_t selector;
    if (!cell || cell_size < 8 || !render_flags || !output) return 0;
    /* SH-2 0x06012eac..0x06012f14 selects the texture slot and
     * adds the two source control bits to the selector. Bits 1 and 2
     * of cell byte 1 are not read by this ground material path. */
    index = ((unsigned)(cell[0] & 15u) << 1) | (cell[1] >> 7);
    selector = (uint16_t)((cell[4] & 2u) ? (0x0800u | index) : (selector_base + index));
    if (cell[0] & 0x20u) selector |= 0x8000u;
    if (cell[0] & 0x10u) selector |= 0x4000u;
    result.flags = render_flags[index];
    result.selector = selector;
    *output = result;
    return 1;
}

int nexus_v1_flat_grid_material(const uint8_t *cell, size_t cell_size,
    uint16_t selector_base, const uint16_t render_flags[32],
    Nexus_V1_GridMaterial *output)
{
    if (!cell || cell_size < 8 || (cell[1] & 0x30u)) return 0;
    return nexus_v1_grid_material(cell, cell_size, selector_base, render_flags, output);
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
    if (!nexus_v1_grid_empty_ceiling(d, size, x0, z0, width, height)) return 0;
    /* Include the corner cells used by the adjoining face tests. */
    for (z = z0; z <= z0 + height; ++z) {
        for (x = x0; x <= x0 + width; ++x) {
            const uint8_t *cell = grid + 8u * (z * 64u + x);
            if ((cell[2] & 3u) || cell[3] || (cell[1] & 0x30u)) return 0;
        }
    }
    return 1;
}

/* SH-2 06088e3c..06088f6a uses signed 16.16 products and the
 * reciprocal square root at 06088f70. Preserve the low word of each
 * 32-bit result, including the source's overflow behavior. */
static int32_t source_word(int64_t value)
{
    uint32_t bits = (uint32_t)(uint64_t)value;
    return bits <= INT32_MAX ? (int32_t)bits : (int32_t)((int64_t)bits - 4294967296LL);
}

static int32_t fixed_product(int32_t a, int32_t b)
{
    int64_t p = (int64_t)a * b;
    return source_word(p >= 0 ? p / 65536 : -((-p + 65535) / 65536));
}

int nexus_v1_grid_placement_height(const uint8_t *dgn, size_t size,
    const uint8_t *placement, size_t placement_size, int32_t *height)
{
    Nexus_V1_GridVertex corners[4];
    uint32_t x, z;
    uint64_t start, grid;
    const uint8_t *cell;
    int32_t offset_x, offset_z, offset, first, next, result;
    if (!dgn || !placement || placement_size < 16 || !height || size < 20)
        return 0;
    x = word(placement);
    z = word(placement + 2);
    offset_x = source_word(longword(placement + 8));
    offset_z = source_word(longword(placement + 12));
    if (offset_x < -0x280000 || offset_x >= 0x280000 ||
        offset_z < -0x280000 || offset_z >= 0x280000 ||
        !nexus_v1_grid_cell_vertices(dgn, size, x, z, corners)) return 0;
    /* The vertex decoder has already validated the grid span. */
    start = (uint64_t)word(dgn + 12) * 2048;
    grid = start + longword(dgn + start + 0x14);
    cell = dgn + grid + (z * 64u + x) * 8u;
    first = corners[0].y / 2;
    if (!(cell[1] & 0x20u) || ((cell[1] & 0x10u) ? z == 63 : x == 63)) {
        *height = first;
        return 1;
    }
    /* 0601acbe..0601ad78 multiplies the two actor heights by
     * 40 minus/plus the local offset, then divides the sum by 80. */
    offset = (cell[1] & 0x10u) ? offset_z : offset_x;
    next = corners[2].y / 2;
    result = (fixed_product(first, 0x280000 - offset) +
              fixed_product(next, 0x280000 + offset)) / 80;
    *height = result;
    return 1;
}

static int terrain_normal(const Nexus_V1_GridVertex v[4], int32_t normal[3])
{
    int32_t a[3], b[3], n[3], length = 0, r = 65536;
    const int32_t p[3][3] = {
        {v[0].x, v[0].y, v[0].z}, {v[1].x, v[1].y, v[1].z},
        {v[2].x, v[2].y, v[2].z}
    };
    int shift = 0;
    unsigned i;
    for (i = 0; i < 3; ++i) {
        a[i] = source_word(((int64_t)p[1][i] - p[0][i]) * 8);
        b[i] = source_word(((int64_t)p[2][i] - p[1][i]) * 8);
    }
    for (i = 0; i < 3; ++i) {
        unsigned j = (i + 1u) % 3u, k = (i + 2u) % 3u;
        n[i] = source_word((int64_t)fixed_product(a[k], b[j]) - fixed_product(a[j], b[k]));
        length = source_word((int64_t)length + fixed_product(n[i], n[i]));
    }
    if (length < 65) length = 65;
    while (length >= 65536) { length >>= 2; ++shift; }
    while (length <= 16384) { length <<= 2; --shift; }
    for (i = 0; i < 3; ++i)
        r = fixed_product(r, source_word(196608LL - fixed_product(length, fixed_product(r, r)))) >> 1;
    if (shift >= 0) r >>= shift;
    else r = source_word((int64_t)r * (1LL << -shift));
    for (i = 0; i < 3; ++i) normal[i] = fixed_product(n[i], r);
    return 1;
}

int nexus_v1_grid_geometry_live(const uint8_t *grid, size_t size,
    uint32_t x0, uint32_t z0, uint32_t width, uint32_t height,
    Nexus_V1_GridVertex *vertices, size_t vc, Nexus_V1_GridFace *faces, size_t fc)
{
    uint32_t x, z, k = 0;
    if (!grid || size < 64u * 64u * 8u || !vertices || !faces || !width || !height ||
        x0 >= 64 || z0 >= 64 || width > 64 - x0 || height > 64 - z0 ||
        (uint64_t)width * height > 16383 || vc < (uint64_t)width * height * 4 ||
        fc < (uint64_t)width * height) return 0;
    for (z = z0; z < z0 + height; ++z) {
        for (x = x0; x < x0 + width; ++x, ++k) {
            const uint8_t *cell = grid + 8u * (z * 64u + x);
            Nexus_V1_GridVertex *v = vertices + 4u * k;
            unsigned j, rotation = cell[0] >> 6;
            if (!grid_cell_vertices(grid, x, z, v)) return 0;
            if (cell[1] & 0x20u) {
                if (!terrain_normal(v, faces[k].normal)) return 0;
            } else {
                faces[k].normal[0] = 0;
                faces[k].normal[1] = 65536;
                faces[k].normal[2] = 0;
            }
            for (j = 0; j < 4; ++j)
                faces[k].vertex[j] = (uint16_t)(4u * k + ((j + 4u - rotation) & 3u));
        }
    }
    return 1;
}

int nexus_v1_grid_geometry(const uint8_t *d, size_t size,
    uint32_t x, uint32_t z, uint32_t width, uint32_t height,
    Nexus_V1_GridVertex *vertices, size_t vc, Nexus_V1_GridFace *faces, size_t fc)
{
    return nexus_v1_grid_geometry_live(source_grid(d, size), 64u * 64u * 8u,
        x, z, width, height, vertices, vc, faces, fc);
}

int nexus_v1_grid_empty_ceiling(const uint8_t *d, size_t size,
    uint32_t x0, uint32_t z0, uint32_t width, uint32_t height)
{
    uint64_t start, bytes, offset;
    const uint8_t *grid;
    uint32_t x, z;
    if (!d || size < 20 || !width || !height || x0 >= 64 || z0 >= 64 ||
        width > 64 - x0 || height > 64 - z0) return 0;
    start = (uint64_t)word(d + 12) * 2048;
    bytes = longword(d + 16);
    if (!start || start > size || bytes > size - start || bytes < 0x38 ||
        d[start + 2] != 64 || d[start + 3] != 64) return 0;
    offset = longword(d + start + 0x14);
    if (offset > bytes || 64u * 64u * 8u > bytes - offset) return 0;
    grid = d + start + offset;
    /* The source cell selects one of the four ceiling texture IDs in
     * the level header. Zero and 0xff have no ceiling surface. */
    for (z = z0; z < z0 + height; ++z)
        for (x = x0; x < x0 + width; ++x) {
            unsigned choice = (grid[8u * (z * 64u + x) + 1] >> 1) & 3u;
            unsigned texture = d[start + 8u + choice];
            if (texture && texture != 0xffu) return 0;
        }
    return 1;
}
