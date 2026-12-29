#include "csb_v22_tripo_skeleton.h"
#include "csb_v22_actor_packet.h"

#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(void)
{
    int count = csb_v22_tripo_skeleton_vertex_count();
    size_t floats = (size_t)count * 8;
    float *local = malloc(floats * sizeof(float));
    float *world = malloc(floats * sizeof(float));
    uint8_t palette[16][3], texture[CSB_V22_TRIPO_TEXTURE_BYTES];
    CSB_V22_ActorPacket packet = {0};
    assert(local && world && count > CSB_V22_ACTOR_PACKET_MAX_VERTICES &&
           count <= CSB_V22_ACTOR_PACKET_EXTENDED_MAX_VERTICES);
    for (int i = 0; i < 16; ++i)
        for (int c = 0; c < 3; ++c) palette[i][c] = (uint8_t)(i * 4);
    {
        size_t bytes = CSB_V22_SKELETON_SURFACE_BYTES;
        uint8_t *base = malloc(bytes), *detail = malloc(bytes);
        assert(base && detail);
        assert(!csb_v22_skeleton_surface(palette, base, detail, bytes-1));
        assert(!csb_v22_skeleton_surface(palette, base, base, bytes));
        assert(csb_v22_skeleton_surface(palette, base, detail, bytes));
        unsigned changes = 0, normals = 0;
        for (size_t i = 0; i < bytes; i += 4) {
            unsigned band = (unsigned)((i/4) % CSB_V22_SKELETON_SURFACE_WIDTH) /
                            (CSB_V22_SKELETON_SURFACE_WIDTH/4);
            unsigned rough = detail[i+3];
            assert(base[i+3] == 255);
            assert(rough >= (band == 3 ? 50 : 110) && rough <= (band == 3 ? 75 : 210));
            assert(detail[i+2] > 245);
            normals += detail[i] != 128 || detail[i+1] != 128;
            if (i >= 4) changes += base[i] != base[i-4];
        }
        assert(changes > 100 && normals > 1000);
        palette[0][0] = 64;
        assert(!csb_v22_skeleton_surface(palette, base, detail, bytes));
        palette[0][0] = 0;
        free(detail);
        free(base);
    }
    assert(csb_v22_tripo_skeleton_texture(palette, texture, sizeof(texture)));
    assert(!csb_v22_tripo_skeleton_texture(palette, texture, sizeof(texture)-1));
    for (size_t i = 3; i < sizeof(texture); i += 4) assert(texture[i] == 255);
    assert(!csb_v22_tripo_skeleton_build(4, 0, local, floats));
    assert(!csb_v22_tripo_skeleton_build(0, 0, local, floats-1));
    for (int direction = 0; direction < 4; ++direction) {
        for (int attack = 0; attack < 2; ++attack) {
            assert(csb_v22_tripo_skeleton_build(direction, attack, local, floats));
            for (int i = 0; i < count; ++i) {
                float *v = local + i*8;
                float norm = v[5]*v[5] + v[6]*v[6] + v[7]*v[7];
                for (int j = 0; j < 8; ++j) assert(isfinite(v[j]));
                assert(v[3] > 0 && v[3] < 1 && v[4] > 0 && v[4] < 1);
                assert(norm > 0.999f && norm < 1.001f);
            }
            assert(csb_v22_tripo_skeleton_place(local, count, 2, -3, world, floats));
            for (int i = 0; i < count; ++i) {
                assert(fabsf(world[i*8] - local[i*8] - 2) < 0.0001f);
                assert(fabsf(world[i*8+2] - local[i*8+2] + 3) < 0.0001f);
                assert(world[i*8+1] == local[i*8+1]);
            }
        }
    }
    assert(csb_v22_tripo_skeleton_build(2, 0, world, floats));
    assert(csb_v22_tripo_skeleton_build(2, 1, local, floats));
    {
        int changed = 0;
        float neutral_forward = -1, attack_forward = -1;
        for (int i = 0; i < count; ++i) {
            changed += fabsf(local[i*8+1] - world[i*8+1]) > 0.001f;
            neutral_forward = fmaxf(neutral_forward, world[i*8+2]);
            attack_forward = fmaxf(attack_forward, local[i*8+2]);
        }
        assert(changed > 100 && attack_forward > neutral_forward + 0.05f);
    }
    palette[0][0] = 64;
    assert(!csb_v22_tripo_skeleton_texture(palette, texture, sizeof(texture)));
    packet.vertex_count = count;
    packet.extended_vertices = world;
    assert(csb_v22_actor_packet_vertices(&packet) == world);
    packet.vertex_count = 3;
    assert(csb_v22_actor_packet_vertices(&packet) == packet.vertices);
    free(world);
    free(local);
    puts("CSB Tripo skeleton geometry, palette and placement passed");
    return 0;
}
