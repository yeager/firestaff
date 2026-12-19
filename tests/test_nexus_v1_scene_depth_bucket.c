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
    {
        /* Captured title ground face 2, frame 8037. */
        const int32_t depths[4] = {-450677, -450677, -368765, -368765};
        const int32_t behind_light[4] = {-600000, -600000, -600000, -600000};
        const Nexus_V1_SceneShadeState light = {0x80000, 0x1814};
        uint16_t table = 0;
        assert(nexus_v1_scene_shade_table(27, depths, &light, &table) && table == 0x181a);
        assert(nexus_v1_scene_shade_table(27, behind_light, &light, &table) && table == 0x1814);
        assert(!nexus_v1_scene_shade_table(27, NULL, &light, &table) && table == 0x1814);
    }
    assert(nexus_v1_scene_bucket_append(heads, tails, 4, links, 5, 2, 0));
    assert(nexus_v1_scene_bucket_append(heads, tails, 4, links, 5, 2, 3));
    assert(heads[2] == 0 && tails[2] == 3 && links[0] == 3);
    assert(!nexus_v1_scene_bucket_append(heads, tails, 4, links, 5, 2, 1));
    {
        Nexus_V1_DgnStructure3Vector camera[1] = {{0}};
        Nexus_V1_DgnStructure3Face faces[4] = {{0}};
        Nexus_V1_SceneFaceCandidate candidates[4] = {{0}};
        Nexus_V1_SceneQueuedFace queued[12];
        Nexus_V1_SceneNodeProjectionBuffers projection = {0};
        Nexus_V1_SceneDrawQueue queue;
        int16_t h[100], t[100], l[12];
        const int expected[] = {0, 1, 4, 5, 8, 9, 2, 3, 6, 7, 10, 11};
        size_t i;
        int index;
        camera[0].z = -700;
        for (i = 0; i < 4; ++i) candidates[i].path = NEXUS_V1_FACE_TEXTURED;
        projection.faces = faces;
        projection.camera = camera;
        projection.face_capacity = 4;
        projection.vertex_capacity = 1;
        projection.projected_face_capacity = 4;
        projection.projected_vertex_capacity = 1;
        {
            uint32_t flags[4] = {0};
            projection.flags = flags;
            assert(nexus_v1_scene_draw_queue_init(&queue, h, t, 100, l, queued, 12));
            for (i = 0; i < 3; ++i)
                assert(nexus_v1_scene_draw_queue_append(&queue, (uint32_t)i, 1, 4,
                    &projection, candidates, 0, 0, -1000, 4));
            index = h[18];
            for (i = 0; i < 12; ++i) {
                assert(index == expected[i]);
                index = l[index];
            }
            assert(index == -1 && t[18] == 11);
            l[11] = 0;
            assert(!nexus_v1_scene_draw_queue_append(&queue, 3, 1, 4,
                &projection, candidates, 0, 0, -1000, 4));
            assert(queue.count == 12);
        }
    }
    return 0;
}
