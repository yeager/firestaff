#include "nexus_v1_scene_screen.h"
#include "nexus_v1_face_visibility.h"
#include <limits.h>

static int32_t signed_bits(uint32_t value)
{
    if (value <= INT32_MAX) return (int32_t)value;
    return -1 - (int32_t)(UINT32_MAX - value);
}

static int32_t fixed_product(int32_t a, int32_t b)
{
    return signed_bits((uint32_t)((uint64_t)((int64_t)a * b) >> 16));
}

static int screen_divide(int32_t value, int32_t high, int32_t depth, uint16_t *word)
{
    int64_t numerator = (int64_t)high * INT64_C(4294967296);
    int64_t quotient;
    uint64_t product;
    if (!depth || (numerator == INT64_MIN && depth == -1)) return 0;
    quotient = numerator / depth;
    if (quotient < INT32_MIN || quotient > INT32_MAX) return 0;
    product = (uint64_t)((int64_t)value * quotient);
    *word = (uint16_t)(product >> 32);
    return 1;
}

int nexus_v1_scene_screen_vertex(const int32_t matrix[12], const int32_t vertex[3],
                                  int32_t depth_min, int32_t depth_max,
                                  int32_t scale_x, int32_t scale_y,
                                  int32_t dividend_x, int32_t dividend_y,
                                  Nexus_V1_SceneScreenVertex *output)
{
    Nexus_V1_SceneScreenVertex result = {{{0,0,0},0},{0,0},0};
    int32_t rotated[3], depth, limit_x, limit_y, negative_x, negative_y, depth_limit;
    if (!matrix || !vertex || !output ||
        !nexus_v1_scene_vertex_transform(matrix, vertex, depth_min, depth_max,
                                         scale_x, scale_y, &result.workspace)) return 0;
    if (result.workspace.written != 7) {
        *output = result;
        return 1;
    }
    /* A positive Y clip can clear the workspace depth after projection.
     * The divider still holds the depth from before that store. */
    if (!nexus_v1_face_transform_normal(matrix, vertex, rotated)) return 0;
    depth = signed_bits((uint32_t)rotated[2] + (uint32_t)matrix[11]);
    if (depth > depth_max) depth = depth_max;
    limit_x = fixed_product(scale_x, depth);
    limit_y = fixed_product(scale_y, depth);
    negative_x = signed_bits(0u - (uint32_t)limit_x);
    negative_y = signed_bits(0u - (uint32_t)limit_y);
    depth_limit = signed_bits((uint32_t)depth_max << 2);
    if (limit_x && result.workspace.xyz[0] > limit_x)
        result.screen[0] = (uint16_t)(int16_t)-800;
    else if (limit_x && result.workspace.xyz[0] <= negative_x)
        result.screen[0] = 800;
    else if (!screen_divide(result.workspace.xyz[0], dividend_x, depth, &result.screen[0]))
        return 0;

    if (limit_y && result.workspace.xyz[1] > limit_y && depth_limit <= depth)
        result.screen[1] = (uint16_t)(int16_t)-800;
    else if (limit_y && result.workspace.xyz[1] < negative_y)
        result.screen[1] = 800;
    else if (!screen_divide(result.workspace.xyz[1], dividend_y, depth, &result.screen[1]))
        return 0;
    result.screen_written = 3;
    *output = result;
    return 1;
}
