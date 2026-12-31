#include "nexus_v1_scene_face_material.h"

static uint16_t face_word(const uint8_t *p)
{
    return (uint16_t)(((unsigned)p[0] << 8) | p[1]);
}

static void face_store(uint8_t *p, uint16_t word)
{
    p[0] = (uint8_t)(word >> 8);
    p[1] = (uint8_t)word;
}

int nexus_v1_scene_face_material_apply(uint8_t *ram, size_t size, int verified,
    uint32_t node_address, uint32_t face_address, Nexus_V1_SceneFaceMaterial *output)
{
    const uint32_t base = UINT32_C(0x06000000);
    const size_t remap = 0x747a8u, remap_size = 0x8000u;
    Nexus_V1_SceneFaceMaterialInput input;
    Nexus_V1_SceneFaceMaterial result;
    size_t node, face;
    if (!verified || !ram || size != 0x100000u || !output ||
        (node_address & 3u) || (face_address & 1u) ||
        node_address < base || node_address > base + size - 48u ||
        face_address < base || face_address > base + size - 12u) return 0;
    node = node_address - base;
    face = face_address - base;
    input.node_override = ((uint32_t)face_word(ram + node + 44) << 16) |
        face_word(ram + node + 46);
    input.face_flags = face_word(ram + face + 8);
    input.face_material = face_word(ram + face + 10);
    input.remap_bytes = ram + remap;
    input.remap_size = remap_size;
    if (!nexus_v1_scene_face_material(&input, &result)) return 0;
    if (result.write_back) {
        /* Reject aliases where the ordered stores could change a later load. */
        size_t entry = remap + (size_t)(input.face_material & 0x07ffu) * 16u;
        if ((face + 8 < entry + 12 && entry < face + 12) ||
            (face + 8 < node + 48 && node < face + 12)) return 0;
        face_store(ram + face + 10, result.replacement_material);
        face_store(ram + face + 8, result.replacement_flags);
    }
    *output = result;
    return 1;
}

int nexus_v1_scene_face_material(const Nexus_V1_SceneFaceMaterialInput *in,
                                 Nexus_V1_SceneFaceMaterial *out)
{
    Nexus_V1_SceneFaceMaterial result = {0};
    uint16_t flags, material;
    if (!in || !out) return 0;
    flags = in->node_override ? (uint16_t)in->node_override : in->face_flags;
    result.projection_mode = flags >> 14;
    result.state_pmod = (uint16_t)((flags & 0x07ffu) | 0x0400u);
    result.palette_mode = flags & 0x0038u;
    if (in->node_override) {
        result.material_control = in->node_override >> 16;
        result.continue_candidate = 1;
    } else {
        material = in->face_material;
        /* Direct materials branch to 0608F29C before the zero test.
         * Only the remap path reaches 0608F27A. */
        result.continue_candidate = 1;
        result.material_control = (material & 0x8000u) ?
            (UINT32_C(0xffff0000) | material) : material;
        if ((flags >> 14) == 1u && (material & 0x0800u)) {
            size_t offset = (size_t)(material & 0x07ffu) * 16u;
            uint16_t mapped, other;
            if (!in->remap_bytes || offset > in->remap_size || in->remap_size - offset < 12u)
                return 0;
            mapped = (uint16_t)(((uint16_t)in->remap_bytes[offset+8] << 8) |
                                in->remap_bytes[offset+9]);
            other = face_word(in->remap_bytes + offset + 10);   /* 0608F262 */
            result.state_pmod = (uint16_t)((mapped & 0x07ffu) | 0x0400u);
            result.palette_mode = mapped & 0x0038u;
            /* 0608F268: the word is sign extended, the kept bits are not. */
            result.material_control = (material & 0xc000u) ^
                ((other & 0x8000u) ? UINT32_C(0xffff0000) | other : other);
            result.continue_candidate = result.material_control != 0;
            if (in->remap_bytes[offset+2] == 2u) {
                result.write_back = 1;
                result.replacement_flags = mapped;
                result.replacement_material = (uint16_t)result.material_control;
            }
        }
    }
    *out = result;
    return 1;
}
