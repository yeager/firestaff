#include "nexus_v1_scene_vertex.h"
#include "nexus_v1_face_visibility.h"
#include <stdlib.h>
#include <string.h>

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

typedef struct { size_t offset, size; } SceneSpan;

static int scene_span_aligned(uint32_t address, size_t count, size_t stride,
    unsigned alignment, SceneSpan *span)
{
    if ((address & (alignment - 1u)) || address < UINT32_C(0x06000000) ||
        count > 0x100000u / stride) return 0;
    span->offset = address - UINT32_C(0x06000000);
    span->size = count * stride;
    return span->offset <= 0x100000u - span->size;
}

static int scene_span(uint32_t address, size_t count, size_t stride, SceneSpan *span)
{
    return scene_span_aligned(address, count, stride, 4, span);
}

static int scene_overlaps(SceneSpan a, SceneSpan b)
{
    return a.size && b.size && a.offset < b.offset + b.size &&
        b.offset < a.offset + a.size;
}

static uint32_t scene_read(const uint8_t *p)
{
    return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) |
        ((uint32_t)p[2] << 8) | p[3];
}

static void scene_write(uint8_t *p, uint32_t value)
{
    p[0] = (uint8_t)(value >> 24); p[1] = (uint8_t)(value >> 16);
    p[2] = (uint8_t)(value >> 8); p[3] = (uint8_t)value;
}

static void scene_words(const uint8_t *p, int32_t *words, size_t count)
{
    for (size_t i = 0; i < count; ++i) words[i] = signed_bits(scene_read(p + 4*i));
}

static int scene_indexed_vertex(const uint8_t *ram, uint32_t base, uint32_t index,
    SceneSpan flags, SceneSpan points, const uint8_t *point_data, int32_t output[3])
{
    SceneSpan vertex;
    if (base > UINT32_MAX - index*12u ||
        !scene_span(base + index*12u, 1, 12, &vertex) ||
        scene_overlaps(flags, vertex)) return 0;
    for (size_t j = 0; j < 3; ++j) {
        size_t offset = vertex.offset + 4*j;
        const uint8_t *word = points.size && offset >= points.offset &&
            offset < points.offset + points.size ?
            point_data + offset - points.offset : ram + offset;
        output[j] = signed_bits(scene_read(word));
    }
    return 1;
}

int nexus_v1_scene_bounds_normal_shades(uint8_t *ram, size_t size, int verified,
    uint32_t node_address, uint32_t context_address, uint32_t direction_address)
{
    SceneSpan node, context, source, output, matrix, direction;
    uint32_t count;
    int32_t rotation[12], light[3], normal[3], transformed[3];
    uint8_t *staged;
    if (!verified || !ram || size != 0x100000u ||
        !scene_span(node_address, 1, 44, &node) ||
        !scene_span(context_address, 1, 68, &context)) return 0;
    count = scene_read(ram + node.offset);
    if (!count) return 1;
    if (!scene_span(scene_read(ram + node.offset + 20), count, 12, &source) ||
        !scene_span(scene_read(ram + node.offset + 36), count, 4, &output) ||
        !scene_span(scene_read(ram + context.offset + 64), 1, 48, &matrix) ||
        !scene_span(direction_address, 1, 12, &direction)) return 0;
    if (scene_overlaps(output, node) || scene_overlaps(output, context) ||
        scene_overlaps(output, source) || scene_overlaps(output, matrix) ||
        scene_overlaps(output, direction)) return 0;
    staged = malloc(output.size);
    if (!staged) return 0;
    scene_words(ram + matrix.offset, rotation, 12);
    scene_words(ram + direction.offset, light, 3);
    for (size_t i = 0; i < count; ++i) {
        uint32_t shade;
        scene_words(ram + source.offset + 12*i, normal, 3);
        nexus_v1_face_transform_normal(rotation, normal, transformed);
        nexus_v1_face_normal_shade(transformed, light, &shade);
        scene_write(staged + 4*i, shade);
    }
    memcpy(ram + output.offset, staged, output.size);
    free(staged);
    return 1;
}

static int bounds_transform(uint8_t *ram, size_t size, int verified,
    uint32_t node_address, uint32_t context_address, int transform_points, int transform_normals)
{
    SceneSpan node, context, inputs[6] = {{0}}, flags = {0}, points = {0};
    uint32_t normal_count, point_count;
    int32_t normal_matrix[12], point_matrix[12], direction[3], position[3];
    int32_t first[3], second[3], transformed[3];
    const uint8_t *n, *c;
    uint8_t *staged;
    if (!verified || !ram || size != 0x100000u ||
        !scene_span(node_address, 1, 44, &node) ||
        !scene_span(context_address, 1, 76, &context)) return 0;
    n = ram + node.offset; c = ram + context.offset;
    point_count = transform_points ? scene_read(n) : 0;
    normal_count = transform_normals ? scene_read(n + 4) : 0;
    if ((transform_points && point_count > 65536u) || normal_count > 65536u) return 0;
    if (normal_count &&
        (!scene_span_aligned(scene_read(n + 8), normal_count, 12, 2, &inputs[0]) ||
         !scene_span(scene_read(n + 16), normal_count, 12, &inputs[1]) ||
         !scene_span(scene_read(c + 64), 1, 12, &inputs[2]) ||
         !scene_span(scene_read(c + 68), 1, 48, &inputs[3]) ||
         !scene_span(scene_read(n + 32), normal_count, 4, &flags))) return 0;
    if (transform_points && scene_read(n + 40) && point_count &&
        (!scene_span(scene_read(n + 12), point_count, 12, &inputs[4]) ||
         !scene_span(scene_read(c + 72), 1, 48, &inputs[5]) ||
         !scene_span(scene_read(n + 40), point_count, 12, &points))) return 0;
    if (scene_overlaps(flags, points) || scene_overlaps(flags, node) ||
        scene_overlaps(points, node) || scene_overlaps(flags, context) ||
        scene_overlaps(points, context)) return 0;
    for (size_t i = 0; i < 6; ++i)
        if (scene_overlaps(flags, inputs[i]) || scene_overlaps(points, inputs[i])) return 0;
    if (!flags.size && !points.size) return 1;
    staged = malloc(flags.size + points.size);
    if (!staged) return 0;
    if (points.size) {
        scene_words(ram + inputs[5].offset, point_matrix, 12);
        for (size_t i = 0; i < point_count; ++i) {
            scene_words(ram + inputs[4].offset + 12*i, position, 3);
            nexus_v1_scene_transform_point(point_matrix, position, transformed);
            for (size_t j = 0; j < 3; ++j)
                scene_write(staged + flags.size + 12*i + 4*j, (uint32_t)transformed[j]);
        }
    }
    if (normal_count) {
        scene_words(ram + inputs[2].offset, direction, 3);
        scene_words(ram + inputs[3].offset, normal_matrix, 12);
        for (size_t i = 0; i < normal_count; ++i) {
            const uint8_t *indices = ram + inputs[0].offset + 12*i;
            uint32_t base = scene_read(c + 40), code;
            uint32_t a = ((uint32_t)indices[0] << 8) | indices[1];
            uint32_t b = ((uint32_t)indices[2] << 8) | indices[3];
            scene_words(ram + inputs[1].offset + 12*i, position, 3);
            if (!scene_indexed_vertex(ram, base, a, flags, points,
                    staged + flags.size, first) ||
                (!first[2] && !scene_indexed_vertex(ram, base, b, flags, points,
                    staged + flags.size, second))) {
                free(staged);
                return 0;
            }
            if (first[2]) memcpy(second, first, sizeof(second));
            nexus_v1_scene_normal_code(normal_matrix, position, direction, first, second, &code);
            scene_write(staged + 4*i, code);
        }
    }
    if (points.size) memcpy(ram + points.offset, staged + flags.size, points.size);
    if (flags.size) memcpy(ram + flags.offset, staged, flags.size);
    free(staged);
    return 1;
}

int nexus_v1_scene_bounds_transform(uint8_t *ram, size_t size, int verified,
    uint32_t node_address, uint32_t context_address)
{
    return bounds_transform(ram, size, verified, node_address, context_address, 1, 1);
}

int nexus_v1_scene_bounds_transform_points(uint8_t *ram, size_t size, int verified,
    uint32_t node_address, uint32_t context_address)
{
    return bounds_transform(ram, size, verified, node_address, context_address, 1, 0);
}

int nexus_v1_scene_bounds_face_flags(uint8_t *ram, size_t size, int verified,
    uint32_t node_address, uint32_t context_address)
{
    return bounds_transform(ram, size, verified, node_address, context_address, 0, 1);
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
