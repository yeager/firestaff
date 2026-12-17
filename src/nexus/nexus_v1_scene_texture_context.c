#include "nexus_v1_scene_texture_context.h"

static uint16_t read_be16(const uint8_t *p)
{
    return (uint16_t)(((uint16_t)p[0] << 8) | p[1]);
}

static uint32_t read_be32(const uint8_t *p)
{
    return ((uint32_t)read_be16(p) << 16) | read_be16(p + 2);
}

int nexus_v1_scene_texture_context(const uint8_t *context, size_t context_size,
                                   const uint8_t *table, size_t table_size,
                                   uint32_t table_address, uint32_t rotation_control,
                                   uint32_t state_pmod, uint32_t palette_mode,
                                   Nexus_V1_SceneTextureCommandFields *output)
{
    Nexus_V1_SceneTextureCommandFields fields;
    size_t offset = (rotation_control & 0x7ffu) * 10u;
    unsigned i;
    if (!context || !table || !output || context_size < 64 ||
        read_be32(context + 32) != table_address ||
        offset > table_size || table_size - offset < 8 ||
        table_address > UINT32_MAX - (uint32_t)offset - 7u) return 0;
    fields.rotation_control = rotation_control;
    fields.state_pmod = state_pmod;
    fields.context_pmod = read_be32(context + 12);
    fields.palette_mode = palette_mode;
    fields.colour_base = read_be32(context + 60);
    for (i = 0; i < 4; ++i) fields.descriptor[i] = read_be16(table + offset + i * 2u);
    *output = fields;
    return 1;
}

int nexus_v1_scene_texture_face_context(const Nexus_V1_SceneTextureFaceContextInput *in,
                                       Nexus_V1_SceneTextureFace *out)
{
    Nexus_V1_SceneTextureFace result;
    Nexus_V1_SceneTextureCommandFields fields;
    uint32_t gathered[4], control;
    if (!in || !out ||
        !nexus_v1_scene_face_gather(in->face, in->screen, in->vertex_count, gathered) ||
        !nexus_v1_scene_clip_face(gathered, in->bounds, result.corners, &control)) return 0;
    control ^= in->material_control;
    if (!nexus_v1_scene_texture_context(in->context_bytes, in->context_size,
            in->table_bytes, in->table_size, in->table_address, control,
            in->state_pmod, in->palette_mode, &fields) ||
        !nexus_v1_scene_texture_command(&fields, &result.words)) return 0;
    result.descriptor_index = (uint16_t)(control & 0x7ffu);
    *out = result;
    return 1;
}
