#include "csb_v22_tripo_golem.h"
#include "csb_v22_actor_packet.h"

#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void triangle_normal(const float *a, float n[3])
{
    const float *b = a + 8, *c = b + 8;
    for (int i = 0; i < 3; ++i) {
        int j = (i+1)%3, k = (i+2)%3;
        n[i] = (b[j]-a[j])*(c[k]-a[k]) - (b[k]-a[k])*(c[j]-a[j]);
    }
}

int main(void)
{
    int count = csb_v22_tripo_golem_vertex_count();
    size_t floats = (size_t)count * 8;
    float *local = malloc(floats * sizeof(float));
    float *world = malloc(floats * sizeof(float));
    uint8_t palette[16][3], *texture = malloc(CSB_V22_TRIPO_GOLEM_TEXTURE_BYTES);
    const uint8_t (*colors)[3] = (const uint8_t (*)[3])palette;
    CSB_V22_ActorPacket packet = {0};
    {
        const uint8_t *detail = csb_v22_tripo_golem_pbr();
        int varied = 0, normals = 0;
        assert(detail);
        for (size_t i = 1; i < CSB_V22_TRIPO_GOLEM_TEXTURE_BYTES / 4u; ++i)
        {
            varied += detail[i*4+3] != detail[(i-1)*4+3];
            normals += memcmp(detail+i*4, detail+(i-1)*4, 3) != 0;
            float x = detail[i*4]/127.5f-1, y = detail[i*4+1]/127.5f-1;
            float z = detail[i*4+2]/127.5f-1;
            assert(fabsf(x*x+y*y+z*z-1) < 0.02f);
        }
        assert(varied > 100 && normals > 100 && detail[3] > 0);
    }
    assert(local && world && texture && count > CSB_V22_ACTOR_PACKET_MAX_VERTICES &&
           count <= CSB_V22_ACTOR_PACKET_EXTENDED_MAX_VERTICES);
    for (int i = 0; i < 16; ++i)
        for (int c = 0; c < 3; ++c) palette[i][c] = (uint8_t)(i * 4);
    assert(csb_v22_tripo_golem_texture(colors, texture, CSB_V22_TRIPO_GOLEM_TEXTURE_BYTES));
    assert(!csb_v22_tripo_golem_texture(colors, texture, CSB_V22_TRIPO_GOLEM_TEXTURE_BYTES-1));
    for (size_t i = 3; i < CSB_V22_TRIPO_GOLEM_TEXTURE_BYTES; i += 4) assert(texture[i] == 255);
    {
        uint16_t *indices = malloc((size_t)count * sizeof(*indices));
        uint16_t *representatives = malloc((size_t)count * sizeof(*representatives));
        assert(indices && representatives);
        assert(!csb_v22_tripo_golem_index_map(indices, representatives, (size_t)count-1));
        int unique = csb_v22_tripo_golem_index_map(indices, representatives, (size_t)count);
        assert(unique > 0 && unique < count);
        for (int direction = 0; direction < 4; ++direction)
            for (int attack = 0; attack < 2; ++attack) {
                assert(csb_v22_tripo_golem_build(direction, attack, local, floats));
                for (int corner = 0; corner < count; ++corner) {
                    assert(indices[corner] < unique);
                    int representative = representatives[indices[corner]];
                    assert(representative < count);
                    assert(memcmp(local + corner*8, local + representative*8,
                                  8*sizeof(float)) == 0);
                }
            }
        printf("CSB Golem indexed vertices: %d -> %d\n", count, unique);
        free(indices);
        free(representatives);
    }
    assert(!csb_v22_tripo_golem_build(4, 0, local, floats));
    assert(!csb_v22_tripo_golem_build(0, 0, local, floats-1));
    for (int direction = 0; direction < 4; ++direction) {
        for (int attack = 0; attack < 2; ++attack) {
            assert(csb_v22_tripo_golem_build(direction, attack, local, floats));
            for (int i = 0; i < count; ++i) {
                float *v = local + i*8;
                float norm = v[5]*v[5] + v[6]*v[6] + v[7]*v[7];
                for (int j = 0; j < 8; ++j) assert(isfinite(v[j]));
                assert(v[3] > 0 && v[3] < 1 && v[4] > 0 && v[4] < 1);
                assert(norm > 0.999f && norm < 1.001f);
            }
            assert(csb_v22_tripo_golem_place(local, count, 2, -3, world, floats));
            for (int i = 0; i < count; ++i) {
                assert(fabsf(world[i*8] - local[i*8] - 2) < 0.0001f);
                assert(fabsf(world[i*8+2] - local[i*8+2] + 3) < 0.0001f);
                assert(world[i*8+1] == local[i*8+1]);
            }
        }
    }
    /* Both profiles still rotate the same geometry and normals. */
    assert(csb_v22_tripo_golem_build(1, 0, world, floats));
    assert(csb_v22_tripo_golem_build(3, 0, local, floats));
    for (int i = 0; i < count; ++i) {
        assert(fabsf(world[i*8] + local[i*8]) < 0.00001f);
        assert(fabsf(world[i*8+1] - local[i*8+1]) < 0.00001f);
        assert(fabsf(world[i*8+2] + local[i*8+2]) < 0.00001f);
        assert(fabsf(world[i*8+5] + local[i*8+5]) < 0.00001f);
        assert(fabsf(world[i*8+6] - local[i*8+6]) < 0.00001f);
        assert(fabsf(world[i*8+7] + local[i*8+7]) < 0.00001f);
    }
    /* G609 adjusts X only. G610 preserves X as the negative depth of
     * the right-facing profile. Combine the two unchanged components
     * with that depth to check all poses against the imported surface. */
    assert(csb_v22_tripo_golem_build(2, 0, world, floats));
    float *original = malloc(floats * sizeof(float));
    assert(original);
    memcpy(original, world, floats * sizeof(float));
    int centered = 0;
    for (int i = 0; i < count; ++i) {
        const float *front = world + 8*i;
        original[8*i] = -local[8*i+2];
        assert(fabsf(front[0]) < 0.25f);
        assert(fabsf(front[3] - 0.5f - original[8*i]) < 1e-6f);
        assert(fabsf(front[4] - 0.01f - front[1]) < 1e-6f);
        if (front[1] <= 0.08f) assert(front[0] == original[8*i]);
        if (front[1] > 0.80f && fabsf(front[0]) < 0.10f) {
            assert(fabsf(front[0] - original[8*i] - 0.03f) < 1e-6f);
            ++centered;
        }
    }
    assert(centered > 0);
    for (int i = 0; i < count; i += 3) {
        float a[3], b[3];
        triangle_normal(original + 8*i, a);
        triangle_normal(world + 8*i, b);
        assert(a[0]*b[0] + a[1]*b[1] + a[2]*b[2] > 0);
    }
    /* F0115:5242,5529. G610 points to +X at delta 3. Check the
     * club, braced stance, stone coordinates and rotated winding. */
    int club_tip = 0, braced = 0;
    for (int i = 0; i < count; ++i) {
        const float *rest = original + 8*i, *side = local + 8*i;
        assert(fabsf(side[3] - 0.01f - rest[1]) < 1e-6f);
        assert(fabsf(side[4] - 0.5f - rest[2]) < 1e-6f);
        assert(fabsf(side[0]) < 0.25f);
        if (rest[0] < -0.2f && rest[1] > 0.85f) {
            assert(side[0] > rest[2] + 0.1f && side[1] < rest[1] - 0.06f);
            ++club_tip;
        }
        if (rest[1] < 0.3f) {
            assert(side[0] < rest[2] - 0.04f && side[1] == rest[1]);
            ++braced;
        }
    }
    assert(club_tip > 0 && braced > 0);
    for (int i = 0; i < count; i += 3) {
        float a[3], b[3];
        triangle_normal(original + 8*i, a);
        triangle_normal(local + 8*i, b);
        assert(a[2]*b[0] + a[1]*b[1] - a[0]*b[2] > 0);
    }
    /* G611 lowers the club and shifts shoulders and shins in opposite
     * directions. The diagnostic
     * rear attack retains the original atlas coordinates for comparison. */
    assert(csb_v22_tripo_golem_build(0, 0, world, floats));
    assert(csb_v22_tripo_golem_build(0, 1, local, floats));
    int lowered = 0, shin = 0, shoulder = 0;
    for (int i = 0; i < count; ++i) {
        const float *front = original + 8*i, *rear = world + 8*i;
        assert(local[8*i+3] == rear[3] && local[8*i+4] == rear[4]);
        if (front[0] == -rear[0] && front[1] == rear[1] && front[2] == -rear[2])
            continue;
        float shift = rear[0] + front[0];
        if (front[1] == rear[1] && front[2] == -rear[2]) {
            assert(front[1] > 0 && front[1] < 0.80f);
            assert(shift >= -0.03501f && shift <= 0.05001f);
            shin += front[1] < 0.30f && shift > 0.049f;
            shoulder += front[1] > 0.60f && shift < -0.034f;
            continue;
        }
        assert(front[0] < -0.10f && front[1] > 0.72f && front[2] > -0.11f);
        assert(rear[0] <= -front[0] && rear[1] < front[1] && rear[2] <= -front[2]);
        lowered += front[1] - rear[1] > 0.1f;
    }
    assert(lowered > 0 && shin && shoulder);
    for (int i = 0; i < count; i += 3) {
        float a[3], b[3];
        triangle_normal(original + 8*i, a);
        triangle_normal(world + 8*i, b);
        assert(-a[0]*b[0] + a[1]*b[1] - a[2]*b[2] > 0);
    }
    assert(csb_v22_tripo_golem_build(2, 0, world, floats));
    assert(csb_v22_tripo_golem_build(2, 0, local, floats));
    assert(memcmp(world, local, floats * sizeof(float)) == 0);
    {
        int varied = 0;
        for (size_t i = 4; i < CSB_V22_TRIPO_GOLEM_TEXTURE_BYTES; i += 4)
            varied += texture[i] != texture[i-4];
        assert(varied > 100);
    }
    assert(csb_v22_tripo_golem_build(2, 1, local, floats));
    {
        int changed = 0, club = 0;
        float neutral_forward = -1, attack_forward = -1, crown = 0;
        for (int i = 0; i < count; ++i) {
            const float *rest = original + i*8, *strike = local + i*8;
            changed += fabsf(strike[1] - rest[1]) > 0.001f;
            neutral_forward = fmaxf(neutral_forward, rest[2]);
            attack_forward = fmaxf(attack_forward, strike[2]);
            crown = fmaxf(crown, strike[1]);
            /* G612 keeps the stone projections on the unposed surface. */
            assert(strike[0] == rest[0]);
            assert(fabsf(strike[3] - 0.01f - rest[1]) < 1e-6f);
            assert(fabsf(strike[4] - 0.5f - rest[2]) < 1e-6f);
            if (rest[1] <= 0.08f) assert(strike[0] == world[8*i]);
            if (rest[1] <= 0.4f) {
                assert(fabsf(strike[1] - rest[1]) < 1e-6f);
                assert(strike[2] == rest[2]);
            }
            if (rest[0] < -0.2f && rest[1] > 0.85f) {
                assert(strike[1] < rest[1] - 0.1f);
                assert(strike[2] > rest[2] + 0.1f);
                ++club;
            }
        }
        assert(changed > 100 && attack_forward > neutral_forward + 0.05f);
        assert(club > 0 && crown > 0.88f && crown <= 0.9f);
        for (int i = 0; i < count; i += 3) {
            float a[3], b[3];
            triangle_normal(original + 8*i, a);
            triangle_normal(local + 8*i, b);
            assert(a[0]*b[0] + a[1]*b[1] + a[2]*b[2] > 0);
        }
    }
    free(original);
    palette[0][0] = 64;
    assert(!csb_v22_tripo_golem_texture(colors, texture, CSB_V22_TRIPO_GOLEM_TEXTURE_BYTES));
    packet.vertex_count = count;
    packet.extended_vertices = world;
    assert(csb_v22_actor_packet_vertices(&packet) == world);
    packet.vertex_count = 3;
    assert(csb_v22_actor_packet_vertices(&packet) == packet.vertices);
    free(texture);
    free(world);
    free(local);
    puts("CSB Tripo golem geometry, palette and placement passed");
    return 0;
}
