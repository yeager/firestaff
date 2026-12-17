#ifndef NEXUS_V1_SCENE_NODE_H
#define NEXUS_V1_SCENE_NODE_H

#include <stddef.h>
#include <stdint.h>

typedef struct {
    uint16_t angle;
    uint8_t operation;
} Nexus_V1_SceneRotation;

typedef struct {
    uint16_t kind;
    int32_t translation[3];
    uint32_t mesh_address, sibling_address, child_address;
    size_t rotation_count;
    Nexus_V1_SceneRotation rotations[3];
} Nexus_V1_SceneNode;

/* Decode the 36-byte big-endian node read by the Saturn scene traversal.
 * Addresses are retained as Saturn addresses and are never dereferenced.
 * Operation values are the raw traversal codes 4, 5 and 6. */
int nexus_v1_scene_node_decode(const uint8_t *bytes, size_t size,
                               Nexus_V1_SceneNode *node);

/* Walk child before sibling, using a bounded, immutable Saturn memory view.
 * A repeated address, invalid pointer or more than 4096 nodes is rejected.
 * Passing NULL output with zero capacity queries the count. Output is unchanged
 * on failure, including when capacity is insufficient. */
int nexus_v1_scene_node_walk(const uint8_t *memory, size_t size, uint32_t base,
                             uint32_t root, uint32_t *output, size_t capacity,
                             size_t *count);

/* Produce the sixteen node-local SCU input words. The first four are
 * translation and operation 3, followed by three rotation sequences.
 * The output remains untouched if the node or retail table is unavailable. */
int nexus_v1_scene_node_dsp_inputs(const Nexus_V1_SceneNode *node,
                                   const uint8_t *dm_bin, size_t size,
                                   uint32_t words[16]);

#endif
