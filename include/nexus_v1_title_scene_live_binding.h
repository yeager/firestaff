#ifndef NEXUS_V1_TITLE_SCENE_LIVE_BINDING_H
#define NEXUS_V1_TITLE_SCENE_LIVE_BINDING_H

#include "nexus_v1_title_scene_graph.h"
#include "nexus_v1_dungeon.h"

/* Match a supported title graph to the live traversal beneath root. Retail
 * placements must match the node's position, rotation and relocated mesh.
 * Built-in ground and ceiling nodes retain their live addresses. The caller
 * authenticates the DGN and supplies the directory for this RAM image.
 * Output is unchanged on failure. */
int nexus_v1_title_scene_bind_live_nodes(const Nexus_V1_TitleSceneNode *nodes, size_t count,
    const uint8_t *ram, size_t size, int verified, uint32_t root, uint32_t directory,
    const Nexus_V1_Level *level, const uint8_t *dgn, int dgn_size, uint32_t *addresses, size_t capacity);

/* Resolve the Japanese title root and the loaded level's relocated directory.
 * The retail program and the complete live graph must both match. */
int nexus_v1_title_scene_resolve_live_nodes(const Nexus_V1_TitleSceneNode *nodes, size_t count,
    const uint8_t *ram, size_t size, int verified, const uint8_t *dm, size_t dm_size,
    const Nexus_V1_Level *level, const uint8_t *dgn, int dgn_size,
    uint32_t *root, uint32_t *directory);

#endif
