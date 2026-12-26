#include "csb_v22_shared_creature.h"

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
    uint8_t *texture = malloc(CSB_V22_SHARED_TEXTURE_BYTES);
    uint8_t palette[16][3] = {{0}};
    const int types[] = {0, 24};
    assert(vertices && reference && texture);
    palette[3][0] = 27; palette[3][1] = 9;
    palette[8][0] = 63;
    palette[9][0] = 63; palette[9][1] = 45;
    palette[10][0] = 54; palette[10][1] = 36; palette[10][2] = 27;
    palette[11][0] = palette[11][1] = 63;
    for (unsigned t = 0; t < sizeof(types)/sizeof(types[0]); ++t) {
        int type = types[t], count = 0, reference_count = 0;
        assert(csb_v22_shared_creature_build(type, 2, 0, reference, capacity,
                                              &reference_count));
        assert(reference_count > CSB_V22_ACTOR_PACKET_MAX_VERTICES);
        for (int direction = 0; direction < 4; ++direction)
            for (int attack = 0; attack < 2; ++attack) {
                assert(csb_v22_shared_creature_build(type, direction, attack,
                    vertices, capacity, &count));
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
        assert(!csb_v22_shared_creature_build(type, 4, 0, vertices, capacity, &count));
        assert(!csb_v22_shared_creature_build(type, 0, 0, vertices, 1, &count));
        assert(!csb_v22_shared_creature_texture(type, palette, texture, CSB_V22_SHARED_TEXTURE_BYTES-1));
        assert(csb_v22_shared_creature_texture(type, palette, texture, CSB_V22_SHARED_TEXTURE_BYTES));
        assert(texture[0] > 200 && texture[1] > 100 && texture[2] == 0);
        int red_marks = 0;
        for (size_t i = 0; i < 144u*384u*4u; i += 4)
            red_marks += texture[i] > 200 && texture[i+1] < 100;
        assert(type == 24 ? red_marks > 100 : red_marks == 0);
        for (size_t i = 3; i < CSB_V22_SHARED_TEXTURE_BYTES; i += 4)
            assert(texture[i] == 255);
    }
    int count = 0;
    assert(!csb_v22_shared_creature_build(1, 0, 0, vertices, capacity, &count));
    assert(!csb_v22_shared_creature_texture(1, palette, texture, CSB_V22_SHARED_TEXTURE_BYTES));
    palette[0][0] = 64;
    assert(!csb_v22_shared_creature_texture(0, palette, texture, CSB_V22_SHARED_TEXTURE_BYTES));
    free(texture);
    free(reference);
    free(vertices);
    puts("CSB shared creature geometry, poses and F31 palette checks passed");
    return 0;
}
