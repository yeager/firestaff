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
