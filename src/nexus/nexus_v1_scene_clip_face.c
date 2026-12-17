#include "nexus_v1_scene_clip_face.h"
#include <stddef.h>

static int coordinate(uint32_t word, unsigned low)
{
    unsigned v = (word >> (low ? 0 : 16)) & 0xffffu;
    return v >= 0x8000u ? (int)v - 65536 : (int)v;
}

static int64_t screen_distance(uint32_t word)
{
    int64_t x = coordinate(word, 0), y = coordinate(word, 1);
    int64_t distance = x * x + y * y;
    return distance > INT32_MAX ? distance - INT64_C(4294967296) : distance;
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
            /* SH-2 0608f418..0608f43a combines the low Y words. */
            unsigned sign = (w[0] >> 15) & 1u, same = 1;
            for (i = 1; i < 4; ++i)
                if (((w[i] >> 15) & 1u) != sign) same = 0;
            if (same) {
                for (i = 0; i < 4; ++i) w[i] = UINT32_C(0xffffff80);
                goto done;
            }
        }
        {
            int64_t minimum = screen_distance(w[0]);
            unsigned rank = 0;
            /* The third comparison in the original rereads corner 2. */
            for (i = 1; i <= 2; ++i) {
                int64_t product = screen_distance(w[i]);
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
