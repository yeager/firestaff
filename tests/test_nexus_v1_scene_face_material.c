#include "nexus_v1_scene_face_material.h"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <string.h>

int main(void)
{
    static uint8_t ram[0x100000];
    uint8_t remap[44] = {0};
    Nexus_V1_SceneFaceMaterialInput in = {0, 0x8038, 0x8123, NULL, 0};
    Nexus_V1_SceneFaceMaterial out, saved;
    assert(nexus_v1_scene_face_material(&in, &out));
    assert(out.material_control == 0xffff8123u && out.projection_mode == 2);
    assert(out.state_pmod == 0x438 && out.palette_mode == 0x38 && out.continue_candidate);
    in.face_material = 0;
    assert(nexus_v1_scene_face_material(&in, &out) && out.continue_candidate);
    assert(out.material_control == 0);
    in.node_override = 0x1234c038;
    assert(nexus_v1_scene_face_material(&in, &out));
    assert(out.material_control == 0x1234 && out.projection_mode == 3 && out.continue_candidate);
    in.node_override = 0; in.face_flags = 0x4000; in.face_material = 0x8802;
    saved = out;
    assert(!nexus_v1_scene_face_material(&in, &out) && !memcmp(&out, &saved, sizeof out));
    remap[34] = 2; remap[40] = 0x12; remap[41] = 0x38; remap[42] = 0x01; remap[43] = 0x45;
    in.remap_bytes = remap; in.remap_size = sizeof remap;
    assert(nexus_v1_scene_face_material(&in, &out));
    assert(out.material_control == 0x8145 && out.state_pmod == 0x638);
    assert(out.palette_mode == 0x38 && out.write_back);
    assert(out.replacement_flags == 0x1238 && out.replacement_material == 0x8145);
    /* Only a remapped material of zero drops the face (0608F27A). */
    remap[42] = 0x80; remap[43] = 0; in.face_material = 0x8802;
    assert(nexus_v1_scene_face_material(&in, &out) && out.material_control == 0xffff0000u);
    remap[42] = 0; in.face_material = 0x0802;
    assert(nexus_v1_scene_face_material(&in, &out) && !out.continue_candidate);
    /* Relocate the same material case into the Saturn address space. */
    ram[0x1008] = 0x40;
    ram[0x100a] = 0x88; ram[0x100b] = 2;
    ram[0x747a8 + 34] = 2;
    ram[0x747a8 + 40] = 0x12; ram[0x747a8 + 41] = 0x38;
    ram[0x747a8 + 42] = 0x01; ram[0x747a8 + 43] = 0x45;
    assert(nexus_v1_scene_face_material_apply(ram, sizeof(ram), 1,
        0x06002000, 0x06001000, &out));
    assert(out.write_back && ram[0x1008] == 0x12 && ram[0x1009] == 0x38 &&
        ram[0x100a] == 0x81 && ram[0x100b] == 0x45);
    saved = out;
    assert(!nexus_v1_scene_face_material_apply(ram, sizeof(ram), 0,
        0x06002000, 0x06001000, &out) && !memcmp(&out, &saved, sizeof(out)));
    assert(!nexus_v1_scene_face_material_apply(ram, sizeof(ram), 1,
        0x060ffffc, 0x06001000, &out));
    assert(!nexus_v1_scene_face_material_apply(ram, sizeof(ram), 1,
        0x06002000, 0x060ffffe, &out));
    return 0;
}
