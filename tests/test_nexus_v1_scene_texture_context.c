#include "nexus_v1_scene_texture_context.h"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <string.h>

int main(void)
{
    uint8_t context[64] = {0}, table[18] = {0};
    Nexus_V1_SceneTextureCommandFields out, saved;
    context[34] = 0x12; context[35] = 0x34;
    context[15] = 0x20; context[63] = 0x40;
    table[10] = 0xab; table[11] = 0xcd;
    table[16] = 0x01; table[17] = 0x23;
    assert(nexus_v1_scene_texture_context(context, sizeof context, table, sizeof table,
                                          0x1234, 0xc001, 4, 8, &out));
    assert(out.context_pmod == 0x20 && out.colour_base == 0x40);
    assert(out.descriptor[0] == 0xabcd && out.descriptor[3] == 0x123);
    saved = out;
    assert(!nexus_v1_scene_texture_context(context, 63, table, sizeof table, 0x1234, 1, 4, 8, &out));
    assert(!nexus_v1_scene_texture_context(context, 64, table, 17, 0x1234, 1, 4, 8, &out));
    assert(!nexus_v1_scene_texture_context(context, 64, table, 18, 0x1235, 1, 4, 8, &out));
    assert(!nexus_v1_scene_texture_context(context, 64, table, 18, 0x1234, 0x7ff, 4, 8, &out));
    assert(!memcmp(&out, &saved, sizeof out));
    {
        const Nexus_V1_DgnStructure3Face face = {{0,1,2,3},0,0,0,0};
        const uint16_t screen[4][2] = {{20,20},{30,20},{30,30},{0,0}};
        Nexus_V1_SceneTextureFaceContextInput input = {
            &face, screen, 4, {-10,10,-10,10}, 1, 4, 8,
            context, sizeof context, table, sizeof table, 0x1234
        };
        Nexus_V1_SceneTextureFace result, previous;
        assert(nexus_v1_scene_texture_face_context(&input, &result));
        assert(result.descriptor_index == 1 && result.words.control == 0x1022);
        assert(result.words.source == 0xabcd && result.words.colour == 0x4cc);
        previous = result;
        input.table_address++;
        assert(!nexus_v1_scene_texture_face_context(&input, &result));
        assert(!memcmp(&result, &previous, sizeof result));
    }
    return 0;
}
