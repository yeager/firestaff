#include "nexus_v1_scene_face_material.h"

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
        result.material_control = (material & 0x8000u) ?
            (UINT32_C(0xffff0000) | material) : material;
        if ((flags >> 14) == 1u && (material & 0x0800u)) {
            size_t offset = (size_t)(material & 0x07ffu) * 16u;
            uint16_t mapped;
            if (!in->remap_bytes || offset > in->remap_size || in->remap_size - offset < 10u)
                return 0;
            mapped = (uint16_t)(((uint16_t)in->remap_bytes[offset+8] << 8) |
                                in->remap_bytes[offset+9]);
            result.state_pmod = (uint16_t)((mapped & 0x07ffu) | 0x0400u);
            result.palette_mode = mapped & 0x0038u;
            result.material_control = (material & 0xc000u) ^ mapped;
            if (in->remap_bytes[offset+2] == 2u) {
                result.write_back = 1;
                result.replacement_flags = mapped;
                result.replacement_material = (uint16_t)result.material_control;
            }
        }
        result.continue_candidate = result.material_control != 0;
    }
    *out = result;
    return 1;
}
