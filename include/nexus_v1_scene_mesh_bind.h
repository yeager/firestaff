#ifndef NEXUS_V1_SCENE_MESH_BIND_H
#define NEXUS_V1_SCENE_MESH_BIND_H
#include <stddef.h>
#include <stdint.h>

typedef struct {
    size_t match_count;
    uint32_t unique_entry;
} Nexus_V1_SceneMeshMatch;

/* Compare a captured Saturn mesh with one retail Structure3 payload.
 * The caller verifies the DGN source identity. The loader changes the final
 * four bytes of each face, so only vertices and face index prefixes are
 * compared. Geometry equality does not establish material or instance ownership.
 * unique_entry is UINT32_MAX unless exactly one entry matches.
 * Returns zero on invalid bounds or framing, leaving output unchanged. */
int nexus_v1_scene_mesh_match(const uint8_t *memory, size_t memory_size,
                              uint32_t memory_base, uint32_t mesh_address,
                              const uint8_t *payload, size_t payload_size,
                              Nexus_V1_SceneMeshMatch *output);
#endif
