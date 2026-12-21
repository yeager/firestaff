#ifndef NEXUS_V1_SCENE_BOUNDS_WALK_H
#define NEXUS_V1_SCENE_BOUNDS_WALK_H

#include "nexus_v1_scene_node.h"
#include "nexus_v1_scene_screen.h"

/* Publish a world transform from scene_node_transforms and begin the bounds
 * operation using the live retail contexts. The caller schedules the ensuing
 * hardware events. A stale node/mesh binding or failed preparation leaves RAM
 * and the traversal unchanged. */
int nexus_v1_scene_bounds_begin_node(uint8_t *ram, size_t size, int verified,
    const Nexus_V1_SceneTransform *node, Nexus_V1_SceneBoundsTraversal *traversal);

/* After both hardware passes and any source-directed face submission,
 * select the live transformed endpoints at 06089E2E..06089E8C. Phase 3
 * records completion. Invalid calls leave RAM and traversal unchanged. */
int nexus_v1_scene_bounds_finish_node(uint8_t *ram, size_t size, int verified,
    Nexus_V1_SceneBoundsTraversal *traversal);

#endif
