#include "nexus_v1_scene_vertex.h"
#include "nexus_v1_face_visibility.h"

static int32_t signed_bits(uint32_t value)
{
    if (value <= INT32_MAX) return (int32_t)value;
    return -1 - (int32_t)(UINT32_MAX - value);
}

static int32_t fixed_product(int32_t a, int32_t b)
{
    uint64_t product = (uint64_t)((int64_t)a * b);
    return signed_bits((uint32_t)(product >> 16));
}

static int outside_x(int32_t value, int32_t limit)
{
    int32_t negative = signed_bits(0u - (uint32_t)limit);
    return limit && (value > limit || value <= negative);
}

int nexus_v1_scene_transform_point(const int32_t matrix[12],
    const int32_t point[3], int32_t output[3])
{
    int32_t rotated[3], result[3];
    if (!matrix || !point || !output ||
        !nexus_v1_face_transform_normal(matrix, point, rotated)) return 0;
    for (unsigned i = 0; i < 3; ++i)
        result[i] = signed_bits((uint32_t)rotated[i] + (uint32_t)matrix[4 * i + 3]);
    for (unsigned i = 0; i < 3; ++i) output[i] = result[i];
    return 1;
}

int nexus_v1_scene_normal_code(const int32_t matrix[12], const int32_t position[3],
    const int32_t direction[3], const int32_t first[3], const int32_t second[3],
    uint32_t *output)
{
    int32_t transformed[3];
    if (!matrix || !position || !direction || !first || !second || !output) return 0;
    /* The normal path skips the translation words in the matrix. */
    if (!nexus_v1_face_transform_normal(matrix, position, transformed)) return 0;
    return nexus_v1_face_visibility_flags(transformed, direction, first, second, output);
}

static int point_ranges_overlap(const void *a, size_t an, const void *b, size_t bn)
{
    uintptr_t x = (uintptr_t)a, y = (uintptr_t)b;
    return x <= y ? y - x < an : x - y < bn;
}

int nexus_v1_scene_transform_points(const int32_t matrix[12],
    const int32_t (*points)[3], size_t count, int32_t (*output)[3])
{
    size_t bytes;
    if (!matrix || !points || !output || !count || count > INT32_MAX ||
        count > SIZE_MAX / sizeof(*points)) return 0;
    bytes = count * sizeof(*points);
    if ((points != (const int32_t (*)[3])output &&
         point_ranges_overlap(points, bytes, output, bytes)) ||
        point_ranges_overlap(matrix, 12 * sizeof(*matrix), output, bytes)) return 0;
    /* After validation each point transform is infallible. The SH-2
     * advances the source and destination by one XYZ record per iteration. */
    for (size_t i = 0; i < count; ++i)
        nexus_v1_scene_transform_point(matrix, points[i], output[i]);
    return 1;
}

int nexus_v1_scene_vertex_transform(const int32_t matrix[12],
                                      const int32_t vertex[3],
                                      int32_t depth_min, int32_t depth_max,
                                      int32_t scale_x, int32_t scale_y,
                                      Nexus_V1_SceneVertexResult *output)
{
    Nexus_V1_SceneVertexResult result = {{0, 0, 0}, NEXUS_V1_VERTEX_Z_WRITTEN};
    int32_t position[3], depth_limit;
    if (!matrix || !vertex || !output) return 0;
    if (!nexus_v1_scene_transform_point(matrix, vertex, position)) return 0;

    /* The depth branch can leave the prior X/Y workspace words untouched. */
    result.xyz[2] = position[2];
    /* SH-2 0608ed3c..0608ed50 writes the far marker 1 or the
     * near marker 0 before returning without writing X and Y. */
    if (depth_min > position[2]) {
        result.xyz[2] = 1;
        goto done;
    }
    if (position[2] > depth_max) {
        int32_t sum = signed_bits((uint32_t)position[2] + (uint32_t)depth_max);
        result.xyz[2] = depth_max;
        if (sum > 0) {
            result.xyz[2] = 0;
            goto done;
        }
    }
    depth_limit = signed_bits((uint32_t)depth_max << 2);
    result.xyz[0] = position[0];
    result.written |= NEXUS_V1_VERTEX_X_WRITTEN;
    if (outside_x(position[0], fixed_product(scale_x, result.xyz[2])) &&
        depth_limit > result.xyz[2]) {
        result.xyz[2] = 0;
        goto done;
    }
    result.xyz[1] = position[1];
    result.written |= NEXUS_V1_VERTEX_Y_WRITTEN;
    {
        int32_t limit_y = fixed_product(scale_y, result.xyz[2]);
        /* The negative Y clip branch writes the screen marker without
         * clearing depth. Only the positive branch tests the depth limit. */
        if (limit_y && position[1] > limit_y && depth_limit > result.xyz[2])
            result.xyz[2] = 0;
    }
done:
    *output = result;
    return 1;
}
