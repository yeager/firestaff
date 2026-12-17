#include "nexus_v1_scene_projected_candidates.h"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <string.h>

int main(void)
{
    Nexus_V1_DgnStructure3Face faces[2] = {
        {{0,1,2,3},0x40,0,1,0}, {{0,1,2,3},0x40,0,1,0}
    };
    uint16_t screen[4][2] = {{20,20},{30,20},{30,30},{0,0}};
    uint32_t flags[2] = {UINT32_C(0xffff0018), 0x18};
    uint8_t context[64] = {0}, table[28] = {0};
    Nexus_V1_DgnStructure3MeshEntryReceipt receipt = {0};
    Nexus_V1_SceneNodeProjectionBuffers projection = {0};
    Nexus_V1_SceneCandidateState state = {{-10,10,-10,10},0,1,0,0,context,64,table,28,0x1234};
    Nexus_V1_SceneFaceCandidate out[2], saved[2];
    size_t count = 99;
    context[34]=0x12; context[35]=0x34;
    receipt.valid = receipt.source_identity_valid = 1;
    receipt.face_count = 2; receipt.vertex_count = 4;
    projection.faces = faces; projection.screen = screen; projection.flags = flags;
    projection.face_capacity = 2; projection.vertex_capacity = 4;
    projection.projected_face_capacity = 2; projection.projected_vertex_capacity = 4;
    memset(out, 0x5a, sizeof(out)); memcpy(saved, out, sizeof(out));
    assert(!nexus_v1_scene_projected_candidates(&receipt, &projection, &state, out, 1, &count));
    assert(count == 99 && !memcmp(out, saved, sizeof(out)));
    state.table_size = 0;
    assert(!nexus_v1_scene_projected_candidates(&receipt, &projection, &state, out, 2, &count));
    assert(count == 99 && !memcmp(out, saved, sizeof(out)));
    state.table_size = sizeof(table);
    assert(nexus_v1_scene_projected_candidates(&receipt, &projection, &state, out, 2, &count));
    assert(count == 2 && out[0].path == NEXUS_V1_FACE_CULLED &&
           !out[0].material.write_back && out[1].path == NEXUS_V1_FACE_TEXTURED);
    return 0;
}
