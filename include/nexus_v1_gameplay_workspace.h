#ifndef NEXUS_V1_GAMEPLAY_WORKSPACE_H
#define NEXUS_V1_GAMEPLAY_WORKSPACE_H

#include "nexus_v1_title_scene_render.h"

typedef struct Nexus_V1_GameplayWorkspace Nexus_V1_GameplayWorkspace;
typedef struct {
    size_t vertices, faces, queued_faces, buckets, nodes;
} Nexus_V1_GameplayWorkspaceCapacity;

/* Allocate reusable projection, raster and frame storage. Capacities bound
 * source geometry and must cover the active scene. Queue indices use signed
 * 16-bit words. Failure returns NULL. */
Nexus_V1_GameplayWorkspace *nexus_v1_gameplay_workspace_create(
    Nexus_V1_GameplayWorkspaceCapacity capacity);
void nexus_v1_gameplay_workspace_destroy(Nexus_V1_GameplayWorkspace *workspace);

/* Views remain valid until destruction. The render queue is initialized
 * empty. A caller must not share the workspace between concurrent renders. */
Nexus_V1_TitleSceneRenderWorkspace *nexus_v1_gameplay_workspace_render(
    Nexus_V1_GameplayWorkspace *workspace);
Nexus_V1_Vdp2SceneFrame *nexus_v1_gameplay_workspace_frame(Nexus_V1_GameplayWorkspace *workspace);
Nexus_V1_TitleSceneTransform *nexus_v1_gameplay_workspace_nodes(
    Nexus_V1_GameplayWorkspace *workspace, size_t *capacity);
#endif
