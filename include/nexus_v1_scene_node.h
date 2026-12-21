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

/* Build the traversal links used by FUN_0601690e in 0x34-byte records.
 * Source supplies the first 28 bytes of a node. A zero parent creates the
 * root in an empty pool. Otherwise append as the parent's child, or as the
 * immediate sibling when sibling is 1. The caller owns allocation order.
 * The allocator's separate bookkeeping is not represented here. */
int nexus_v1_scene_node_append(uint8_t *memory, size_t memory_size,
    uint32_t base, size_t *used, uint32_t parent, int sibling,
    const uint8_t *source_node, size_t source_size, uint32_t *out_address);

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

/* Apply translation and each rotation to the parent matrix in traversal order.
 * Matrices are row-major 3x4 signed 16.16. Output is unchanged on failure.
 * Captured nonzero rotations currently cover operation 5. */
int nexus_v1_scene_node_transform(const Nexus_V1_SceneNode *node,
                                  const uint8_t *dm_bin, size_t size,
                                  const int32_t parent[12], int32_t output[12]);
/* Compose SH-2 rotation operations using the CPU trigonometry table.
 * The scene node transform above uses the separate SCU DSP table. */
int nexus_v1_scene_node_transform_sh2(const Nexus_V1_SceneNode *node,
    const uint8_t *dm_bin, size_t size, const int32_t parent[12], int32_t output[12]);

/* Publish a traversal node's world matrix and its camera-space composition
 * at 06089CA2..06089CD8. The active stack slot is taken from 060971D4,
 * then toggled. The camera matrix is read from 060969D4. */
int nexus_v1_scene_node_publish_bounds(uint8_t *ram, size_t size, int verified,
    uint32_t node_address, const int32_t world[12]);

typedef struct {
    uint32_t address, mesh_address, parent_address;
    int32_t matrix[12];
} Nexus_V1_SceneTransform;

/* Compose the hierarchy in traversal order. The root and its siblings use
 * parent. Query count with NULL output and zero capacity. Output is unchanged
 * on failure. Addresses refer to the supplied immutable memory view. */
int nexus_v1_scene_node_transforms(const uint8_t *memory, size_t memory_size,
                                   uint32_t base, uint32_t root,
                                   const uint8_t *dm_bin, size_t dm_size,
                                   const int32_t parent[12],
                                   Nexus_V1_SceneTransform *output, size_t capacity,
                                   size_t *count);

#endif
