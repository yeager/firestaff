#include "nexus_v1_scene_bank_candidates.h"
#include "nexus_v1_scene_texture_command.h"
#include "nexus_v1_scene_face_gather.h"

static uint16_t word(const uint8_t *p)
{
    return (uint16_t)(((uint16_t)p[0] << 8) | p[1]);
}

static int resolve(const Nexus_V1_DgnStructure3Face *face,
    const uint16_t (*screen)[2], size_t vertices, uint32_t visibility,
    const Nexus_V1_SceneBankCandidateState *state, Nexus_V1_SceneFaceCandidate *out, int ground)
{
    Nexus_V1_SceneFaceCandidate result = {0};
    Nexus_V1_SceneFaceMaterialInput material;
    Nexus_V1_SceneTextureCommandFields fields;
    uint32_t gathered[4], control;
    size_t offset;
    const uint8_t *descriptor;
    unsigned i;
    if ((visibility & UINT32_C(0x80000000)) && !(state->bank.context_mode & 0x1000u)) {
        result.path = NEXUS_V1_FACE_CULLED;
        *out = result;
        return 1;
    }
    {
        int visible = nexus_v1_scene_face_screen_visible(face, screen, vertices, state->bounds);
        if (visible < 0) return 0;
        if (!visible) { result.path = NEXUS_V1_FACE_CULLED; *out = result; return 1; }
    }
    material.node_override = state->node_override;
    material.face_flags = (uint16_t)(((uint16_t)face->flags << 8) | face->raw_byte_9);
    material.face_material = nexus_v1_scene_material_relocate(material.face_flags,
        face->fill_selector, state->material_base);
    material.remap_bytes = state->remap;
    material.remap_size = state->remap_size;
    if (!nexus_v1_scene_face_material(&material, &result.material)) return 0;
    if (!result.material.continue_candidate) result.path = NEXUS_V1_FACE_SKIPPED;
    else if (state->flat_enabled && !ground && !state->node_override &&
             result.material.projection_mode == 0 && result.material.palette_mode != 8u) {
        if (!nexus_v1_scene_face_gather(face, screen, vertices, gathered) ||
            !nexus_v1_scene_clip_face(gathered, state->bounds, result.texture.corners, &control)) return 0;
        result.texture.words.control = 0x1004U;
        result.texture.words.pmod = (uint16_t)(result.material.state_pmod | state->bank.context_pmod);
        result.texture.words.colour = (uint16_t)result.material.material_control;
        result.path = NEXUS_V1_FACE_FLAT;
    }
    else if (result.material.projection_mode != 1) result.path = NEXUS_V1_FACE_OTHER_PATH;
    else {
        if (!nexus_v1_scene_face_gather(face, screen, vertices, gathered) ||
            !nexus_v1_scene_clip_face(gathered, state->bounds, result.texture.corners, &control)) return 0;
        /* The clipper can still submit a zero-area command to VDP1. */
        if (result.texture.corners[0] == UINT32_C(0xffffff80) &&
            result.texture.corners[1] == UINT32_C(0xffffff80) &&
            result.texture.corners[2] == UINT32_C(0xffffff80) &&
            result.texture.corners[3] == UINT32_C(0xffffff80)) {
            if (!state->retain_clipped) {
                result.path = NEXUS_V1_FACE_SKIPPED;
                *out = result;
                return 1;
            }
            result.clipped_submission = 1;
        }
        control ^= result.material.material_control;
        result.texture.descriptor_index = (uint16_t)(control & 0x7ffu);
        if (result.clipped_submission && state->global_descriptors) {
            offset = result.texture.descriptor_index;
            if (offset >= state->global_descriptor_count || offset > SIZE_MAX / 10u) return 0;
            descriptor = state->global_descriptors + offset * 10u;
        } else {
            if (!state->bank.descriptors || result.texture.descriptor_index < state->bank.first) return 0;
            offset = (size_t)result.texture.descriptor_index - state->bank.first;
            if (offset >= state->bank.count || offset > SIZE_MAX / 10u) return 0;
            descriptor = state->bank.descriptors + offset * 10u;
        }
        fields.rotation_control = control;
        fields.state_pmod = result.material.state_pmod;
        fields.context_pmod = state->bank.context_pmod;
        fields.palette_mode = result.material.palette_mode;
        fields.colour_base = state->bank.colour_base;
        for (i = 0; i < 4; ++i)
            fields.descriptor[i] = word(descriptor + i * 2u);
        if (!nexus_v1_scene_texture_command(&fields, &result.texture.words)) return 0;
        /* The unlit 0608F83C path preserves the source PMOD bit 2. */
        if (!(state->bank.context_mode & 0x300u))
            result.texture.words.pmod = (uint16_t)((fields.state_pmod & ~UINT32_C(0x38)) |
                fields.descriptor[2] | fields.context_pmod);
        result.path = NEXUS_V1_FACE_TEXTURED;
    }
    *out = result;
    return 1;
}

static int candidates(size_t n, size_t vertices,
    const Nexus_V1_SceneNodeProjectionBuffers *p, const Nexus_V1_SceneBankCandidateState *state,
    Nexus_V1_SceneFaceCandidate *output, size_t capacity, size_t *count, int ground)
{
    size_t i;
    unsigned pass;
    if (!n || !vertices || !p || !state || !output || !count ||
        !p->faces || !p->screen || !p->flags ||
        p->face_capacity < 0 || p->vertex_capacity < 0) return 0;
    if ((size_t)p->face_capacity < n || (size_t)p->vertex_capacity < vertices ||
        p->projected_face_capacity < n || p->projected_vertex_capacity < vertices ||
        capacity < n) return 0;
    for (pass = 0; pass < 2; ++pass) {
        for (i = 0; i < n; ++i) {
            Nexus_V1_SceneFaceCandidate candidate;
            if (!resolve(&p->faces[i], (const uint16_t (*)[2])p->screen, vertices,
                    p->flags[i], state, &candidate, ground)) return 0;
            if (pass) output[i] = candidate;
        }
    }
    *count = n;
    return 1;
}

int nexus_v1_scene_bank_candidates(const Nexus_V1_DgnStructure3MeshEntryReceipt *receipt,
    const Nexus_V1_SceneNodeProjectionBuffers *p, const Nexus_V1_SceneBankCandidateState *state,
    Nexus_V1_SceneFaceCandidate *output, size_t capacity, size_t *count)
{
    if (!receipt || !receipt->valid || !receipt->source_identity_valid ||
        receipt->face_count <= 0 || receipt->vertex_count <= 0) return 0;
    return candidates((size_t)receipt->face_count, (size_t)receipt->vertex_count,
                      p, state, output, capacity, count, 0);
}

int nexus_v1_scene_ground_bank_candidates(const Nexus_V1_FlatGridProjection *receipt,
    const Nexus_V1_SceneNodeProjectionBuffers *p, const Nexus_V1_SceneBankCandidateState *state,
    Nexus_V1_SceneFaceCandidate *output, size_t capacity, size_t *count)
{
    Nexus_V1_SceneBankCandidateState ground;
    if (!receipt || !state || !receipt->face_count ||
        receipt->face_count > SIZE_MAX / 4u ||
        receipt->vertex_count < receipt->face_count * 4u) return 0;
    ground = *state;
    ground.material_base = 0;
    return candidates(receipt->face_count, receipt->vertex_count, p, &ground,
                      output, capacity, count, 1);
}

int nexus_v1_scene_ground_texture_face(const Nexus_V1_DgnStructure3Face *face,
    const Nexus_V1_SceneFaceCandidate *candidate, uint16_t base,
    Nexus_V1_DgnStructure3Face *source_face)
{
    Nexus_V1_DgnStructure3Face result;
    unsigned slot, selector;
    if (!face || !candidate || !source_face || !(face->flags & 0x40u) ||
        candidate->path != NEXUS_V1_FACE_TEXTURED ||
        (face->fill_selector & 0x3800u)) return 0;
    /* The ground generator stores rotation in the high two bits. */
    selector = face->fill_selector & 0x07ffu;
    if (selector < base) return 0;
    slot = selector - base;
    if (slot >= 32u || (unsigned)base + slot > 0x7ffu ||
        candidate->texture.descriptor_index != (unsigned)base + slot) return 0;
    result = *face;
    result.fill_selector = (uint16_t)slot;
    *source_face = result;
    return 1;
}
