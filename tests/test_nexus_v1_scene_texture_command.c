#include "nexus_v1_scene_texture_command.h"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <stddef.h>

int main(void)
{
    Nexus_V1_SceneTextureCommandFields in = {0xc14e, 0x4c0, 0, 8, 0x30e4,
                                             {0xbbac,0x840,8,0x2b}};
    Nexus_V1_SceneTextureCommandWords out;
    assert(nexus_v1_scene_texture_command(&in, &out));
    assert(out.control == 0x1032 && out.pmod == 0x4cc && out.colour == 0x3190);
    assert(out.source == 0xbbac && out.size == 0x840);
    in.palette_mode = 0;
    assert(nexus_v1_scene_texture_command(&in, &out) && out.colour == 0x2b);
    assert(!nexus_v1_scene_texture_command(NULL, &out));
    return 0;
}
