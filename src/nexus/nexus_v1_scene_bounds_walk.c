#include "nexus_v1_scene_bounds_walk.h"
#include "nexus_v1_scene_face_live.h"
#include "nexus_v1_scene_camera.h"

#include <stdlib.h>
#include <string.h>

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
    void *context, int render_faces)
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
        Nexus_V1_LiveNodeSubmission submission;
        size_t mesh;
        unsigned vertices;
        if (node->mesh_address < UINT32_C(0x06000000) ||
            node->mesh_address > UINT32_C(0x060ffffc) ||
            !nexus_v1_scene_bounds_register_face_work(staged, size, 1, &batch)) goto done;
        mesh = node->mesh_address - UINT32_C(0x06000000);
        vertices = ((unsigned)staged[mesh + 2] << 8) | staged[mesh + 3];
        if (!nexus_v1_scene_node_submit_staged(staged, size, 1, batch.direct_node,
                vertices, &submission) ||
            !nexus_v1_scene_node_submit_staged(staged, size, 1, batch.callback_node,
                vertices, &submission)) goto done;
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
    return bounds_walk_node(ram, size, verified, node, call, context, 0);
}

int nexus_v1_scene_bounds_walk_node_render(uint8_t *ram, size_t size, int verified,
    const Nexus_V1_SceneTransform *node, Nexus_V1_SceneBoundsFaceCall call,
    void *context)
{
    return bounds_walk_node(ram, size, verified, node, call, context, 1);
}

int nexus_v1_scene_bounds_walk_render(uint8_t *ram, size_t size, int verified,
    const Nexus_V1_SceneTransform *nodes, size_t count,
    Nexus_V1_SceneBoundsFaceCall call, void *context, size_t *processed)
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
        if (!nexus_v1_scene_bounds_walk_node_render(staged, size, 1, &nodes[i], call, context)) {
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

int nexus_v1_scene_bounds_render_frame(uint8_t *ram, size_t size, int verified,
    const uint8_t *dm, size_t dm_size, uint32_t root,
    const int32_t camera_parent[12], const int32_t scene_parent[12],
    Nexus_V1_SceneBoundsFaceCall call, void *context, size_t *processed)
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
        !nexus_v1_scene_bounds_walk_render(staged, size, 1, nodes, count,
            call, context, &rendered)) goto done;
    memcpy(ram, staged, size);
    *processed = rendered;
    ok = 1;
done:
    free(nodes);
    free(staged);
    return ok;
}
