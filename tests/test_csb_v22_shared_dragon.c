#include "csb_v22_shared_dragon.h"

#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(void)
{
    size_t capacity = CSB_V22_ACTOR_PACKET_EXTENDED_MAX_VERTICES * 8u;
    float *vertices = malloc(capacity * sizeof(float));
    float *reference = malloc(capacity * sizeof(float));
    uint8_t *texture = malloc(CSB_V22_DRAGON_TEXTURE_BYTES);
    int count = 0, reference_count = 0;
    assert(vertices && reference && texture);
    assert(csb_v22_shared_dragon_build(2, 0, reference, capacity, &reference_count));
    assert(reference_count > CSB_V22_ACTOR_PACKET_MAX_VERTICES);
    for (int direction = 0; direction < 4; ++direction)
        for (int attack = 0; attack < 2; ++attack) {
            assert(csb_v22_shared_dragon_build(direction, attack, vertices,
                                               capacity, &count));
            assert(count == reference_count && count % 3 == 0);
            if (direction != 2 || attack)
                assert(memcmp(vertices, reference, (size_t)count * 8u * sizeof(float)));
            for (int i = 0; i < count; ++i) {
                const float *v = vertices + i*8;
                for (int c = 0; c < 8; ++c) assert(isfinite(v[c]));
                assert(v[1] >= -0.0001f && v[1] <= 1.04f);
                assert(v[3] > 0 && v[3] < 1 && v[4] > 0 && v[4] < 1);
                float length = v[5]*v[5]+v[6]*v[6]+v[7]*v[7];
                assert(fabsf(length - 1) < 0.01f);
            }
        }
    assert(!csb_v22_shared_dragon_build(4, 0, vertices, capacity, &count));
    assert(!csb_v22_shared_dragon_build(0, 0, vertices, 1, &count));
    assert(!csb_v22_shared_dragon_texture(texture, CSB_V22_DRAGON_TEXTURE_BYTES-1));
    assert(csb_v22_shared_dragon_texture(texture, CSB_V22_DRAGON_TEXTURE_BYTES));
    assert(texture[0] > 200 && texture[1] > 100 && texture[2] == 0);
    int red_marks = 0;
    for (size_t i = 0; i < 144u*384u*4u; i += 4)
        red_marks += texture[i] > 200 && texture[i+1] < 100;
    assert(red_marks > 100);
    for (size_t i = 3; i < CSB_V22_DRAGON_TEXTURE_BYTES; i += 4)
        assert(texture[i] == 255);
    free(texture);
    free(reference);
    free(vertices);
    puts("CSB shared Dragon geometry, poses and F31 palette checks passed");
    return 0;
}
