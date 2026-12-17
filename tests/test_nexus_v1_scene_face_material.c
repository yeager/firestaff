#include "nexus_v1_scene_face_material.h"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <string.h>

int main(void)
{
    uint8_t remap[42] = {0};
    Nexus_V1_SceneFaceMaterialInput in = {0, 0x8038, 0x8123, NULL, 0};
    Nexus_V1_SceneFaceMaterial out, saved;
    assert(nexus_v1_scene_face_material(&in, &out));
    assert(out.material_control == 0xffff8123u && out.projection_mode == 2);
    assert(out.state_pmod == 0x438 && out.palette_mode == 0x38 && out.continue_candidate);
    in.face_material = 0;
    assert(nexus_v1_scene_face_material(&in, &out) && !out.continue_candidate);
    in.node_override = 0x1234c038;
    assert(nexus_v1_scene_face_material(&in, &out));
    assert(out.material_control == 0x1234 && out.projection_mode == 3 && out.continue_candidate);
    in.node_override = 0; in.face_flags = 0x4000; in.face_material = 0x8802;
    saved = out;
    assert(!nexus_v1_scene_face_material(&in, &out) && !memcmp(&out, &saved, sizeof out));
    remap[34] = 2; remap[40] = 0x12; remap[41] = 0x38;
    in.remap_bytes = remap; in.remap_size = sizeof remap;
    assert(nexus_v1_scene_face_material(&in, &out));
    assert(out.material_control == 0x9238 && out.state_pmod == 0x638);
    assert(out.palette_mode == 0x38 && out.write_back);
    assert(out.replacement_flags == 0x1238 && out.replacement_material == 0x9238);
    return 0;
}
