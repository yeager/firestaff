#include "nexus_v1_scene_texture_face.h"

int nexus_v1_scene_texture_face(const Nexus_V1_SceneTextureFaceInput *in,
                                 Nexus_V1_SceneTextureFace *out)
{
    Nexus_V1_SceneTextureFace result;
    Nexus_V1_SceneTextureCommandFields fields;
    uint32_t gathered[4], control;
    unsigned i;
    if (!in || !out || !in->descriptors ||
        !nexus_v1_scene_face_gather(in->face, in->screen, in->vertex_count, gathered) ||
        !nexus_v1_scene_clip_face(gathered, in->bounds, result.corners, &control)) return 0;
    fields.rotation_control = control ^ in->material_control;
    result.descriptor_index = (uint16_t)(fields.rotation_control & 0x7ffu);
    if (result.descriptor_index >= in->descriptor_count) return 0;
    fields.state_pmod = in->state_pmod;
    fields.context_pmod = in->context_pmod;
    fields.palette_mode = in->palette_mode;
    fields.colour_base = in->colour_base;
    for (i = 0; i < 4; ++i) fields.descriptor[i] = in->descriptors[result.descriptor_index][i];
    if (!nexus_v1_scene_texture_command(&fields, &result.words)) return 0;
    *out = result;
    return 1;
}
