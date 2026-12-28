#include "nexus_v1_scene_bounds_walk.h"
#include "nexus_v1_scene_face_live.h"
#include "nexus_v1_scene_camera.h"

#include <stdlib.h>
#include <string.h>

typedef struct {
    Nexus_V1_ScenePacketOrigin *items;
    size_t capacity, count;
} BoundsOrigins;

static uint32_t bounds_long(const uint8_t *p)
{
    return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) |
        ((uint32_t)p[2] << 8) | p[3];
}

static int bounds_submit_node(uint8_t *ram, size_t size, uint32_t scene_node,
    uint32_t processing_node, unsigned vertices, BoundsOrigins *origins)
{
    Nexus_V1_LiveNodeSubmission submission;
    if (!origins)
        return nexus_v1_scene_node_submit_staged(ram, size, 1, processing_node,
            vertices, &submission);
    if (processing_node < UINT32_C(0x06000000) ||
        processing_node > UINT32_C(0x060ffff0)) return 0;
    size_t node = processing_node - UINT32_C(0x06000000);
    uint32_t count = bounds_long(ram + node), faces = bounds_long(ram + node + 4);
    if (count > 0x100000u / 12u) return 0;
    for (uint32_t i = 0; i < count; ++i) {
        Nexus_V1_LiveFaceSubmission face;
        if (!nexus_v1_scene_face_submit_staged(ram, size, 1, processing_node, i,
                vertices, &face)) return 0;
        if (face.submitted) {
            if (origins->count >= origins->capacity) return 0;
            Nexus_V1_ScenePacketOrigin entry = {scene_node, processing_node, i,
                faces + i * 12u, face.command_address, face.bucket};
            origins->items[origins->count++] = entry;
        }
    }
    return 1;
}

int nexus_v1_scene_bounds_title_callback_idle(void *context, uint8_t *ram,
    size_t size, const Nexus_V1_SceneBoundsDispatch *dispatch)
{
    static const uint8_t gate_code[] = {0xd2, 0x16, 0x7f, 0xec, 0x60,
        0x22, 0x20, 0x08, 0x8b, 0x01};
    static const uint8_t gate_address[] = {0x06, 0x06, 0x46, 0x08};
    (void)context;
    if (!ram || size != 0x100000u || !dispatch || !dispatch->invoke ||
        dispatch->target != UINT32_C(0x0601484a) ||
        memcmp(ram + 0x1485c, gate_code, sizeof(gate_code)) ||
        memcmp(ram + 0x148b8, gate_address, sizeof(gate_address))) return 0;
    /* 06014860..06014868 branches to the return when the gate is zero. */
    return !(ram[0x64608] | ram[0x64609] | ram[0x6460a] | ram[0x6460b]);
}

int nexus_v1_scene_bounds_begin_node(uint8_t *ram, size_t size, int verified,
    const Nexus_V1_SceneTransform *node, Nexus_V1_SceneBoundsTraversal *traversal)
{
    Nexus_V1_SceneBoundsTraversal result;
    uint8_t *staged;
    size_t offset;
    uint32_t mesh;
    int ok;
    if (!ram || size != 0x100000u || !verified || !node || !traversal ||
        (node->address & 3u) || node->address < UINT32_C(0x06000000) ||
        node->address > UINT32_C(0x060ffffc) - 48u) return 0;
    offset = node->address - UINT32_C(0x06000000) + 24u;
    mesh = ((uint32_t)ram[offset] << 24) | ((uint32_t)ram[offset + 1] << 16) |
        ((uint32_t)ram[offset + 2] << 8) | ram[offset + 3];
    if (!mesh || mesh != node->mesh_address) return 0;
    staged = malloc(size);
    if (!staged) return 0;
    memcpy(staged, ram, size);
    ok = nexus_v1_scene_node_publish_bounds(staged, size, 1, node->address, node->matrix) &&
        nexus_v1_scene_bounds_begin_from_work_ram(staged, size, 1, &result);
    if (ok) {
        memcpy(ram, staged, size);
        *traversal = result;
    }
    free(staged);
    return ok;
}

int nexus_v1_scene_bounds_face_dispatch(const uint8_t *ram, size_t size, int verified,
    const Nexus_V1_SceneBoundsTraversal *traversal, Nexus_V1_SceneBoundsDispatch *dispatch)
{
    Nexus_V1_SceneBoundsCall call;
    if (!traversal || traversal->phase != 2 || traversal->executed != 3 || !dispatch ||
        !nexus_v1_scene_bounds_call_from_work_ram(ram, size, verified, &call)) return 0;
    return nexus_v1_scene_bounds_dispatch(ram, size, verified, call.node,
        UINT32_C(0x060969ac), call.argument6, dispatch);
}

int nexus_v1_scene_bounds_finish_node(uint8_t *ram, size_t size, int verified,
    Nexus_V1_SceneBoundsTraversal *traversal)
{
    if (!ram || size != 0x100000u || !verified || !traversal ||
        traversal->phase != 2 || traversal->executed != 3 ||
        !nexus_v1_scene_depth_store_node_endpoints(ram, size, verified)) return 0;
    traversal->phase = 3;
    return 1;
}

static int bounds_walk_node(uint8_t *ram, size_t size, int verified,
    const Nexus_V1_SceneTransform *node, Nexus_V1_SceneBoundsFaceCall call,
    void *context, int render_faces, BoundsOrigins *origins)
{
    Nexus_V1_SceneBoundsTraversal traversal;
    Nexus_V1_SceneBoundsDispatch dispatch;
    uint8_t *staged;
    int ok = 0;
    if (!ram || size != 0x100000u || !verified || !node) return 0;
    staged = malloc(size);
    if (!staged) return 0;
    memcpy(staged, ram, size);
    if (!nexus_v1_scene_bounds_begin_node(staged, size, 1, node, &traversal))
        goto done;
    for (unsigned pass = 0; pass < 2; ++pass) {
        if (!nexus_v1_scene_bounds_service(staged, size, 1, &traversal, NEXUS_BOUNDS_DIRECT) ||
            !nexus_v1_scene_bounds_service(staged, size, 1, &traversal, NEXUS_BOUNDS_CALLBACK) ||
            !nexus_v1_scene_bounds_service(staged, size, 1, &traversal, NEXUS_BOUNDS_WAIT_COMPLETE))
            goto done;
    }
    if (!nexus_v1_scene_bounds_face_modes_initialize(staged, size, 1, node->address))
        goto done;
    if (render_faces) {
        Nexus_V1_SceneBoundsBatch batch;
        size_t mesh;
        unsigned vertices;
        if (node->mesh_address < UINT32_C(0x06000000) ||
            node->mesh_address > UINT32_C(0x060ffffc) ||
            !nexus_v1_scene_bounds_register_face_work(staged, size, 1, &batch)) goto done;
        mesh = node->mesh_address - UINT32_C(0x06000000);
        vertices = ((unsigned)staged[mesh + 2] << 8) | staged[mesh + 3];
        if (!bounds_submit_node(staged, size, node->address, batch.direct_node, vertices, origins) ||
            !bounds_submit_node(staged, size, node->address, batch.callback_node, vertices, origins))
            goto done;
    }
    if (!nexus_v1_scene_bounds_face_dispatch(staged, size, 1, &traversal, &dispatch) ||
        (dispatch.invoke && (!call || !call(context, staged, size, &dispatch))) ||
        !nexus_v1_scene_bounds_finish_node(staged, size, 1, &traversal)) goto done;
    memcpy(ram, staged, size);
    ok = 1;
done:
    free(staged);
    return ok;
}

int nexus_v1_scene_bounds_walk_node(uint8_t *ram, size_t size, int verified,
    const Nexus_V1_SceneTransform *node, Nexus_V1_SceneBoundsFaceCall call,
    void *context)
{
    return bounds_walk_node(ram, size, verified, node, call, context, 0, NULL);
}

int nexus_v1_scene_bounds_walk_node_render(uint8_t *ram, size_t size, int verified,
    const Nexus_V1_SceneTransform *node, Nexus_V1_SceneBoundsFaceCall call,
    void *context)
{
    return bounds_walk_node(ram, size, verified, node, call, context, 1, NULL);
}

static int bounds_walk_render(uint8_t *ram, size_t size, int verified,
    const Nexus_V1_SceneTransform *nodes, size_t count,
    Nexus_V1_SceneBoundsFaceCall call, void *context, size_t *processed, BoundsOrigins *origins)
{
    uint8_t *staged;
    size_t rendered = 0;
    if (!verified || !ram || size != 0x100000u || (!nodes && count) ||
        count > 4096u || !processed) return 0;
    staged = malloc(size);
    if (!staged) return 0;
    memcpy(staged, ram, size);
    for (size_t i = 0; i < count; ++i) {
        if (!nodes[i].mesh_address) continue;
        if (!bounds_walk_node(staged, size, 1, &nodes[i], call, context, 1, origins)) {
            free(staged);
            return 0;
        }
        ++rendered;
    }
    /* 06089558..06089562 copies the direct and interrupt work counts
     * back to the pool state for the next frame. */
    memcpy(staged + 0x951dc, staged + 0x96940, 4);
    memcpy(staged + 0x951e8, staged + 0x96970, 4);
    memcpy(ram, staged, size);
    *processed = rendered;
    free(staged);
    return 1;
}

int nexus_v1_scene_bounds_walk_render(uint8_t *ram, size_t size, int verified,
    const Nexus_V1_SceneTransform *nodes, size_t count,
    Nexus_V1_SceneBoundsFaceCall call, void *context, size_t *processed)
{
    return bounds_walk_render(ram, size, verified, nodes, count, call, context, processed, NULL);
}

static int bounds_render_frame(uint8_t *ram, size_t size, int verified,
    const uint8_t *dm, size_t dm_size, uint32_t root,
    const int32_t camera_parent[12], const int32_t scene_parent[12],
    Nexus_V1_SceneBoundsFaceCall call, void *context, size_t *processed, BoundsOrigins *origins)
{
    Nexus_V1_SceneTransform *nodes = NULL;
    uint8_t *staged = NULL;
    size_t count = 0, rendered = 0;
    int ok = 0;
    if (!verified || !ram || size != 0x100000u || !dm || dm_size != 555144u || !camera_parent ||
        !scene_parent || !processed) return 0;
    staged = malloc(size);
    if (!staged) return 0;
    memcpy(staged, ram, size);
    /* 06089516 checks 06097058 before publishing camera and context. */
    if ((staged[0x97058] | staged[0x97059] | staged[0x9705a] | staged[0x9705b]) &&
        (!nexus_v1_scene_camera_publish_bounds(staged, size, 1, dm, dm_size, camera_parent) ||
         !nexus_v1_scene_context_finalize(staged, size, 1))) goto done;
    /* 06089526..0608952C resets the matrix stack state. */
    memset(staged + 0x971d4, 0, 4);
    memset(staged + 0x971d8, 0, 4);
    if (!nexus_v1_scene_node_transforms(staged, size, UINT32_C(0x06000000), root,
            dm, dm_size, scene_parent, NULL, 0, &count) || !count ||
        count > 4096u || !(nodes = malloc(count * sizeof(*nodes))) ||
        !nexus_v1_scene_node_transforms(staged, size, UINT32_C(0x06000000), root,
            dm, dm_size, scene_parent, nodes, count, &count) ||
        !bounds_walk_render(staged, size, 1, nodes, count,
            call, context, &rendered, origins)) goto done;
    memcpy(ram, staged, size);
    *processed = rendered;
    ok = 1;
done:
    free(nodes);
    free(staged);
    return ok;
}

int nexus_v1_scene_bounds_render_frame(uint8_t *ram, size_t size, int verified,
    const uint8_t *dm, size_t dm_size, uint32_t root,
    const int32_t camera_parent[12], const int32_t scene_parent[12],
    Nexus_V1_SceneBoundsFaceCall call, void *context, size_t *processed)
{
    return bounds_render_frame(ram, size, verified, dm, dm_size, root, camera_parent,
        scene_parent, call, context, processed, NULL);
}

int nexus_v1_scene_bounds_render_frame_recorded(uint8_t *ram, size_t size, int verified,
    const uint8_t *dm, size_t dm_size, uint32_t root,
    const int32_t camera_parent[12], const int32_t scene_parent[12],
    Nexus_V1_SceneBoundsFaceCall call, void *context, size_t *processed,
    Nexus_V1_ScenePacketOrigin *origins, size_t capacity, size_t *origin_count)
{
    BoundsOrigins ledger = {NULL, capacity, 0};
    if (!origins || !origin_count || capacity > 65534u) return 0;
    ledger.items = malloc((capacity ? capacity : 1u) * sizeof(*origins));
    if (!ledger.items) return 0;
    int ok = bounds_render_frame(ram, size, verified, dm, dm_size, root, camera_parent,
        scene_parent, call, context, processed, &ledger);
    if (ok) {
        memcpy(origins, ledger.items, ledger.count * sizeof(*origins));
        *origin_count = ledger.count;
    }
    free(ledger.items);
    return ok;
}
