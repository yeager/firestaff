#include "csb_v22_bob_creature.h"

#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Project a source pixel centre into the doubled, padded C19 atlas. */
static int zytaz_covers(const CSB_V22_MummyMesh *mesh, int width, int x, int y)
{
    const float u = (72 - width + 2*x + 1) / 144.0f;
    const float v = (6 + y + 0.5f) / 96.0f;
    for (int q = 0; q < mesh->quad_count; ++q) {
        const CSB_V22_MummyMeshVertex *p = mesh->quads[q].vertices;
        for (int k = 1; k <= 2; ++k) {
            const CSB_V22_MummyMeshVertex *t[] = {p, p+k, p+k+1};
            int positive = 0, negative = 0;
            for (int e = 0; e < 3; ++e) {
                const CSB_V22_MummyMeshVertex *a = t[e], *b = t[(e+1)%3];
                float side = (b->u-a->u)*(v-a->v) - (b->v-a->v)*(u-a->u);
                positive += side > 0;
                negative += side < 0;
            }
            if (positive == 3 || negative == 3) return 1;
        }
    }
    return 0;
}

int main(void)
{
    static const int types[] = {5, 19, 25, 10, 18};
    uint8_t palette[16][3], rgba[CSB_V22_BOB_TEXTURE_BYTES];
    CSB_V22_MummyMesh *mesh = malloc(sizeof(*mesh));
    CSB_V22_MummyMesh *previous = malloc(sizeof(*previous));
    assert(mesh && previous);
    for (int i = 0; i < 16; ++i)
        for (int c = 0; c < 3; ++c) palette[i][c] = (uint8_t)(i * 4);
    for (int t = 0; t < (int)(sizeof(types) / sizeof(types[0])); ++t) {
        for (int direction = 0; direction < 4; ++direction) {
            assert(csb_v22_bob_creature_build(types[t], direction, 0,
                palette, rgba, sizeof(rgba), NULL, 0, 0, 0, mesh));
            assert(mesh->quad_count > 100 &&
                   mesh->quad_count <= CSB_V22_MUMMY_MESH_MAX_QUADS);
            assert(mesh->smooth_normals == (types[t] == 10 || types[t] == 18 ||
                                             types[t] == 25));
            for (int i = 0; i < CSB_V22_BOB_TEXTURE_WIDTH *
                                CSB_V22_BOB_TEXTURE_HEIGHT; ++i)
                assert(rgba[4*i+3] == 255);
            assert(memcmp(rgba + 4*100, rgba + 4*110, 3) != 0 ||
                   memcmp(rgba + 4*101, rgba + 4*111, 3) != 0);
            for (int q = 0; q < mesh->quad_count; ++q) {
                const CSB_V22_MummyMeshQuad *face = &mesh->quads[q];
                float length = face->normal[0]*face->normal[0] +
                    face->normal[1]*face->normal[1] +
                    face->normal[2]*face->normal[2];
                assert(isfinite(length) && fabsf(length - 1) < 0.001f);
                for (int k = 0; k < 4; ++k)
                    assert(face->vertices[k].u > 0 &&
                           face->vertices[k].u < 1 &&
                           face->vertices[k].v > 0 &&
                           face->vertices[k].v < 1);
                if (mesh->smooth_normals) {
                    for (int k = 0; k < 4; ++k) {
                        const float *n = face->corner_normals[k];
                        assert(fabsf(n[0]*n[0]+n[1]*n[1]+n[2]*n[2]-1) < 0.001f);
                    }
                }
            }
            if (direction == 1) {
                int moved = 0;
                int common = mesh->quad_count < previous->quad_count
                    ? mesh->quad_count : previous->quad_count;
                if (types[t] == 25)
                    assert(mesh->quad_count == previous->quad_count);
                for (int q = 0; q < common; ++q)
                    for (int k = 0; k < 4; ++k) {
                        const CSB_V22_MummyMeshVertex *a = &mesh->quads[q].vertices[k];
                        const CSB_V22_MummyMeshVertex *b = &previous->quads[q].vertices[k];
                        moved += fabsf(a->x - b->x) > 0.0001f ||
                                 fabsf(a->z - b->z) > 0.0001f;
                    }
                assert(moved > 0);
            }
            *previous = *mesh;
        }
    }
    {
        uint8_t authored[CSB_V22_BOB_TEXTURE_BYTES];
        uint8_t detail[CSB_V22_BOB_TEXTURE_BYTES];
        uint8_t unrelated[64*90*4];
        memset(unrelated, 255, sizeof(unrelated));
        assert(csb_v22_bob_creature_build(25, 2, 0, palette, authored,
            sizeof(authored), NULL, 0, 0, 0, previous));
        assert(csb_v22_bob_creature_build(25, 2, 0, palette, rgba,
            sizeof(rgba), unrelated, 64, 90, 0, mesh));
        /* An unrelated C26 image must not change C25's authored finish. */
        assert(!memcmp(authored, rgba, sizeof(authored)));
        assert(!memcmp(mesh, previous, sizeof(*mesh)));
        assert(csb_v22_bob_lord_order_detail(detail, sizeof(detail)));
        assert(!csb_v22_bob_lord_order_detail(detail, sizeof(detail)-1));
        assert(detail[(24*144+90)*4+3] == 205); /* cloth */
        assert(detail[(72*144+90)*4+3] == 80);  /* gold */
        assert(authored[(72*144+90)*4] > authored[(24*144+90)*4+2]);
    }
    assert(csb_v22_bob_creature_build(19, 2, 0, palette, rgba,
                                      sizeof(rgba), NULL, 0, 0, 0, previous));
    assert(csb_v22_bob_creature_build(19, 2, 1, palette, rgba,
                                      sizeof(rgba), NULL, 0, 0, 0, mesh));
    assert(memcmp(mesh, previous, sizeof(*mesh)) != 0);
    assert(csb_v22_bob_creature_build(18, 2, 0, palette, rgba,
                                      sizeof(rgba), NULL, 0, 0, 0, previous));
    assert(csb_v22_bob_creature_build(18, 2, 1, palette, rgba,
                                      sizeof(rgba), NULL, 0, 0, 0, mesh));
    assert(memcmp(mesh, previous, sizeof(*mesh)) != 0);
    /* F0115:5331-5334. G645 wins even if both the front flip
     * and attack bits are present. Its upright blade is on the right. */
    assert(csb_v22_bob_creature_build(18, 0, 0, palette, rgba,
                                      sizeof(rgba), NULL, 0, 0, 0, previous));
    assert(csb_v22_bob_creature_build(18, 0, 1, palette, rgba,
                                      sizeof(rgba), NULL, 0, 0, 1, mesh));
    assert(!memcmp(mesh, previous, sizeof(*mesh)));
    {
        float near_heel = 1, far_heel = 1, blade = 0;
        for (int q = 0; q < mesh->quad_count; ++q)
            for (int k = 0; k < 4; ++k) {
                const CSB_V22_MummyMeshVertex *v = &mesh->quads[q].vertices[k];
                if (v->x < 0) near_heel = fminf(near_heel, v->y);
                else far_heel = fminf(far_heel, v->y);
                if (v->v > 0.5f && v->u < 0.75f && v->x > 0.23f)
                    blade = fmaxf(blade, v->y);
                assert(fabsf(v->z) < 0.41f);
            }
        assert(near_heel >= 0 && near_heel < 0.02f);
        assert(far_heel - near_heel > 0.04f && far_heel - near_heel < 0.041f);
        assert(blade > 0.90f && blade < 0.91f);
    }
    /* The F31 mask must retain single clear texels within the shroud. */
    uint8_t shroud[64*83*4] = {0};
    uint8_t *eye = shroud + (16*64+32)*4;
    eye[0] = 224;
    eye[3] = 255;
    assert(csb_v22_bob_creature_build(19, 2, 0, palette, rgba,
                                      sizeof(rgba), shroud, 64, 83, 0, previous));
    assert(previous->smooth_normals);
    size_t pixel = ((16+6)*144 + 72)*4;
    assert(!memcmp(rgba + pixel, eye, 4) && !memcmp(rgba + pixel+4, eye, 4));
    assert(!rgba[pixel-1] && !rgba[pixel+11]);
    assert(!csb_v22_bob_creature_build(19, 2, 0, palette, rgba,
                                       sizeof(rgba), shroud, 64, 82, 0, mesh));
    assert(!csb_v22_bob_creature_build(19, 1, 0, palette, rgba,
                                       sizeof(rgba), shroud, 64, 83, 0, mesh));
    assert(!csb_v22_bob_creature_build(19, 0, 0, palette, rgba,
                                       sizeof(rgba), shroud, 3, 3, 0, mesh));
    assert(!csb_v22_bob_zytaz_detail(NULL, sizeof(rgba)));
    assert(!csb_v22_bob_zytaz_detail(rgba, sizeof(rgba)-1));
    assert(csb_v22_bob_zytaz_detail(rgba, sizeof(rgba)));
    assert(rgba[pixel+3] < 60 && rgba[pixel+2] == 255);
    assert(rgba[3] > 150 && rgba[2] >= 252 && rgba[4] != rgba[0]);
    /* F0115:5465-5468 reflects the C19 side and both frontal poses. */
    for (int pose = 0; pose < 6; ++pose) {
        int type = pose < 2 ? 18 : pose == 2 ? 10 : 19;
        int attack = pose == 1 || pose == 2 || pose == 5;
        int delta = pose == 4 ? 3 : 2;
        const uint8_t *source = type == 19 ? shroud : NULL;
        int width = pose == 4 ? 61 : 64;
        assert(csb_v22_bob_creature_build(type, delta, attack, palette, rgba,
                                          sizeof(rgba), source, width, 83, 0, previous));
        assert(csb_v22_bob_creature_build(type, delta == 3 ? 1 : delta, attack,
                                          palette, rgba, sizeof(rgba), source, width, 83, 1, mesh));
        assert(mesh->quad_count == previous->quad_count);
        /* F31E/J G648, unreflected source columns along the left cowl. */
        if (pose == 4) {
            static const int edge[][2] = {
                {13,11}, {12,13}, {11,15}, {10,17}, {10,19}, {9,20},
                {9,22}, {8,23}, {7,26}, {6,27}, {6,28}, {5,29},
                {4,30}, {3,32}, {2,33}, {1,36}
            };
            for (size_t j = 0; j < sizeof(edge)/sizeof(edge[0]); ++j) {
                assert(zytaz_covers(previous, width, edge[j][0], edge[j][1]));
                assert(zytaz_covers(mesh, width, edge[j][0], edge[j][1]));
            }
        }
        for (int i = 0; i < mesh->quad_count; ++i) {
            const CSB_V22_MummyMeshQuad *p = &previous->quads[i], *q = &mesh->quads[i];
            const CSB_V22_MummyMeshVertex *v = q->vertices;
            assert(q->normal[0] == -p->normal[0]);
            assert(q->normal[1] == p->normal[1] && q->normal[2] == p->normal[2]);
            /* A reflection reverses winding. Check the first triangle
             * remains front-facing, including packed triangle records. */
            float ax = v[1].x-v[0].x, ay = v[1].y-v[0].y, az = v[1].z-v[0].z;
            float bx = v[2].x-v[0].x, by = v[2].y-v[0].y, bz = v[2].z-v[0].z;
            assert((ay*bz-az*by)*q->normal[0] + (az*bx-ax*bz)*q->normal[1] +
                   (ax*by-ay*bx)*q->normal[2] > 0);
            for (int k = 0; k < 4; ++k) {
                int match = 0;
                for (int j = 0; j < 4; ++j) {
                    const CSB_V22_MummyMeshVertex *u = &p->vertices[j];
                    if (v[k].x != -u->x || v[k].y != u->y || v[k].z != u->z) continue;
                    assert(v[k].u == u->u && v[k].v == u->v);
                    assert(q->corner_normals[k][0] == -p->corner_normals[j][0]);
                    assert(q->corner_normals[k][1] == p->corner_normals[j][1]);
                    assert(q->corner_normals[k][2] == p->corner_normals[j][2]);
                    match = 1;
                }
                assert(match);
            }
        }
    }
    *previous = *mesh;
    assert(!csb_v22_bob_creature_build(6, 2, 0, palette, rgba,
                                       sizeof(rgba), NULL, 0, 0, 0, mesh));
    assert(!csb_v22_bob_creature_build(5, 4, 0, palette, rgba,
                                       sizeof(rgba), NULL, 0, 0, 0, mesh));
    assert(!csb_v22_bob_creature_build(5, 2, 0, palette, rgba, 1, NULL, 0, 0, 0, mesh));
    assert(memcmp(mesh, previous, sizeof(*mesh)) == 0);
    {
        const uint8_t source[16] = {
            120, 80, 40, 255, 200, 180, 90, 255,
            50, 60, 70, 0, 90, 100, 110, 255
        };
        int projected = 0;
        assert(!csb_v22_bob_creature_build(25, 2, 0, palette, rgba,
                sizeof(rgba), source, 161, 2, 0, mesh));
        assert(memcmp(mesh, previous, sizeof(*mesh)) == 0);
        assert(csb_v22_bob_creature_build(25, 2, 0, palette, rgba,
                sizeof(rgba), source, 2, 2, 0, mesh));
        for (int q = 0; q < mesh->quad_count; ++q)
            if (mesh->quads[q].vertices[0].u < 0.5f) ++projected;
        /* G669 is empty. No face may sample the unrelated G670 image. */
        assert(projected == 0 && rgba[0] != 120);
    }
    {
        uint8_t albedo[CSB_V22_BOB_TEXTURE_BYTES];
        for (int y = 0; y < 96; ++y) for (int x = 0; x < 144; ++x) {
            size_t i = 4u*((size_t)y*144+x);
            int color = x < 72 ? 30+y : x < 108 ? 240 : 10;
            albedo[i] = albedo[i+1] = albedo[i+2] = (uint8_t)color;
            albedo[i+3] = 255;
        }
        assert(!csb_v22_bob_mummy_surface_detail(albedo, sizeof(albedo),
                                                    rgba, sizeof(rgba)-1));
        assert(!csb_v22_bob_mummy_surface_detail(albedo, sizeof(albedo),
                                                    albedo, sizeof(albedo)));
        assert(csb_v22_bob_mummy_surface_detail(albedo, sizeof(albedo),
                                                  rgba, sizeof(rgba)));
        size_t mid = 4u*(48u*144u+30u), seam = 4u*(20u*144u+107u);
        assert(rgba[mid+1] < 128); /* Brightening downwards tilts up. */
        assert(abs((int)rgba[seam]-128) <= 3); /* No relief across tiles. */
        assert(rgba[mid+3] >= 220 && rgba[mid+3] <= 234);
    }
    {
        assert(!csb_v22_bob_mummy_detail(rgba, sizeof(rgba)-1));
        assert(csb_v22_bob_mummy_detail(rgba, sizeof(rgba)));
        int varied = 0;
        for (int i = 0; i < CSB_V22_BOB_TEXTURE_WIDTH *
                                CSB_V22_BOB_TEXTURE_HEIGHT; ++i) {
            float nx = rgba[4*i]/127.5f-1, ny = rgba[4*i+1]/127.5f-1;
            float nz = rgba[4*i+2]/127.5f-1;
            assert(fabsf(nx*nx+ny*ny+nz*nz-1) < 0.02f);
            assert(rgba[4*i+3] >= 215 && rgba[4*i+3] <= 230);
            varied += rgba[4*i+1] != rgba[1];
        }
        assert(varied > 1000);
    }
    {
        uint8_t albedo[CSB_V22_BOB_TEXTURE_BYTES];
        for (int y = 0; y < 96; ++y) for (int x = 0; x < 144; ++x) {
            size_t i = 4u*((size_t)y*144+x);
            int color = x < 72 ? 30+y : 255;
            albedo[i] = albedo[i+1] = albedo[i+2] = (uint8_t)color;
            albedo[i+3] = 255;
        }
        assert(!csb_v22_bob_armour_surface_detail(albedo, sizeof(albedo),
                                                   rgba, sizeof(rgba)-1));
        assert(!csb_v22_bob_armour_surface_detail(albedo, sizeof(albedo),
                                                   albedo, sizeof(albedo)));
        assert(csb_v22_bob_armour_surface_detail(albedo, sizeof(albedo),
                                                  rgba, sizeof(rgba)));
        size_t mid = 4u*(48u*144u+30u), seam = 4u*(20u*144u+71u);
        assert(rgba[mid+1] < 128 && rgba[mid+3] > 110 && rgba[mid+3] < 135);
        assert(abs((int)rgba[seam]-128) <= 1); /* Ignore adjacent atlas tiles. */
        assert(!csb_v22_bob_creature_build(18, 2, 0, palette, rgba,
            sizeof(rgba), albedo, 1, 1, 0, mesh));
    }
    {
        uint8_t before[sizeof(rgba)];
        assert(!csb_v22_bob_armour_detail(rgba, sizeof(rgba)-1));
        assert(csb_v22_bob_armour_detail(rgba, sizeof(rgba)));
        memcpy(before, rgba, sizeof(rgba));
        assert(csb_v22_bob_armour_detail(rgba, sizeof(rgba)));
        assert(memcmp(before, rgba, sizeof(rgba)) == 0);
        int tilted = 0, polished = 0, recessed = 0;
        for (int y = 0; y < 96; ++y)
            for (int x = 0; x < 144; ++x) {
                size_t i = ((size_t)y * 144 + x) * 4;
                float nx = rgba[i]/127.5f-1, ny = rgba[i+1]/127.5f-1;
                float nz = rgba[i+2]/127.5f-1;
                assert(fabsf(nx*nx+ny*ny+nz*nz-1) < 0.02f);
                assert(rgba[i+3] >= 71 && rgba[i+3] <= 151);
                tilted += abs((int)rgba[i]-128) > 2 || abs((int)rgba[i+1]-128) > 2;
                polished += rgba[i+3] < 100;
                recessed += rgba[i+3] > 120;
            }
        assert(tilted > 1000 && polished > 1000 && recessed > 1000);
        assert(rgba[(48*144+108)*4+3] > rgba[(0*144+72)*4+3]);
    }
    free(previous);
    free(mesh);
    puts("CSB Bob creature geometry and palette checks passed");
    return 0;
}
