#ifndef NEXUS_V1_RELOCATED_SCENE_DIRECTORY_H
#define NEXUS_V1_RELOCATED_SCENE_DIRECTORY_H

#include <stddef.h>
#include <stdint.h>

typedef enum {
    NEXUS_SCENE_DIRECTORY_INVALID = 0,
    NEXUS_SCENE_DIRECTORY_EXTERNAL = 1,
    NEXUS_SCENE_DIRECTORY_BOUND = 2
} Nexus_SceneDirectoryResult;

/* Bind a captured mesh pointer to a relocated Structure3 directory entry.
 * The caller authenticates the source payload and supplies its runtime base.
 * No pointer is dereferenced outside the supplied immutable memory view.
 * entry_index is written only on BOUND. */
Nexus_SceneDirectoryResult nexus_v1_relocated_scene_directory_bind(
    const uint8_t *memory, size_t memory_size, uint32_t memory_base,
    uint32_t directory_address, const uint8_t *payload, size_t payload_size,
    uint32_t mesh_address, uint32_t *entry_index);

typedef struct {
    uint32_t entry_index, face_index, payload_face_offset;
} Nexus_V1_RelocatedFaceOwner;

/* Resolve a live face address through its scene node and authenticated
 * Structure3 directory. The caller supplies the loader's material base.
 * Check the selected face's complete relocated row. Output changes only
 * when bound. External meshes return NEXUS_SCENE_DIRECTORY_EXTERNAL. */
Nexus_SceneDirectoryResult nexus_v1_relocated_scene_face_bind(
    const uint8_t *memory, size_t memory_size, uint32_t memory_base,
    uint32_t directory_address, const uint8_t *payload, size_t payload_size,
    uint32_t scene_node, uint32_t face_address, uint16_t material_base,
    Nexus_V1_RelocatedFaceOwner *output);

/* Copy a Structure3 payload and relocate its directory and four mesh-header
 * pointers to the supplied bus base. Face material state remains in source
 * form. The caller authenticates the payload. Output is unchanged on failure. */
int nexus_v1_scene_directory_relocate_headers(const uint8_t *payload,
    size_t payload_size, uint32_t base, uint8_t *output, size_t output_size);

/* Relocate the directory and apply the loader's mesh and face material words.
 * mesh_word_add and material_base are the SH-2 caller's R7 and R6.
 * Failure leaves output unchanged. */
int nexus_v1_scene_directory_relocate_materials(const uint8_t *payload,
    size_t payload_size, uint32_t base, uint16_t mesh_word_add,
    uint16_t material_base, uint8_t *output, size_t output_size);

/* Resolve a directory entry in the relocated payload produced above. */
int nexus_v1_scene_directory_entry_address(const uint8_t *relocated,
    size_t size, uint32_t base, uint32_t index, uint32_t *address);

#endif
