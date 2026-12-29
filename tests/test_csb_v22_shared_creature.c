#include "csb_v22_shared_creature.h"
#include "csb_v1_fmtowns_f0093_viewport_palette.h"
#include "dm1_modern_creature_mesh.h"

#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../src/csb/csb_v22_dragon_rig.inc"
#include "../src/csb/csb_v22_grey_rig.inc"
#include "../src/csb/csb_v22_viper_rig.inc"
#include "../src/csb/csb_v22_skeleton_rig.inc"

/* Sample the CSB cloth atlas at source rows in the 49-pixel pose. */
static void check_tie(const uint8_t *texture, const uint8_t rgb[3],
                      float u, int row)
{
    int x = (int)(1.5f + 141*u);
    int y = (int)(1.5f + 381*(1 - (row + 0.5f)*1.765f/(49*1.8f)));
    const uint8_t *pixel = texture + 4*(576*y + x);
    for (int c = 0; c < 3; ++c)
        assert(pixel[c] == (uint8_t)(rgb[c]*(255.0f/63.0f)));
}

static int giggler_band(const float *vertex)
{
    int slot = 4*(int)(2*vertex[4]) + (int)(4*vertex[3]);
    return slot == 7 ? 6 : slot;
}

static void check_face_normal(const float *a)
{
    const float *b = a+8, *c = b+8;
    float dot = 0;
    for (int axis = 0; axis < 3; ++axis) {
        int u = (axis+1)%3, v = (axis+2)%3;
        float face = (b[u]-a[u])*(c[v]-a[v]) - (c[u]-a[u])*(b[v]-a[v]);
        dot += face * (a[axis+5]+b[axis+5]+c[axis+5]);
    }
    assert(dot > 0);
}

/* The first 64 spans of 13-couatl.pipe join 16-point rings. A fold
 * on the inside of a tight bend can turn a triangle against its smooth
 * normals even though every individual vector remains normalized. */
static void check_couatl_coil(const float *vertices, int count)
{
    const int triangles = 2 * (DM1_MODERN_COUATL_COIL - 16);
    assert(count >= 3 * triangles);
    for (int i = 0; i < triangles; ++i) {
        check_face_normal(vertices + i*24);
    }
}

static float skeleton_distance(const float *packet, int a, int b)
{
    float d = 0;
    for (int j = 0; j < 3; ++j) {
        float v = packet[8*a+j]-packet[8*b+j];
        d += v*v;
    }
    return sqrtf(d);
}

static void check_skeleton_motion(float *bind, float *work, size_t capacity)
{
    const float origin[3] = {2, 0.25f, -3};
    for (int dir = 0; dir < 4; ++dir) for (int state = 0; state < 3; ++state) {
        int n, attack = dir == 2 && state == 2;
        assert(csb_v22_shared_skeleton_build(dir, attack, bind, capacity, &n));
        assert(n == 22428);
        for (int i = 0; i < n; ++i)
            for (int j = 0; j < 3; ++j) bind[8*i+j] += origin[j];
        size_t bytes = (size_t)n*8*sizeof(float);
        memcpy(work, bind, bytes);
        assert(!skeleton_motion(work, n-3, origin, dir, state, 1, 0));
        assert(skeleton_motion(work, n, origin, dir, state, 1, 0));
        assert(!memcmp(work, bind, bytes));
        unsigned period = state == 1 ? 16 : 32;
        for (unsigned tick = period/4; tick < period; tick += period/2) {
            memcpy(work, bind, bytes);
            assert(skeleton_motion(work, n, origin, dir, state, 1, tick));
            int moved = 0;
            for (int i = 0; i < n; ++i) {
                const float *v = work+8*i, *a = bind+8*i;
                assert(v[1] >= origin[1]-1e-5f);
                if (attack) {
                    assert(fabsf(v[0]-origin[0]) < 0.24001f);
                    assert(fabsf(v[2]-origin[2]) < 0.24001f);
                }
                assert(v[3] == a[3] && v[4] == a[4]);
                assert(fabsf(v[5]*v[5]+v[6]*v[6]+v[7]*v[7]-1) < 1e-4f);
                int changed = memcmp(v, a, 3*sizeof(float)) != 0;
                if (i >= 12726 && i < 14406)
                    assert(changed == (state == 1 && ((i < 13566) == (tick < period/2))));
                if (i >= 17742 && i < 18024) moved += changed;
            }
            assert(moved);
            /* Grip to blade tip and shield strap to boss stay rigid. */
            assert(fabsf(skeleton_distance(bind, 16206, 18003) -
                         skeleton_distance(work, 16206, 18003)) < 1e-5f);
            assert(fabsf(skeleton_distance(bind, 18600, 20400) -
                         skeleton_distance(work, 18600, 20400)) < 1e-5f);
        }
    }
}

static void check_skeleton_profile(float *right, float *left, size_t capacity)
{
    int count, mirrored, blade = 0, shield = 0;
    unsigned slots = 0;
    assert(!csb_v22_shared_skeleton_build(-1, 0, right, capacity, &count));
    assert(!csb_v22_shared_skeleton_build(4, 0, right, capacity, &count));
    assert(!csb_v22_shared_skeleton_build(3, 0, NULL, capacity, &count));
    assert(!csb_v22_shared_skeleton_build(1, 0, left, capacity, NULL));
    assert(csb_v22_shared_skeleton_build(3, 0, right, capacity, &count));
    assert(count > 0 && count % 3 == 0 && (size_t)count*8 <= capacity);
    assert(!csb_v22_shared_skeleton_build(1, 0, left, (size_t)count*8-1, &mirrored));
    assert(csb_v22_shared_skeleton_build(1, 0, left, (size_t)count*8, &mirrored));
    assert(mirrored == count);
    for (int i = 0; i < count; ++i) {
        const float *a = right + 8*i;
        const float *b = left + 8*(i - i%3 + (2 - i%3));
        for (int k = 0; k < 8; ++k)
            assert(isfinite(a[k]) && b[k] == (k == 0 || k == 5 ? -a[k] : a[k]));
        assert(fabsf(a[0]) <= 0.34f && a[1] >= 0 && a[1] <= 0.901f);
        assert(fabsf(a[2]) < 0.21f);
        assert(a[3] > 0 && a[3] < 1 && a[4] > 0 && a[4] < 1);
        assert(fabsf(a[5]*a[5] + a[6]*a[6] + a[7]*a[7] - 1) < 0.001f);
        unsigned slot = (unsigned)(4*a[3]);
        slots |= 1u << slot;
        blade += slot == 3 && a[0] > 0.3f && a[1] > 0.7f && a[2] < 0;
        shield += slot == 2 && a[0] > 0 && a[2] > 0.1f;
    }
    assert(slots == 15 && blade && shield);
}

static void check_skeleton_front(float *vertices, size_t capacity, int attack)
{
    int count, blade = 0, shield = 0, skull = 0, foot = 0;
    assert(!csb_v22_shared_skeleton_build(1, 1, vertices, capacity, &count));
    assert(!csb_v22_shared_skeleton_build(2, 2, vertices, capacity, &count));
    assert(!csb_v22_shared_skeleton_build(2, attack, vertices, 8, &count));
    assert(csb_v22_shared_skeleton_build(2, attack, vertices, capacity, &count));
    assert(count > 0 && count % 3 == 0 && (size_t)count*8 <= capacity);
    for (int i = 0; i < count; ++i) {
        const float *a = vertices + 8*i;
        for (int k = 0; k < 8; ++k) assert(isfinite(a[k]));
        assert(fabsf(a[0]) < (attack ? 0.24f : 0.34f));
        assert(fabsf(a[2]) < (attack ? 0.24f : 0.31f));
        assert(a[1] >= 0 && a[1] <= (attack ? 0.856f : 0.901f));
        assert(a[3] > 0 && a[3] < 1 && a[4] > 0 && a[4] < 1);
        assert(fabsf(a[5]*a[5] + a[6]*a[6] + a[7]*a[7] - 1) < 0.001f);
        unsigned slot = (unsigned)(4*a[3]);
        assert(slot == (unsigned)(4*vertices[8*(i-i%3)+3]));
        if (attack) {
            blade += slot == 3 && a[0] < 0 && a[1] > 0.82f && a[2] > 0.15f;
            shield += slot == 2 && a[0] > 0.15f && a[1] > 0.5f && a[2] > 0.14f;
        } else {
            blade += slot == 3 && a[0] < -0.3f && a[1] > 0.8f;
            shield += slot == 2 && a[0] > 0.3f && a[2] > 0.12f;
        }
        skull += slot == 0 && a[0] > 0 && a[1] > (attack ? 0.85f : 0.89f);
        foot += slot == 0 && a[1] < 0.001f;
    }
    assert(blade && shield && skull && foot);
}

static void check_skeleton_rear(float *vertices, size_t capacity)
{
    int count, blade = 0, shield = 0, skull = 0, foot = 0;
    assert(!csb_v22_shared_skeleton_build(0, 1, vertices, capacity, &count));
    assert(!csb_v22_shared_skeleton_build(0, 0, vertices, 8, &count));
    assert(csb_v22_shared_skeleton_build(0, 0, vertices, capacity, &count));
    assert(count > 0 && count % 3 == 0 && (size_t)count*8 <= capacity);
    for (int i = 0; i < count; ++i) {
        const float *a = vertices + 8*i;
        for (int k = 0; k < 8; ++k) assert(isfinite(a[k]));
        assert(fabsf(a[0]) < 0.315f && fabsf(a[2]) < 0.30f);
        assert(a[1] >= 0 && a[1] <= 0.901f);
        assert(a[3] > 0 && a[3] < 1 && a[4] > 0 && a[4] < 1);
        assert(fabsf(a[5]*a[5] + a[6]*a[6] + a[7]*a[7] - 1) < 0.001f);
        unsigned slot = (unsigned)(4*a[3]);
        assert(slot == (unsigned)(4*vertices[8*(i-i%3)+3]));
        blade += slot == 3 && a[0] > 0.27f && a[1] > 0.76f;
        shield += slot == 2 && a[0] < -0.3f && a[2] < 0;
        skull += slot == 0 && a[0] < 0 && a[1] > 0.89f;
        foot += slot == 0 && a[1] < 0.001f;
    }
    assert(blade && shield && skull && foot);
}

static void check_viper_front(const uint8_t palette[16][3])
{
    const size_t size = CSB_V22_VIPER_FRONT_BYTES;
    const int width = CSB_V22_VIPER_FRONT_WIDTH;
    uint8_t *rgba = malloc(size);
    uint8_t *detail = malloc(size);
    uint8_t active[256][3] = {0};
    int shifted = 0, relief = 0, distinct = 0;
    unsigned inks = 0;
    assert(rgba && detail);
    assert(csb_v22_viper_front_ink(576, 0) == -1);
    assert(csb_v22_viper_front_ink(0, -1) == -1);
    assert(!csb_v22_viper_front_material(NULL, rgba, detail, size));
    assert(!csb_v22_viper_front_material(palette, NULL, detail, size));
    assert(!csb_v22_viper_front_material(palette, rgba, NULL, size));
    assert(!csb_v22_viper_front_material(palette, rgba, rgba, size));
    assert(!csb_v22_viper_front_material(palette, rgba, detail, size-1));
    active[10][0] = 64;
    assert(!csb_v22_viper_front_material(active, rgba, detail, size));
    memcpy(active, palette, 16*3);
    csb_v1_fmtowns_f0093_viewport_palette(active, 0, 10, 11);
    assert(csb_v22_viper_front_material(active, rgba, detail, size));
    for (int y = 122; y < 644; ++y) for (int x = 96; x < 480; ++x) {
        size_t i = 4*(y*width+x);
        int ink = csb_v22_viper_front_ink(x/2, y/2);
        if (!(x&1) && (ink == 3 || ink == 5))
            distinct += abs(detail[i]-detail[i+4]) + abs(detail[i+1]-detail[i+5]) > 5;
        assert(ink >= 0 && ink < 16 && rgba[i+3] == 255);
        inks |= 1u << ink;
        if (ink == 9 || ink == 10)
            shifted += rgba[i] > 80 && rgba[i+1] == 0 && rgba[i+2] == 0;
        float nx = (detail[i]-128)/127.0f;
        float ny = (detail[i+1]-128)/127.0f;
        float nz = (detail[i+2]-128)/127.0f;
        assert(nz > 0 && fabsf(nx*nx + ny*ny + nz*nz - 1) < 0.016f);
        assert(detail[i+3] >= 70 && detail[i+3] <= 206);
        relief += fabsf(nx) + fabsf(ny) > 0.04f;
    }
    assert(inks == 0xbf2bu && shifted > 8000 && relief > 24000);
    /* Adjacent subtexels on the hide must carry their own scale normals. */
    assert(distinct > 12000);
    /* Slit pupils, yellow irises, fangs and red insets from G657. */
    for (int sign = -1; sign <= 1; sign += 2) {
        size_t eye = 4*((122+55)*width + 96+6*37+sign*27);
        size_t yellow = eye + 4*sign*6;
        size_t fang = 4*((122+101)*width + 96+6*37+sign*9);
        size_t gem = 4*((122+159)*width + 96+6*34+sign*12);
        assert(rgba[eye] < 30 && rgba[eye+1] < 30);
        assert(rgba[yellow] > 210 && rgba[yellow+1] > 210 && rgba[yellow+2] < 10);
        assert(rgba[fang] > 225 && rgba[fang+1] > 225 && rgba[fang+2] > 225);
        assert(rgba[gem] > 225 && rgba[gem+1] < 10 && rgba[gem+2] < 10);
    }
    free(rgba);
    free(detail);
}

/* Exercise the actual expanded bind packets, including both G666
 * directions and the alternate G668 topology. */
/* Test the actual expanded G657..660 geometry, not a synthetic body. */
static void check_viper_motion(float *bind, float *work, size_t capacity)
{
    const float origin[3] = {2, 0.25f, -3};
    for (int dir = 0; dir < 4; ++dir) for (int state = 0; state < 3; ++state) {
        int count, attack = dir == 2 && state == 2;
        assert(csb_v22_shared_creature_build(22, dir, attack, bind, capacity, &count));
        for (int i = 0; i < count; ++i)
            for (int j = 0; j < 3; ++j) bind[8*i+j] += origin[j];
        size_t bytes = (size_t)count*8*sizeof(float);
        memcpy(work, bind, bytes);
        assert(!viper_motion(work, count-3, origin, dir, state, 1, 4));
        assert(!memcmp(work, bind, bytes));
        if (state == 1) {
            assert(viper_motion(work, count, origin, dir, state, 0, 4));
            assert(!memcmp(work, bind, bytes));
        }
        assert(viper_motion(work, count, origin, dir, state, 1, 4));
        int planted = 0, raised = 0;
        for (int i = 0; i < count; ++i) {
            const float *a = bind+8*i, *b = work+8*i;
            assert(a[3] == b[3] && a[4] == b[4]);
            assert(fabsf(b[5]*b[5]+b[6]*b[6]+b[7]*b[7]-1) < 0.0001f);
            if (a[1]-origin[1] < 19*(0.9f/82)-0.00001f) {
                assert(!memcmp(a, b, 8*sizeof(float)));
                ++planted;
            }
            if (a[1]-origin[1] > 58*(0.9f/82)+0.00001f &&
                fabsf(a[0]-b[0])+fabsf(a[2]-b[2]) > 0.001f) ++raised;
        }
        assert(planted > 0 && raised > 0);
    }
}

static void check_dragon_motion(const float *bind, float *work, int count,
                                int delta, int attack)
{
    const float origin[3] = {1, 0.25f, -2};
    for (int state = attack ? 2 : 0; state <= (attack ? 2 : 1); ++state) {
        unsigned period = state == 1 ? 16 : 32;
        for (unsigned tick = period/4; tick < period; tick += period/2) {
            for (int i = 0; i < count; ++i) {
                float *v = work + i*8;
                memcpy(v, bind + i*8, 8*sizeof(float));
                for (int c = 0; c < 3; ++c) v[c] += origin[c];
                if (delta == 1) {
                    v[0] = 2*origin[0]-v[0];
                    v[5] = -v[5];
                }
            }
            assert(!dragon_motion(work, count-3, origin, delta, state, 1, tick));
            assert(dragon_motion(work, count, origin, delta, state, 1, tick));
            int head = 0, tail = 0, lift = 0, planted = 0;
            const int lateral = delta & 1 ? 2 : 0;
            for (int i = 0; i < count; ++i) {
                const float *a = bind + i*8, *b = work + i*8;
                float rise = b[1]-origin[1]-a[1];
                assert(a[3] == b[3] && a[4] == b[4]);
                assert(b[1] >= origin[1]-1e-5f);
                assert(fabsf(b[5]*b[5]+b[6]*b[6]+b[7]*b[7]-1) < 1e-4f);
                assert(fabsf(b[0]-origin[0]) < 0.51f && fabsf(b[2]-origin[2]) < 0.51f);
                if (i >= 6864 && i < 12828) head += fabsf(rise) > 0.0001f;
                if (i >= 21120) tail += fabsf(rise) > 0.0001f;
                if (i >= 19248 && i < 21120) {
                    planted += fabsf(rise) < 1e-5f;
                    lift += rise > 0.01f;
                    if (state == 1) {
                        int raised = (b[lateral] < origin[lateral]) == (tick > period/2);
                        assert(raised ? rise > 0.01f : fabsf(rise) < 1e-5f);
                    }
                }
            }
            assert(head && tail && planted);
            assert(state == 1 ? lift > 0 : lift == 0);
        }
    }
}

static void check_grey_lord_motion(const float *bind, float *work, int count)
{
    const float origin[3] = {0,0,0};
    assert(!grey_lord_motion(work, count-3, origin, 0, 1, 16));
    for (unsigned tick = 16; tick < 64; tick += 32) {
        int head=0, hands=0, cuffs=0, folds=0, cord=0, grounded=0;
        memcpy(work,bind,count*8u*sizeof(float));
        assert(grey_lord_motion(work,count,origin,0,1,tick));
        for (int i=0; i<count; ++i) {
            const float *a=bind+i*8, *b=work+i*8;
            assert(a[3]==b[3] && a[4]==b[4] && b[1]>=0);
            assert(fabsf(b[5]*b[5]+b[6]*b[6]+b[7]*b[7]-1)<1e-4f);
            int moved = memcmp(a,b,3*sizeof(float))!=0;
            if (a[1]==0) { assert(!moved); ++grounded; }
            if (i<6540) head+=moved;
            if (i>=6540 && i<10632) hands+=moved;
            if (i>=17442 && i<17946) cuffs+=moved;
            if (i>=14034 && i<16434) folds+=moved;
            if (i>=22758 && i<23070) cord+=moved;
            if (i>=21654 && i<22758) assert(!moved); /* Belt and knot. */
        }
        assert(head && hands && cuffs && folds && cord && grounded);
    }
    memcpy(work,bind,count*8u*sizeof(float));
}

int main(void)
{
    size_t capacity = CSB_V22_ACTOR_PACKET_EXTENDED_MAX_VERTICES * 8u;
    float *vertices = malloc(capacity * sizeof(float));
    float *reference = malloc(capacity * sizeof(float));
    uint8_t *texture = malloc(CSB_V22_SHARED_TEXTURE_BYTES);
    uint8_t palette[16][3] = {{0}};
    const int types[] = {0, 1, 2, 3, 4, 6, 7, 8, 11, 13, 14, 15, 16, 17, 20, 21, 22, 23, 24, 26};
    assert(vertices && reference && texture);
    check_viper_motion(vertices, reference, capacity);
    check_skeleton_motion(vertices, reference, capacity);
    check_skeleton_profile(vertices, reference, capacity);
    check_skeleton_rear(vertices, capacity);
    check_skeleton_front(vertices, capacity, 0);
    check_skeleton_front(vertices, capacity, 1);
    palette[3][0] = 27; palette[3][1] = 9;
    palette[4][1] = palette[4][2] = 54;
    palette[6][1] = 36;
    palette[7][1] = 54;
    palette[8][0] = 63;
    palette[9][0] = 63; palette[9][1] = 45;
    palette[10][0] = 54; palette[10][1] = 36; palette[10][2] = 27;
    palette[11][0] = palette[11][1] = 63;
    palette[1][0] = palette[1][1] = palette[1][2] = 27;
    palette[2][0] = palette[2][1] = palette[2][2] = 36;
    palette[5][0] = 36; palette[5][1] = 18;
    palette[12][0] = palette[12][1] = palette[12][2] = 18;
    palette[13][0] = palette[13][1] = palette[13][2] = 45;
    palette[14][2] = 63;
    palette[15][0] = palette[15][1] = palette[15][2] = 63;
    for (unsigned t = 0; t < sizeof(types)/sizeof(types[0]); ++t) {
        int type = types[t], count = 0, reference_count = 0;
        assert(csb_v22_shared_creature_build(type, 2, 0, reference, capacity,
                                              &reference_count));
        assert(reference_count > 1000);
        for (int direction = 0; direction < 4; ++direction)
            for (int attack = 0; attack < 2; ++attack) {
                assert(csb_v22_shared_creature_build(type, direction, attack,
                    vertices, capacity, &count));
                assert(count > 1000 && count % 3 == 0);
                if (type == 4 || type == 16 || type == 17 || type == 22) {
                    const float unit = 0.9f/82;
                    const int hound_widths[] = {64, 109, 62, 109, 64};
                    const int hound_heights[] = {64, 64, 64, 64, 64};
                    const int ant_widths[] = {62, 56, 63, 56, 49};
                    const int ant_heights[] = {80, 74, 80, 74, 74};
                    const int muncher_widths[] = {41, 42, 46, 42, 48};
                    const int muncher_heights[] = {35, 35, 34, 35, 48};
                    const int viper_widths[] = {64, 62, 64, 62, 64};
                    const int viper_heights[] = {87, 90, 87, 90, 88};
                    const int *widths = type == 4 ? hound_widths :
                                        type == 16 ? ant_widths :
                                        type == 22 ? viper_widths : muncher_widths;
                    const int *heights = type == 4 ? hound_heights :
                                         type == 16 ? ant_heights :
                                         type == 22 ? viper_heights : muncher_heights;
                    const int floors[] = {8, 3, 6, 3, 0};
                    int pose = attack && direction == 2 ? 4 : direction;
                    float left = 0, right = 0, top = 0, bottom = 1;
                    for (int i = 0; i < count; ++i) {
                        left = fminf(left, vertices[i*8]);
                        right = fmaxf(right, vertices[i*8]);
                        top = fmaxf(top, vertices[i*8+1]);
                        bottom = fminf(bottom, vertices[i*8+1]);
                    }
                    assert(fabsf(right - left - unit * widths[pose]) < 0.0001f);
                    assert(fabsf(top - unit * heights[pose]) < 0.0001f);
                    if (type == 4) {
                        /* Only G599 samples the lower regions of the
                         * red and yellow tiles, below the glossy eyes. */
                        int plume = 0;
                        for (int i = 0; i < count; ++i) {
                            const float *v = vertices + i*8;
                            if (v[3] < 0.5f || v[4] >= 0.5f) continue;
                            if (pose != 4 || v[1] > 46*unit) assert(384*v[4] < 85);
                            if (384*v[4] >= 112) plume |= v[3] < 0.75f ? 1 : 2;
                        }
                        assert(plume == (pose == 4 ? 3 : 0));
                    }
                    if (type == 22) {
                        /* Only G657 uses the closed Tripo hull. */
                        assert(count == 3*(pose == 2 ? 7938 : pose == 0 ? 5216 : 5052));
                    }
                    int padding = type == 17 ? floors[pose] : type == 22 && (pose & 1) ? 4 : 0;
                    assert(fabsf(bottom - unit * padding) < 0.0001f);
                    assert(!csb_v22_shared_creature_build(type, direction, attack,
                        vertices, count*8u - 1u, &count));
                } else if (type == 14 && attack && direction == 2) {
                    assert(count == 24258 && reference_count == 23994);
                    assert(!csb_v22_shared_creature_build(type, direction, attack,
                        vertices, count*8u - 1u, &count));
                } else if (type == 15) {
                    int copies = !direction ? 4 : direction == 2 && attack ? 6 : 2;
                    assert(reference_count == 16296 + 2*180);
                    assert(count == 16296 + copies*180);
                } else if ((type == 1 || type == 3 || type == 8) && attack)
                    assert(count != reference_count);
                else
                    assert(count == reference_count);
                if (type == 0 || type == 13 || type == 14 || type == 15 || type == 23) {
                    /* G584..587, G623..634 and G661..664. Only the front can strike. */
                    const int scorpion[] = {70, 84, 84, 84, 83};
                    const int couatl[] = {96, 93, 96, 93, 90};
                    const int vexirk[] = {49, 49, 49, 49, 56};
                    const int worm[] = {58, 43, 59, 43, 67};
                    const int chaos[] = {96, 94, 97, 94, 95};
                    const int *heights = type == 13 ? couatl : type == 14 ? vexirk :
                                         type == 23 ? chaos : type == 0 ? scorpion : worm;
                    const int fitted = type == 0 || type == 13 || type == 23;
                    const int pose = direction == 2 && attack ? 4 : direction;
                    const float unit = type == 23 ? 0.99f/97 : type == 13 ? 0.99f/96 : 0.9f/82;
                    float top = 0, bottom = 1, left = 0, right = 0;
                    int near_tip = 0, far_tip = 0, fin = 0, snout = 0;
                    int high_wing = 0, low_wing = 0, tongue = 0, rear_head = 0;
                    int lip = 0, resting_white = 0;
                    int upper_fixed = 0, upper_finger = 0, lower_fixed = 0, lower_finger = 0;
                    unsigned planted = 0;
                    for (int i = 0; i < count; ++i) {
                        const float *v = vertices + i*8;
                        top = fmaxf(top, v[1]);
                        if (!fitted) continue;
                        if (type == 13 && direction == 2 && !attack) {
                            /* DUNVIEW.C G0219:1640, F0115:5313-5331.
                             * G623 banks the wings and extends the fork. */
                            float x = 32 + v[0]/unit, row = 96 - v[1]/unit;
                            high_wing += x > 60 && row < 12;
                            low_wing += x < 3 && row > 54 && row < 65;
                            tongue += x > 40 && row > 45 && row < 50 && v[2] > 43*unit;
                        }
                        if (type == 13 && direction == 2 && attack) {
                            /* In G626 the fork stops inside the lower lip.
                             * At this depth only the tongue and teeth remain. */
                            float row = 90 - v[1]/unit;
                            if (v[2] > 36*unit && row > 30) {
                                assert(row < 36);
                                ++tongue;
                            }
                        }
                        if (type == 13 && direction == 0) {
                            /* DUNVIEW.C G0219:1640, F0115:5356-5359.
                             * In G625 the raised wings clear the skull and
                             * both branches of the fin reach the floor. */
                            float x = 32 + v[0]/unit, row = 96 - v[1]/unit;
                            if (x > 19 && x < 44 && v[2] < -12*unit) assert(row >= 20);
                            rear_head += x > 14 && x < 25 && row >= 21 && row < 32 &&
                                        v[2] < -16*unit;
                            near_tip += row > 93 && x < 30;
                            far_tip += row > 93 && x > 43;
                        }
                        if (type == 23 && direction == 0) {
                            /* G663 reaches the left edge above the hem
                             * and the right edge at floor level. */
                            float x = 32 + v[0]/unit, row = 96 - v[1]/unit;
                            near_tip += x < 1 && row > 68 && row < 76;
                            far_tip += x > 63 && row > 86;
                        }
                        if (type == 23 && (direction & 1)) {
                            /* G662 exposes both crown points above the hood. */
                            float x = 32 + v[0]/unit, row = 94 - v[1]/unit;
                            near_tip += x >= 32 && x <= 38 && row < 9 && v[2] > 9*unit;
                            far_tip += x > 52 && row < 9;
                        }
                        if (type == 13 && (direction & 1)) {
                            float x = 55.5f + v[0]*111/0.98f, row = 93 - v[1]/unit;
                            near_tip += row < 4 && x < 46 && v[2] > 0;
                            far_tip += row < 4 && x >= 52 && v[2] < -5*unit;
                            fin += x > 18 && x < 27 && row > 50 && row < 56;
                            /* G624 reaches the right edge with a closed
                             * snout. The fork alone is too thin here. */
                            snout += x > 107 && row < 33 && fabsf(v[2]) > 4*unit;
                        }
                        bottom = fminf(bottom, v[1]);
                        left = fminf(left, v[0]);
                        right = fmaxf(right, v[0]);
                        assert(fabsf(v[2]) <= 0.4901f);
                        if (type == 0) {
                            if (direction == 2 && !attack) {
                                /* DUNVIEW.C G0219:1627, F0115:5313-5331.
                                 * In G584 the right claw rises over the left.
                                 * Check both pairs of tips in front of the legs. */
                                float x = 50 + v[0]*100/0.98f, row = 84 - v[1]/unit;
                                if (v[2] > 0.36f) {
                                    upper_fixed += x > 70 && x < 75 && row > 34 && row < 39;
                                    upper_finger += x > 69 && x < 76 && row > 40 && row < 44;
                                    lower_fixed += x > 24 && x < 27 && row > 51 && row < 55;
                                    lower_finger += x > 24 && x < 30 && row > 56 && row < 60;
                                }
                                /* Three planted feet on each side at distinct depths. */
                                if (row > 83.98f) {
                                    int foot = v[2] < -0.15f ? 0 : v[2] > 0.15f ? 2 : 1;
                                    if (x > 8 && x < 25) planted |= 1u << foot;
                                    if (x > 74 && x < 95) planted |= 1u << (foot+3);
                                }
                            } else if (direction == 2) {
                                /* F0115:5331-5343,5465-5466. The G587 strike
                                 * opens both claws vertically below the sting. */
                                float x = 55 + v[0]*110/0.98f, row = 83 - v[1]/unit;
                                if (v[2] > 0.36f) {
                                    upper_fixed += x > 27 && x < 34 && row > 30 && row < 37;
                                    upper_finger += x > 23 && x < 29 && row > 69 && row < 76;
                                    lower_fixed += x > 86 && x < 94 && row > 30 && row < 38;
                                    lower_finger += x > 87 && x < 94 && row > 69 && row < 77;
                                    near_tip += x > 71 && x < 78 && row > 23 && row < 29;
                                }
                                if (row > 82.98f) {
                                    int foot = v[2] < -0.4f ? 0 : v[2] < -0.15f ? 1 : 2;
                                    if (x > 17 && x < 28) planted |= 1u << foot;
                                    if (x > 90 && x < 100) planted |= 1u << (foot+3);
                                }
                            } else if (direction == 0) {
                                /* F0115:5330-5331,5356-5359. Both G586 claws
                                 * are behind the tail even if the group strikes. */
                                float x = 52 + v[0]*104/0.98f, row = 70 - v[1]/unit;
                                if (v[2] < -0.30f) {
                                    upper_fixed += x > 9 && x < 15 && row > 12 && row < 17;
                                    upper_finger += x > 10 && x < 16 && row > 17 && row < 20;
                                    lower_fixed += x > 82 && x < 89 && row > 20 && row < 26;
                                    lower_finger += x > 82 && x < 88 && row > 30 && row < 35;
                                }
                                if (row > 69.98f) {
                                    if (x > 2 && x < 9 && v[2] < -0.15f) planted |= 1;
                                    if (x > 30 && x < 40 && v[2] > 0.35f) planted |= 2;
                                    if (x > 61 && x < 68 && v[2] > 0.35f) planted |= 4;
                                    if (x > 92 && x < 99 && v[2] < -0.15f) planted |= 8;
                                }
                            } else if (direction & 1) {
                                /* In G585 both pincers open, with the higher one nearer. */
                                float x = 52.5f + v[0]*105/0.98f, row = 84 - v[1]/unit;
                                upper_fixed += x > 92 && row < 23 && v[2] > 0.2f;
                                upper_finger += x > 99 && row > 27 && row < 34 && v[2] > 0.2f;
                                lower_fixed += x > 98 && row >= 47 && row < 52 && v[2] < -0.2f;
                                lower_finger += x > 101 && row >= 54 && row < 60 && v[2] < -0.2f;
                            }
                            assert((int)(v[3]*4) == (int)(vertices[(i-i%3)*8+3]*4));
                            if (v[3] < 0.5f) {
                                /* No shell edge may cross a long run of
                                 * unrelated rows in the 384-texel strip. */
                                const float *next = vertices + 8*(i-i%3+(i+1)%3);
                                assert(fabsf(v[4] - next[4]) < 0.16f);
                            }
                            continue;
                        }
                        if (type == 13 && direction == 2 && !attack) {
                            /* The white teeth tuck behind the closed lips in
                             * G623. Keep all eye and tooth triangles intact. */
                            float row = 96 - v[1]/unit;
                            if (v[4] == 0.5f && v[3] == 0.125f) {
                                assert(row < 45 && v[2] < 39*unit);
                                ++resting_white;
                            }
                            if (v[3] < 0.25f && v[4]*384 >= 76 && v[4]*384 < 120) {
                                float x = 32 + v[0]/unit;
                                assert(fabsf(v[3]*576 - (72 + 6*(x-36.5f))) < 0.001f);
                                assert(fabsf(v[4]*384 - (96 + 8*(row-42.5f))) < 0.001f);
                                ++lip;
                                continue;
                            }
                        }
                        if (type == 13 && direction == 0 && v[4]*384 < 58) {
                            /* Only G625 maps the fin above the flat cyan swatch.
                             * The joined web reaches row 93 between both tips. */
                            float x = 32 + v[0]/unit, row = 96 - v[1]/unit;
                            assert(x > 26 && x < 47 && row > 78);
                            assert(fabsf(v[3]*576 - (504 + 6*(x-37))) < 0.001f);
                            assert(fabsf(v[4]*384 - (4 + 3*(96-row))) < 0.001f);
                            if (x > 36 && x < 39 && row >= 93 && row < 94.5f) ++fin;
                            continue;
                        }
                        if (type == 23 && (direction & 1) &&
                            v[3] >= 0.5f && v[4] >= 256.0f/384) {
                            /* G662 maps the near cloak into two continuous
                             * fold tiles. Each triangle stays in one tile. */
                            const float *first = vertices + (i-i%3)*8;
                            int tile = (int)(v[3]*576)/144;
                            assert(tile == 2 || tile == 3);
                            assert((int)(first[3]*576)/144 == tile);
                            assert(v[4] < 1 && first[4] >= 256.0f/384);
                            float column = 32 + v[0]/unit;
                            float row = 94 - v[1]/(0.99f/94);
                            float u = (v[3]*576 - tile*144)*64/144;
                            float t = (v[4]*384 - 256)*94/128;
                            assert(fabsf(u - fminf(63.75f, fmaxf(0.25f, column))) < 0.001f);
                            assert(fabsf(t - fminf(93.6f, fmaxf(0.4f, row))) < 0.001f);
                            continue;
                        }
                        /* No interpolation across the palette tiles. */
                        assert(v[3] == vertices[(i-i%3)*8+3]);
                        assert(v[4] == vertices[(i-i%3)*8+4]);
                    }
                    assert(fabsf(top - unit*heights[pose]) < 0.0001f);
                    if (type == 0 && direction == 2 && !attack) {
                        assert(upper_fixed > 35 && upper_finger > 95 &&
                               lower_fixed > 35 && lower_finger > 75);
                        assert(planted == 0x3f);
                    }
                    if (type == 0 && direction == 2 && attack) {
                        assert(upper_fixed > 75 && upper_finger > 95 &&
                               lower_fixed > 100 && lower_finger > 145);
                        assert(near_tip > 170 && planted == 0x3f);
                    }
                    if (type == 0 && direction == 0) {
                        assert(upper_fixed > 130 && upper_finger > 115 &&
                               lower_fixed > 70 && lower_finger > 140);
                        assert(planted == 0x0f);
                    }
                    if (type == 0 && (direction & 1))
                        assert(upper_fixed > 80 && upper_finger > 75 &&
                               lower_fixed > 80 && lower_finger > 100);
                    if (type == 13 && direction == 2) {
                        if (attack) assert(tongue > 220);
                        else {
                            assert(high_wing > 280 && low_wing > 120 && tongue > 75);
                            assert(lip == 336 && resting_white == 1440);
                        }
                        check_couatl_coil(vertices, count);
                    }
                    if (type == 13 && direction == 0) {
                        assert(rear_head > 4200 && near_tip > 35 && far_tip > 35 && fin > 0);
                        check_couatl_coil(vertices, count);
                    }
                    if (type == 23 && direction == 0) {
                        assert(count == 15900 && near_tip > 20 && far_tip > 40);
                        /* Check the mantle, frays and wisps after shearing. */
                        for (int j = 2640; j < 9120; j += 3)
                            check_face_normal(vertices + j*8);
                    }
                    if (type == 23 && direction == 2 && !attack) {
                        /* The dark red G661 bindings flare over both sleeves,
                         * then return towards the knees. */
                        int outer = 0, inner = 0;
                        assert(count == 15900);
                        for (int j = 12264; j < 13224; j += 3) {
                            const float *v = vertices + j*8;
                            check_face_normal(v);
                            if ((int)(4*v[3]) + 4*(int)(3*v[4]) != 7) continue;
                            float x = fabsf(v[0]/unit), row = 97 - v[1]/unit;
                            if (row > 45 && row < 61 && x > 13)
                                outer |= v[0] < 0 ? 1 : 2;
                            if (row > 70 && row < 83 && x < 12)
                                inner |= v[0] < 0 ? 1 : 2;
                        }
                        assert(inner == 3 && outer == 3);
                    }
                    if (type == 23 && direction == 2 && attack) {
                        /* The G664 sleeve used to fold through itself at
                         * the elbow. Check the sleeve, cuff and hand. */
                        assert(count == 15900);
                        for (int j = 9120; j < 9888; j += 3)
                            check_face_normal(vertices + j*8);
                        for (int j = 10656; j < 10848; j += 3)
                            check_face_normal(vertices + j*8);
                        for (int j = 11220; j < 11988; j += 3)
                            check_face_normal(vertices + j*8);
                    }
                    if (type == 23 && (direction & 1))
                        assert(near_tip > 130 && far_tip > 55);
                    if (type == 13 && (direction & 1))
                        assert(near_tip > 100 && far_tip > 100 && fin > 30 && snout > 450);
                    if (fitted) {
                        const int shadow[] = {0, 5, 9, 5, 5};
                        const int widths[] = {64, 64, 54, 64, 59};
                        float half = type == 0 ? 0.49f : type == 23 ? widths[pose]*unit*0.5f :
                                     direction & 1 ? 0.49f : 32*unit;
                        assert(fabsf(bottom - (type == 13 ? shadow[pose] : 0)*unit) < 0.0001f);
                        assert(fabsf(left + half) < 0.0001f && fabsf(right - half) < 0.0001f);
                        assert(!csb_v22_shared_creature_build(type, direction, attack,
                            vertices, count*8u - 1u, &count));
                    }
                    if ((direction != 2 && attack) || (fitted && direction == 1)) {
                        /* The viewport reflects a single profile. */
                        int rest = fitted && direction == 1 ? 3 : direction;
                        assert(csb_v22_shared_creature_build(type, rest, 0,
                            reference, capacity, &reference_count));
                        assert(reference_count == count);
                        assert(memcmp(vertices, reference, count*8u*sizeof(float)) == 0);
                        assert(csb_v22_shared_creature_build(type, 2, 0,
                            reference, capacity, &reference_count));
                    }
                }
                if (type == 2) {
                    const float unit = 0.9f/82;
                    float low = 1, high = 0;
                    unsigned bands = 0;
                    int elbow = 0, wrist = 0, heel = 0, fingertips = 0, raised_heel = 0;
                    int fingers = 0, knee = 0;
                    int rear_thumb = 0, rear_fingers = 0, rear_knee = 0, rear_shin = 0;
                    assert(count == 16038);
                    for (int i = 0; i < count; ++i) {
                        const float *v = vertices + i*8;
                        int band = giggler_band(v);
                        assert(band == giggler_band(vertices + (i-i%3)*8));
                        bands |= 1u << band;
                        assert(fabsf(v[0]) <= 24*unit + 0.0001f);
                        if (band < 2) {
                            elbow += v[0] < -7*unit && v[1] > 41*unit && v[2] > 12*unit;
                            wrist += v[0] > 12*unit && v[1] > 34*unit && v[2] < -12*unit;
                            fingertips += v[0] > 20*unit && v[1] > 35*unit && v[2] < -12*unit;
                            fingers += v[0] < -21.5f*unit && v[1] > 43*unit && v[2] > 17*unit;
                            rear_fingers += v[0] > 17*unit && v[1] < 28*unit && v[2] > 14*unit;
                            rear_thumb += v[0] > 7*unit && v[0] < 12*unit &&
                                          v[1] < 26*unit && v[2] > 13*unit;
                        } else if (band == 4 || band == 5) {
                            heel += v[0] < -17*unit && v[1] > 10*unit && v[1] < 20*unit;
                            raised_heel += v[0] < -20*unit && v[1] > 15*unit && v[1] < 25*unit;
                            knee += v[0] > 0 && v[1] > 21*unit;
                            rear_knee += v[0] < -4*unit && v[1] > 21*unit;
                            rear_shin += v[0] < -9.5f*unit && v[1] >= 6*unit && v[1] <= 15*unit;
                        }
                        low = fminf(low,v[1]);
                        high = fmaxf(high,v[1]);
                    }
                    assert(bands == (direction ? 0x7fu : 0x3fu));
                    if (direction & 1) {
                        assert(elbow > 100 && wrist > 500 && heel > 20);
                        assert(fingertips > 265 && raised_heel > 35);
                    }
                    if (direction == 2) assert(fingers > 10 && knee > 80);
                    if (direction == 0) {
                        assert(rear_thumb > 25 && rear_fingers > 60 && rear_knee > 500);
                        assert(rear_shin >= 50);
                    }
                    assert(low == 0 && fabsf(high-48*unit) < 0.0001f);
                    assert(!csb_v22_shared_creature_build(type, direction, attack,
                        vertices, count*8u - 1u, &count));
                    /* G591 is reflected by the viewport. The attack
                     * flag alone never changes G590, G591 or G592. */
                    assert(csb_v22_shared_creature_build(type, direction == 1 ? 3 : direction,
                        0, reference, capacity, &reference_count));
                    assert(count == reference_count && !memcmp(vertices, reference,
                        count*8u*sizeof(float)));
                    assert(csb_v22_shared_creature_build(type, 2, 0,
                        reference, capacity, &reference_count));
                }
                if (type == 6) {
                    const float unit = 0.9f/82;
                    float left = 0, right = 0, top = 0;
                    assert(count == 16242);
                    for (int i = 0; i < count; ++i) {
                        left = fminf(left, vertices[i*8]);
                        right = fmaxf(right, vertices[i*8]);
                        top = fmaxf(top, vertices[i*8+1]);
                    }
                    assert(fabsf(top - 60*unit) < 0.0001f);
                    assert(fabsf(left + right) < 0.0001f);
                    assert(fabsf(right - left - (attack ? 60 : 61)*unit) < 0.0001f);
                    if (attack && direction != 2) {
                        assert(csb_v22_shared_creature_build(type, 2, 1,
                            reference, capacity, &reference_count));
                        assert(!memcmp(vertices, reference, count*8u*sizeof(float)));
                        assert(csb_v22_shared_creature_build(type, 2, 0,
                            reference, capacity, &reference_count));
                    }
                }
                if (type == 11) {
                    const float unit = 0.99f/92;
                    const float half = (attack ? 32 : 26.5f)*unit;
                    float left = 0, right = 0, low = 1, high = 0;
                    unsigned bands = 0;
                    assert(count == 16368);
                    for (int i = 0; i < count; ++i) {
                        const float *v = vertices + i*8;
                        left = fminf(left, v[0]);
                        right = fmaxf(right, v[0]);
                        low = fminf(low, v[1]);
                        high = fmaxf(high, v[1]);
                        assert(fabsf(v[2]) < 0.45f);
                        assert((int)(v[4]*2) == attack);
                        bands |= 1u << (int)(4*v[3]);
                    }
                    /* Bands 0, 1 and 3 include an interpolated glow in band 2. */
                    assert(bands == 0xb && low == 0 && high <= 0.99f);
                    assert(fabsf(high - (attack ? 92 : 73)*unit) < 0.0001f);
                    assert(fabsf(left + half) < 0.0001f && fabsf(right - half) < 0.0001f);
                    assert(!csb_v22_shared_creature_build(type, direction, attack,
                        vertices, count*8u - 1u, &count));
                    if (attack) {
                        assert(csb_v22_shared_creature_build(type, 2, 1,
                            reference, capacity, &reference_count));
                        assert(!memcmp(vertices, reference, count*8u*sizeof(float)));
                        assert(csb_v22_shared_creature_build(type, 2, 0,
                            reference, capacity, &reference_count));
                    }
                }
                if (type == 20) {
                    const float unit = 0.9f/82;
                    const float half = attack ? 42.5f*unit : 0.49f;
                    float left = 0, right = 0, low = 1, high = 0;
                    int dark = 0;
                    float pool = 0;
                    assert(count == 16110);
                    for (int i = 0; i < count; ++i) {
                        const float *v = vertices + i*8;
                        left = fminf(left, v[0]);
                        right = fmaxf(right, v[0]);
                        low = fminf(low, v[1]);
                        high = fmaxf(high, v[1]);
                        if (attack && i < 1782) pool = fmaxf(pool, v[1]);
                        if (attack && i%3 == 0 && (i < 1782 || (i >= 8802 && i < 10542)))
                            check_face_normal(v);
                        assert(fabsf(v[2]) < (attack ? 0.48f : 0.29f));
                        assert((int)(v[3]*4) == (int)(vertices[(i-i%3)*8+3]*4));
                        if (v[3] > 0.75f && v[4] > 0.5f) {
                            assert(v[1] > 12*unit && v[1] < 22*unit);
                            ++dark;
                        }
                    }
                    /* G652. The five jets above the wash must remain
                     * visible past the middle of the 80-row surge. */
                    if (attack) assert(pool > 43*unit && pool < 46*unit);
                    assert(dark == (attack ? 480 : 0));
                    assert(low == 0 && fabsf(high-(attack ? 80 : 26)*unit) < 0.0001f);
                    assert(fabsf(left + half) < 0.0001f && fabsf(right - half) < 0.0001f);
                    assert(!csb_v22_shared_creature_build(type, direction, attack,
                        vertices, count*8u - 1u, &count));
                    if (attack) {
                        assert(csb_v22_shared_creature_build(type, 2, 1,
                            reference, capacity, &reference_count));
                        assert(!memcmp(vertices, reference, count*8u*sizeof(float)));
                        assert(csb_v22_shared_creature_build(type, 2, 0,
                            reference, capacity, &reference_count));
                    }
                }
                if (type == 26) {
                    const float unit = 0.9f/82;
                    float left = 0, right = 0, low = 1, high = 0;
                    unsigned bands = 0;
                    assert(count == 23274 && !memcmp(vertices, reference,
                        count*8u*sizeof(float)));
                    for (int i = 0; i < count; ++i) {
                        const float *v = vertices + i*8;
                        const float *first = vertices + (i-i%3)*8;
                        int band = 4*(int)(2*v[4]) + (int)(4*v[3]);
                        assert(band == 4*(int)(2*first[4]) + (int)(4*first[3]));
                        bands |= 1u << band;
                        left = fminf(left, v[0]);
                        right = fmaxf(right, v[0]);
                        low = fminf(low, v[1]);
                        high = fmaxf(high, v[1]);
                    }
                    if (direction == 2 && !attack) {
                        check_grey_lord_motion(vertices,reference,count);
                        for (int i=11856; i<13794; i+=3) check_face_normal(vertices+i*8);
                        for (int i=17946; i<18666; i+=3) check_face_normal(vertices+i*8);
                    }
                    assert(bands == 0xff && low == 0 && fabsf(high-90*unit) < 0.0001f);
                    assert(left < -31.5f*unit && right > 31.5f*unit);
                    assert(left >= -32*unit && right <= 32*unit);
                    assert(!csb_v22_shared_creature_build(type, direction, attack,
                        vertices, count*8u - 1u, &count));
                } else if ((type == 1 || type == 3 || type == 6 || type == 8 ||
                            type == 11 || type == 20) && !attack)
                    assert(memcmp(vertices, reference, (size_t)count * 8u * sizeof(float)) == 0);
                else if (count == reference_count && (direction != 2 || (attack && type != 2)))
                    assert(memcmp(vertices, reference, (size_t)count * 8u * sizeof(float)));
                for (int i = 0; i < count; ++i) {
                    const float *v = vertices + i*8;
                    const float *front = reference + i*8;
                    if (!attack && type != 0 && type != 1 && type != 2 && type != 3 &&
                        type != 4 && type != 6 && type != 8 && type != 11 &&
                        type != 13 && type != 16 && type != 17 && type != 20 &&
                        type != 21 && !(type == 14 && (direction & 1)) &&
                        !(type == 15 && direction != 2) &&
                        type != 22 && type != 23 && type != 24 && type != 26) {
                        /* +Z is model forward. Delta 3 means the creature
                         * faces the viewer's right, delta 1 the left. */
                        float x = direction == 0 ? -front[0] :
                                  direction == 1 ? -front[2] :
                                  direction == 2 ? front[0] : front[2];
                        float z = direction == 0 ? -front[2] :
                                  direction == 1 ? front[0] :
                                  direction == 2 ? front[2] : -front[0];
                        if (type == 14 && direction == 0 &&
                            (i < 480 || (i >= 21066 && i < 21354))) {
                            /* Only G627 moves light_eyes and dark_iris from
                             * their G629 locations in the shared index stream. */
                            const float unit = 0.9f/82;
                            float row = 49 - front[1]/unit;
                            assert(row > 8 && row < 12 && fabsf(front[0]) < 5*unit);
                            assert(fabsf(v[2] - z - 0.36f*unit) < 0.0001f);
                            assert((int)(4*front[3]) == (i < 480 ? 1 : 2));
                            assert(v[3] == front[3] && v[4] == front[4]);
                        } else {
                            assert(fabsf(v[0] - x) < 0.0001f);
                            assert(fabsf(v[2] - z) < 0.0001f);
                        }
                    }
                    if (type == 15 && (direction & 1) && (int)(4*v[3]) == 2)
                        assert(v[4]*384 < 232); /* clearance above the coil strip */
                    for (int c = 0; c < 8; ++c) assert(isfinite(v[c]));
                    assert(v[1] >= -0.0001f && v[1] <= 1.10f);
                    assert(v[3] > 0 && v[3] < 1 && v[4] > 0 && v[4] < 1);
                    float length = v[5]*v[5]+v[6]*v[6]+v[7]*v[7];
                    assert(fabsf(length - 1) < 0.01f);
                }
            }
        assert(!csb_v22_shared_creature_build(type, 4, 0, vertices, capacity, &count));
        if (type == 14) {
            /* F0115:5321-5324,5529. One G628 profile turns either
             * way before the attack flag can select G630. */
            const float unit = 0.9f/82;
            assert(csb_v22_shared_creature_build(14, 3, 0,
                reference, capacity, &reference_count));
            for (int delta = 1; delta <= 3; delta += 2)
                for (int attack = 0; attack < 2; ++attack) {
                    assert(csb_v22_shared_creature_build(14, delta, attack,
                        vertices, capacity, &count));
                    assert(count == 23994 && count == reference_count);
                    int hem = 0, cuff = 0;
                    for (int i = 0; i < count; ++i) {
                        const float *v = vertices + i*8, *right = reference + i*8;
                        float sign = delta == 1 ? -1 : 1;
                        float x = sign*v[0], row = 49 - v[1]/unit;
                        assert(x == right[0] && sign*v[2] == right[2] && v[1] == right[1]);
                        assert(v[3] == right[3] && v[4] == right[4]);
                        assert(v[5]*sign == right[5] && v[6] == right[6] && v[7]*sign == right[7]);
                        if (row < 18) assert(x > -11*unit && x < 12*unit);
                        hem += x < -14*unit && row > 42 && row < 46;
                        cuff += x > 13*unit && row > 24 && row < 33 && v[3] < 0.25f;
                    }
                    assert(hem && cuff);
                }
        }
        if (type == 15) {
            /* F0115:5321-5324,5529 selects one G632 pose for both
             * profiles, reflected in the viewport at delta 1. */
            assert(csb_v22_shared_creature_build(15, 3, 0,
                reference, capacity, &reference_count));
            assert(reference_count == 16296 + 2*180);
            assert(!csb_v22_shared_creature_build(15, 3, 0, vertices,
                16296u*8u, &count));
            for (int delta = 1; delta <= 3; delta += 2)
                for (int attack = 0; attack < 2; ++attack) {
                    assert(csb_v22_shared_creature_build(15, delta, attack,
                        vertices, capacity, &count));
                    assert(count == reference_count &&
                        !memcmp(vertices, reference, count*8u*sizeof(float)));
                }
            int tip = 0, arch = 0, teeth = 0;
            for (int i = 0; i < count; ++i) {
                const float *v = vertices + i*8;
                int tile = (int)(4*v[3]);
                if (tile == 1 && v[4] < 0.5f) {
                    assert(v[0] < -0.5f && v[1] > 0.35f);
                    if (i%3 == 0) check_face_normal(v);
                    ++tip;
                }
                arch += tile == 0 && fabsf(v[0]) < 0.12f && v[1] > 0.39f;
                teeth += tile == 3 && v[0] > 0.55f;
            }
            assert(tip == 3*180 && arch && teeth);

            /* G633 keeps the red tips on the near loop and two shell
             * points above the jaw. All 18 folds stay right side out. */
            assert(csb_v22_shared_creature_build(15, 0, 0,
                vertices, capacity, &count));
            assert(count == 16296 + 4*180);
            assert(!csb_v22_shared_creature_build(15, 0, 0, reference,
                count*8u - 1u, &reference_count));
            tip = 0;
            int horns = 0;
            const float unit = 0.9f/82;
            for (int i = 0; i < count; ++i) {
                const float *v = vertices + i*8;
                int tile = (int)(4*v[3]);
                if (tile == 1 && v[4] < 0.5f) {
                    assert(v[1] > 16*unit && v[1] < 29*unit && v[2] > 46*unit);
                    ++tip;
                }
                if (tile == 2 && v[4]*384 > 232) {
                    assert(fabsf(v[4] - vertices[(i-i%3)*8+4])*384 < 35);
                    if (v[1] > 57*unit) {
                        assert(v[2] < -32*unit);
                        horns |= v[0] < -14*unit ? 1 : v[0] > 9*unit ? 2 : 0;
                    }
                }
                if (i%3 == 0 && (i < 7176 || i >= 16296)) check_face_normal(v);
            }
            assert(tip == 3*180 && horns == 3);

            /* G631 puts the fork on the far right. G634 raises it
             * over the center of the open jaw and splits the hooks. */
            for (int attack = 0; attack < 2; ++attack) {
                assert(csb_v22_shared_creature_build(15, 2, attack,
                    vertices, capacity, &count));
                assert(!csb_v22_shared_creature_build(15, 2, attack, reference,
                    count*8u - 1u, &reference_count));
                tip = teeth = 0;
                for (int i = 0; i < count; ++i) {
                    const float *v = vertices + i*8;
                    int tile = (int)(4*v[3]);
                    if (tile == 1 && v[4] < 0.5f) {
                        if (attack) assert(fabsf(v[0]) < 7*unit && v[1] > 53*unit);
                        else assert(v[0] > 19*unit && v[1] > 45*unit);
                        assert(v[2] < -32*unit);
                        ++tip;
                    }
                    if (tile == 2 && v[4]*384 > 232)
                        assert(fabsf(v[4] - vertices[(i-i%3)*8+4])*384 < 35);
                    if (tile == 3) {
                        if (attack) assert(v[1] > 12*unit && v[1] < 39*unit && v[2] > 38*unit);
                        else assert(v[1] < 27*unit && v[2] > 26*unit);
                        ++teeth;
                    }
                    if (i >= 16296 + 4*180) {
                        assert(attack && tile == 1 && v[4] > 0.5f);
                        assert(fabsf(v[0]) > 14*unit && v[1] < 17*unit && v[2] > 30*unit);
                    }
                    if (i%3 == 0 && (i < 7176 || i >= 16296)) check_face_normal(v);
                }
                assert(tip == 3*180 && teeth);
            }
        }
        if (type == 24) {
            /* F0115:5242,5321,5529. One centred dragon. Both sides
             * share G666, and only the front can select G668. */
            const float unit = 0.98f/120;
            for (int delta = 0; delta < 4; ++delta)
                for (int attack = 0; attack < 2; ++attack) {
                    const int side = delta & 1;
                    const float half = unit*(delta == 0 ? 115 :
                        delta == 2 && attack ? 120 : 118)/2;
                    const float width = side ? 0.49f : half;
                    const float depth = side ? half : 0.49f;
                    float left = 0, right = 0, low = 1, high = 0, front = 0, back = 0;
                    float eye_u0 = 1, eye_u1 = 0, eye_v0 = 1, eye_v1 = 0;
                    assert(csb_v22_shared_creature_build(24, delta, attack,
                        vertices, capacity, &count));
                    assert(count == 22764);
                    check_dragon_motion(vertices, reference, count, delta, attack);
                    if (delta == 2) {
                        /* Check the twelve upper teeth and each palm
                         * followed by three digits with distinct claws. */
                        for (int j = 11898; j < 12828; j += 3)
                            check_face_normal(vertices + j*8);
                        if (!attack) {
                            /* G665. The old horn extended 30 samples to
                             * the left. Keep the new seven folds over
                             * the cheek and the long fangs on the gum. */
                            for (int j = 8760; j < 9870; j += 3) {
                                check_face_normal(vertices + j*8);
                                for (int k = 0; k < 3; ++k)
                                    assert(vertices[8*(j+k)] > -25*unit);
                            }
                            for (int j = 11898; j < 12078; ++j) {
                                assert(vertices[8*j] > -2*unit);
                                assert(vertices[8*j+1] > 18*unit);
                            }
                        }
                        for (int foot = 19248; foot < 21120; foot += 936) {
                            for (int j = 0; j < 936; j += 3) {
                                const float *v = vertices + (foot+j)*8;
                                int claw = j >= 108 && (j-108)%276 >= 180;
                                assert((int)(4*v[3]) == claw);
                                check_face_normal(v);
                            }
                        }
                    }
                    if (delta == 2 && attack) {
                        /* The G668 tongue and tail are closed Bob parts.
                         * The mouth must use its grey strip above the
                         * dark throat and below the rest pose sample. */
                        for (int j = 0; j < 528; j += 3) {
                            check_face_normal(vertices + j*8);
                            assert(vertices[j*8+4] > 0.51f && vertices[j*8+4] < 0.74f);
                        }
                        for (int j = 21120; j < count; j += 3)
                            check_face_normal(vertices + j*8);
                    }
                    if (delta != 2) {
                        assert(csb_v22_shared_creature_build(24, side ? 3 : 0, 0,
                            reference, capacity, &reference_count));
                        assert(count == reference_count &&
                               !memcmp(vertices, reference, count*8u*sizeof(float)));
                    }
                    int crest = 0, nape = 0;
                    for (int i = 0; i < count; ++i) {
                        const float *v = vertices + i*8;
                        left = fminf(left, v[0]);
                        right = fmaxf(right, v[0]);
                        low = fminf(low, v[1]);
                        high = fmaxf(high, v[1]);
                        back = fminf(back, v[2]);
                        front = fmaxf(front, v[2]);
                        if ((int)(4*v[3]) == 3) {
                            eye_u0 = fminf(eye_u0, v[3]);
                            eye_u1 = fmaxf(eye_u1, v[3]);
                            eye_v0 = fminf(eye_v0, v[4]);
                            eye_v1 = fmaxf(eye_v1, v[4]);
                        }
                        if (delta == 2 && !attack) {
                            /* G665. Keep the 500-triangle rib cage behind
                             * the shoulder shields. The neck spans the
                             * high spine and enters the turned skull. */
                            float depth = 72 + v[2]*(144/0.98f);
                            if (i >= 528 && i < 2028) {
                                assert(depth < 100 && v[1] > 25*unit);
                                if (i%3 == 0) check_face_normal(v);
                            }
                            if (i >= 5958 && i < 6864) {
                                assert(depth > 49 && depth < 125);
                                crest += v[1] > 86*unit && depth < 80;
                                nape += v[1] < 52*unit && depth > 120;
                                if (i%3 == 0) check_face_normal(v);
                            }
                            if (fabsf(v[0]) < 15*unit && v[1] > 65*unit)
                                assert(depth < 113);
                        }
                        if (side && (int)(4*v[3]) == 3) {
                            /* G666 marks the visible eye in columns
                             * 99..108 at rows 26..29 of the 144x94 frame. */
                            float x = 72 + v[0]*(144/0.98f);
                            float row = 94 - v[1]/unit;
                            assert(x > 98 && x < 110 && row > 24 && row < 32);
                        }
                        if (delta == 0 && i >= 21120 && i%3 == 0)
                            check_face_normal(v);
                        if (side && i >= 21120) {
                            if (i%3 == 0) check_face_normal(v);
                            /* The tip ends over the haunch, not the shoulder. */
                            if (v[1] > 93*unit) {
                                float x = 72 + v[0]*(144/0.98f);
                                assert(x > 43 && x < 49);
                            }
                        }
                    }
                    if (delta == 2 && !attack) assert(crest && nape);
                    assert(eye_u1-eye_u0 > 0.20f && eye_v1-eye_v0 > 0.85f);
                    assert(fabsf(left + width) < 0.0001f && fabsf(right - width) < 0.0001f);
                    assert(fabsf(back + depth) < 0.0001f && fabsf(front - depth) < 0.0001f);
                    assert(low == 0 && fabsf(high-(delta ? 94 : 93)*unit) < 0.0001f);
                    assert(!csb_v22_shared_creature_build(24, delta, attack,
                        vertices, count*8u-1u, &count));
                }
        }
        if (type == 21) {
            /* F0115:5321,5529 selects G654 even during an attack.
             * The viewport reflects this same pose for delta 1. */
            assert(csb_v22_shared_creature_build(21, 3, 0,
                reference, capacity, &reference_count));
            assert(reference_count == 15600);
            for (int delta = 1; delta <= 3; delta += 2)
                for (int attack = 0; attack < 2; ++attack) {
                    assert(csb_v22_shared_creature_build(21, delta, attack,
                        vertices, capacity, &count));
                    assert(count == reference_count &&
                        !memcmp(vertices, reference, count*8u*sizeof(float)));
                }
            int near_knee = 0, far_knee = 0, planted = 0, lifted = 0;
            for (int i = 0; i < count; ++i) {
                const float *v = vertices + i*8;
                assert(fabsf(v[0]) < 0.49f && fabsf(v[2]) < 0.49f);
                assert(v[1] >= 0 && v[1] <= 81*(0.9f/82));
                near_knee += v[1] > 0.86f && v[0] < -0.08f;
                far_knee += v[1] > 0.88f && v[0] > 0.18f;
                if ((int)(4*v[3]) == 1) {
                    planted += v[0] < -0.48f && v[1] < 0.01f;
                    lifted += v[0] > 0.48f && v[1] > 0.18f;
                }
            }
            assert(near_knee && far_knee && planted && lifted);
            assert(!csb_v22_shared_creature_build(21, 3, 0,
                vertices, count*8u-1u, &count));

            /* G653 and G655 both lift the foot on the viewer's left.
             * The far stance must therefore change before rotating,
             * rather than mirroring the planted foot with the body. */
            for (int delta = 0; delta <= 2; delta += 2) {
                assert(csb_v22_shared_creature_build(21, delta, 0,
                    vertices, capacity, &count));
                assert(count == 15600);
                float left = 0, right = 0, grounded = 1, raised = 1, top = 0;
                for (int i = 0; i < count; ++i) {
                    const float *v = vertices + i*8;
                    assert(fabsf(v[0]) < 0.49f && fabsf(v[2]) < 0.49f);
                    left = fminf(left, v[0]);
                    right = fmaxf(right, v[0]);
                    top = fmaxf(top, v[1]);
                    if ((int)(4*v[3]) == 1) {
                        if (v[0] > 0) grounded = fminf(grounded, v[1]);
                        if (v[0] < 0) raised = fminf(raised, v[1]);
                    }
                }
                assert(left < -0.48f && right > 0.48f);
                assert(grounded == 0 && raised > 0.1f && raised < 0.12f);
                assert(fabsf(top - 77*(0.9f/82)) < 0.0001f);
            }

            /* F0115:5330-5346. The attack bit cannot replace the
             * rear G655. Only the open jaws in G656 face forward. */
            assert(csb_v22_shared_creature_build(21, 0, 0,
                reference, capacity, &reference_count));
            assert(csb_v22_shared_creature_build(21, 0, 1,
                vertices, capacity, &count));
            assert(count == reference_count &&
                !memcmp(vertices, reference, count*8u*sizeof(float)));
            assert(csb_v22_shared_creature_build(21, 2, 1,
                vertices, capacity, &count));
            assert(count == 15600);
            int high_left = 0, high_right = 0, needle = 0;
            float left = 0, right = 0, bottom = 1, top = 0;
            for (int i = 0; i < count; ++i) {
                const float *v = vertices + i*8;
                assert(fabsf(v[0]) < 0.49f && fabsf(v[2]) < 0.49f);
                left = fminf(left, v[0]);
                right = fmaxf(right, v[0]);
                bottom = fminf(bottom, v[1]);
                top = fmaxf(top, v[1]);
                if (v[1] > 69*(0.9f/82) && fabsf(v[0]) < 0.31f) {
                    high_left += v[0] < 0;
                    high_right += v[0] > 0;
                }
                needle += fabsf(v[0]) < 0.02f && v[1] < 0.18f && v[2] > 0.30f;
            }
            assert(left < -0.48f && right > 0.48f && high_left && high_right && needle);
            assert(bottom == 0 && fabsf(top - 77*(0.9f/82)) < 0.0001f);
        }
        if (type == 16) {
            /* DUNVIEW.C F0115:5321-5328,5465-5468 selects G636 before
             * attack. The viewport reflects the same mesh at delta one. */
            assert(csb_v22_shared_creature_build(type, 3, 0,
                reference, capacity, &reference_count));
            for (int direction = 1; direction <= 3; direction += 2)
                for (int attack = 0; attack < 2; ++attack) {
                    assert(csb_v22_shared_creature_build(type, direction, attack,
                        vertices, capacity, &count));
                    assert(count == reference_count &&
                        !memcmp(vertices, reference, count*8u*sizeof(float)));
                }
            const float unit = 0.9f/82;
            int near_tip = 0, far_tip = 0;
            float heel = 1, ground = 1;
            for (int i = 0; i < reference_count; ++i) {
                const float *v = reference + i*8;
                if (v[1] > 72*unit && v[0] < 13*unit) {
                    near_tip += v[2] > 5*unit;
                    far_tip += v[2] < -9*unit && v[0] > 6*unit;
                }
                if (v[0] < -10*unit) heel = fminf(heel, v[1]);
                if (v[0] > 0) ground = fminf(ground, v[1]);
                assert(fabsf(v[2]) <= 17*unit + 0.00001f);
            }
            assert(near_tip && far_tip);
            assert(heel > 2*unit && heel < 3*unit && ground == 0);
        }
        if (type == 4 || type == 17) {
            /* DUNVIEW.C F0115:5321-5346 selects G598 or G641 at
             * delta zero even when the attack flag is set. */
            assert(csb_v22_shared_creature_build(type, 0, 0, reference, capacity, &reference_count));
            assert(csb_v22_shared_creature_build(type, 0, 1, vertices, capacity, &count));
            assert(count == reference_count && !memcmp(vertices, reference,
                count*8u*sizeof(float)));
            float near_z = 0, far_z = 0;
            for (int i = 0; i < count; ++i) {
                const float *v = vertices + i*8;
                /* Only the Hellhound exposes ivory in this view. */
                if (type == 17) assert(v[4] < 0.5f);
                near_z = fmaxf(near_z, v[2]);
                far_z = fminf(far_z, v[2]);
            }
            const float depth = type == 4 ? 82 : 25;
            assert(fabsf(near_z - far_z - depth*0.9f/82) < 0.0001f);
        }
        if (type == 1 || type == 3 || type == 8 || type == 11 || type == 14 || type == 20) {
            float front_height = 0, attack_height = 0;
            assert(csb_v22_shared_creature_build(type, 2, 0, reference, capacity, &count));
            for (int i = 0; i < count; ++i)
                front_height = fmaxf(front_height, reference[i*8+1]);
            assert(csb_v22_shared_creature_build(type, 2, 1, vertices, capacity, &count));
            for (int i = 0; i < count; ++i)
                attack_height = fmaxf(attack_height, vertices[i*8+1]);
            float ratio = attack_height / front_height;
            float expected = type == 1 ? 67.0f/64.0f : type == 3 ? 1.0f :
                             type == 8 ? 0.99f/(13.0f*0.9f/82.0f) :
                             type == 11 ? 92.0f/73.0f :
                             type == 14 ? 56.0f/49.0f : 80.0f/26.0f;
            if (type == 1 || type == 3) {
                /* G588/589 and G594/595 have no direction variants.
                 * The viewport performs explicit mirroring. */
                const int rows = type == 3 ? 3 : 2;
                for (int pose = 0; pose < 2; ++pose) {
                    assert(csb_v22_shared_creature_build(type, 2, pose,
                        reference, capacity, &reference_count));
                    float left = 0, right = 0, top = 0, bottom = 1;
                    unsigned mask = 0;
                    for (int i = 0; i < reference_count; ++i) {
                        const float *v = reference + i*8;
                        left = fminf(left, v[0]);
                        right = fmaxf(right, v[0]);
                        bottom = fminf(bottom, v[1]);
                        top = fmaxf(top, v[1]);
                        mask |= 1u << ((int)(4*v[3]) + 4*(int)(rows*v[4]));
                    }
                    if (type == 3) {
                        /* The brown far wing is absent from G595 and
                         * its bottom row is clear. Check the set 2 lift. */
                        assert(mask == (pose ? 0x7ffu : 0xfffu));
                        assert(fabsf(bottom - pose*0.9f/82) < 0.0001f);
                        assert(fabsf(top - 61*0.9f/82) < 0.0001f);
                        assert(fabsf(right - left - (64 - pose)*0.9f/82) < 0.0001f);
                        assert(top + 0.26f < 1);
                    } else {
                        assert(mask == 0xff && bottom == 0);
                        assert(fabsf(top - (pose ? 67 : 64)*0.9f/82) < 0.0001f);
                        assert(fabsf(right - left - (pose ? 64 : 53)*0.9f/82) < 0.0001f);
                    }
                    for (int dir = 0; dir < 4; ++dir) {
                        assert(!csb_v22_shared_creature_build(type, dir, pose,
                            vertices, (size_t)reference_count*8u - 1u, &count));
                        assert(csb_v22_shared_creature_build(type, dir, pose,
                            vertices, capacity, &count));
                        assert(count == reference_count);
                        assert(memcmp(vertices, reference, (size_t)count*8u*sizeof(float)) == 0);
                    }
                }
            } else if (type == 8) {
                /* G607 is a sparse 64x13 field of lights, independent
                 * of the geometry and pose deformation of DM1 C08. */
                assert(fabsf(front_height - 13.0f*0.9f/82.0f) < 0.0001f);
                /* G608 leaves a small gap below the y=1 ceiling. */
                assert(fabsf(attack_height - 0.99f) < 0.0001f);
                int bright = 0, dim = 0;
                float left = 0, right = 0, bottom = front_height;
                for (int i = 0; i < reference_count; ++i) {
                    const float *v = reference + i*8;
                    left = fminf(left, v[0]);
                    right = fmaxf(right, v[0]);
                    bottom = fminf(bottom, v[1]);
                    bright += v[3] == 0.375f;
                    dim += v[3] == 0.125f;
                }
                /* Both outer columns and the bottom row of G607 are clear. */
                assert(fabsf(bottom - 0.9f/82.0f) < 0.0001f);
                assert(fabsf(right - left - 62.0f*0.9f/82.0f) < 0.0001f);
                assert(bright + dim == reference_count && dim > 0 && bright > dim);
                assert(!csb_v22_shared_creature_build(type, 2, 0, reference,
                    (size_t)reference_count*8u - 1u, &count));
                /* G608 uses F, 0, 8, B and C. D belongs only to G607. */
                unsigned mask = 0, eyes = 0;
                const float unit = 0.9f/82;
                float veil_back = 0, veil_front = 0, crest = 0, floor = 1;
                left = right = 0;
                for (int i = 0; i < count; ++i) {
                    const float *v = vertices + i*8;
                    int slot = (int)(4*v[3]) + 4*(int)(2*v[4]);
                    left = fminf(left, v[0]);
                    right = fmaxf(right, v[0]);
                    mask |= 1u << slot;
                    if (slot == 1) floor = fminf(floor, v[1]);
                    if (slot == 3) {
                        veil_back = fminf(veil_back, v[2]);
                        veil_front = fmaxf(veil_front, v[2]);
                        crest = fmaxf(crest, v[1]);
                    }
                    if (slot == 4) {
                        /* The upper eyes end at row 23. The lower pair
                         * starts at row 28, on either side of the rift. */
                        int row = v[1] > 67*0.99f/93 ? 0 : 2;
                        assert(fabsf(v[0]) > 2*unit);
                        eyes |= 1u << (row + (v[0] > 0));
                    }
                }
                assert(fabsf(right - left - 64*unit) < 0.0001f);
                assert(mask == 0x3eu && eyes == 15u);
                assert(fabsf(crest - attack_height) < 0.0001f && fabsf(floor) < 0.0001f);
                assert(veil_back < -10*unit && veil_front > 5*unit);
                assert(!csb_v22_shared_creature_build(type, 2, 1, reference,
                    (size_t)count*8u - 1u, &reference_count));
                for (int direction = 0; direction < 4; ++direction) {
                    assert(csb_v22_shared_creature_build(type, direction, 1,
                        reference, capacity, &reference_count));
                    assert(count == reference_count);
                    assert(memcmp(vertices, reference, (size_t)count*8u*sizeof(float)) == 0);
                }
            } else {
                /* The shared model's attack pose can also change its height.
                 * Account for that deformation before checking CSB's scale. */
                DM1ModernCreatureMesh *mesh = malloc(sizeof(*mesh));
                float native_height[2] = {0, 0};
                assert(mesh);
                for (int pose = 0; pose < 2; ++pose) {
                    assert(dm1_modern_creature_mesh_build_pose(type, 0, (float)pose, mesh));
                    for (unsigned i = 0; i < mesh->vertexCount; ++i)
                        native_height[pose] = fmaxf(native_height[pose], mesh->vertices[i].y);
                }
                if (type == 14) {
                    /* G627 -> G630. Compare the two CSB packets to
                     * the authored Bob parts in the shared index stream. */
                    int eyes = 0, hands = 0, sparks = 0;
                    float left = 0, right = 0, arc_left = 0, arc_right = 0;
                    float arc_bottom = 1, arc_near = 0, arc_far = 1;
                    const float unit = 0.9f/82;
                    assert(mesh->indexCount == (unsigned)reference_count);
                    /* All shared points before light_cast retain their
                     * order. The CSB discharge has its own topology. */
                    for (int i = 0; i < count; ++i) {
                        const float *v = vertices + i*8;
                        if (i >= 22938) {
                            assert((int)(v[3] * 4) == 3);
                            assert(v[1] <= 56*unit + 0.0001f);
                            arc_bottom = fminf(arc_bottom, v[1]);
                            arc_near = fmaxf(arc_near, v[2]);
                            arc_far = fminf(arc_far, v[2]);
                            arc_left = fminf(arc_left, v[0]);
                            arc_right = fmaxf(arc_right, v[0]);
                            ++sparks;
                            continue;
                        }
                        unsigned index = mesh->indices[i];
                        assert(index < 3863);
                        unsigned slot = mesh->vertices[index].material;
                        int rest = (int)(reference[i*8+3] * 4);
                        int cast = (int)(vertices[i*8+3] * 4);
                        /* Only the appended G630 sparks use the emissive
                         * fourth atlas band during a cast. */
                        assert(cast != 3);
                        if (slot == 0) {
                            /* Only robe and overlap cross the belt rows.
                             * No rear triangle may span the front knot. */
                            float v = index >= 1693 && index < 2335 ?
                                      mesh->vertices[index].v / 2.7f : 1.0f;
                            float expected_v = (1.5f + 381*v) / 384;
                            int next = i - i%3 + (i+1)%3;
                            assert(rest == 0 && cast == 0);
                            assert(fabsf(vertices[i*8+4] - expected_v) < 0.0001f);
                            assert(fabsf(reference[i*8+4] - expected_v) < 0.0001f);
                            assert(vertices[i*8+3] == reference[i*8+3]);
                            assert(fabsf(vertices[i*8+3] - vertices[next*8+3]) < 0.125f);
                        }
                        if (index < 84) {
                            assert(slot == 3 && rest == 1 && cast == 1);
                            ++eyes;
                        } else if (slot == 1) {
                            assert(rest == 2 && cast == 1);
                            left = fminf(left, v[0]);
                            right = fmaxf(right, v[0]);
                            ++hands;
                        }
                    }
                    for (int i = 22938; i < reference_count; ++i)
                        assert((int)(reference[i*8+3] * 4) == 3);
                    assert(eyes && hands && sparks == 440*3);
                    assert(fabsf(left + 22*unit) < 0.0001f);
                    assert(fabsf(right - 24*unit) < 0.0001f);
                    assert(fabsf(arc_left + 32*unit) < 0.0001f);
                    assert(fabsf(arc_right - 32*unit) < 0.0001f);
                    /* G630 has a lone spark on row 20. The branches
                     * spread behind the palms and clear the fingertips. */
                    assert(fabsf(arc_bottom - 35*unit) < 0.0001f);
                    assert(fabsf(arc_near - 17*unit) < 0.0001f);
                    assert(fabsf(arc_far - 3*unit) < 0.0001f);
                    /* Fit a copy as the viewport does for a packed
                     * group. Keep the hood, texture and height intact. */
                    memcpy(reference, vertices, count*8u*sizeof(float));
                    csb_v22_vexirk_fit_cast(reference, count);
                    left = right = 0;
                    for (int i = 0; i < count; ++i) {
                        const float *v = vertices + i*8, *q = reference + i*8;
                        left = fminf(left, q[0]);
                        right = fmaxf(right, q[0]);
                        if (fabsf(v[0]) <= 9*unit)
                            assert(!memcmp(q, v, 8*sizeof(float)));
                        assert(!memcmp(q+1, v+1, 4*sizeof(float)));
                        assert(fabsf(q[2]) < 0.24f);
                        float n = q[5]*q[5] + q[6]*q[6] + q[7]*q[7];
                        assert(fabsf(n - 1) < 0.0001f);
                    }
                    assert(fabsf(left + 0.24f) < 0.0001f && fabsf(right - 0.24f) < 0.0001f);
                    assert(fabsf(ratio - 56.0f/49.0f) < 0.001f);
                }
                assert(native_height[0] > 0);
                expected *= native_height[1] / native_height[0];
                free(mesh);
            }
            assert(fabsf(ratio - expected) < 0.001f);
        }
        assert(!csb_v22_shared_creature_build(type, 0, 0, vertices, 1, &count));
        assert(!csb_v22_shared_creature_texture(type, palette, texture, CSB_V22_SHARED_TEXTURE_BYTES-1));
        assert(csb_v22_shared_creature_texture(type, palette, texture, CSB_V22_SHARED_TEXTURE_BYTES));
        if (type == 6) {
            /* The canopy darkens in G604. Bark stays brown. The collar
             * has yellow tips and brown stalks in both poses. */
            int black[2] = {0}, gold = 0;
            for (int y = 0; y < 384; ++y) for (int x = 0; x < 144; ++x) {
                const uint8_t *pixel = texture + 4*(576*y + x);
                assert(pixel[0] >= pixel[1] && pixel[1] > 0);
                for (int pose = 0; pose < 2; ++pose) {
                    const uint8_t *leaf = pixel + 4*144*(1+pose);
                    assert(!leaf[0]);
                    black[pose] += !leaf[1];
                }
                const uint8_t *tip = pixel + 4*144*3;
                gold += tip[0] >= 254 && tip[1] >= 254 && tip[2] == 0;
            }
            assert(black[0] > 0 && black[1] > 2*black[0]);
            assert(gold > 30000 && gold < 40000);
        }
        if (type == 14) {
            int blended = 0;
            for (int y = 98; y <= 178; ++y) for (int x = 0; x < 144; ++x) {
                const uint8_t *p = texture + 4*(576*y+x);
                int matches = 0;
                for (int ink = 0; ink < 3; ++ink) {
                    int color = ink == 0 ? 1 : ink == 1 ? 10 : 11;
                    int same = 1;
                    for (int c = 0; c < 3; ++c)
                        same &= p[c] == (uint8_t)(palette[color][c]*(255.0f/63.0f));
                    matches |= same;
                }
                blended += !matches;
            }
            if (blended <= 50 || blended >= 2500)
                fprintf(stderr, "Vexirk sash blended texels: %d\n", blended);
            assert(blended > 50 && blended < 2500);
            for (int i = 0; i <= 4; ++i) {
                check_tie(texture, palette[11], i*0.25f, 29);
                check_tie(texture, palette[10], i*0.25f, 30);
                check_tie(texture, palette[1], i*0.25f, 33);
            }
            check_tie(texture, palette[11], 0.57f, 28);
            check_tie(texture, palette[11], 0.57f, 35);
            check_tie(texture, palette[11], 0.57f, 33);
            check_tie(texture, palette[1], 0.59f, 33);
            check_tie(texture, palette[1], 0.596f, 33);
            check_tie(texture, palette[11], 0.615f, 33);
            check_tie(texture, palette[1], 0.615f, 35);
            check_tie(texture, palette[1], 0.57f, 36);
            const int colors[] = {1, 8, 0, 11};
            for (int band = 0; band < 4; ++band) {
                const uint8_t *pixel = texture + 4*(144*band + 72 + 576*96);
                for (int c = 0; c < 3; ++c)
                    assert(pixel[c] == (uint8_t)(palette[colors[band]][c]*(255.0f/63.0f)));
            }
        }
        if (type == 8) {
            const int colors[] = {13, 15, 0, 8, 11, 12};
            for (int slot = 0; slot < 6; ++slot) {
                size_t x = 72 + 144*(slot % 4), y = 96 + 192*(slot / 4);
                const uint8_t *pixel = texture + (y*576 + x)*4;
                for (int c = 0; c < 3; ++c)
                    assert(pixel[c] == (uint8_t)(palette[colors[slot]][c]*(255.0f/63.0f)));
            }
        }
        if (type == 3 || type == 4 || type == 13 || type == 16 || type == 17 ||
            type == 22 || type == 23) {
            if (type == 13) {
                /* Flanking marks in the final G625 tile. */
                for (int ink = 1; ink <= 2; ++ink) {
                    int x = ink == 1 ? 456 : 552;
                    const uint8_t *pixel = texture + (320*576 + x)*4;
                    for (int c = 0; c < 3; ++c)
                        assert(pixel[c] == (uint8_t)(palette[ink][c]*(255.0f/63.0f)));
                }
            }
            const int eye[] = {9, 10, 0, 8, 11, 15, 7, 6, 13, 12, 5, 3};
            const int hound[] = {0, 12, 8, 11, 1, 15, 3, 15};
            const int couatl[] = {6, 14, 0, 4, 15, 3, 8, 11, 7, 10, 5, 12};
            const int ant[] = {9, 10, 0, 14, 8, 15, 3, 5, 12, 13};
            const int muncher[] = {3, 5, 0, 8, 15, 11, 12, 13};
            const int viper[] = {5, 3, 12, 0, 9, 10, 8, 11, 15, 13, 1, 2};
            const int chaos[] = {12, 1, 0, 9, 8, 11, 13, 10, 2, 3};
            const int *colors = type == 3 ? eye : type == 4 ? hound :
                                type == 13 ? couatl : type == 16 ? ant :
                                type == 22 ? viper : type == 23 ? chaos : muncher;
            int height = type == 3 || type == 13 || type == 16 || type == 22 || type == 23 ? 128 : 192;
            int slots = type == 3 || type == 13 || type == 22 ? 12 :
                        type == 16 ? 10 : type == 23 ? 10 : 8;
            for (int slot = 0; slot < slots; ++slot) {
                size_t x = 72 + 144*(slot % 4), y = height/2 + height*(slot / 4);
                const uint8_t *pixel = texture + (y*576 + x)*4;
                for (int c = 0; c < 3; ++c)
                    assert(pixel[c] == (uint8_t)(palette[colors[slot]][c]*(255.0f/63.0f)));
            }
        }
        if (type == 1) {
            const int colors[] = {7, 6, 10, 0, 9, 5, 12, 3};
            for (int slot = 0; slot < 8; ++slot) {
                unsigned char low = 255, high = 0;
                for (int y = 0; y < 192; ++y) for (int x = 0; x < 144; ++x) {
                    size_t pixel = (y + 192*(slot/4))*576 + x + 144*(slot%4);
                    const uint8_t *p = texture + 4*pixel;
                    if (slot < 2) {
                        if (p[0] < low) low = p[0];
                        if (p[0] > high) high = p[0];
                        /* The darkest fold can use 67% of palette 6. */
                        if (slot == 0) assert(p[1] >= 145 && p[1] <= 218);
                        else assert(p[1] >= 97 && p[1] <= 145);
                    } else for (int c = 0; c < 3; ++c)
                        assert(p[c] == (uint8_t)(palette[colors[slot]][c]*(255.0f/63.0f)));
                }
                if (slot < 2) assert(high > low + 100);
            }
        }
        if (type == 0) {
            /* Map 4 gold on the shell, black eye sockets and white fangs. */
            const uint8_t *shell = texture + 4*(576*192+92);
            const uint8_t *socket = texture + 4*(576*192+360);
            const uint8_t *fang = texture + 4*(576*48+504);
            assert(shell[0] >= 254 && shell[1] > 100 && !shell[2]);
            assert(!(socket[0] | socket[1] | socket[2]));
            for (int c = 0; c < 3; ++c) assert(fang[c] >= 254);
        }
        if (type == 15) {
            /* DUNVIEW.C:1747. Different owners supply the same shell
             * registers on map 4 and maps 0/9. The tail stays red. */
            for (int map4 = 0; map4 < 2; ++map4) {
                uint8_t active[256][3] = {0};
                memcpy(active, palette, sizeof(palette));
                csb_v1_fmtowns_f0093_viewport_palette(active, 0,
                    map4 ? 0 : 10, map4 ? 2 : 11);
                assert(csb_v22_shared_creature_texture(15, active, texture,
                                                       CSB_V22_SHARED_TEXTURE_BYTES));
                const int samples[][3] = {
                    {5,15,3}, {70,2,5}, {66,10,9}, {70,16,10}, {120,331,11},
                    {216,96,8}, {216,288,5}, {360,96,0}, {504,96,15}
                };
                /* Both fold ends share the brown seam. The middle of
                 * the plate blends the map's two replacement colours. */
                const uint8_t *seam = texture + 4*(576*240+360);
                const uint8_t *plate = texture + 4*(576*308+360);
                assert(!memcmp(seam, texture + 4*(576*376+360), 4));
                for (int c = 0; c < 3; ++c) {
                    assert(seam[c] == (uint8_t)(active[5][c]*(255.0f/63.0f)));
                    float a = active[9][c]*(255.0f/63.0f);
                    float b = active[10][c]*(255.0f/63.0f);
                    assert(plate[c] >= (int)fminf(a,b) && plate[c] <= (int)fmaxf(a,b));
                }
                for (unsigned j = 0; j < sizeof(samples)/sizeof(samples[0]); ++j) {
                    const int *s = samples[j];
                    const uint8_t *rgb = texture + 4*(s[1]*576+s[0]);
                    for (int c = 0; c < 3; ++c)
                        assert(rgb[c] == (uint8_t)(active[s[2]][c]*(255.0f/63.0f)));
                }
            }
        }
        if (type == 24) {
            /* F31 MINI map 9. G0219:1651 sets 0xCB. F0093 replaces
             * 9 and 10 only, leaving the eyes and claws bright. */
            uint8_t active[256][3] = {0};
            memcpy(active, palette, sizeof(palette));
            csb_v1_fmtowns_f0093_viewport_palette(active, 0, 10, 11);
            assert(csb_v22_shared_creature_texture(24, active, texture,
                                                     CSB_V22_SHARED_TEXTURE_BYTES));
            int dark = 0, body = 0, transitions = 0, yellow = 0, rim = 0;
            for (int y = 0; y < 384; ++y) for (int x = 0; x < 144; ++x) {
                const uint8_t *scale = texture + 4*(y*576+x);
                const uint8_t *claw = scale + 4*144;
                const uint8_t *mouth = scale + 4*288;
                const uint8_t *eye = scale + 4*432;
                assert(scale[1] == 0 && scale[2] == 0);
                dark += scale[0] < 110;
                body += scale[0] > 120;
                transitions += scale[0] >= 110 && scale[0] <= 120;
                assert(scale[0] >= active[10][0]*(255.0f/63.0f)-1 &&
                       scale[0] <= active[9][0]*(255.0f/63.0f)+1);
                assert(claw[0] > 220 && claw[0] == claw[1] && claw[1] == claw[2]);
                assert(mouth[0] == (y < 192 ? 0 : 109) &&
                       mouth[0] == mouth[1] && mouth[1] == mouth[2]);
                assert(eye[0] >= eye[1] && !eye[2]);
                yellow += eye[0] > 230 && eye[1] > 230;
                rim += eye[0] > eye[1]+20 && eye[1] < 100;
            }
            assert(dark > 100 && body > 1000 && transitions > 1000);
            assert(yellow > 1000 && rim > 1000);
        }
        for (size_t i = 3; i < CSB_V22_SHARED_TEXTURE_BYTES; i += 4)
            assert(texture[i] == 255);
    }
    {
        uint8_t *front = malloc(CSB_V22_SHARED_TEXTURE_BYTES);
        assert(front);
        assert(csb_v22_shared_creature_texture(7, palette, front,
                                               CSB_V22_SHARED_TEXTURE_BYTES));
        assert(!csb_v22_rockpile_attack_texture(palette, texture,
                                               CSB_V22_SHARED_TEXTURE_BYTES-1));
        assert(csb_v22_rockpile_attack_texture(palette, texture,
                                              CSB_V22_SHARED_TEXTURE_BYTES));
        for (int y = 0; y < CSB_V22_SHARED_TEXTURE_HEIGHT; ++y)
            for (int x = 0; x < CSB_V22_SHARED_TEXTURE_WIDTH; ++x) {
                size_t i = ((size_t)y * CSB_V22_SHARED_TEXTURE_WIDTH + x)*4u;
                if (x < CSB_V22_SHARED_TEXTURE_WIDTH/2)
                    assert(memcmp(front+i, texture+i, 4) == 0);
                else {
                    int color = x < 3*CSB_V22_SHARED_TEXTURE_WIDTH/4 ? 15 : 8;
                    for (int c = 0; c < 3; ++c)
                        assert(texture[i+c] == (uint8_t)(palette[color][c]*(255.0f/63.0f)));
                    assert(texture[i+3] == 255);
                }
            }
        free(front);
    }
    {
        int stone_detail = 0, bark_detail = 0;
        assert(!csb_v22_rockpile_detail(texture, CSB_V22_SHARED_TEXTURE_BYTES-1));
        assert(csb_v22_rockpile_detail(texture, CSB_V22_SHARED_TEXTURE_BYTES));
        for (int y = 0; y < CSB_V22_SHARED_TEXTURE_HEIGHT; ++y) {
            for (int material = 0; material < 4; ++material) {
                size_t first = ((size_t)y * CSB_V22_SHARED_TEXTURE_WIDTH +
                                material * 144) * 4u;
                size_t last = first + 143u * 4u;
                for (int c = 0; c < 4; ++c)
                    assert(abs((int)texture[first+c] - texture[last+c]) <= 1);
                for (int x = 0; x < 144; ++x) {
                    size_t i = first + (size_t)x * 4u;
                    if (material == 0) {
                        assert(texture[i+3] >= 167 && texture[i+3] <= 200);
                        stone_detail += abs((int)texture[i] - 128) > 2 ||
                                        abs((int)texture[i+1] - 128) > 2;
                    } else if (material == 1) {
                        assert(texture[i+3] >= 150 && texture[i+3] <= 185);
                        bark_detail += abs((int)texture[i] - 128) > 2 ||
                                       abs((int)texture[i+1] - 128) > 2;
                    } else {
                        assert(texture[i] == 128 && texture[i+1] == 128 &&
                               texture[i+2] == 255);
                        assert(texture[i+3] == (material == 2 ? 71 : 46));
                    }
                }
            }
        }
        for (int x = 0; x < CSB_V22_SHARED_TEXTURE_WIDTH; ++x) {
            size_t top = (size_t)x * 4u;
            size_t bottom = ((size_t)(CSB_V22_SHARED_TEXTURE_HEIGHT-1) *
                             CSB_V22_SHARED_TEXTURE_WIDTH + x) * 4u;
            for (int c = 0; c < 4; ++c)
                assert(abs((int)texture[top+c] - texture[bottom+c]) <= 1);
        }
        assert(stone_detail > 100 && bark_detail > 100);
    }
    int count = 0;
    assert(!csb_v22_scorpion_detail(NULL, CSB_V22_SHARED_TEXTURE_BYTES));
    assert(!csb_v22_scorpion_detail(texture, CSB_V22_SHARED_TEXTURE_BYTES-1));
    assert(csb_v22_scorpion_detail(texture, CSB_V22_SHARED_TEXTURE_BYTES));
    {
        int ridges[2] = {0}, pits[2] = {0};
        for (int y = 0; y < 384; ++y) for (int x = 0; x < 576; ++x) {
            const uint8_t *p = texture + 4*(576*y+x);
            float nx = (p[0]-128.0f)/127, ny = (p[1]-128.0f)/127;
            float nz = (p[2]-128.0f)/127;
            assert(fabsf(nx*nx+ny*ny+nz*nz-1) < 0.025f);
            if (x < 288) {
                ridges[x/144] += abs((int)p[0]-128) > 5 && abs((int)p[1]-128) > 5;
                pits[x/144] += p[2] < 244;
                assert(p[3] >= 90 && p[3] <= 160);
            } else {
                assert(p[0] == 128 && p[1] == 128 && p[2] == 255);
                assert(p[3] == (x < 432 ? 66 : 87));
            }
        }
        for (int i = 0; i < 2; ++i) {
            assert(ridges[i] > 35000);
            assert(pits[i] > 1000 && pits[i] < 3000);
        }
    }
    assert(!csb_v22_red_dragon_detail(NULL, CSB_V22_SHARED_TEXTURE_BYTES));
    {
        const size_t size = CSB_V22_DRAGON_BYTES;
        uint8_t *material = malloc(2*size);
        assert(material);
        assert(!csb_v22_red_dragon_material(NULL, material, material+size, size));
        assert(!csb_v22_red_dragon_material(palette, material, material, size));
        assert(!csb_v22_red_dragon_material(palette, material, material+size, size-1));
        /* F31 G0219:1651, F0093 and F0695. On maps 3 and 9 C24 owns
         * both shell inks. The executable base row alone is ochre. */
        uint8_t active[256][3] = {0};
        memcpy(active, palette, sizeof(palette));
        csb_v1_fmtowns_f0093_viewport_palette(active, 0, 10, 11);
        assert(csb_v22_red_dragon_material(active, material, material+size, size));
        /* G668 attack UVs near the fork. The shaded cleft, lobe
         * and crest retain the order of F31 inks 12, 1 and 2. */
        const uint8_t *tongue = material + 4u*(530u*CSB_V22_DRAGON_WIDTH +
                                               CSB_V22_DRAGON_WIDTH*5/8);
        for (int c = 0; c < 3; ++c) {
            assert(tongue[c] >= 54 && tongue[c] <= 56);
            assert(tongue[4*97+c] >= 81 && tongue[4*97+c] <= 83);
            assert(tongue[4*60+c] >= 108 && tongue[4*60+c] <= 110);
        }
        int relief = 0, roughness = 0, iris = 0, keratin = 0, flecks = 0;
        int steep = 0, matte = 0;
        for (int y = 0; y < CSB_V22_DRAGON_HEIGHT; ++y)
            for (int x = 0; x < CSB_V22_DRAGON_WIDTH; ++x) {
                size_t i = 4u*((size_t)y*CSB_V22_DRAGON_WIDTH+x);
                const uint8_t *p = material+size+i;
                float nx = (p[0]-128.0f)/127, ny = (p[1]-128.0f)/127;
                float nz = (p[2]-128.0f)/127;
                assert(material[i+3] == 255);
                assert(fabsf(nx*nx+ny*ny+nz*nz-1) < 0.035f);
                if (x < CSB_V22_DRAGON_WIDTH/4) {
                    /* F0093 replaces the two shell inks. Ink 8
                     * remains bright red and supplies sparse flecks. */
                    assert(material[i] >= 97);
                    assert(!material[i+1] && !material[i+2]);
                    flecks += material[i] > 170;
                    relief += abs((int)p[0]-128) > 8 || abs((int)p[1]-128) > 8;
                    assert(p[3] >= 150 && p[3] <= 198);
                    roughness += p[3] >= 160 && p[3] <= 190;
                    steep += abs((int)p[0]-128) > 16 || abs((int)p[1]-128) > 16;
                    matte += p[3] >= 190;
                } else if (x < CSB_V22_DRAGON_WIDTH/2) {
                    assert(p[3] >= 92 && p[3] <= 112);
                    keratin += abs((int)p[0]-128) > 5;
                } else if (x >= 3*CSB_V22_DRAGON_WIDTH/4) {
                    iris += p[3] > 65;
                }
            }
        fprintf(stderr,"Dragon material relief=%d rough=%d iris=%d keratin=%d flecks=%d\n",
                relief,roughness,iris,keratin,flecks);
        /* G665–668. Keep the raised scale edges and rough recesses
         * without making most of the shell steep or uniformly matte. */
        const int hide = CSB_V22_DRAGON_WIDTH/4 * CSB_V22_DRAGON_HEIGHT;
        assert(steep > hide/4 && steep < hide/2);
        assert(matte > hide/6 && matte < hide/3);
        assert(relief > 40000 && roughness > 40000 && iris > 10000 &&
               keratin > 20000 && flecks > 500 && flecks < 10000);
        size_t centre = 4u*((size_t)(CSB_V22_DRAGON_HEIGHT/2)*
                            CSB_V22_DRAGON_WIDTH+7*CSB_V22_DRAGON_WIDTH/8);
        size_t rim = 4u*((size_t)(CSB_V22_DRAGON_HEIGHT/2)*
                         CSB_V22_DRAGON_WIDTH+CSB_V22_DRAGON_WIDTH-1);
        assert(2*material[centre] > 3*material[rim] &&
               material[centre] == material[centre+1] &&
               material[centre+2] == 0);
        /* F0695 writes black to both shell inks at light row four.
         * The unreplaced ink 8 remains dim red in G8155. */
        active[8][0] = 27;
        csb_v1_fmtowns_f0093_viewport_palette(active, 4, 10, 11);
        assert(csb_v22_red_dragon_material(active, material, material+size, size));
        flecks = 0;
        for (int y = 0; y < CSB_V22_DRAGON_HEIGHT; ++y)
            for (int x = 0; x < CSB_V22_DRAGON_WIDTH/4; ++x) {
                size_t i = 4u*((size_t)y*CSB_V22_DRAGON_WIDTH+x);
                assert(material[i] <= 110 && !material[i+1] && !material[i+2]);
                flecks += material[i] > 35;
            }
        assert(flecks > 500);
        free(material);
    }
    assert(!csb_v22_red_dragon_detail(texture, CSB_V22_SHARED_TEXTURE_BYTES-1));
    assert(csb_v22_red_dragon_detail(texture, CSB_V22_SHARED_TEXTURE_BYTES));
    {
        int scale_normals = 0, claw_normals = 0, rough_values = 0;
        int min_rough = 255, max_rough = 0;
        for (int y = 0; y < 384; ++y) for (int x = 0; x < 576; ++x) {
            const uint8_t *p = texture + 4*(576*y+x);
            float nx = (p[0]-128.0f)/127, ny = (p[1]-128.0f)/127;
            float nz = (p[2]-128.0f)/127;
            assert(fabsf(nx*nx+ny*ny+nz*nz-1) < 0.025f);
            if (x < 144) {
                scale_normals += abs((int)p[0]-128) > 8 || abs((int)p[1]-128) > 8;
                if (p[3] < min_rough) min_rough = p[3];
                if (p[3] > max_rough) max_rough = p[3];
                rough_values += p[3] != 133;
            } else if (x < 288) {
                claw_normals += abs((int)p[0]-128) > 5;
            } else if (x < 432) {
                assert(p[0] == 128 && p[1] == 128 && p[2] == 255);
                assert(p[3] == 140);
            } else {
                assert(p[3] >= 56 && p[3] <= 100);
            }
        }
        assert(scale_normals > 10000 && claw_normals > 10000);
        assert(rough_values > 10000 && max_rough-min_rough > 10);
    }
    assert(!csb_v22_vexirk_detail(NULL, CSB_V22_SHARED_TEXTURE_BYTES));
    assert(!csb_v22_vexirk_detail(texture, CSB_V22_SHARED_TEXTURE_BYTES-1));
    assert(csb_v22_vexirk_detail(texture, CSB_V22_SHARED_TEXTURE_BYTES));
    {
        int cloth = 0, sash = 0, weave = 0;
        for (int y = 0; y < 384; ++y) for (int x = 0; x < 576; ++x) {
            const uint8_t *p = texture + 4*(576*y+x);
            float nx = (p[0]-128.0f)/127, ny = (p[1]-128.0f)/127;
            float nz = (p[2]-128.0f)/127;
            assert(fabsf(nx*nx+ny*ny+nz*nz-1) < 0.025f);
            if (x < 144) {
                cloth += p[3] > 200;
                sash += p[3] < 140;
                weave += abs((int)p[0]-128) > 5 || abs((int)p[1]-128) > 5;
            } else {
                assert(p[0] == 128 && p[1] == 128 && p[2] == 255);
            }
        }
        assert(cloth > 40000 && sash > 100 && weave > 10000);
    }
    assert(!csb_v22_slime_devil_detail(NULL, CSB_V22_SHARED_TEXTURE_BYTES));
    assert(!csb_v22_slime_devil_detail(texture, CSB_V22_SHARED_TEXTURE_BYTES-1));
    assert(csb_v22_slime_devil_detail(texture, CSB_V22_SHARED_TEXTURE_BYTES));
    int ridges = 0;
    for (int y = 0; y < 384; ++y) for (int x = 0; x < 576; ++x) {
        const uint8_t *p = texture + (y*576 + x)*4;
        int slot = (y/192)*4 + x/144;
        if (slot < 3) {
            assert(p[3] < 110 && p[2] > 238);
            ridges += abs((int)p[0] - 128) > 5;
        } else {
            assert(p[0] == 128 && p[1] == 128 && p[2] == 255);
            assert(p[3] > 110);
        }
    }
    assert(ridges > 10000);
    assert(!csb_v22_flying_eye_detail(NULL, CSB_V22_SHARED_TEXTURE_BYTES));
    assert(!csb_v22_flying_eye_detail(texture, CSB_V22_SHARED_TEXTURE_BYTES-1));
    assert(csb_v22_flying_eye_detail(texture, CSB_V22_SHARED_TEXTURE_BYTES));
    int membrane = 0;
    for (int y = 0; y < 384; ++y) for (int x = 0; x < 576; ++x) {
        const uint8_t *p = texture + (y*576 + x)*4;
        int slot = (y/128)*4 + x/144;
        if (slot == 3 || slot == 10) {
            assert(p[2] >= 252 && p[3] > 100);
            membrane += abs((int)p[0] - 128) > 5;
        } else if (slot == 5 || slot == 7) {
            assert(p[0] == 128 && p[1] == 128 && p[2] == 255 && p[3] < 55);
        }
    }
    assert(membrane > 2*128*144*3/4);
    check_viper_front(palette);
    assert(!csb_v22_viper_demon_detail(NULL, CSB_V22_SHARED_TEXTURE_BYTES));
    assert(!csb_v22_viper_demon_detail(texture, CSB_V22_SHARED_TEXTURE_BYTES-1));
    assert(csb_v22_viper_demon_detail(texture, CSB_V22_SHARED_TEXTURE_BYTES));
    int scales = 0;
    for (int y = 0; y < 384; ++y) for (int x = 0; x < 576; ++x) {
        const uint8_t *p = texture + (y*576 + x)*4;
        int slot = (y/128)*4 + x/144;
        assert(p[2] >= 252);
        if (slot < 2 || (slot >= 4 && slot <= 6)) {
            assert(p[3] > 80);
            scales += abs((int)p[0] - 128) + abs((int)p[1] - 128) > 6;
        } else {
            assert(p[0] == 128 && p[1] == 128 && p[2] == 255);
            if (slot == 7) assert(p[3] < 55);
        }
    }
    assert(scales > 5*128*144*3/4);
    assert(!csb_v22_hellhound_detail(NULL, CSB_V22_SHARED_TEXTURE_BYTES));
    assert(!csb_v22_hellhound_detail(texture, CSB_V22_SHARED_TEXTURE_BYTES-1));
    assert(csb_v22_hellhound_detail(texture, CSB_V22_SHARED_TEXTURE_BYTES));
    int fur = 0;
    for (int y = 0; y < 384; ++y) {
        for (int x = 0; x < 576; ++x) {
            const uint8_t *p = texture + (y*576 + x)*4;
            int slot = (y/192)*4 + x/144;
            assert(p[2] >= 249);
            if (slot == 0) {
                fur += abs((int)p[0] - 128) > 5;
                assert(p[3] >= 170);
            } else if (slot == 2 || slot == 3) {
                assert(p[0] == 128 && p[1] == 128);
                if (y <= 96) assert(p[3] == (slot == 2 ? 46 : 82));
                if (y >= 112) assert(p[3] >= 225);
            }
        }
    }
    assert(fur > 10000);
    assert(!csb_v22_ant_man_detail(NULL, CSB_V22_SHARED_TEXTURE_BYTES));
    assert(!csb_v22_ant_man_detail(texture, CSB_V22_SHARED_TEXTURE_BYTES-1));
    assert(csb_v22_ant_man_detail(texture, CSB_V22_SHARED_TEXTURE_BYTES));
    int shell = 0, wood = 0;
    for (int y = 0; y < 384; ++y) {
        for (int x = 0; x < 576; ++x) {
            const uint8_t *p = texture + (y*576 + x)*4;
            int slot = (y/128)*4 + x/144;
            assert(p[2] > 250);
            if (slot == 4) assert(p[3] < 60); /* Glossy eye. */
            if (slot == 0) {
                assert(p[3] > 85 && p[3] < 115);
                shell += abs(p[1]-128) > 4;
            }
            if (slot == 6) {
                assert(p[3] > 180 && p[3] < 220);
                wood += abs(p[0]-128) > 10;
            }
        }
    }
    assert(shell > 5000 && wood > 5000);
    assert(!csb_v22_water_elemental_detail(NULL, CSB_V22_SHARED_TEXTURE_BYTES));
    assert(!csb_v22_water_elemental_detail(texture, CSB_V22_SHARED_TEXTURE_BYTES-1));
    assert(csb_v22_water_elemental_detail(texture, CSB_V22_SHARED_TEXTURE_BYTES));
    uint8_t *water = malloc(CSB_V22_SHARED_TEXTURE_BYTES);
    assert(water && csb_v22_shared_creature_texture(20, palette, water,
                                                     CSB_V22_SHARED_TEXTURE_BYTES));
    int ripples = 0, crests = 0;
    for (int y = 0; y < 384; ++y) for (int x = 0; x < 144; ++x) {
        int i = 4*(y*576+x);
        const uint8_t *p = texture + i;
        const uint8_t *drop = p + 3*144*4;
        float nx = p[0]/127.5f-1, ny = p[1]/127.5f-1, nz = p[2]/127.5f-1;
        assert(nz > 0.9f && fabsf(nx*nx + ny*ny + nz*nz - 1) < 0.015f);
        assert(p[3] >= 48 && p[3] <= 102);
        assert(!memcmp(p, p+144*4, 4) && !memcmp(p, p+288*4, 4));
        ripples += fabsf(nx) > 0.06f && fabsf(ny) > 0.06f;
        if (water[i] > 250 && water[i+1] > 250 && water[i+2] > 250) {
            assert(p[3] <= 52); /* White crests catch a narrow highlight. */
            ++crests;
        }
        assert(drop[0] == 128 && drop[1] == 128 && drop[2] == 255);
        assert(drop[3] == (y < 192 ? 72 : 54));
    }
    assert(ripples > 10000 && crests > 200);
    free(water);
    assert(!csb_v22_oitu_detail(texture, CSB_V22_SHARED_TEXTURE_BYTES-1));
    assert(csb_v22_oitu_detail(texture, CSB_V22_SHARED_TEXTURE_BYTES));
    unsigned sloped = 0;
    for (int y = 0; y < 384; ++y) for (int x = 0; x < 576; ++x) {
        size_t i = ((size_t)y * 576u + x) * 4u;
        if (x < 144) {
            sloped += abs((int)texture[i] - 128) > 5;
            assert(texture[i+3] >= 76 && texture[i+3] <= 118);
        } else {
            assert(texture[i] == 128 && texture[i+1] == 128 && texture[i+2] == 255);
        }
    }
    assert(sloped > 10000);
    assert(!csb_v22_shared_creature_build(27, 0, 0, vertices, capacity, &count));
    assert(!csb_v22_shared_creature_texture(27, palette, texture, CSB_V22_SHARED_TEXTURE_BYTES));
    palette[0][0] = 64;
    assert(!csb_v22_shared_creature_texture(0, palette, texture, CSB_V22_SHARED_TEXTURE_BYTES));
    free(texture);
    free(reference);
    free(vertices);
    puts("CSB shared creature geometry, poses and F31 palette checks passed");
    return 0;
}
