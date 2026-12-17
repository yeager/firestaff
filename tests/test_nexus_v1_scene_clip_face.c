#include "nexus_v1_scene_clip_face.h"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <stddef.h>

#define POINT(x,y) (((uint32_t)(uint16_t)(x) << 16) | (uint16_t)(y))

int main(void)
{
    Nexus_V1_SceneClipBounds b = {-10,10,-10,10};
    uint32_t in[4] = {POINT(20,20),POINT(30,20),POINT(30,30),POINT(0,0)};
    uint32_t out[4], control = 99;
    assert(nexus_v1_scene_clip_face(in, b, out, &control));
    assert(control == 0x8000 && out[0] == in[3] && out[1] == in[2] &&
           out[2] == in[1] && out[3] == in[0]);
    in[3] = POINT(20,40);
    assert(nexus_v1_scene_clip_face(in, b, out, &control));
    assert(control == 10 && out[0] == 0xffffff80 && out[3] == 0xffffff80);
    in[0] = POINT(-10,-10);
    assert(nexus_v1_scene_clip_face(in, b, out, &control));
    assert(control == 0 && out[0] == in[0]);
    in[0] = POINT(20,-10); in[1] = POINT(30,-20);
    in[2] = POINT(40,20); in[3] = POINT(50,30);
    assert(nexus_v1_scene_clip_face(in, b, out, &control));
    assert(control == 0 && out[0] == in[0]);
    in[2] = POINT(40,-30);
    assert(nexus_v1_scene_clip_face(in, b, out, &control));
    assert(control == 0 && out[0] == in[0]);
    in[0] = POINT(20,40); in[1] = POINT(100,-11);
    in[2] = POINT(30,12); in[3] = POINT(50,30);
    assert(nexus_v1_scene_clip_face(in, b, out, &control));
    assert(control == 0x4000 && out[0] == in[1] && out[1] == in[0]);
    assert(!nexus_v1_scene_clip_face(NULL, b, out, &control));
    return 0;
}
