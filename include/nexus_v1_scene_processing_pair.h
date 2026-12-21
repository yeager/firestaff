#ifndef NEXUS_V1_SCENE_PROCESSING_PAIR_H
#define NEXUS_V1_SCENE_PROCESSING_PAIR_H

#include <stddef.h>
#include <stdint.h>

typedef struct {
    uint32_t mesh_address, face_address, visibility_address;
    uint32_t vertex_count, face_count, first_face_count;
} Nexus_V1_SceneProcessingPair;

/* Bind the two face-processing slots initialized at 06089EAC to a scene node.
 * Both slots must describe the source mesh's contiguous face and visibility
 * ranges. The first slot owns floor(face_count / 2) faces. This checks live
 * pointers and counts in high work RAM. It does not authenticate the DGN or
 * establish that the slot contents belong to the current frame. */
int nexus_v1_scene_processing_pair_bind(const uint8_t *ram, size_t size, int verified,
    uint32_t scene_node, uint32_t first_slot, uint32_t second_slot,
    Nexus_V1_SceneProcessingPair *output);

#endif
