#include "nexus_v1_scene_face_candidate.h"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <string.h>

int main(void)
{
    const Nexus_V1_DgnStructure3Face face = {{0,1,2,3},0,0,0,0};
    const uint16_t screen[4][2] = {{20,20},{30,20},{30,30},{0,0}};
    uint8_t context[64] = {0}, table[18] = {0}, remap[16] = {0};
    Nexus_V1_SceneFaceCandidateInput in = {{0,0x4000,1,NULL,0},
        &face, screen, 4, {-10,10,-10,10}, context,64,table,18,0x1234};
    Nexus_V1_SceneFaceCandidate out, saved;
    context[34]=0x12; context[35]=0x34; table[10]=0xab; table[11]=0xcd;
    assert(nexus_v1_scene_face_candidate(&in,&out));
    assert(out.path == NEXUS_V1_FACE_TEXTURED && out.texture.descriptor_index == 1);
    assert(out.texture.words.source == 0xabcd && out.texture.words.control == 0x1022);
    saved=out; in.table_address++;
    assert(!nexus_v1_scene_face_candidate(&in,&out) && !memcmp(&out,&saved,sizeof out));
    remap[8]=0x40; in.material.remap_bytes=remap; in.material.remap_size=sizeof remap;
    in.material.face_material=0x0800;         /* remapped to nothing */
    assert(nexus_v1_scene_face_candidate(&in,&out) && out.path == NEXUS_V1_FACE_SKIPPED);
    in.material.face_flags=0; in.material.face_material=1;
    assert(nexus_v1_scene_face_candidate(&in,&out) && out.path == NEXUS_V1_FACE_OTHER_PATH);
    return 0;
}
