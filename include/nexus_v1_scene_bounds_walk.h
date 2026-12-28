#ifndef NEXUS_V1_SCENE_BOUNDS_WALK_H
#define NEXUS_V1_SCENE_BOUNDS_WALK_H

#include "nexus_v1_scene_node.h"
#include "nexus_v1_scene_screen.h"
#include "nexus_v1_scene_depth_bucket.h"

/* Publish a world transform from scene_node_transforms and begin the bounds
 * operation using the live retail contexts. The caller schedules the ensuing
 * hardware events. A stale node/mesh binding or failed preparation leaves RAM
 * and the traversal unchanged. */
int nexus_v1_scene_bounds_begin_node(uint8_t *ram, size_t size, int verified,
    const Nexus_V1_SceneTransform *node, Nexus_V1_SceneBoundsTraversal *traversal);

/* Resolve the optional face submission at 06089DFE using the current
 * traversal node, frame and saved stack argument. Call after both passes.
 * A skipped submission is successful with invoke set to zero. */
int nexus_v1_scene_bounds_face_dispatch(const uint8_t *ram, size_t size, int verified,
    const Nexus_V1_SceneBoundsTraversal *traversal, Nexus_V1_SceneBoundsDispatch *dispatch);

/* After both hardware passes and any source-directed face submission,
 * select the live transformed endpoints at 06089E2E..06089E8C. Phase 3
 * records completion. Invalid calls leave RAM and traversal unchanged. */
int nexus_v1_scene_bounds_finish_node(uint8_t *ram, size_t size, int verified,
    Nexus_V1_SceneBoundsTraversal *traversal);

/* Handle a source-directed face submission on the private RAM image.
 * The callback must keep its effects within that image. */
typedef int (*Nexus_V1_SceneBoundsFaceCall)(void *context, uint8_t *ram,
    size_t size, const Nexus_V1_SceneBoundsDispatch *dispatch);

/* Handle the title callback at 0601484A when its retail gate is zero.
 * A live gate requires the callback's drawing path and is rejected. */
int nexus_v1_scene_bounds_title_callback_idle(void *context, uint8_t *ram,
    size_t size, const Nexus_V1_SceneBoundsDispatch *dispatch);

/* Execute both bounds passes, the optional face call and endpoint selection.
 * The host services the two hardware waits in source order. The callback is
 * required when the source requests a face call. Failure leaves RAM unchanged. */
int nexus_v1_scene_bounds_walk_node(uint8_t *ram, size_t size, int verified,
    const Nexus_V1_SceneTransform *node, Nexus_V1_SceneBoundsFaceCall call,
    void *context);

/* Execute the registered face-work records as well as the optional node
 * callback. The renderer context and command workspace must already be live.
 * Failure leaves RAM unchanged. */
int nexus_v1_scene_bounds_walk_node_render(uint8_t *ram, size_t size, int verified,
    const Nexus_V1_SceneTransform *node, Nexus_V1_SceneBoundsFaceCall call,
    void *context);

/* Render mesh-bearing nodes in traversal order on a private RAM image,
 * then publish the two command counts at 06089558..06089562.
 * Transforms must be world matrices from scene_node_transforms. The camera
 * matrix and renderer workspace must already be published. On failure RAM
 * and processed remain unchanged. Callbacks must only modify staged RAM. */
int nexus_v1_scene_bounds_walk_render(uint8_t *ram, size_t size, int verified,
    const Nexus_V1_SceneTransform *nodes, size_t count,
    Nexus_V1_SceneBoundsFaceCall call, void *context, size_t *processed);

/* Execute the frame setup at 060894D0..06089562 and the ordered scene walk.
 * The caller supplies the scene root, DMA parents and any active callback.
 * The depth accumulator must already be initialized for the scene. */
int nexus_v1_scene_bounds_render_frame(uint8_t *ram, size_t size, int verified,
    const uint8_t *dm, size_t dm_size, uint32_t root,
    const int32_t camera_parent[12], const int32_t scene_parent[12],
    Nexus_V1_SceneBoundsFaceCall call, void *context, size_t *processed);

typedef struct {
    uint32_t scene_node, processing_node, face_index, face_address;
    uint32_t command_address, bucket;
} Nexus_V1_ScenePacketOrigin;

/* Render the same frame while retaining the source face for each emitted
 * packet in allocation order. The ledger describes live work-RAM ownership,
 * and does not establish a DGN asset join. Failure leaves RAM and outputs
 * unchanged. Capacity bounds the number of submitted faces. */
int nexus_v1_scene_bounds_render_frame_recorded(uint8_t *ram, size_t size, int verified,
    const uint8_t *dm, size_t dm_size, uint32_t root,
    const int32_t camera_parent[12], const int32_t scene_parent[12],
    Nexus_V1_SceneBoundsFaceCall call, void *context, size_t *processed,
    Nexus_V1_ScenePacketOrigin *origins, size_t capacity, size_t *origin_count);

#endif
