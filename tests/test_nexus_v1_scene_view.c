#ifdef NDEBUG
#undef NDEBUG
#endif
#include "nexus_v1_scene_view.h"
#include <assert.h>

int main(void)
{
    Nexus_V1_SceneCamera camera = {{0}, {0}, {0}, 6};
    int32_t identity[12] = {65536, 0, 0, 0, 0, 65536, 0, 0, 0, 0, 65536, 0};
    uint8_t memory[80] = {0};
    Nexus_V1_SceneTransform result[2] = {{0}};
    size_t count = 0;
    memory[3] = 6;
    memory[15] = 1;
    memory[34] = 0x10; memory[35] = 0x28;
    memory[43] = 6; memory[55] = 2;
    assert(nexus_v1_scene_view_transforms(&camera, identity, memory, sizeof(memory),
        0x1000, 0x1000, NULL, 0, identity, NULL, 0, &count) && count == 2);
    assert(!nexus_v1_scene_view_transforms(&camera, identity, memory, sizeof(memory),
        0x1000, 0x1000, NULL, 0, identity, result, 1, &count));
    assert(result[0].address == 0);
    assert(nexus_v1_scene_view_transforms(&camera, identity, memory, sizeof(memory),
        0x1000, 0x1000, NULL, 0, identity, result, 2, &count));
    assert(result[0].matrix[3] == 1 && result[0].matrix[10] == -65536);
    assert(result[1].matrix[3] == 3 && result[1].parent_address == 0x1000);
    memory[35] = 0xff;
    assert(!nexus_v1_scene_view_transforms(&camera, identity, memory, sizeof(memory),
        0x1000, 0x1000, NULL, 0, identity, result, 2, &count));
    assert(result[0].address == 0x1000);
    return 0;
}
