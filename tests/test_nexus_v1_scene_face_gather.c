#include "nexus_v1_scene_face_gather.h"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>

int main(void)
{
    Nexus_V1_DgnStructure3Face face = {{2,0,1,1},0,0,0,0};
    const uint16_t screen[3][2] = {{1,2},{0xffff,0x8000},{3,4}};
    uint32_t words[4] = {0,0,0,0};
    assert(nexus_v1_scene_face_gather(&face, screen, 3, words));
    assert(words[0] == 0x00030004 && words[1] == 0x00010002);
    assert(words[2] == 0xffff8000 && words[3] == words[2]);
    face.vertex_indexes[3] = 3;
    assert(!nexus_v1_scene_face_gather(&face, screen, 3, words));
    assert(words[0] == 0x00030004 && words[3] == 0xffff8000);
    assert(!nexus_v1_scene_face_gather(NULL, screen, 3, words));
    {
        Nexus_V1_DgnStructure3Face edge = {{0,1,2,3},0,0,0,0};
        Nexus_V1_SceneClipBounds bounds = {-160,160,-112,112};
        uint16_t points[4][2] = {{160,112},{160,113},{161,112},{161,113}};
        assert(nexus_v1_scene_face_screen_visible(&edge, points, 4, bounds) == 1);
        points[0][0] = 161;
        points[1][0] = 161;
        assert(nexus_v1_scene_face_screen_visible(&edge, points, 4, bounds) == 0);
        points[0][0] = (uint16_t)-160; points[0][1] = (uint16_t)-112;
        points[1][0] = (uint16_t)-161; points[1][1] = (uint16_t)-113;
        points[2][0] = (uint16_t)-161; points[2][1] = (uint16_t)-112;
        points[3][0] = (uint16_t)-161; points[3][1] = (uint16_t)-113;
        assert(nexus_v1_scene_face_screen_visible(&edge, points, 4, bounds) == 1);
        points[0][0] = (uint16_t)-161;
        assert(nexus_v1_scene_face_screen_visible(&edge, points, 4, bounds) == 0);
    }
    return 0;
}
