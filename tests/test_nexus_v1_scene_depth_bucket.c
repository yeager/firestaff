#include "nexus_v1_scene_depth_bucket.h"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void verify_context_capture(void)
{
    const char *path = getenv("FIRESTAFF_NEXUS_SCENE_CONTEXT_RAM");
    /* First context stores in the complete Ymir title-flags trace. */
    static const struct { unsigned offset; uint32_t value; } stores[] = {
        {0x00, 0xfff91f8b}, {0x04, 10}, {0x08, 0x200}, {0x0c, 0},
        {0x10, 0}, {0x14, 0x060970ec}, {0x18, 0x060970f4},
        {0x1c, 0x060970fc}, {0x20, 0x0604be44}, {0x24, 0x06062d30},
        {0x28, 0x0605cef0}, {0x2c, 0x060615a0}, {0x3c, 0x30e4},
        {0x40, 0x06097070}
    };
    uint8_t *ram, *before;
    FILE *file;
    if (!path || !*path) return;
    file = fopen(path, "rb");
    ram = malloc(0x100000);
    before = malloc(0x100000);
    assert(file && ram && before);
    assert(fread(ram, 1, 0x100000, file) == 0x100000 && fgetc(file) == EOF);
    fclose(file);
    memcpy(before, ram, 0x100000);
    assert(!nexus_v1_scene_context_initialize(ram, 0x100000, 0));
    assert(!nexus_v1_scene_context_initialize(ram, 0xfffff, 1));
    assert(!memcmp(ram, before, 0x100000));
    assert(nexus_v1_scene_context_initialize(ram, 0x100000, 1));
    for (size_t i = 0; i < sizeof(stores) / sizeof(stores[0]); ++i) {
        const uint8_t *p = ram + 0x96880 + stores[i].offset;
        uint32_t value = ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) |
            ((uint32_t)p[2] << 8) | p[3];
        assert(value == stores[i].value);
    }
    assert(!memcmp(ram + 0x968b0, before + 0x968b0, 12));
    assert(!memcmp(ram + 0x968c4, before + 0x968c4, 16));
    free(before);
    free(ram);
}

int main(void)
{
    verify_context_capture();
    {
        uint8_t *ram = calloc(1, 0x100000);
        assert(ram);
        ram[0x951d4] = 6; ram[0x951d7] = 0x44;
        ram[0x951e0] = 6; ram[0x951e3] = 0x88;
        ram[0x96924] = 0x5a;
        assert(nexus_v1_scene_context_initialize(ram, 0x100000, 1));
        assert(ram[0x96924] == 0x5a);
        assert(ram[0x96930] == 0x7f && ram[0x96931] == 0xff);
        assert(ram[0x96934] == 0x80 && !ram[0x96935]);
        assert(ram[0x96938] == 6 && ram[0x9693b] == 0x44);
        assert(ram[0x96968] == 6 && ram[0x9696b] == 0x88);
        free(ram);
    }
    {
        uint8_t *ram = calloc(1, 0x100000);
        assert(ram);
        ram[0x951be] = 2;
        ram[0x970d2] = 0x5a;
        assert(!nexus_v1_scene_depth_begin(ram, 0x100000, 0));
        assert(!nexus_v1_scene_depth_begin(ram, 0xfffff, 1));
        assert(nexus_v1_scene_depth_begin(ram, 0x100000, 1));
        assert(ram[0x970c0] == 0xff && ram[0x970c1] == 0xf6);
        assert(ram[0x970d0] == 2 && !ram[0x970d1] && ram[0x970d2] == 0x5a);
        assert(!ram[0x970d8] && !ram[0x970d9] && !ram[0x970da] && ram[0x970db] == 5);
        ram[0x951be] = 0;
        assert(nexus_v1_scene_depth_begin(ram, 0x100000, 1) && ram[0x970db] == 16);
        free(ram);
    }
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
        assert(nexus_v1_scene_shade_table(0x8000001bu, depths, &light, &table) && table == 0x1818);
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
