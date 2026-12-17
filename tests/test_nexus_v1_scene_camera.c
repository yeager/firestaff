#ifdef NDEBUG
#undef NDEBUG
#endif
#include "nexus_v1_scene_camera.h"
#include <assert.h>
#include <limits.h>
#include <string.h>

int main(void)
{
    uint8_t bytes[36] = {0};
    Nexus_V1_SceneCamera camera;
    int32_t parent[12] = {65536, 0, 0, 0, 0, 65536, 0, 0, 0, 0, 65536, 0};
    int32_t out[12] = {0};
    bytes[3] = 1; bytes[7] = 2; bytes[11] = 3;
    bytes[15] = 4; bytes[19] = 5; bytes[23] = 6; bytes[35] = 6;
    assert(!nexus_v1_scene_camera_decode(bytes, 35, &camera));
    assert(nexus_v1_scene_camera_decode(bytes, sizeof(bytes), &camera));
    assert(camera.first_translation[2] == 3 && camera.origin_translation[2] == 6);
    assert(camera.order == 6);
    assert(nexus_v1_scene_camera_transform(&camera, NULL, 0, parent, out));
    assert(out[0] == 65536 && out[5] == 65536 && out[10] == -65536);
    assert(out[3] == -3 && out[7] == -3 && out[11] == 3);
    camera.origin_translation[0] = INT32_MIN;
    out[0] = 123;
    assert(!nexus_v1_scene_camera_transform(&camera, NULL, 0, parent, out));
    assert(out[0] == 123);
    camera.origin_translation[0] = 0;
    camera.order = 0;
    assert(!nexus_v1_scene_camera_transform(&camera, NULL, 0, parent, out));
    assert(out[0] == 123);
    return 0;
}
