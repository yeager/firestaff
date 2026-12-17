#include "nexus_v1_scene_vertex.h"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <stddef.h>

int main(void)
{
    const int32_t m[12] = {65536,0,0,0, 0,65536,0,0, 0,0,65536,0};
    const int32_t inside[3] = {0,0,-65536};
    const int32_t far[3] = {7,8,-2000000};
    const int32_t near[3] = {7,8,100000};
    const int32_t clipped[3] = {1000000,8,-65536};
    const int32_t clipped_y[3] = {0,1000000,-65536};
    const int32_t clipped_negative_y[3] = {0,-1000000,-65536};
    const int32_t mild[3] = {1000000,8,-3000};
    Nexus_V1_SceneVertexResult r;
    assert(nexus_v1_scene_vertex_transform(m, inside, -1000000, -1000, -65536, -65536, &r));
    assert(r.written == 7 && r.xyz[2] == -65536);
    assert(nexus_v1_scene_vertex_transform(m, far, -1000000, -1000, -65536, -65536, &r));
    assert(r.written == 4 && r.xyz[2] == -2000000);
    assert(nexus_v1_scene_vertex_transform(m, near, -1000000, -1000, -65536, -65536, &r));
    assert(r.written == 4 && r.xyz[2] == -1000);
    assert(nexus_v1_scene_vertex_transform(m, clipped, -1000000, -1000, -65536, -65536, &r));
    assert(r.written == 5 && r.xyz[2] == 0);
    assert(nexus_v1_scene_vertex_transform(m, clipped_y, -1000000, -1000, -65536, -65536, &r));
    assert(r.written == 7 && r.xyz[2] == 0);
    assert(nexus_v1_scene_vertex_transform(m, clipped_negative_y, -1000000, -1000, -65536, -65536, &r));
    assert(r.written == 7 && r.xyz[2] == -65536);
    assert(nexus_v1_scene_vertex_transform(m, mild, -1000000, -1000, -65536, -65536, &r));
    assert(r.written == 7 && r.xyz[2] == -3000);
    assert(!nexus_v1_scene_vertex_transform(NULL, inside, -1000000, -1000, 0, 0, &r));
    return 0;
}
