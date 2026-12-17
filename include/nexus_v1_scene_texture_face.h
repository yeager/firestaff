#ifndef NEXUS_V1_SCENE_TEXTURE_FACE_H
#define NEXUS_V1_SCENE_TEXTURE_FACE_H
#include "nexus_v1_scene_face_gather.h"
#include "nexus_v1_scene_clip_face.h"
#include "nexus_v1_scene_texture_command.h"

typedef struct {
    const Nexus_V1_DgnStructure3Face *face;
    const uint16_t (*screen)[2];
    size_t vertex_count;
    Nexus_V1_SceneClipBounds bounds;
    uint32_t material_control, state_pmod, context_pmod, palette_mode, colour_base;
    const uint16_t (*descriptors)[4];
    size_t descriptor_count;
} Nexus_V1_SceneTextureFaceInput;

typedef struct {
    uint32_t corners[4];
    uint16_t descriptor_index;
    Nexus_V1_SceneTextureCommandWords words;
} Nexus_V1_SceneTextureFace;

/* Gather, reorder and assemble a textured command candidate. The descriptor
 * table and state must be bound to this face by the caller. No command link,
 * material ownership or draw permission is inferred. Output is unchanged on
 * invalid input or an out-of-range descriptor index. */
int nexus_v1_scene_texture_face(const Nexus_V1_SceneTextureFaceInput *input,
                                 Nexus_V1_SceneTextureFace *output);
#endif
