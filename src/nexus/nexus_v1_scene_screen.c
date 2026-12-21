#include "nexus_v1_scene_screen.h"
#include "nexus_v1_scene_depth_bucket.h"
#include "nexus_v1_face_visibility.h"
#include <limits.h>
#include <stdlib.h>
#include <string.h>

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

typedef struct { size_t offset, size; } ScreenSpan;

static int screen_span(uint32_t address, size_t count, size_t stride,
    unsigned alignment, ScreenSpan *span)
{
    if ((address & (alignment - 1u)) || address < UINT32_C(0x06000000) ||
        count > 0x100000u / stride) return 0;
    span->offset = address - UINT32_C(0x06000000);
    span->size = count * stride;
    return span->offset <= 0x100000u - span->size;
}

static int screen_overlap(ScreenSpan a, ScreenSpan b)
{
    return a.size && b.size && a.offset < b.offset + b.size &&
        b.offset < a.offset + a.size;
}

static uint32_t screen_read(const uint8_t *p)
{
    return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) |
        ((uint32_t)p[2] << 8) | p[3];
}

static void screen_write_long(uint8_t *p, uint32_t value)
{
    p[0] = (uint8_t)(value >> 24); p[1] = (uint8_t)(value >> 16);
    p[2] = (uint8_t)(value >> 8); p[3] = (uint8_t)value;
}

int nexus_v1_scene_bounds_project_vertices(uint8_t *ram, size_t size, int verified,
    uint32_t node_address, uint32_t context_address)
{
    ScreenSpan spans[8];
    const uint8_t *node, *context;
    uint32_t count;
    int32_t matrix[12], bounds[6];
    uint8_t *staged, *camera;
    if (!verified || !ram || size != 0x100000u ||
        !screen_span(node_address, 1, 32, 4, &spans[0]) ||
        !screen_span(context_address, 1, 72, 4, &spans[1])) return 0;
    node = ram + spans[0].offset; context = ram + spans[1].offset;
    count = screen_read(node);
    if (!count) return 1;
    if (!screen_span(screen_read(node + 12), count, 12, 4, &spans[2]) ||
        !screen_span(screen_read(node + 28), count, 4, 2, &spans[3]) ||
        !screen_span(screen_read(node + 24), count, 12, 4, &spans[4]) ||
        !screen_span(screen_read(context + 20), 1, 8, 4, &spans[5]) ||
        !screen_span(screen_read(context + 24), 1, 8, 4, &spans[6]) ||
        !screen_span(screen_read(context + 28), 1, 8, 4, &spans[7])) return 0;
    /* The matrix is also read throughout the loop. */
    {
        ScreenSpan matrix_span;
        if (!screen_span(screen_read(context + 68), 1, 48, 4, &matrix_span) ||
            screen_overlap(matrix_span, spans[3]) || screen_overlap(matrix_span, spans[4]))
            return 0;
        for (size_t i = 0; i < 12; ++i)
            matrix[i] = signed_bits(screen_read(ram + matrix_span.offset + 4*i));
    }
    for (size_t i = 0; i < 8; ++i)
        if (i != 3 && i != 4 &&
            (screen_overlap(spans[i], spans[3]) || screen_overlap(spans[i], spans[4])))
            return 0;
    if (screen_overlap(spans[3], spans[4])) return 0;
    /* Argument order follows scene_screen_vertex. */
    for (size_t i = 0; i < 2; ++i) {
        bounds[i] = signed_bits(screen_read(ram + spans[7].offset + 4*i));
        bounds[2+i] = signed_bits(screen_read(ram + spans[6].offset + 4*i));
        bounds[4+i] = signed_bits(screen_read(ram + spans[5].offset + 4*i));
    }
    staged = malloc(spans[3].size + spans[4].size);
    if (!staged) return 0;
    camera = staged + spans[3].size;
    memcpy(staged, ram + spans[3].offset, spans[3].size);
    memcpy(camera, ram + spans[4].offset, spans[4].size);
    for (size_t i = 0; i < count; ++i) {
        int32_t point[3];
        Nexus_V1_SceneScreenVertex result;
        for (size_t j = 0; j < 3; ++j)
            point[j] = signed_bits(screen_read(ram + spans[2].offset + 12*i + 4*j));
        if (!nexus_v1_scene_screen_vertex(matrix, point, bounds[0], bounds[1],
                bounds[2], bounds[3], bounds[4], bounds[5], &result)) {
            free(staged);
            return 0;
        }
        for (size_t j = 0; j < 3; ++j)
            if (result.workspace.written & (1u << j))
                screen_write_long(camera + 12*i + 4*j, (uint32_t)result.workspace.xyz[j]);
        for (size_t j = 0; j < 2; ++j)
            if (result.screen_written & (1u << j)) {
                staged[4*i + 2*j] = (uint8_t)(result.screen[j] >> 8);
                staged[4*i + 2*j + 1] = (uint8_t)result.screen[j];
            }
    }
    memcpy(ram + spans[3].offset, staged, spans[3].size);
    memcpy(ram + spans[4].offset, camera, spans[4].size);
    free(staged);
    return 1;
}

int nexus_v1_scene_bounds_project(uint8_t *ram, size_t size, int verified,
    uint32_t node_address, uint32_t context_address)
{
    ScreenSpan node;
    uint32_t count, direction;
    uint8_t *staged;
    int ok;
    if (!verified || !ram || size != 0x100000u ||
        !screen_span(node_address, 1, 44, 4, &node)) return 0;
    count = screen_read(ram + node.offset);
    if (!count) return 1;
    staged = malloc(size);
    if (!staged) return 0;
    memcpy(staged, ram, size);
    ok = nexus_v1_scene_bounds_project_vertices(staged, size, 1, node_address, context_address);
    if (ok && screen_read(staged + node.offset + 20)) {
        uint32_t screen = screen_read(staged + node.offset + 28);
        /* 0608ED46..0608EE4C advances R7 between vertices, with no
         * final increment. 0608A34E passes that live register to 0608EFB8. */
        if (count - 1u > (UINT32_MAX - screen) / 4u) ok = 0;
        else {
            direction = screen + (count - 1u) * 4u;
            ok = nexus_v1_scene_bounds_normal_shades(staged, size, 1,
                node_address, context_address, direction);
        }
    }
    if (ok && screen_read(staged + node.offset + 40))
        ok = nexus_v1_scene_bounds_transform_points(staged, size, 1, node_address, context_address);
    if (ok) memcpy(ram, staged, size);
    free(staged);
    return ok;
}

int nexus_v1_scene_bounds_execute_batch(uint8_t *ram, size_t size, int verified,
    uint32_t projection_context, const Nexus_V1_SceneBoundsBatch *batch, int callback)
{
    size_t direct, queued;
    uint32_t node;
    if (!ram || size != 0x100000u || !verified || !batch ||
        (callback != 0 && callback != 1) || batch->notification != 0xffffU ||
        (batch->target != UINT32_C(0x0608a308) && batch->target != UINT32_C(0x0608a376)) ||
        !screen_span(batch->direct_node, 1, 44, 4, &(ScreenSpan){0}) ||
        !screen_span(batch->callback_node, 1, 44, 4, &(ScreenSpan){0})) return 0;
    direct = batch->direct_node - UINT32_C(0x06000000);
    queued = batch->callback_node - UINT32_C(0x06000000);
    if ((direct < queued + 44 && queued < direct + 44) ||
        screen_read(ram + 0x97460) != batch->target ||
        screen_read(ram + 0x97468) != batch->callback_node) return 0;
    node = callback ? batch->callback_node : batch->direct_node;
    if (batch->target == UINT32_C(0x0608a308))
        return nexus_v1_scene_bounds_project(ram, size, verified, node, projection_context);
    return nexus_v1_scene_bounds_face_flags(ram, size, verified, node, projection_context);
}

static void screen_traversal_batch(const Nexus_V1_SceneBoundsTraversal *t,
    Nexus_V1_SceneBoundsBatch *batch)
{
    batch->target = t->target;
    batch->direct_node = t->direct_node;
    batch->callback_node = t->callback_node;
    batch->notification = t->notification;
}

static void screen_traversal_register(Nexus_V1_SceneBoundsTraversal *t,
    const Nexus_V1_SceneBoundsBatch *batch)
{
    t->target = batch->target;
    t->direct_node = batch->direct_node;
    t->callback_node = batch->callback_node;
    t->notification = batch->notification;
}

int nexus_v1_scene_bounds_wait(uint8_t status, uint16_t priority,
    Nexus_V1_SceneBoundsWait *result)
{
    if (!result) return 0;
    if (!(status & 0x80u)) return 2;
    result->status_value = 0;
    result->priority_value = (uint16_t)(priority | 0x10u);
    return 1;
}

int nexus_v1_scene_bounds_begin(uint8_t *ram, size_t size, int verified,
    uint32_t node_address, uint32_t preparation_context, uint32_t projection_context,
    uint32_t argument5, uint32_t argument6, Nexus_V1_SceneBoundsTraversal *traversal)
{
    Nexus_V1_SceneBoundsTraversal result = {0};
    Nexus_V1_SceneBoundsBatch batch;
    ScreenSpan projection;
    uint8_t *staged;
    int ok;
    if (!ram || size != 0x100000u || !verified || !traversal ||
        !screen_span(projection_context, 1, 76, 4, &projection)) return 0;
    staged = malloc(size);
    if (!staged) return 0;
    memcpy(staged, ram, size);
    ok = nexus_v1_scene_bounds_prepare(staged, size, 1, node_address,
            preparation_context, argument5, argument6) &&
        nexus_v1_scene_bounds_register_batch(staged, size, 1, preparation_context, 0, &batch);
    if (ok) {
        result.preparation_context = preparation_context;
        result.projection_context = projection_context;
        screen_traversal_register(&result, &batch);
        memcpy(ram, staged, size);
        *traversal = result;
    }
    free(staged);
    return ok;
}

int nexus_v1_scene_bounds_begin_from_work_ram(uint8_t *ram, size_t size,
    int verified, Nexus_V1_SceneBoundsTraversal *traversal)
{
    Nexus_V1_SceneBoundsCall call;
    uint32_t bounds_node;
    if (!nexus_v1_scene_bounds_call_from_work_ram(ram, size, verified, &call)) return 0;
    /* 06089D66 loads the mesh pointer from the traversal node before
     * passing it to 06089EAC. */
    bounds_node = screen_read(ram + (call.node - UINT32_C(0x06000000)) + 24);
    return nexus_v1_scene_bounds_begin(ram, size, verified, bounds_node,
        UINT32_C(0x060969ac), UINT32_C(0x06096880), call.argument5, call.argument6, traversal);
}

int nexus_v1_scene_bounds_service(uint8_t *ram, size_t size, int verified,
    Nexus_V1_SceneBoundsTraversal *traversal, int event)
{
    Nexus_V1_SceneBoundsBatch batch;
    ScreenSpan preparation;
    if (!ram || size != 0x100000u || !verified || !traversal ||
        traversal->phase > 1 || traversal->executed > 3 ||
        !screen_span(traversal->preparation_context, 1, 40, 4, &preparation) ||
        screen_read(ram + preparation.offset + 24) != traversal->direct_node ||
        screen_read(ram + preparation.offset + 28) != traversal->callback_node ||
        traversal->target != (traversal->phase ? UINT32_C(0x0608a376) : UINT32_C(0x0608a308)) ||
        traversal->notification != 0xffffU ||
        screen_read(ram + 0x97460) != traversal->target ||
        screen_read(ram + 0x97468) != traversal->callback_node) return 0;
    if (event == NEXUS_BOUNDS_DIRECT || event == NEXUS_BOUNDS_CALLBACK) {
        unsigned bit = 1u << event;
        if (traversal->executed & bit) return 0;
        screen_traversal_batch(traversal, &batch);
        if (!nexus_v1_scene_bounds_execute_batch(ram, size, 1, traversal->projection_context,
                &batch, event)) return 0;
        traversal->executed |= bit;
        return 1;
    }
    if (event != NEXUS_BOUNDS_WAIT_COMPLETE || traversal->executed != 3) return 0;
    if (!traversal->phase) {
        if (!nexus_v1_scene_bounds_register_batch(ram, size, 1,
                traversal->preparation_context, 1, &batch)) return 0;
        screen_traversal_register(traversal, &batch);
        traversal->executed = 0;
    }
    ++traversal->phase;
    return 1;
}
