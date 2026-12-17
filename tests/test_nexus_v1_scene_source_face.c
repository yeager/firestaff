#include "nexus_v1_scene_source_face.h"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>

int main(void)
{
    const Nexus_V1_DgnStructure3Face face = {{0,1,2,3},0x40,0,1,0};
    const uint16_t screen[4][2] = {{20,20},{30,20},{30,30},{0,0}};
    uint8_t context[64]={0}, table[28]={0};
    Nexus_V1_SceneSourceFaceInput in = {&face,screen,4,{-10,10,-10,10},0,1,
                                       NULL,0,context,64,table,28,0x1234};
    Nexus_V1_SceneFaceCandidate out;
    context[34]=0x12; context[35]=0x34; table[20]=0xab; table[21]=0xcd;
    assert(nexus_v1_scene_source_face(&in,&out));
    assert(out.path == NEXUS_V1_FACE_TEXTURED && out.texture.descriptor_index == 2);
    assert(out.texture.words.source == 0xabcd);
    return 0;
}
