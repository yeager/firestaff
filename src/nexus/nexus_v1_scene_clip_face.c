#include "nexus_v1_scene_clip_face.h"
#include <stddef.h>

static int coordinate(uint32_t word, unsigned low)
{
    unsigned v = (word >> (low ? 0 : 16)) & 0xffffu;
    return v >= 0x8000u ? (int)v - 65536 : (int)v;
}

static void reorder(uint32_t w[4], const unsigned order[4])
{
    uint32_t copy[4];
    unsigned i;
    for (i = 0; i < 4; ++i) copy[i] = w[order[i]];
    for (i = 0; i < 4; ++i) w[i] = copy[i];
}

int nexus_v1_scene_clip_face(const uint32_t input[4],
                              Nexus_V1_SceneClipBounds bounds,
                              uint32_t output[4], uint32_t *control)
{
    static const unsigned test_order[4] = {0, 2, 1, 3};
    static const unsigned orders[4][4] = {
        {0,1,2,3}, {1,0,3,2}, {2,3,0,1}, {3,2,1,0}
    };
    static const uint32_t controls[4] = {0, 0x4000, 0xc000, 0x8000};
    uint32_t w[4], ctl = (uint32_t)(int32_t)bounds.bottom;
    unsigned i;
    if (!input || !output || !control) return 0;
    for (i = 0; i < 4; ++i) w[i] = input[i];
    {
        for (i = 0; i < 4; ++i) {
            unsigned k = test_order[i];
            int x = coordinate(w[k], 0), y = coordinate(w[k], 1);
            if (x >= bounds.left && x <= bounds.right &&
                y >= bounds.top && y <= bounds.bottom) {
                reorder(w, orders[k]);
                ctl = controls[k];
                goto done;
            }
        }
        {
            unsigned sign = (w[0] >> 15) & 1u, same = 1;
            for (i = 1; i < 4; ++i)
                if (((w[i] >> 15) & 1u) != sign) same = 0;
            if (same) {
                for (i = 0; i < 4; ++i) w[i] = UINT32_C(0xffffff80);
                goto done;
            }
        }
        {
            int32_t minimum = coordinate(w[0], 0) * coordinate(w[0], 1);
            unsigned rank = 0;
            /* The third comparison in the original rereads corner 2. */
            for (i = 1; i <= 2; ++i) {
                int32_t product = coordinate(w[i], 0) * coordinate(w[i], 1);
                if (minimum > product) { ++rank; minimum = product; }
            }
            ctl = controls[rank];
            if (rank) reorder(w, orders[rank]);
            goto done;
        }
    }
    return 0;
done:
    for (i = 0; i < 4; ++i) output[i] = w[i];
    *control = ctl;
    return 1;
}
