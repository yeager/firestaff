#include "nexus_v1_fixed_projection.h"

#include <limits.h>
#include <stddef.h>

static int add_checked(int64_t *sum, int64_t value) {
    if ((value > 0 && *sum > INT64_MAX - value) ||
        (value < 0 && *sum < INT64_MIN - value)) {
        return 0;
    }
    *sum += value;
    return 1;
}

/* C division truncates toward zero. The captured projection uses floor. */
static int64_t divide_floor(int64_t numerator, int64_t denominator) {
    int64_t quotient = numerator / denominator;
    int64_t remainder = numerator % denominator;
    if (remainder != 0 && ((remainder < 0) != (denominator < 0))) {
        --quotient;
    }
    return quotient;
}


int nexus_v1_fixed_compose(const int32_t left[12], const int32_t right[12],
                           int32_t output[12]) {
    int32_t result[12];
    unsigned row, column, k;
    if (!left || !right || !output) return 0;
    for (row = 0; row < 3; ++row) {
        for (column = 0; column < 4; ++column) {
            int64_t sum = 0;
            int64_t value;
            for (k = 0; k < 3; ++k) {
                if (!add_checked(&sum, (int64_t)left[4 * row + k] * right[4 * k + column]))
                    return 0;
            }
            if (column == 3 && !add_checked(&sum, (int64_t)left[4 * row + 3] * 65536))
                return 0;
            value = divide_floor(sum, 65536);
            if (value < INT32_MIN || value > INT32_MAX) return 0;
            result[4 * row + column] = (int32_t)value;
        }
    }
    for (k = 0; k < 12; ++k) output[k] = result[k];
    return 1;
}

int nexus_v1_fixed_compose_sh2(const int32_t left[12], const int32_t right[12],
                              int32_t output[12])
{
    int32_t result[12];
    if (!left || !right || !output) return 0;
    for (unsigned row = 0; row < 3; ++row) {
        for (unsigned column = 0; column < 4; ++column) {
            uint64_t accumulator = 0;
            uint32_t bits;
            for (unsigned k = 0; k < 3; ++k)
                accumulator += (uint64_t)((int64_t)left[4*row + k] * right[4*k + column]);
            if (column == 3)
                accumulator += (uint64_t)((int64_t)left[4*row + 3] * 65536);
            bits = (uint32_t)(accumulator >> 16);
            result[4*row + column] = bits <= INT32_MAX ? (int32_t)bits :
                -1 - (int32_t)(UINT32_MAX - bits);
        }
    }
    for (unsigned i = 0; i < 12; ++i) output[i] = result[i];
    return 1;
}

int nexus_v1_fixed_project(const int32_t xyz[3], const int32_t matrix[12],
                           int32_t xy[2]) {
    int32_t transformed[3];
    int32_t projected[2];
    int64_t quotient;
    unsigned row, column;
    if (!xyz || !matrix || !xy) return 0;
    for (row = 0; row < 3; ++row) {
        int64_t sum = 0;
        int64_t value;
        for (column = 0; column < 3; ++column) {
            if (!add_checked(&sum, (int64_t)matrix[4 * row + column] * xyz[column])) return 0;
        }
        value = divide_floor(sum, 65536) + matrix[4 * row + 3];
        if (value < INT32_MIN || value > INT32_MAX) return 0;
        transformed[row] = (int32_t)value;
    }
    if (!transformed[2]) return 0;
    /* SH-2 division unit: signed 64/32 division, then the high word
     * of the signed 32x32 product. Reject division overflow. */
    quotient = INT64_C(1099511627776) / transformed[2];
    if (quotient < INT32_MIN || quotient > INT32_MAX) return 0;
    for (row = 0; row < 2; ++row) {
        int64_t value = divide_floor((int64_t)transformed[row] * quotient, INT64_C(4294967296));
        if (value < INT32_MIN || value > INT32_MAX) return 0;
        projected[row] = (int32_t)value;
    }
    xy[0] = projected[0];
    xy[1] = projected[1];
    return 1;
}

int nexus_v1_fixed_project_table(const int32_t (*vertices)[3], size_t vertex_count,
                                 const int32_t matrix[12], uint32_t *table,
                                 size_t table_count)
{
    size_t i;
    int32_t xy[2];
    if (!vertices || !matrix || !table || vertex_count > table_count) return 0;
    for (i = 0; i < vertex_count; ++i) {
        if (!nexus_v1_fixed_project(vertices[i], matrix, xy) ||
            xy[0] < -32768 || xy[0] > 32767 || xy[1] < -32768 || xy[1] > 32767)
            return 0;
    }
    for (i = 0; i < vertex_count; ++i) {
        if (!nexus_v1_fixed_project(vertices[i], matrix, xy)) return 0;
        table[i] = ((uint32_t)(uint16_t)xy[0] << 16) | (uint16_t)xy[1];
    }
    return 1;
}

int nexus_v1_fixed_face(const uint32_t *table, size_t table_count,
                        const uint16_t indices[4], uint32_t corners[4])
{
    uint32_t result[4];
    unsigned i;
    if (!table || !indices || !corners) return 0;
    for (i = 0; i < 4; ++i) {
        if ((size_t)indices[i] >= table_count) return 0;
        result[i] = table[indices[i]];
    }
    for (i = 0; i < 4; ++i) corners[i] = result[i];
    return 1;
}

static int32_t signed_word(uint32_t word)
{
    int32_t value = (int32_t)(word & UINT32_C(65535));
    return value >= 32768 ? value - 65536 : value;
}

static int64_t screen_distance(uint32_t corner)
{
    int64_t x = signed_word(corner >> 16), y = signed_word(corner);
    int64_t distance = x * x + y * y;
    return distance > INT32_MAX ? distance - INT64_C(4294967296) : distance;
}

static int corner_inside(uint32_t corner, const int32_t bounds[4])
{
    int32_t x = signed_word(corner >> 16), y = signed_word(corner);
    return x >= bounds[0] && x <= bounds[1] && y >= bounds[2] && y <= bounds[3];
}

int nexus_v1_fixed_face_order(const uint32_t corners[4], const int32_t bounds[4],
                              uint32_t ordered[4])
{
    static const unsigned permutation[4][4] = {
        {0, 1, 2, 3}, {1, 0, 3, 2}, {2, 3, 0, 1}, {3, 2, 1, 0}
    };
    static const unsigned priority[3] = {2, 1, 3};
    uint32_t result[4];
    unsigned selection = 0, i;
    if (!corners || !bounds || !ordered || bounds[0] > bounds[1] ||
        bounds[2] > bounds[3]) return -1;

    /* SH-2 0x0608f37e..0x0608f4ca first tries the other corners
     * in this order, then counts strict distance minima. */
    if (!corner_inside(corners[0], bounds)) {
        for (i = 0; i < 3; ++i) {
            if (corner_inside(corners[priority[i]], bounds)) {
                selection = priority[i];
                break;
            }
        }
        if (i == 3) {
            int32_t y = signed_word(corners[0]);
            if (signed_word(corners[1]) == y && signed_word(corners[2]) == y &&
                signed_word(corners[3]) == y) {
                for (i = 0; i < 4; ++i) ordered[i] = UINT32_C(0xffffff80);
                return 0;
            }
            {
                int64_t best = screen_distance(corners[0]);
                for (i = 1; i < 4; ++i) {
                    int64_t distance = screen_distance(corners[i]);
                    if (best > distance) {
                        ++selection;
                        best = distance;
                    }
                }
            }
        }
    }
    for (i = 0; i < 4; ++i) result[i] = corners[permutation[selection][i]];
    for (i = 0; i < 4; ++i) ordered[i] = result[i];
    return 1;
}

static int valid_mesh(const Nexus_V1_DgnMesh *mesh)
{
    return mesh && mesh->status == NEXUS_V1_DGN_MESH_READY_GEOMETRY &&
        mesh->canonical_source_verified && mesh->can_submit_geometry &&
        mesh->vertex_count > 0 && mesh->vertex_count <= NEXUS_V1_DGN_MESH_MAX_VERTICES &&
        mesh->face_count > 0 && mesh->face_count <= NEXUS_V1_DGN_MESH_MAX_FACES &&
        mesh->corner_count > 0 && mesh->corner_count <= NEXUS_V1_DGN_MESH_MAX_CORNERS;
}

int nexus_v1_fixed_project_mesh(const Nexus_V1_DgnMesh *mesh,
                                 const int32_t matrix[12], uint32_t *table,
                                 size_t table_count)
{
    size_t i;
    unsigned pass;
    if (!valid_mesh(mesh) || !matrix || !table || table_count < (size_t)mesh->vertex_count)
        return 0;
    for (pass = 0; pass < 2; ++pass) {
        for (i = 0; i < (size_t)mesh->vertex_count; ++i) {
            const Nexus_V1_DgnMeshFixedVertex *v = &mesh->vertices[i];
            int32_t xyz[3] = {v->x, v->y, v->z}, xy[2];
            if (!nexus_v1_fixed_project(xyz, matrix, xy) ||
                xy[0] < -32768 || xy[0] > 32767 || xy[1] < -32768 || xy[1] > 32767)
                return 0;
            if (pass) table[i] = ((uint32_t)(uint16_t)xy[0] << 16) | (uint16_t)xy[1];
        }
    }
    return 1;
}

int nexus_v1_fixed_order_mesh_face(const Nexus_V1_DgnMesh *mesh,
                                    size_t face_index, const uint32_t *table,
                                    size_t table_count, const int32_t bounds[4],
                                    uint32_t ordered[4])
{
    const Nexus_V1_DgnMeshFace *face;
    uint16_t indices[4];
    uint32_t corners[4];
    int i;
    if (!valid_mesh(mesh) || face_index >= (size_t)mesh->face_count ||
        !table || table_count < (size_t)mesh->vertex_count || !bounds || !ordered)
        return -1;
    face = &mesh->faces[face_index];
    if ((face->corner_count != 3 && face->corner_count != 4) || face->first_corner < 0 ||
        face->first_corner > mesh->corner_count - face->corner_count) return -1;
    for (i = 0; i < face->corner_count; ++i)
        indices[i] = mesh->corner_vertex_indexes[face->first_corner + i];
    if (face->corner_count == 3) indices[3] = indices[2];
    if (!nexus_v1_fixed_face(table, (size_t)mesh->vertex_count, indices, corners)) return -1;
    return nexus_v1_fixed_face_order(corners, bounds, ordered);
}
