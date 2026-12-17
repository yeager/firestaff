#include "nexus_v1_scene_texture_face.h"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>

int main(void)
{
    const Nexus_V1_DgnStructure3Face face = {{0,1,2,3},0,0,0,0};
    const uint16_t screen[4][2] = {{20,20},{30,20},{30,30},{0,0}};
    static uint16_t descriptors[2][4] = {{0,0,0,0},{0xbbac,0x840,8,0x2b}};
    Nexus_V1_SceneTextureFaceInput in = {
        &face, screen, 4, {-10,10,-10,10}, 1, 0x4c0, 0, 8, 0x30e4,
        (const uint16_t (*)[4])descriptors, 2
    };
    Nexus_V1_SceneTextureFace out;
    assert(nexus_v1_scene_texture_face(&in, &out));
    assert(out.descriptor_index == 1 && out.words.control == 0x1022);
    assert(out.words.colour == 0x3190 && out.words.source == 0xbbac);
    assert(out.corners[0] == 0 && out.corners[3] == 0x00140014);
    in.descriptor_count = 1;
    assert(!nexus_v1_scene_texture_face(&in, &out) && out.descriptor_index == 1);
    return 0;
}
