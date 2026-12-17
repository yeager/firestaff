#include "nexus_v1_scene_depth_bucket.h"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>

int main(void)
{
    const int32_t d[4] = {-700, -500, -300, -100};
    const int32_t behind[4] = {-4, -3, -2, 1};
    int16_t heads[4] = {-1,-1,-1,-1}, tails[4] = {-1,-1,-1,-1};
    int16_t links[5] = {-1,-1,-1,-1,-1};
    uint32_t b = 99;
    assert(nexus_v1_scene_depth_bucket(d, 0, 0, 0, 0, -1000, 4, 100, &b) && b == 18);
    assert(nexus_v1_scene_depth_bucket(d, 0, 0, 0x1000, 0, -1000, 4, 100, &b) && b == 56);
    assert(nexus_v1_scene_depth_bucket(d, 0, 0, 0x2000, 0, -1000, 4, 100, &b) && b == 37);
    assert(nexus_v1_scene_depth_bucket(d, 0, 0, 0, 0x1001, -1000, 4, 10, &b) && b == 9);
    assert(nexus_v1_scene_depth_bucket(d, 0, 0, 0x1000, 1, -1000, 4, 100, &b) && b == 18);
    b = 99;
    assert(!nexus_v1_scene_depth_bucket(behind, 0, 1, 0, 0, -1000, 4, 100, &b) && b == 99);
    assert(!nexus_v1_scene_depth_bucket(d, 0x80000000u, 0, 0, 0, -1000, 4, 100, &b) && b == 99);
    assert(nexus_v1_scene_bucket_append(heads, tails, 4, links, 5, 2, 0));
    assert(nexus_v1_scene_bucket_append(heads, tails, 4, links, 5, 2, 3));
    assert(heads[2] == 0 && tails[2] == 3 && links[0] == 3);
    assert(!nexus_v1_scene_bucket_append(heads, tails, 4, links, 5, 2, 1));
    return 0;
}
