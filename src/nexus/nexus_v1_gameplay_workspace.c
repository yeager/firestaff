#include "nexus_v1_gameplay_workspace.h"

#include <limits.h>
#include <stdlib.h>

struct Nexus_V1_GameplayWorkspace {
    Nexus_V1_TitleSceneRenderWorkspace render;
    Nexus_V1_SceneNodeProjectionBuffers projection;
    Nexus_V1_SceneDrawQueue queue;
    Nexus_V1_SceneVdp1RasterWorkspace raster;
    Nexus_V1_TitleSceneTransform *nodes;
    size_t node_capacity;
    Nexus_V1_Vdp2SceneFrame frame;
};

void nexus_v1_gameplay_workspace_destroy(Nexus_V1_GameplayWorkspace *w)
{
    if (!w) return;
    free(w->projection.vertices); free(w->projection.normals); free(w->projection.faces);
    free(w->projection.camera); free(w->projection.screen); free(w->projection.masks);
    free(w->projection.flags); free(w->render.candidates);
    free(w->queue.heads); free(w->queue.tails); free(w->queue.links); free(w->queue.faces);
    free(w->render.surface); free(w->render.scratch);
    free(w->raster.decoded_pixels); free(w->raster.packed_image);
    free(w->nodes);
    nexus_v1_hud_scene_workspace_destroy(w->render.hud_workspace);
    nexus_v1_magic_ring_render_cache_destroy(w->render.magic_ring_cache);
    free(w);
}

Nexus_V1_GameplayWorkspace *nexus_v1_gameplay_workspace_create(
    Nexus_V1_GameplayWorkspaceCapacity c)
{
    Nexus_V1_GameplayWorkspace *w;
    int16_t *heads, *tails, *links;
    Nexus_V1_SceneQueuedFace *faces;
    const size_t texture_bytes = 504U * 255U * 2U;
    if (!c.vertices || !c.faces || !c.queued_faces || !c.buckets || !c.nodes ||
        c.vertices > 32768u || c.faces > 32768u || c.queued_faces > 32768u ||
        c.buckets > 32768u || c.nodes > 256u) return NULL;
    w = calloc(1, sizeof(*w));
    if (!w) return NULL;
    w->projection.vertices = calloc(c.vertices, sizeof(*w->projection.vertices));
    w->projection.normals = calloc(c.faces, sizeof(*w->projection.normals));
    w->projection.faces = calloc(c.faces, sizeof(*w->projection.faces));
    w->projection.camera = calloc(c.vertices, sizeof(*w->projection.camera));
    w->projection.screen = calloc(c.vertices, sizeof(*w->projection.screen));
    w->projection.masks = calloc(c.vertices, sizeof(*w->projection.masks));
    w->projection.flags = calloc(c.faces, sizeof(*w->projection.flags));
    w->render.candidates = calloc(c.faces, sizeof(*w->render.candidates));
    /* Assign each allocation immediately so partial failure can be freed. */
    w->queue.heads = heads = calloc(c.buckets, sizeof(*heads));
    w->queue.tails = tails = calloc(c.buckets, sizeof(*tails));
    w->queue.links = links = calloc(c.queued_faces, sizeof(*links));
    w->queue.faces = faces = calloc(c.queued_faces, sizeof(*faces));
    w->render.surface = calloc(1, sizeof(*w->render.surface));
    w->render.scratch = calloc(1, sizeof(*w->render.scratch));
    w->raster.decoded_pixels = malloc(texture_bytes);
    w->raster.packed_image = malloc(texture_bytes);
    w->nodes = calloc(c.nodes, sizeof(*w->nodes));
    w->render.hud_workspace = nexus_v1_hud_scene_workspace_create();
    w->render.magic_ring_cache = nexus_v1_magic_ring_render_cache_create();
    if (!w->projection.vertices || !w->projection.normals || !w->projection.faces ||
        !w->projection.camera || !w->projection.screen || !w->projection.masks ||
        !w->projection.flags || !w->render.candidates || !heads || !tails || !links ||
        !faces || !w->render.hud_workspace || !w->render.magic_ring_cache || !w->render.surface || !w->render.scratch || !w->raster.decoded_pixels ||
        !w->raster.packed_image || !w->nodes ||
        !nexus_v1_scene_draw_queue_init(&w->queue, heads, tails, c.buckets, links,
            faces, c.queued_faces)) {
        nexus_v1_gameplay_workspace_destroy(w);
        return NULL;
    }
    w->projection.vertex_capacity = (int)c.vertices;
    w->projection.face_capacity = w->projection.normal_capacity = (int)c.faces;
    w->projection.projected_vertex_capacity = c.vertices;
    w->projection.projected_face_capacity = c.faces;
    w->raster.decoded_capacity = w->raster.packed_capacity = texture_bytes;
    w->render.projection = &w->projection;
    w->render.candidate_capacity = c.faces;
    w->render.clear_projection_per_node = 1;
    w->render.queue = &w->queue;
    w->render.raster = &w->raster;
    w->node_capacity = c.nodes;
    return w;
}

Nexus_V1_TitleSceneRenderWorkspace *nexus_v1_gameplay_workspace_render(Nexus_V1_GameplayWorkspace *w)
{
    return w ? &w->render : NULL;
}

Nexus_V1_Vdp2SceneFrame *nexus_v1_gameplay_workspace_frame(Nexus_V1_GameplayWorkspace *w)
{
    return w ? &w->frame : NULL;
}

Nexus_V1_TitleSceneTransform *nexus_v1_gameplay_workspace_nodes(
    Nexus_V1_GameplayWorkspace *w, size_t *capacity)
{
    if (capacity) *capacity = w ? w->node_capacity : 0;
    return w ? w->nodes : NULL;
}
