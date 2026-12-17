#ifndef NEXUS_V1_SCENE_TEXTURE_CONTEXT_H
#define NEXUS_V1_SCENE_TEXTURE_CONTEXT_H

#include <stddef.h>
#include "nexus_v1_scene_texture_face.h"

/* Resolve the descriptor through the renderer context used at SH-2
 * 0x0608f52c..0x0608f56c. Both views contain big-endian Saturn bytes.
 * table_address is the captured or emulated address of table_bytes.
 * The context pointer at offset 32 must identify that table. The caller
 * supplies the rotation and stack-derived PMOD and palette values.
 * Output is unchanged on invalid input. */
int nexus_v1_scene_texture_context(const uint8_t *context_bytes, size_t context_size,
                                   const uint8_t *table_bytes, size_t table_size,
                                   uint32_t table_address, uint32_t rotation_control,
                                   uint32_t state_pmod, uint32_t palette_mode,
                                   Nexus_V1_SceneTextureCommandFields *output);
typedef struct {
    const Nexus_V1_DgnStructure3Face *face;
    const uint16_t (*screen)[2];
    size_t vertex_count;
    Nexus_V1_SceneClipBounds bounds;
    uint32_t material_control, state_pmod, palette_mode;
    const uint8_t *context_bytes;
    size_t context_size;
    const uint8_t *table_bytes;
    size_t table_size;
    uint32_t table_address;
} Nexus_V1_SceneTextureFaceContextInput;

/* Compose a face candidate using a pointer-checked renderer context.
 * Material selection and draw admission remain the caller's responsibility.
 * Output is unchanged on failure. */
int nexus_v1_scene_texture_face_context(const Nexus_V1_SceneTextureFaceContextInput *input,
                                       Nexus_V1_SceneTextureFace *output);
#endif
