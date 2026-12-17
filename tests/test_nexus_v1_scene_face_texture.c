#include "nexus_v1_scene_face_texture.h"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>

int main(void)
{
    Nexus_V1_DgnStructure3Face face = {{0},0x40,0,0x0801,0};
    Nexus_V1_SceneFaceTextureReceipt receipt;
    uint8_t pixel = 0x55;
    uint16_t palette[16] = {0};
    assert(!nexus_v1_scene_face_texture(0,0,0,&face,&pixel,1,palette,16,&receipt));
    assert(!receipt.source_hash_verified && pixel == 0x55);
    assert(!nexus_v1_scene_face_texture(0,0,1,&face,&pixel,1,palette,16,&receipt));
    face.fill_selector=1; face.flags=0;
    assert(!nexus_v1_scene_face_texture(0,0,1,&face,&pixel,1,palette,16,&receipt));
    return 0;
}
