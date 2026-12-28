#include "csb_v22_sword.h"

#include <math.h>

/* F31 G0209 bitmap 511 has a left grip, crossguard and right blade.
 * Dimensions are in native pixels before conversion to the V2.2 floor scale.
 * The broad face lies on the floor, with a raised ridge on each blade face. */
typedef struct { float x, y, z; } SwordPoint;

static void sword_triangle(float *out, SwordPoint a, SwordPoint b,
                           SwordPoint c, int material)
{
    const float unit = 0.9f/82.0f;
    float ux = b.x-a.x, uy = b.y-a.y, uz = b.z-a.z;
    float vx = c.x-a.x, vy = c.y-a.y, vz = c.z-a.z;
    float nx = uy*vz-uz*vy, ny = uz*vx-ux*vz, nz = ux*vy-uy*vx;
    float length = sqrtf(nx*nx+ny*ny+nz*nz);
    const SwordPoint points[3] = {a,b,c};
    nx /= length; ny /= length; nz /= length;
    for (int i = 0; i < 3; ++i) {
        out[i*8] = points[i].x*unit;
        out[i*8+1] = points[i].y*unit;
        out[i*8+2] = points[i].z*unit;
        /* Project each face onto its dominant plane. Stay inside the
         * material band so filtering cannot sample a neighboring material. */
        float ax = fabsf(nx), ay = fabsf(ny), az = fabsf(nz);
        float u = ax > ay && ax > az ? points[i].z : points[i].x;
        float v = ay >= ax && ay >= az ? points[i].z : points[i].y - 5.0f;
        u = fminf(1.0f, fmaxf(0.0f, (u+40.0f)/80.0f));
        v = fminf(1.0f, fmaxf(0.0f, (v+12.0f)/24.0f));
        out[i*8+3] = ((material == 4 ? 3 : material) + 0.08f + 0.84f*u)/4.0f;
        out[i*8+4] = 0.02f + 0.96f*v;
        out[i*8+5] = nx; out[i*8+6] = ny; out[i*8+7] = nz;
    }
}

/* ReDMCSB DUNGEON.C G0237:109-110,113-119,121 maps ten weapons
 * to aspect 12. DUNVIEW.C G0209:1436 adds 13 to DEFS.H M612:2391.
 * G0238:268-269,272-278,280 gives ordinal 9, G0210:1520 selects
 * G477-479. Fit the G479 broadside to the G511 floor landmarks. */
#include "csb_v22_sword_mesh.inc"
#include "csb_v22_sword_far_mesh.inc"

typedef struct { float xx, xz, x0, zz, z0; } SwordFit;

/* The four UV bands identify the blade, guard, pommel and grip.
 * The foreshortening of the diagonal guard differs from the grip. */
static const SwordFit sword_floor[4] = {
    {0.855f,-0.52f, 0.05f,0.54f,-0.5f},
    {1.60f, -0.40f,14.18f,0.465f,-0.05f},
    {0.855f, 0,    -0.05f,0.8f,-0.5f},
    {0.855f,-0.19f,-0.15f,0.565f,-0.5f}
};

static SwordPoint sword_floor_point(SwordPoint p, SwordFit fit)
{
    return (SwordPoint){fit.xx*p.x + fit.xz*p.z + fit.x0, p.y, fit.zz*p.z + fit.z0};
}

static void sword_floor_triangle(float *triangle, const SwordPoint *points,
    int a, int b, int c, int strip)
{
    SwordFit fit = sword_floor[strip/2];
    sword_triangle(triangle, sword_floor_point(points[a], fit),
        sword_floor_point(points[b], fit), sword_floor_point(points[c], fit), 0);
    for (int j = 0; j < 3; ++j)
        triangle[j*8+3] = 0.125f*strip + 0.5f*triangle[j*8+3];
}

int csb_v22_sword_build(float *vertices, size_t capacity, int *vertex_count)
{
    size_t faces = sizeof(sword_faces)/sizeof(sword_faces[0]);
    if (!vertices || !vertex_count || capacity < faces*3u*8u) return 0;
    for (size_t i = 0; i < faces; ++i) {
        sword_floor_triangle(vertices+i*24u, sword_points,
            sword_faces[i].a, sword_faces[i].b, sword_faces[i].c, sword_faces[i].material);
    }
    *vertex_count = (int)(faces*3u);
    return 1;
}

int csb_v22_distant_sword_build(float *vertices, size_t capacity, int *vertex_count)
{
    size_t faces = sizeof(sword_far_faces)/sizeof(sword_far_faces[0]);
    if (!vertices || !vertex_count || capacity < faces*3u*8u) return 0;
    for (size_t i = 0; i < faces; ++i) {
        sword_floor_triangle(vertices+i*24u, sword_far_points,
            sword_far_faces[i].a, sword_far_faces[i].b, sword_far_faces[i].c, sword_far_faces[i].material);
    }
    *vertex_count = (int)(faces*3u);
    return 1;
}

/* ReDMCSB DUNGEON.C G0237:112 gives weapon 8 aspect 17. DUNVIEW.C
 * G0209:1441 and F0115:4927-4933 add 18 to DEFS.H M612:2391 for G516.
 * G0238:271 gives G0210:1513 (M613 + 3), the G457–459 flight views.
 * Fit the G459 broadside to the diagonal G516 floor silhouette using
 * the point, grip and guard tips as landmarks in native pixels. */
#include "csb_v22_dagger_mesh.inc"
#include "csb_v22_dagger_far_mesh.inc"
static const float dagger_xx = 0.8f, dagger_xz = 0.7f, dagger_x0 = 0.08f;
static const float dagger_zx = -0.21f, dagger_zz = 0.565f, dagger_z0 = -0.68f;

static SwordPoint dagger_floor_point(SwordPoint p)
{
    return (SwordPoint){dagger_xx*p.x + dagger_xz*p.z + dagger_x0, p.y,
                        dagger_zx*p.x + dagger_zz*p.z + dagger_z0};
}

static void dagger_floor_triangle(float *triangle, const SwordPoint *points,
    int a, int b, int c, int material)
{
    sword_triangle(triangle, dagger_floor_point(points[a]), dagger_floor_point(points[b]),
                   dagger_floor_point(points[c]), material);
}

int csb_v22_dagger_build(float *vertices, size_t capacity, int *vertex_count)
{
    size_t faces = sizeof(dagger_faces)/sizeof(dagger_faces[0]);
    if (!vertices || !vertex_count || capacity < faces*3u*8u) return 0;
    for (size_t i = 0; i < faces; ++i) {
        dagger_floor_triangle(vertices+i*24u, dagger_points, dagger_faces[i].a,
            dagger_faces[i].b, dagger_faces[i].c, dagger_faces[i].material);
    }
    *vertex_count = (int)(faces*3u);
    return 1;
}

int csb_v22_distant_dagger_build(float *vertices, size_t capacity, int *vertex_count)
{
    size_t faces = sizeof(dagger_far_faces)/sizeof(dagger_far_faces[0]);
    if (!vertices || !vertex_count || capacity < faces*3u*8u) return 0;
    for (size_t i = 0; i < faces; ++i) {
        dagger_floor_triangle(vertices+i*24u, dagger_far_points, dagger_far_faces[i].a,
            dagger_far_faces[i].b, dagger_far_faces[i].c, dagger_far_faces[i].material);
    }
    *vertex_count = (int)(faces*3u);
    return 1;
}

static int blade_palette(const uint8_t palette[16][3], uint8_t *color,
                         uint8_t *detail, size_t capacity,
                         const int indices[8], const uint8_t *roughness)
{
    if (!palette || !color || !detail || capacity < CSB_V22_CHEST_TEXTURE_BYTES)
        return 0;
    for (int i = 0; i < 16; ++i) for (int c = 0; c < 3; ++c)
        if (palette[i][c] > 63) return 0;
    for (int y = 0; y < 64; ++y) for (int x = 0; x < 128; ++x) {
        size_t i = ((size_t)y*128u+x)*4u;
        int material = indices[x/16];
        for (int c = 0; c < 3; ++c)
            color[i+c] = (uint8_t)(palette[material][c]*255.0f/63.0f+0.5f);
        color[i+3] = 255;
        detail[i] = detail[i+1] = 128; detail[i+2] = 255;
        detail[i+3] = roughness ? roughness[x/16] : (uint8_t)(y*255.0f/63.0f+0.5f);
    }
    return 1;
}

int csb_v22_dagger_textures(const uint8_t palette[16][3], uint8_t *color,
                            uint8_t *detail, size_t capacity)
{
    static const int indices[8] = {15,15,13,13,11,11,5,5};
    return blade_palette(palette, color, detail, capacity, indices, NULL);
}

int csb_v22_sword_textures(const uint8_t palette[16][3], uint8_t *color,
                           uint8_t *detail, size_t capacity)
{
    static const int indices[8] = {15,13,11,12,11,15,5,3};
    static const uint8_t roughness[8] = {73,95,116,132,108,80,183,204};
    return blade_palette(palette, color, detail, capacity, indices, roughness);
}

/* ReDMCSB DUNGEON.C G0237:122-123 maps weapons 18 and 19 to aspect 13.
 * DUNVIEW.C G0209:1437 and F0115:4927-4933 add 14 to DEFS.H M612:2391.
 * F31 G512 shows offset silver edges, black cheeks and a wooden haft. */
#include "csb_v22_axe_mesh.inc"
#include "csb_v22_axe_far_mesh.inc"

static void weapon_strip_triangle(float *triangle, const SwordPoint *points,
    int a, int b, int c, int strip);

int csb_v22_axe_build(float *vertices, size_t capacity, int *vertex_count)
{
    size_t faces = sizeof(axe_faces)/sizeof(axe_faces[0]);
    if (!vertices || !vertex_count || capacity < faces*3u*8u) return 0;
    for (size_t i = 0; i < faces; ++i) {
        weapon_strip_triangle(vertices+i*24u, axe_points,
            axe_faces[i].a, axe_faces[i].b, axe_faces[i].c, axe_faces[i].material);
    }
    *vertex_count = (int)(faces*3u);
    return 1;
}

int csb_v22_distant_axe_build(float *vertices, size_t capacity, int *vertex_count)
{
    size_t faces = sizeof(axe_far_faces)/sizeof(axe_far_faces[0]);
    if (!vertices || !vertex_count || capacity < faces*3u*8u) return 0;
    for (size_t i = 0; i < faces; ++i) {
        weapon_strip_triangle(vertices+i*24u, axe_far_points,
            axe_far_faces[i].a, axe_far_faces[i].b, axe_far_faces[i].c, axe_far_faces[i].material);
    }
    *vertex_count = (int)(faces*3u);
    return 1;
}

int csb_v22_axe_textures(const uint8_t palette[16][3], uint8_t *color,
                        uint8_t *detail, size_t capacity)
{
    static const int indices[8] = {0,1,15,13,1,12,5,3};
    static const int roughness[8] = {154,139,75,97,145,154,201,218};
    if (!csb_v22_wood_club_textures(palette, color, detail, capacity)) return 0;
    for (int y = 0; y < 64; ++y) for (int x = 0; x < 128; ++x) {
        size_t i = ((size_t)y*128u+x)*4u;
        int material = indices[x/16];
        for (int c = 0; c < 3; ++c)
            color[i+c] = (uint8_t)(palette[material][c]*255.0f/63.0f+0.5f);
        if (x < 96) {
            detail[i] = detail[i+1] = 128;
            detail[i+2] = 255;
        }
        detail[i+3] = (uint8_t)roughness[x/16];
    }
    return 1;
}

/* ReDMCSB DUNGEON.C G0237:128 maps weapon 24 to aspect 44.
 * DUNVIEW.C G0209:1468 and F0115:4925-4933 add 45 to DEFS.H M612:2391.
 * F31E/J G543 has a broad left head and a descending stone haft. */
#include "csb_v22_stone_club_mesh.inc"

int csb_v22_stone_club_build(float *vertices, size_t capacity, int *vertex_count)
{
    size_t faces = sizeof(stone_club_faces)/sizeof(stone_club_faces[0]);
    if (!vertices || !vertex_count || capacity < faces*3u*8u) return 0;
    for (size_t i = 0; i < faces; ++i) {
        sword_triangle(vertices+i*24u,
            stone_club_points[stone_club_faces[i].a],
            stone_club_points[stone_club_faces[i].b],
            stone_club_points[stone_club_faces[i].c],
            stone_club_faces[i].material);
    }
    *vertex_count = (int)(faces*3u);
    return 1;
}

#include "csb_v22_stone_club_far_mesh.inc"

int csb_v22_distant_stone_club_build(float *vertices, size_t capacity, int *vertex_count)
{
    size_t faces = sizeof(stone_club_far_faces)/sizeof(stone_club_far_faces[0]);
    if (!vertices || !vertex_count || capacity < faces*3u*8u) return 0;
    for (size_t i = 0; i < faces; ++i) {
        sword_triangle(vertices+i*24u,
            stone_club_far_points[stone_club_far_faces[i].a],
            stone_club_far_points[stone_club_far_faces[i].b],
            stone_club_far_points[stone_club_far_faces[i].c],
            stone_club_far_faces[i].material);
    }
    *vertex_count = (int)(faces*3u);
    return 1;
}

int csb_v22_stone_club_textures(const uint8_t palette[16][3], uint8_t *color,
                                uint8_t *detail, size_t capacity)
{
    static const int indices[4] = {13,12,2,1};
    if (!palette || !color || !detail || capacity < CSB_V22_CHEST_TEXTURE_BYTES)
        return 0;
    for (int i = 0; i < 16; ++i) for (int c = 0; c < 3; ++c)
        if (palette[i][c] > 63) return 0;
    for (int y = 0; y < 64; ++y) for (int x = 0; x < 128; ++x) {
        size_t i = ((size_t)y*128u+x)*4u;
        int material = indices[x/32];
        for (int c = 0; c < 3; ++c)
            color[i+c] = (uint8_t)(palette[material][c]*255.0f/63.0f+0.5f);
        color[i+3] = 255;
        detail[i] = detail[i+1] = 128;
        detail[i+2] = 255;
        detail[i+3] = (uint8_t)(192 + ((x*13+y*7) & 31));
    }
    return 1;
}

/* ReDMCSB DUNGEON.C G0237:127 maps weapon 23 to aspect 43.
 * DUNVIEW.C G0209:1467 and F0115:4927-4933 add 44 to DEFS.H M612:2391.
 * F31E/J G542 has a narrow left grip and a knot in the broad right head. */
#include "csb_v22_wood_club_mesh.inc"

int csb_v22_wood_club_build(float *vertices, size_t capacity, int *vertex_count)
{
    size_t faces = sizeof(wood_club_faces)/sizeof(wood_club_faces[0]);
    if (!vertices || !vertex_count || capacity < faces*3u*8u) return 0;
    for (size_t i = 0; i < faces; ++i) {
        sword_triangle(vertices+i*24u,
            wood_club_points[wood_club_faces[i].a],
            wood_club_points[wood_club_faces[i].b],
            wood_club_points[wood_club_faces[i].c],
            wood_club_faces[i].material);
    }
    *vertex_count = (int)(faces*3u);
    return 1;
}

#include "csb_v22_wood_club_far_mesh.inc"

int csb_v22_distant_wood_club_build(float *vertices, size_t capacity, int *vertex_count)
{
    size_t faces = sizeof(wood_club_far_faces)/sizeof(wood_club_far_faces[0]);
    if (!vertices || !vertex_count || capacity < faces*3u*8u) return 0;
    for (size_t i = 0; i < faces; ++i) {
        sword_triangle(vertices+i*24u,
            wood_club_far_points[wood_club_far_faces[i].a],
            wood_club_far_points[wood_club_far_faces[i].b],
            wood_club_far_points[wood_club_far_faces[i].c],
            wood_club_far_faces[i].material);
    }
    *vertex_count = (int)(faces*3u);
    return 1;
}

int csb_v22_wood_club_textures(const uint8_t palette[16][3], uint8_t *color,
                               uint8_t *detail, size_t capacity)
{
    static const int indices[4] = {5,3,12,0};
    if (!palette || !color || !detail || capacity < CSB_V22_CHEST_TEXTURE_BYTES)
        return 0;
    for (int i = 0; i < 16; ++i) for (int c = 0; c < 3; ++c)
        if (palette[i][c] > 63) return 0;
    for (int y = 0; y < 64; ++y) for (int x = 0; x < 128; ++x) {
        size_t i = ((size_t)y*128u+x)*4u;
        int material = indices[x/32];
        float grain = sinf((float)y*1.7f + 0.35f*sinf((float)x*0.16f));
        for (int c = 0; c < 3; ++c)
            color[i+c] = (uint8_t)(palette[material][c]*255.0f/63.0f+0.5f);
        color[i+3] = 255;
        detail[i] = 128;
        detail[i+1] = (uint8_t)(128+grain*18);
        detail[i+2] = 253;
        detail[i+3] = (uint8_t)(155+grain*12);
    }
    return 1;
}

/* ReDMCSB DUNGEON.C G0237:129 maps weapon 25 (Bow / Claw Bow)
 * to aspect 14. DUNVIEW.C G0209:1438 and F0115:4927-4933 add 15 to
 * DEFS.H M612:2391. The F31 G513 limbs meet a red and black grip. */
#include "csb_v22_bow_mesh.inc"
#include "csb_v22_bow_far_mesh.inc"

int csb_v22_bow_build(float *vertices, size_t capacity, int *vertex_count)
{
    size_t faces = sizeof(bow_faces)/sizeof(bow_faces[0]);
    if (!vertices || !vertex_count || capacity < faces*3u*8u) return 0;
    for (size_t i = 0; i < faces; ++i) {
        weapon_strip_triangle(vertices+i*24u, bow_points,
            bow_faces[i].a, bow_faces[i].b, bow_faces[i].c, bow_faces[i].material);
    }
    *vertex_count = (int)(faces*3u);
    return 1;
}

int csb_v22_distant_bow_build(float *vertices, size_t capacity, int *vertex_count)
{
    size_t faces = sizeof(bow_far_faces)/sizeof(bow_far_faces[0]);
    if (!vertices || !vertex_count || capacity < faces*3u*8u) return 0;
    for (size_t i = 0; i < faces; ++i) {
        weapon_strip_triangle(vertices+i*24u, bow_far_points,
            bow_far_faces[i].a, bow_far_faces[i].b, bow_far_faces[i].c, bow_far_faces[i].material);
    }
    *vertex_count = (int)(faces*3u);
    return 1;
}

int csb_v22_bow_textures(const uint8_t palette[16][3], uint8_t *color,
                        uint8_t *detail, size_t capacity)
{
    static const int indices[8] = {13,2,12,15,8,0,3,3};
    static const int roughness[8] = {143,151,145,165,190,192,213,213};
    if (!csb_v22_wood_club_textures(palette, color, detail, capacity)) return 0;
    for (int y = 0; y < 64; ++y) for (int x = 0; x < 128; ++x) {
        size_t i = ((size_t)y*128u+x)*4u;
        int material = indices[x/16];
        for (int c = 0; c < 3; ++c)
            color[i+c] = (uint8_t)(palette[material][c]*255.0f/63.0f+0.5f);
        detail[i+3] = (uint8_t)roughness[x/16];
    }
    return 1;
}

/* ReDMCSB DUNGEON.C G0237:130,148 maps Crossbow (26) and Speedbow
 * (44) to aspect 45. DUNVIEW.C G0209:1469 and F0115:4927-4933 add 46
 * to DEFS.H M612:2391. Both F31 G544 decodes show the straight string
 * crossing the stock ahead of the catch. */
#include "csb_v22_crossbow_mesh.inc"
#include "csb_v22_crossbow_far_mesh.inc"

int csb_v22_crossbow_build(float *vertices, size_t capacity, int *vertex_count)
{
    size_t faces = sizeof(crossbow_faces)/sizeof(crossbow_faces[0]);
    if (!vertices || !vertex_count || capacity < faces*3u*8u) return 0;
    for (size_t i = 0; i < faces; ++i) {
        weapon_strip_triangle(vertices+i*24u, crossbow_points, crossbow_faces[i].a,
            crossbow_faces[i].b, crossbow_faces[i].c, crossbow_faces[i].material);
    }
    *vertex_count = (int)(faces*3u);
    return 1;
}

int csb_v22_distant_crossbow_build(float *vertices, size_t capacity, int *vertex_count)
{
    size_t faces = sizeof(crossbow_far_faces)/sizeof(crossbow_far_faces[0]);
    if (!vertices || !vertex_count || capacity < faces*3u*8u) return 0;
    for (size_t i = 0; i < faces; ++i) {
        weapon_strip_triangle(vertices+i*24u, crossbow_far_points, crossbow_far_faces[i].a,
            crossbow_far_faces[i].b, crossbow_far_faces[i].c, crossbow_far_faces[i].material);
    }
    *vertex_count = (int)(faces*3u);
    return 1;
}

int csb_v22_crossbow_textures(const uint8_t palette[16][3], uint8_t *color,
                              uint8_t *detail, size_t capacity)
{
    static const int indices[8] = {5,3,12,2,13,13,15,15};
    if (!csb_v22_wood_club_textures(palette, color, detail, capacity)) return 0;
    for (int y = 0; y < 64; ++y) for (int x = 0; x < 128; ++x) {
        size_t i = ((size_t)y*128u+x)*4u;
        int material = indices[x/16];
        for (int c = 0; c < 3; ++c)
            color[i+c] = (uint8_t)(palette[material][c]*255.0f/63.0f+0.5f);
        if (x >= 32) {
            detail[i] = detail[i+1] = 128;
            detail[i+2] = 255;
            detail[i+3] = x < 96 ? 85 : 211;
        }
    }
    return 1;
}

/* ReDMCSB DUNGEON.C G0237:132 maps weapon 28 to aspect 46.
 * DUNVIEW.C G0209:1470 selects G545 (DEFS.H M612:2391 + 47).
 * G0238:291 and G0210:1516 select G465–467 (M613:2388 + 11).
 * The broadside pose confirms the swept head and paired vanes. */
#include "csb_v22_slayer_mesh.inc"
#include "csb_v22_slayer_far_mesh.inc"

static void weapon_strip_triangle(float *triangle, const SwordPoint *points,
    int a, int b, int c, int strip)
{
    sword_triangle(triangle, points[a], points[b], points[c], 0);
    /* Split each metal-mask band into two 16-texel palette strips. */
    for (int j = 0; j < 3; ++j)
        triangle[j*8+3] = 0.125f*strip + 0.5f*triangle[j*8+3];
}

int csb_v22_slayer_build(float *vertices, size_t capacity, int *vertex_count)
{
    size_t faces = sizeof(slayer_faces)/sizeof(slayer_faces[0]);
    if (!vertices || !vertex_count || capacity < faces*3u*8u) return 0;
    for (size_t i = 0; i < faces; ++i) {
        weapon_strip_triangle(vertices+i*24u, slayer_points,
            slayer_faces[i].a, slayer_faces[i].b, slayer_faces[i].c, slayer_faces[i].material);
    }
    *vertex_count = (int)(faces*3u);
    return 1;
}

int csb_v22_distant_slayer_build(float *vertices, size_t capacity, int *vertex_count)
{
    size_t faces = sizeof(slayer_far_faces)/sizeof(slayer_far_faces[0]);
    if (!vertices || !vertex_count || capacity < faces*3u*8u) return 0;
    for (size_t i = 0; i < faces; ++i) {
        weapon_strip_triangle(vertices+i*24u, slayer_far_points,
            slayer_far_faces[i].a, slayer_far_faces[i].b, slayer_far_faces[i].c, slayer_far_faces[i].material);
    }
    *vertex_count = (int)(faces*3u);
    return 1;
}

static int weapon_wood_palette(const uint8_t palette[16][3], uint8_t *color,
                                uint8_t *detail, size_t capacity,
                                const int indices[8], const int roughness[8])
{
    if (!csb_v22_wood_club_textures(palette, color, detail, capacity)) return 0;
    for (int y = 0; y < 64; ++y) for (int x = 0; x < 128; ++x) {
        size_t i = ((size_t)y*128u+x)*4u;
        int material = indices[x/16];
        for (int c = 0; c < 3; ++c)
            color[i+c] = (uint8_t)(palette[material][c]*255.0f/63.0f+0.5f);
        if (x >= 32) {
            detail[i] = detail[i+1] = 128;
            detail[i+2] = 255;
        }
        detail[i+3] = (uint8_t)roughness[x/16];
    }
    return 1;
}

int csb_v22_slayer_textures(const uint8_t palette[16][3], uint8_t *color,
                           uint8_t *detail, size_t capacity)
{
    static const int indices[8] = {0,2,15,13,6,7,13,13};
    static const int roughness[8] = {163,155,85,110,215,202,161,161};
    return weapon_wood_palette(palette, color, detail, capacity, indices, roughness);
}

int csb_v22_arrow_textures(const uint8_t palette[16][3], uint8_t *color,
                          uint8_t *detail, size_t capacity)
{
    static const int indices[8] = {5,3,15,13,8,11,13,13};
    static const int roughness[8] = {182,192,85,110,215,205,161,161};
    return weapon_wood_palette(palette, color, detail, capacity, indices, roughness);
}

int csb_v22_slayer_flight_transform(float *vertices, int vertex_count,
                                    int relative_direction, float x, float z)
{
    /* The arrow points along local -X. C14's event direction is relative
     * to the party, with north along camera -Z. */
    static const float dx[4] = {0,1,0,-1}, dz[4] = {-1,0,1,0};
    if (!vertices || vertex_count < 1 || relative_direction < 0 ||
        relative_direction > 3 || !isfinite(x) || !isfinite(z)) return 0;
    float forward_x = dx[relative_direction], forward_z = dz[relative_direction];
    for (int i = 0; i < vertex_count; ++i) {
        float *v = vertices + i*8;
        float px=v[0], pz=v[2], nx=v[5], nz=v[7];
        v[0] = x-forward_x*px+forward_z*pz;
        v[1] += 0.5f-0.85f*0.9f/82.0f;
        v[2] = z-forward_z*px-forward_x*pz;
        v[5] = -forward_x*nx+forward_z*nz;
        v[7] = -forward_z*nx-forward_x*nz;
    }
    return 1;
}

/* ReDMCSB DUNGEON.C G0237:131 maps weapon 27 to aspect 16.
 * DUNVIEW.C G0209:1440 selects G515 (DEFS.H M612:2391 + 17).
 * G0238:290 and G0210:1512 select G454–456 (M613:2388 + 0).
 * G515 faces right. The shaft shares the Slayer flight axis. */
#include "csb_v22_arrow_mesh.inc"
#include "csb_v22_arrow_far_mesh.inc"

int csb_v22_arrow_build(float *vertices, size_t capacity, int *vertex_count)
{
    size_t faces = sizeof(arrow_faces)/sizeof(arrow_faces[0]);
    if (!vertices || !vertex_count || capacity < faces*3u*8u) return 0;
    for (size_t i = 0; i < faces; ++i) {
        weapon_strip_triangle(vertices+i*24u, arrow_points,
            arrow_faces[i].a, arrow_faces[i].b, arrow_faces[i].c, arrow_faces[i].material);
    }
    *vertex_count = (int)(faces*3u);
    return 1;
}

int csb_v22_distant_arrow_build(float *vertices, size_t capacity, int *vertex_count)
{
    size_t faces = sizeof(arrow_far_faces)/sizeof(arrow_far_faces[0]);
    if (!vertices || !vertex_count || capacity < faces*3u*8u) return 0;
    for (size_t i = 0; i < faces; ++i) {
        weapon_strip_triangle(vertices+i*24u, arrow_far_points,
            arrow_far_faces[i].a, arrow_far_faces[i].b, arrow_far_faces[i].c, arrow_far_faces[i].material);
    }
    *vertex_count = (int)(faces*3u);
    return 1;
}

/* ReDMCSB DUNGEON.C G0237:107 maps weapon 3 to aspect 37.
 * DUNVIEW.C G0209:1461 and F0115:4927-4933 add 38 to DEFS.H M612:2391.
 * OBJECT.C F0033:200-206 selects G042 icons 14/15 by charge. Both
 * inform the glove silhouette. Floor and thrown views share G536. */
#include "csb_v22_flamitt_mesh.inc"

int csb_v22_flamitt_build(float *vertices, size_t capacity, int *vertex_count)
{
    size_t faces = sizeof(flamitt_faces)/sizeof(flamitt_faces[0]);
    if (!vertices || !vertex_count || capacity < faces*3u*8u) return 0;
    for (size_t i = 0; i < faces; ++i) {
        sword_triangle(vertices+i*24u,
            flamitt_points[flamitt_faces[i].a],
            flamitt_points[flamitt_faces[i].b],
            flamitt_points[flamitt_faces[i].c],
            flamitt_faces[i].material);
    }
    *vertex_count = (int)(faces*3u);
    return 1;
}

#include "csb_v22_flamitt_far_mesh.inc"

int csb_v22_distant_flamitt_build(float *vertices, size_t capacity, int *vertex_count)
{
    size_t faces = sizeof(flamitt_far_faces)/sizeof(flamitt_far_faces[0]);
    if (!vertices || !vertex_count || capacity < faces*3u*8u) return 0;
    for (size_t i = 0; i < faces; ++i) {
        sword_triangle(vertices+i*24u,
            flamitt_far_points[flamitt_far_faces[i].a],
            flamitt_far_points[flamitt_far_faces[i].b],
            flamitt_far_points[flamitt_far_faces[i].c],
            flamitt_far_faces[i].material);
    }
    *vertex_count = (int)(faces*3u);
    return 1;
}

int csb_v22_flamitt_textures(const uint8_t palette[16][3], uint8_t *color,
                              uint8_t *detail, size_t capacity)
{
    static const int indices[4] = {8,0,12,1};
    static const int roughness[4] = {95,194,163,178};
    if (!csb_v22_dagger_textures(palette, color, detail, capacity)) return 0;
    for (int y = 0; y < 64; ++y) for (int x = 0; x < 128; ++x) {
        size_t i = ((size_t)y*128u+x)*4u;
        int band = x/32;
        float grain = sinf(x*0.8f+y*1.1f)*cosf(y*0.9f);
        for (int c = 0; c < 3; ++c)
            color[i+c] = (uint8_t)(palette[indices[band]][c]*255.0f/63.0f+0.5f);
        detail[i] = (uint8_t)(128+grain*7);
        detail[i+1] = (uint8_t)(128+grain*8);
        detail[i+2] = 254;
        detail[i+3] = (uint8_t)(roughness[band]+grain*8);
    }
    return 1;
}

/* ReDMCSB DUNGEON.C G0237:137 maps weapon 33 to aspect 50.
 * DUNVIEW.C G0209:1474 and F0115:4927-4933 add 51 to DEFS.H M612:2391.
 * F31E/J G549 turns down again beyond the fork at column 42. */
#include "csb_v22_stick_mesh.inc"

int csb_v22_stick_build(float *vertices, size_t capacity, int *vertex_count)
{
    size_t faces = sizeof(stick_faces)/sizeof(stick_faces[0]);
    if (!vertices || !vertex_count || capacity < faces*3u*8u) return 0;
    for (size_t i = 0; i < faces; ++i) {
        sword_triangle(vertices+i*24u,
            stick_points[stick_faces[i].a],
            stick_points[stick_faces[i].b],
            stick_points[stick_faces[i].c],
            stick_faces[i].material);
    }
    *vertex_count = (int)(faces*3u);
    return 1;
}

#include "csb_v22_stick_far_mesh.inc"

int csb_v22_distant_stick_build(float *vertices, size_t capacity, int *vertex_count)
{
    size_t faces = sizeof(stick_far_faces)/sizeof(stick_far_faces[0]);
    if (!vertices || !vertex_count || capacity < faces*3u*8u) return 0;
    for (size_t i = 0; i < faces; ++i) {
        sword_triangle(vertices+i*24u,
            stick_far_points[stick_far_faces[i].a],
            stick_far_points[stick_far_faces[i].b],
            stick_far_points[stick_far_faces[i].c],
            stick_far_faces[i].material);
    }
    *vertex_count = (int)(faces*3u);
    return 1;
}

/* ReDMCSB DUNGEON.C G0237:133-134 assigns aspect 47 to weapon 30
 * (Rock). The Sling is weapon 29, aspect 11. DUNVIEW.C G0209:1471
 * and F0115:4927-4933 add 48 to DEFS.H M612:2391 for G546. */
#include "csb_v22_rock_mesh.inc"

int csb_v22_rock_build(float *vertices, size_t capacity, int *vertex_count)
{
    size_t faces = sizeof(rock_faces)/sizeof(rock_faces[0]);
    if (!vertices || !vertex_count || capacity < faces*3u*8u) return 0;
    for (size_t i = 0; i < faces; ++i) {
        sword_triangle(vertices+i*24u,
            rock_points[rock_faces[i].a],
            rock_points[rock_faces[i].b],
            rock_points[rock_faces[i].c],
            rock_faces[i].material);
    }
    *vertex_count = (int)(faces*3u);
    return 1;
}

#include "csb_v22_rock_far_mesh.inc"

int csb_v22_distant_rock_build(float *vertices, size_t capacity, int *vertex_count)
{
    size_t faces = sizeof(rock_far_faces)/sizeof(rock_far_faces[0]);
    if (!vertices || !vertex_count || capacity < faces*3u*8u) return 0;
    for (size_t i = 0; i < faces; ++i) {
        sword_triangle(vertices+i*24u,
            rock_far_points[rock_far_faces[i].a],
            rock_far_points[rock_far_faces[i].b],
            rock_far_points[rock_far_faces[i].c],
            rock_far_faces[i].material);
    }
    *vertex_count = (int)(faces*3u);
    return 1;
}

/* ReDMCSB DUNGEON.C G0237:136 maps weapon 32 to aspect 49.
 * DUNVIEW.C G0209:1473 and F0115:4927-4933 add 50 to DEFS.H M612:2391.
 * G0238:295 selects G0210:1521, relative 26 from M613:2388 in flight. */
#include "csb_v22_throwing_star_mesh.inc"

int csb_v22_throwing_star_build(float *vertices, size_t capacity, int *vertex_count)
{
    size_t faces = sizeof(throwing_star_faces)/sizeof(throwing_star_faces[0]);
    if (!vertices || !vertex_count || capacity < faces*3u*8u) return 0;
    for (size_t i = 0; i < faces; ++i) {
        sword_triangle(vertices+i*24u,
            throwing_star_points[throwing_star_faces[i].a],
            throwing_star_points[throwing_star_faces[i].b],
            throwing_star_points[throwing_star_faces[i].c],
            throwing_star_faces[i].material);
    }
    *vertex_count = (int)(faces*3u);
    return 1;
}

#include "csb_v22_throwing_star_far_mesh.inc"

int csb_v22_distant_throwing_star_build(float *vertices, size_t capacity, int *vertex_count)
{
    size_t faces = sizeof(throwing_star_far_faces)/sizeof(throwing_star_far_faces[0]);
    if (!vertices || !vertex_count || capacity < faces*3u*8u) return 0;
    for (size_t i = 0; i < faces; ++i) {
        sword_triangle(vertices+i*24u,
            throwing_star_far_points[throwing_star_far_faces[i].a],
            throwing_star_far_points[throwing_star_far_faces[i].b],
            throwing_star_far_points[throwing_star_far_faces[i].c],
            throwing_star_far_faces[i].material);
    }
    *vertex_count = (int)(faces*3u);
    return 1;
}

int csb_v22_throwing_star_textures(const uint8_t palette[16][3], uint8_t *color,
                                    uint8_t *detail, size_t capacity)
{
    /* The F31E/J bevel changes from index 15 in G548 to 13 in G480/481.
     * Both poses share the dark steel and black trailing bevel. */
    static const int indices[4] = {15, 1, 0, 13};
    static const uint8_t roughness[4] = {58, 122, 151, 58};
    if (!palette || !color || !detail || capacity < CSB_V22_CHEST_TEXTURE_BYTES)
        return 0;
    for (int i = 0; i < 16; ++i) for (int c = 0; c < 3; ++c)
        if (palette[i][c] > 63) return 0;
    for (int y = 0; y < 64; ++y) for (int x = 0; x < 128; ++x) {
        size_t i = ((size_t)y*128u+x)*4u;
        int band = x/32;
        for (int c = 0; c < 3; ++c)
            color[i+c] = (uint8_t)(palette[indices[band]][c]*255.0f/63.0f+0.5f);
        color[i+3] = 255;
        detail[i] = detail[i+1] = 128;
        detail[i+2] = 255;
        detail[i+3] = roughness[band];
    }
    return 1;
}

static void reverse_flight_triangle_winding(float *vertices, int vertex_count)
{
    for (int i = 0; i < vertex_count; i += 3)
        for (int c = 0; c < 8; ++c) {
            float t = vertices[(i+1)*8+c];
            vertices[(i+1)*8+c] = vertices[(i+2)*8+c];
            vertices[(i+2)*8+c] = t;
        }
}

int csb_v22_throwing_star_flight_transform(float *vertices, int vertex_count,
                                           int direction, float x, float z)
{
    static const float dx[4] = {0,1,0,-1}, dz[4] = {-1,0,1,0};
    if (!vertices || vertex_count < 3 || vertex_count % 3 || direction < 0 || direction > 3 ||
        !isfinite(x) || !isfinite(z)) return 0;
    for (int i = 0; i < vertex_count; ++i) {
        float *v = vertices+i*8;
        float px=v[0], py=v[1], pz=v[2], nx=v[5], ny=v[6], nz=v[7];
        if (v[3] < 0.25f) v[3] += 0.75f; /* G480/481 bevel */
        v[0] = x + dx[direction]*px + dz[direction]*py;
        /* DUNVIEW.C F0115:5741-5777 mirrors G481 for a rightward
         * throw. Rolling the star upright puts its lower edge on top,
         * giving that reflection on the half-turn symmetric blades. */
        v[1] = 0.5f + pz;
        v[2] = z + dz[direction]*px - dx[direction]*py;
        v[5] = dx[direction]*nx + dz[direction]*ny;
        v[6] = nz;
        v[7] = dz[direction]*nx - dx[direction]*ny;
    }
    return 1;
}

/* ReDMCSB DUNGEON.C G0237:135 maps weapon 31 to aspect 48.
 * DUNVIEW.C G0209:1472 and F0115:4927-4933 add 49 to DEFS.H M612:2391.
 * G0238:294 selects G0210:1519, relative 20 from M613:2388 in flight. */
#include "csb_v22_dart_mesh.inc"
#include "csb_v22_dart_far_mesh.inc"

int csb_v22_dart_build(float *vertices, size_t capacity, int *vertex_count)
{
    size_t faces = sizeof(dart_faces)/sizeof(dart_faces[0]);
    if (!vertices || !vertex_count || capacity < faces*3u*8u) return 0;
    for (size_t i = 0; i < faces; ++i) {
        weapon_strip_triangle(vertices+i*24u, dart_points,
            dart_faces[i].a, dart_faces[i].b, dart_faces[i].c, dart_faces[i].material);
    }
    *vertex_count = (int)(faces*3u);
    return 1;
}

int csb_v22_distant_dart_build(float *vertices, size_t capacity, int *vertex_count)
{
    size_t faces = sizeof(dart_far_faces)/sizeof(dart_far_faces[0]);
    if (!vertices || !vertex_count || capacity < faces*3u*8u) return 0;
    for (size_t i = 0; i < faces; ++i) {
        weapon_strip_triangle(vertices+i*24u, dart_far_points,
            dart_far_faces[i].a, dart_far_faces[i].b, dart_far_faces[i].c, dart_far_faces[i].material);
    }
    *vertex_count = (int)(faces*3u);
    return 1;
}

int csb_v22_dart_textures(const uint8_t palette[16][3], uint8_t *color,
                          uint8_t *detail, size_t capacity)
{
    static const int indices[8] = {1,2,8,15,4,0,12,13};
    static const uint8_t roughness[8] = {145,145,85,85,215,100,114,80};
    if (!palette || !color || !detail || capacity < CSB_V22_CHEST_TEXTURE_BYTES)
        return 0;
    for (int i = 0; i < 16; ++i) for (int c = 0; c < 3; ++c)
        if (palette[i][c] > 63) return 0;
    for (int y = 0; y < 64; ++y) for (int x = 0; x < 128; ++x) {
        size_t i = ((size_t)y*128u+x)*4u;
        int strip = x/16;
        for (int c = 0; c < 3; ++c)
            color[i+c] = (uint8_t)(palette[indices[strip]][c]*255.0f/63.0f + 0.5f);
        color[i+3] = 255;
        detail[i] = detail[i+1] = 128;
        detail[i+2] = 255;
        detail[i+3] = roughness[strip];
    }
    return 1;
}

int csb_v22_dart_flight_transform(float *vertices, int vertex_count,
                                  int relative_direction, float x, float z)
{
    if (!csb_v22_slayer_flight_transform(vertices, vertex_count,
                                         relative_direction, x, z)) return 0;
    /* G474-476 use a white point and lighter shaft than G547. */
    for (int i = 0; i < vertex_count; ++i) {
        float *u = &vertices[i*8+3];
        if (*u < 0.125f || (*u >= 0.25f && *u < 0.375f)) *u += 0.125f;
    }
    return 1;
}

int csb_v22_arrow_flight_transform(float *vertices, int vertex_count,
                                    int relative_direction, float x, float z)
{
    if (relative_direction < 0 || relative_direction > 3) return 0;
    return csb_v22_slayer_flight_transform(vertices, vertex_count,
                                           (relative_direction+2)&3, x, z);
}

int csb_v22_blade_flight_transform(float *vertices, int vertex_count,
                                    int graphic, int direction, float x, float z)
{
    static const float dx[4] = {0, 1, 0, -1}, dz[4] = {-1, 0, 1, 0};
    if (!vertices || vertex_count < 3 || vertex_count % 3 || direction < 0 || direction > 3 ||
        (graphic != 511 && graphic != 512 && graphic != 516) ||
        !isfinite(x) || !isfinite(z)) return 0;
    for (int i = 0; i < vertex_count; ++i) {
        float *v = vertices + i*8;
        float px = v[0], py = v[2], pz = v[1] - 0.0132f;
        float nx = v[5], ny = v[6], nz = v[7];
        if (graphic == 511) {
            /* Invert the floor projection and apply its transpose to normals.
             * The strip is constant across the triangle. */
            const float unit = 0.9f/82.0f;
            int band = v[3] >= 0 && v[3] < 1 ? (int)(v[3]*4) : 0;
            SwordFit fit = sword_floor[band];
            py = (py - fit.z0*unit)/fit.zz;
            px = (px - fit.x0*unit - fit.xz*py)/fit.xx;
            pz = v[1] - 1.48f*unit;
            nx = fit.xx*v[5];
            nz = fit.xz*v[5] + fit.zz*v[7];
            float length = sqrtf(nx*nx+ny*ny+nz*nz);
            nx /= length; ny /= length; nz /= length;
        } else if (graphic == 516) {
            /* Undo the G516 floor fit before applying the C14 direction.
             * Positions use its inverse and normals its transpose. */
            const float unit = 0.9f/82.0f;
            float det = dagger_xx*dagger_zz - dagger_xz*dagger_zx;
            float u = px - dagger_x0*unit, w = py - dagger_z0*unit;
            px = (dagger_zz*u - dagger_xz*w)/det;
            py = (dagger_xx*w - dagger_zx*u)/det;
            pz = v[1] - 1.12f*unit;
            nx = dagger_xx*v[5] + dagger_zx*v[7];
            nz = dagger_xz*v[5] + dagger_zz*v[7];
            float length = sqrtf(nx*nx+ny*ny+nz*nz);
            nx /= length; ny /= length; nz /= length;
        }
        v[0] = x + dx[direction]*px + dz[direction]*pz;
        v[1] = 0.5f - py;
        v[2] = z + dz[direction]*px - dx[direction]*pz;
        v[5] = dx[direction]*nx + dz[direction]*ny;
        v[6] = -nz;
        v[7] = dz[direction]*nx - dx[direction]*ny;
    }
    /* This basis also reflects the mesh while transforming its normals. */
    reverse_flight_triangle_winding(vertices, vertex_count);
    return 1;
}

int csb_v22_club_flight_transform(float *vertices, int vertex_count,
                                   int object_graphic, int projectile_graphic,
                                   int flags, float x, float z)
{
    /* F31 468..473 show the clubs diagonally. These directions follow the
     * head-to-grip axes in those source images. F0115 supplies the flips. */
    static const float head_x[6] = {0.62f,-0.55f,-0.72f,0.55f,-0.55f,-0.75f};
    static const float head_y[6] = {0.7846f,0.8352f,0.6940f,0.8352f,0.8352f,0.6614f};
    int index = projectile_graphic - 468;
    if (!vertices || vertex_count < 3 || vertex_count % 3 || flags < 0 ||
        flags > 3 || !isfinite(x) || !isfinite(z) ||
        (object_graphic != 543 && object_graphic != 542) || index < 0 || index > 5 ||
        (object_graphic == 543 ? index >= 3 : index < 3)) return 0;
    float sign = object_graphic == 543 ? -1.0f : 1.0f;
    float cx = sign*head_x[index], cy = sign*head_y[index];
    float sx = flags & 1 ? -1.0f : 1.0f, sy = flags & 2 ? -1.0f : 1.0f;
    float depth = object_graphic == 543 ? 0.060f : 0.050f;
    for (int i = 0; i < vertex_count; ++i) {
        float *v = vertices + i*8;
        float px = v[0], py = v[2], pz = v[1] - depth;
        float nx = v[5], ny = v[7], nz = v[6];
        v[0] = x + sx*(cx*px + cy*py);
        v[1] = 0.5f + sy*(cy*px - cx*py);
        v[2] = z + pz;
        v[5] = sx*(cx*nx + cy*ny);
        v[6] = sy*(cy*nx - cx*ny);
        v[7] = nz;
    }
    if (sx*sy < 0) {
        /* Reflection reverses triangle winding. */
        for (int i = 0; i < vertex_count; i += 3)
            for (int c = 0; c < 8; ++c) {
                float t = vertices[(i+1)*8+c];
                vertices[(i+1)*8+c] = vertices[(i+2)*8+c];
                vertices[(i+2)*8+c] = t;
            }
    }
    return 1;
}

/* ReDMCSB DUNGEON.C G0237:108,133,138,141-143 maps six weapons,
 * including Sling, to aspect 11. DUNVIEW.C G0209:1435 and F0115:4927-4933
 * add 12 to DEFS.H M612:2391. G510 has one ferrule at the left. */
#include "csb_v22_staff_mesh.inc"
#include "csb_v22_staff_far_mesh.inc"

int csb_v22_staff_build(float *vertices, size_t capacity, int *vertex_count)
{
    size_t faces = sizeof(staff_faces)/sizeof(staff_faces[0]);
    if (!vertices || !vertex_count || capacity < faces*3u*8u) return 0;
    for (size_t i = 0; i < faces; ++i) {
        weapon_strip_triangle(vertices+i*24u, staff_points, staff_faces[i].a,
            staff_faces[i].b, staff_faces[i].c, staff_faces[i].material);
    }
    *vertex_count = (int)(faces*3u);
    return 1;
}

int csb_v22_distant_staff_build(float *vertices, size_t capacity, int *vertex_count)
{
    size_t faces = sizeof(staff_far_faces)/sizeof(staff_far_faces[0]);
    if (!vertices || !vertex_count || capacity < faces*3u*8u) return 0;
    for (size_t i = 0; i < faces; ++i) {
        weapon_strip_triangle(vertices+i*24u, staff_far_points, staff_far_faces[i].a,
            staff_far_faces[i].b, staff_far_faces[i].c, staff_far_faces[i].material);
    }
    *vertex_count = (int)(faces*3u);
    return 1;
}

int csb_v22_staff_textures(const uint8_t palette[16][3], uint8_t *color,
                           uint8_t *detail, size_t capacity)
{
    static const int indices[8] = {5,3,2,13,1,1,1,1};
    static const int roughness[8] = {172,184,115,86,143,143,143,143};
    return weapon_wood_palette(palette, color, detail, capacity, indices, roughness);
}

/* ReDMCSB DUNGEON.C G0237:124-125 maps Mace and Mace of Order
 * to object aspect 21. DUNVIEW.C G0209:1445 and F0115:4927-4933
 * add 22 to DEFS.H M612:2391 for G520. The two 0x2000 entries
 * in G0238:283-284 keep this aspect in flight (F0142:1219-1226). */
#include "csb_v22_mace_mesh.inc"

int csb_v22_mace_build(float *vertices, size_t capacity, int *vertex_count)
{
    size_t faces = sizeof(mace_faces)/sizeof(mace_faces[0]);
    if (!vertices || !vertex_count || capacity < faces*3u*8u) return 0;
    for (size_t i = 0; i < faces; ++i) {
        float *triangle = vertices+i*24u;
        sword_triangle(triangle, mace_points[mace_faces[i].a],
                       mace_points[mace_faces[i].b], mace_points[mace_faces[i].c], 0);
        /* Split each metal-mask band into two 16-texel palette strips. */
        for (int j = 0; j < 3; ++j)
            triangle[j*8+3] = 0.125f*mace_faces[i].material + 0.5f*triangle[j*8+3];
    }
    *vertex_count = (int)(faces*3u);
    return 1;
}

int csb_v22_mace_textures(const uint8_t palette[16][3], uint8_t *color,
                           uint8_t *detail, size_t capacity)
{
    static const int indices[8] = {5,3,0,15,1,12,12,12};
    static const int roughness[8] = {172,184,121,75,140,110,110,110};
    return weapon_wood_palette(palette, color, detail, capacity, indices, roughness);
}

/* ReDMCSB DUNGEON.C G0237:120 maps Vorpal Blade to aspect 42.
 * DUNVIEW.C G0209:1466 and F0115:4927-4933 add 43 to DEFS.H M612:2391.
 * G0238:279 and F0142:1219-1226 keep G541 in flight (ordinal zero). */
#include "csb_v22_vorpal_blade_mesh.inc"
#include "csb_v22_vorpal_blade_far_mesh.inc"

int csb_v22_vorpal_blade_build(float *vertices, size_t capacity, int *vertex_count)
{
    size_t faces = sizeof(vorpal_blade_faces)/sizeof(vorpal_blade_faces[0]);
    if (!vertices || !vertex_count || capacity < faces*3u*8u) return 0;
    for (size_t i = 0; i < faces; ++i) {
        weapon_strip_triangle(vertices+i*24u, vorpal_blade_points,
            vorpal_blade_faces[i].a, vorpal_blade_faces[i].b,
            vorpal_blade_faces[i].c, vorpal_blade_faces[i].material);
    }
    *vertex_count = (int)(faces*3u);
    return 1;
}

int csb_v22_distant_vorpal_blade_build(float *vertices, size_t capacity, int *vertex_count)
{
    size_t faces = sizeof(vorpal_blade_far_faces)/sizeof(vorpal_blade_far_faces[0]);
    if (!vertices || !vertex_count || capacity < faces*3u*8u) return 0;
    for (size_t i = 0; i < faces; ++i) {
        weapon_strip_triangle(vertices+i*24u, vorpal_blade_far_points,
            vorpal_blade_far_faces[i].a, vorpal_blade_far_faces[i].b,
            vorpal_blade_far_faces[i].c, vorpal_blade_far_faces[i].material);
    }
    *vertex_count = (int)(faces*3u);
    return 1;
}

int csb_v22_vorpal_blade_textures(const uint8_t palette[16][3], uint8_t *color,
                                 uint8_t *detail, size_t capacity)
{
    /* The guard and ridge share index 12. The silver grip wrap has
     * three shades in F31 G541, including the dark return at (10,8). */
    static const int indices[8] = {5,3,0,12,0,1,13,2};
    static const int roughness[8] = {174,196,104,75,135,139,83,121};
    return weapon_wood_palette(palette, color, detail, capacity, indices, roughness);
}

/* ReDMCSB DUNGEON.C G0237:144 maps weapon 40 to aspect 51.
 * DUNVIEW.C G0209:1475 adds 52 to DEFS.H M612:2391 for G550.
 * F31E M564 entry 64 names the Serpent Staff. C064 on G044 shows
 * its red eye. G0238:303 and F0142:1219-1226 keep G550 in flight. */
#include "csb_v22_serpent_staff_mesh.inc"
#include "csb_v22_serpent_staff_far_mesh.inc"

int csb_v22_serpent_staff_build(float *vertices, size_t capacity, int *vertex_count)
{
    size_t faces = sizeof(serpent_staff_faces)/sizeof(serpent_staff_faces[0]);
    if (!vertices || !vertex_count || capacity < faces*3u*8u) return 0;
    for (size_t i = 0; i < faces; ++i) {
        weapon_strip_triangle(vertices+i*24u, serpent_staff_points,
            serpent_staff_faces[i].a, serpent_staff_faces[i].b,
            serpent_staff_faces[i].c, serpent_staff_faces[i].material);
    }
    *vertex_count = (int)(faces*3u);
    return 1;
}

int csb_v22_distant_serpent_staff_build(float *vertices, size_t capacity, int *vertex_count)
{
    size_t faces = sizeof(serpent_staff_far_faces)/sizeof(serpent_staff_far_faces[0]);
    if (!vertices || !vertex_count || capacity < faces*3u*8u) return 0;
    for (size_t i = 0; i < faces; ++i) {
        weapon_strip_triangle(vertices+i*24u, serpent_staff_far_points,
            serpent_staff_far_faces[i].a, serpent_staff_far_faces[i].b,
            serpent_staff_far_faces[i].c, serpent_staff_far_faces[i].material);
    }
    *vertex_count = (int)(faces*3u);
    return 1;
}

int csb_v22_serpent_staff_textures(const uint8_t palette[16][3], uint8_t *color,
                                 uint8_t *detail, size_t capacity)
{
    static const int indices[8] = {7,6,13,1,2,2,8,8};
    static const uint8_t roughness[8] = {150,173,88,118,134,134,55,55};
    return blade_palette(palette, color, detail, capacity, indices, roughness);
}

/* ReDMCSB DUNGEON.C G0237:146 maps weapon 42 to aspect 30.
 * DUNVIEW.C G0209:1454 adds 31 to DEFS.H M612:2391 for G529.
 * F31E M564 entry 66 names the Sceptre of Lyf. G0238:305 and
 * F0142:1219-1226 keep the same object aspect in flight. */
#include "csb_v22_sceptre_mesh.inc"
#include "csb_v22_sceptre_far_mesh.inc"

int csb_v22_sceptre_build(float *vertices, size_t capacity, int *vertex_count)
{
    size_t faces = sizeof(sceptre_faces)/sizeof(sceptre_faces[0]);
    if (!vertices || !vertex_count || capacity < faces*3u*8u) return 0;
    for (size_t i = 0; i < faces; ++i)
        sword_triangle(vertices+i*24u, sceptre_points[sceptre_faces[i].a],
                       sceptre_points[sceptre_faces[i].b],
                       sceptre_points[sceptre_faces[i].c], sceptre_faces[i].material);
    *vertex_count = (int)(faces*3u);
    return 1;
}

int csb_v22_distant_sceptre_build(float *vertices, size_t capacity, int *vertex_count)
{
    size_t faces = sizeof(sceptre_far_faces)/sizeof(sceptre_far_faces[0]);
    if (!vertices || !vertex_count || capacity < faces*3u*8u) return 0;
    for (size_t i = 0; i < faces; ++i)
        sword_triangle(vertices+i*24u, sceptre_far_points[sceptre_far_faces[i].a],
                       sceptre_far_points[sceptre_far_faces[i].b],
                       sceptre_far_points[sceptre_far_faces[i].c], sceptre_far_faces[i].material);
    *vertex_count = (int)(faces*3u);
    return 1;
}

int csb_v22_sceptre_textures(const uint8_t palette[16][3], uint8_t *color,
                             uint8_t *detail, size_t capacity)
{
    static const int indices[8] = {11,11,8,8,14,14,4,4};
    static const uint8_t roughness[8] = {97,97,128,128,65,65,53,53};
    return blade_palette(palette, color, detail, capacity, indices, roughness);
}

/* ReDMCSB DUNGEON.C G0237:145 maps weapon 41 to aspect 32.
 * DUNVIEW.C G0209:1456 adds 33 to DEFS.H M612:2391 for G531.
 * F31E M564 entry 65 names Dragon Spit. G0238:304 and
 * F0142:1219-1226 keep the same object aspect in flight. */
#include "csb_v22_dragon_spit_mesh.inc"
#include "csb_v22_dragon_spit_far_mesh.inc"

int csb_v22_dragon_spit_build(float *vertices, size_t capacity, int *vertex_count)
{
    size_t faces = sizeof(dragon_spit_faces)/sizeof(dragon_spit_faces[0]);
    if (!vertices || !vertex_count || capacity < faces*3u*8u) return 0;
    for (size_t i = 0; i < faces; ++i)
        sword_triangle(vertices+i*24u, dragon_spit_points[dragon_spit_faces[i].a],
                       dragon_spit_points[dragon_spit_faces[i].b],
                       dragon_spit_points[dragon_spit_faces[i].c], dragon_spit_faces[i].material);
    *vertex_count = (int)(faces*3u);
    return 1;
}

int csb_v22_distant_dragon_spit_build(float *vertices, size_t capacity, int *vertex_count)
{
    size_t faces = sizeof(dragon_spit_far_faces)/sizeof(dragon_spit_far_faces[0]);
    if (!vertices || !vertex_count || capacity < faces*3u*8u) return 0;
    for (size_t i = 0; i < faces; ++i)
        sword_triangle(vertices+i*24u, dragon_spit_far_points[dragon_spit_far_faces[i].a],
                       dragon_spit_far_points[dragon_spit_far_faces[i].b],
                       dragon_spit_far_points[dragon_spit_far_faces[i].c], dragon_spit_far_faces[i].material);
    *vertex_count = (int)(faces*3u);
    return 1;
}

int csb_v22_dragon_spit_textures(const uint8_t palette[16][3], uint8_t *color,
                                 uint8_t *detail, size_t capacity)
{
    static const int indices[8] = {12,12,12,12,8,8,5,5};
    static const uint8_t roughness[8] = {124,124,80,80,59,59,101,101};
    return blade_palette(palette, color, detail, capacity, indices, roughness);
}

/* ReDMCSB DUNGEON.C G0237:147 maps weapon 43 to aspect 65.
 * DUNVIEW.C G0209:1489 adds 66 to DEFS.H M612:2391 for G564.
 * F31E M564 entry 135 names the Horn of Fear. G0238:306 and
 * F0142:1219-1226 keep the same object aspect in flight. */
#include "csb_v22_horn_mesh.inc"
#include "csb_v22_horn_far_mesh.inc"

int csb_v22_horn_build(float *vertices, size_t capacity, int *vertex_count)
{
    size_t faces = sizeof(horn_faces)/sizeof(horn_faces[0]);
    if (!vertices || !vertex_count || capacity < faces*3u*8u) return 0;
    for (size_t i = 0; i < faces; ++i)
        sword_triangle(vertices+i*24u, horn_points[horn_faces[i].a],
                       horn_points[horn_faces[i].b],
                       horn_points[horn_faces[i].c], horn_faces[i].material);
    *vertex_count = (int)(faces*3u);
    return 1;
}

int csb_v22_distant_horn_build(float *vertices, size_t capacity, int *vertex_count)
{
    size_t faces = sizeof(horn_far_faces)/sizeof(horn_far_faces[0]);
    if (!vertices || !vertex_count || capacity < faces*3u*8u) return 0;
    for (size_t i = 0; i < faces; ++i)
        sword_triangle(vertices+i*24u, horn_far_points[horn_far_faces[i].a],
                       horn_far_points[horn_far_faces[i].b],
                       horn_far_points[horn_far_faces[i].c], horn_far_faces[i].material);
    *vertex_count = (int)(faces*3u);
    return 1;
}

int csb_v22_horn_textures(const uint8_t palette[16][3], uint8_t *color,
                          uint8_t *detail, size_t capacity)
{
    static const int indices[8] = {3,3,5,5,3,3,0,0};
    static const uint8_t roughness[8] = {134,134,92,92,168,168,213,213};
    return blade_palette(palette, color, detail, capacity, indices, roughness);
}

/* ReDMCSB DUNGEON.C G0237:139-140 maps Wand and Teowand (35/36)
 * to aspect 31. DUNVIEW.C G0209:1455 adds 32 to M612 for G530.
 * G0238:298-299 and F0142:1219-1226 keep this aspect in flight.
 * F31E M564 entries 59 and 60 have distinct G043 inventory icons. */
#include "csb_v22_wand_mesh.inc"

int csb_v22_wand_build(float *vertices, size_t capacity, int *vertex_count)
{
    size_t faces = sizeof(wand_faces)/sizeof(wand_faces[0]);
    if (!vertices || !vertex_count || capacity < faces*3u*8u) return 0;
    for (size_t i = 0; i < faces; ++i)
        sword_triangle(vertices+i*24u, wand_points[wand_faces[i].a],
                       wand_points[wand_faces[i].b],
                       wand_points[wand_faces[i].c], wand_faces[i].material);
    *vertex_count = (int)(faces*3u);
    return 1;
}

int csb_v22_wand_textures(const uint8_t palette[16][3], uint8_t *color,
                          uint8_t *detail, size_t capacity)
{
    static const int indices[8] = {0,0,3,3,5,5,3,3};
    static const uint8_t roughness[8] = {87,87,155,155,104,104,155,155};
    return blade_palette(palette, color, detail, capacity, indices, roughness);
}

/* ReDMCSB DUNGEON.C G0237:104-105 maps Eye of Time and Stormring
 * (0/1) to aspect 38. DUNVIEW.C G0209:1462 adds 39 to M612 for G537.
 * G0238:263-264 and F0142:1219-1226 keep this aspect in flight.
 * F31E M564 entries 16 and 18 have distinct G042 inventory icons. */
#include "csb_v22_ring_mesh.inc"

int csb_v22_ring_build(float *vertices, size_t capacity, int *vertex_count)
{
    size_t faces = sizeof(ring_faces)/sizeof(ring_faces[0]);
    if (!vertices || !vertex_count || capacity < faces*3u*8u) return 0;
    for (size_t i = 0; i < faces; ++i)
        sword_triangle(vertices+i*24u, ring_points[ring_faces[i].a],
                       ring_points[ring_faces[i].b],
                       ring_points[ring_faces[i].c], ring_faces[i].material);
    *vertex_count = (int)(faces*3u);
    return 1;
}

int csb_v22_ring_textures(const uint8_t palette[16][3], uint8_t *color,
                          uint8_t *detail, size_t capacity)
{
    static const int indices[8] = {11,11,11,11,0,0,0,0};
    static const uint8_t roughness[8] = {83,83,115,115,44,44,44,44};
    return blade_palette(palette, color, detail, capacity, indices, roughness);
}

/* ReDMCSB DUNGEON.C G0237:149 maps the complete Firestaff (45)
 * to aspect 82. DUNVIEW.C G0209:1506 adds 83 to M612 for G581.
 * G0238:308 and F0142:1219-1226 keep this aspect in flight.
 * Unlike the G538 form, G581 and G042 C028 show flames and a core. */
#include "csb_v22_complete_staff_mesh.inc"

int csb_v22_complete_staff_build(float *vertices, size_t capacity, int *vertex_count)
{
    size_t faces = sizeof(complete_staff_faces)/sizeof(complete_staff_faces[0]);
    if (!vertices || !vertex_count || capacity < faces*3u*8u) return 0;
    for (size_t i = 0; i < faces; ++i) {
        float *triangle = vertices+i*24u;
        sword_triangle(triangle, complete_staff_points[complete_staff_faces[i].a],
                       complete_staff_points[complete_staff_faces[i].b],
                       complete_staff_points[complete_staff_faces[i].c], 0);
        /* The blue guard edge shares the green strip's lower half. */
        unsigned band = complete_staff_faces[i].material;
        for (int j = 0; j < 3; ++j) {
            triangle[j*8+3] = 0.125f*(band % 8) + 0.5f*triangle[j*8+3];
            if (band == 0 || band == 8)
                triangle[j*8+4] = 0.5f*triangle[j*8+4] + (band == 8 ? 0.5f : 0);
        }
    }
    *vertex_count = (int)(faces*3u);
    return 1;
}

int csb_v22_complete_staff_textures(const uint8_t palette[16][3], uint8_t *color,
                                 uint8_t *detail, size_t capacity)
{
    static const int indices[8] = {7,6,12,0,8,11,4,15};
    static const uint8_t roughness[8] = {132,155,115,93,76,68,47,39};
    if (!blade_palette(palette, color, detail, capacity, indices, roughness)) return 0;
    for (int y = 32; y < 64; ++y) for (int x = 0; x < 16; ++x)
        for (int c = 0; c < 3; ++c)
            color[(y*128+x)*4+c] = (uint8_t)(palette[14][c]*255.0f/63.0f+0.5f);
    return 1;
}

/* ReDMCSB DUNGEON.C G0237:258 maps junk 50 to aspect 78.
 * DUNVIEW.C G0209:1502 adds 79 to M612 for G577. F0142:1226
 * retains this aspect in flight. M564 entry 193 names the Magnifier. */
#include "csb_v22_magnifier_mesh.inc"

int csb_v22_magnifier_build(float *vertices, size_t capacity, int *vertex_count)
{
    size_t faces = sizeof(magnifier_faces)/sizeof(magnifier_faces[0]);
    if (!vertices || !vertex_count || capacity < faces*3u*8u) return 0;
    for (size_t i = 0; i < faces; ++i) {
        float *triangle = vertices+i*24u;
        sword_triangle(triangle, magnifier_points[magnifier_faces[i].a],
                       magnifier_points[magnifier_faces[i].b],
                       magnifier_points[magnifier_faces[i].c], 0);
        /* Split each metal-mask band into two 16-texel palette strips. */
        for (int j = 0; j < 3; ++j)
            triangle[j*8+3] = 0.125f*magnifier_faces[i].material + 0.5f*triangle[j*8+3];
    }
    *vertex_count = (int)(faces*3u);
    return 1;
}

int csb_v22_magnifier_textures(const uint8_t palette[16][3], uint8_t *color,
                                 uint8_t *detail, size_t capacity)
{
    static const int indices[8] = {2,13,15,1,14,4,14,14};
    static const uint8_t roughness[8] = {132,99,69,150,44,32,44,44};
    return blade_palette(palette, color, detail, capacity, indices, roughness);
}

/* ReDMCSB DUNGEON.C G0237:257 maps junk 49 to aspect 77.
 * DUNVIEW.C G0209:1501 adds 78 to M612 for G576. F0142:1226
 * retains this aspect in flight. M564 entry 192 names the Lock Picks. */
#include "csb_v22_lock_picks_mesh.inc"
#include "csb_v22_lock_picks_far_mesh.inc"

int csb_v22_lock_picks_build(float *vertices, size_t capacity, int *vertex_count)
{
    size_t faces = sizeof(lock_picks_faces)/sizeof(lock_picks_faces[0]);
    if (!vertices || !vertex_count || capacity < faces*3u*8u) return 0;
    for (size_t i = 0; i < faces; ++i) {
        weapon_strip_triangle(vertices+i*24u, lock_picks_points,
            lock_picks_faces[i].a, lock_picks_faces[i].b,
            lock_picks_faces[i].c, lock_picks_faces[i].material);
    }
    *vertex_count = (int)(faces*3u);
    return 1;
}

int csb_v22_distant_lock_picks_build(float *vertices, size_t capacity, int *vertex_count)
{
    size_t faces = sizeof(lock_picks_far_faces)/sizeof(lock_picks_far_faces[0]);
    if (!vertices || !vertex_count || capacity < faces*3u*8u) return 0;
    for (size_t i = 0; i < faces; ++i) {
        weapon_strip_triangle(vertices+i*24u, lock_picks_far_points,
            lock_picks_far_faces[i].a, lock_picks_far_faces[i].b,
            lock_picks_far_faces[i].c, lock_picks_far_faces[i].material);
    }
    *vertex_count = (int)(faces*3u);
    return 1;
}

int csb_v22_lock_picks_textures(const uint8_t palette[16][3], uint8_t *color,
                                 uint8_t *detail, size_t capacity)
{
    static const int indices[8] = {5,3,5,3,15,15,15,15};
    static const uint8_t roughness[8] = {163,180,146,129,55,55,55,55};
    return blade_palette(palette, color, detail, capacity, indices, roughness);
}

/* ReDMCSB DUNGEON.C G0237:256 maps junk 48 to aspect 75.
 * DUNVIEW.C G0209:1499 adds 76 to M612 for G574. F0142:1226
 * retains this aspect in flight. M564 entry 139 names the Choker. */
#include "csb_v22_choker_mesh.inc"
#include "csb_v22_choker_far_mesh.inc"

int csb_v22_choker_build(float *vertices, size_t capacity, int *vertex_count)
{
    size_t faces = sizeof(choker_faces)/sizeof(choker_faces[0]);
    if (!vertices || !vertex_count || capacity < faces*3u*8u) return 0;
    for (size_t i = 0; i < faces; ++i) {
        weapon_strip_triangle(vertices+i*24u, choker_points,
            choker_faces[i].a, choker_faces[i].b,
            choker_faces[i].c, choker_faces[i].material);
    }
    *vertex_count = (int)(faces*3u);
    return 1;
}

int csb_v22_distant_choker_build(float *vertices, size_t capacity, int *vertex_count)
{
    size_t faces = sizeof(choker_far_faces)/sizeof(choker_far_faces[0]);
    if (!vertices || !vertex_count || capacity < faces*3u*8u) return 0;
    for (size_t i = 0; i < faces; ++i) {
        weapon_strip_triangle(vertices+i*24u, choker_far_points,
            choker_far_faces[i].a, choker_far_faces[i].b,
            choker_far_faces[i].c, choker_far_faces[i].material);
    }
    *vertex_count = (int)(faces*3u);
    return 1;
}

int csb_v22_choker_textures(const uint8_t palette[16][3], uint8_t *color,
                                 uint8_t *detail, size_t capacity)
{
    static const int indices[8] = {0,0,14,4,15,15,15,15};
    static const uint8_t roughness[8] = {161,134,48,33,81,81,81,81};
    return blade_palette(palette, color, detail, capacity, indices, roughness);
}

/* ReDMCSB DUNGEON.C G0237:254 maps junk 46 to aspect 73.
 * DUNVIEW.C G0209:1497 adds 74 to M612 for G572. F0142:1226
 * retains this aspect in flight. M564 entry 137 names the Rabbit's Foot. */
#include "csb_v22_rabbit_foot_mesh.inc"

int csb_v22_rabbit_foot_build(float *vertices, size_t capacity, int *vertex_count)
{
    size_t faces = sizeof(rabbit_foot_faces)/sizeof(rabbit_foot_faces[0]);
    if (!vertices || !vertex_count || capacity < faces*3u*8u) return 0;
    for (size_t i = 0; i < faces; ++i) {
        float *triangle = vertices+i*24u;
        sword_triangle(triangle, rabbit_foot_points[rabbit_foot_faces[i].a],
                       rabbit_foot_points[rabbit_foot_faces[i].b],
                       rabbit_foot_points[rabbit_foot_faces[i].c], 0);
        /* Split each metal-mask band into two 16-texel palette strips. */
        for (int j = 0; j < 3; ++j)
            triangle[j*8+3] = 0.125f*rabbit_foot_faces[i].material + 0.5f*triangle[j*8+3];
    }
    *vertex_count = (int)(faces*3u);
    return 1;
}

int csb_v22_rabbit_foot_textures(const uint8_t palette[16][3], uint8_t *color,
                                 uint8_t *detail, size_t capacity)
{
    static const int indices[8] = {15,13,0,0,11,11,11,11};
    static const uint8_t roughness[8] = {213,195,180,180,95,71,71,71};
    return blade_palette(palette, color, detail, capacity, indices, roughness);
}

/* ReDMCSB DUNGEON.C G0237:253 maps junk 45 to aspect 72.
 * DUNVIEW.C G0209:1496 adds 73 to M612 for G571. F0142:1226
 * retains this aspect in flight. M564 entry 136 names the Rope. */
#include "csb_v22_rope_mesh.inc"
#include "csb_v22_rope_far_mesh.inc"

static void rope_triangle(float *triangle, const SwordPoint *points,
    unsigned a, unsigned b, unsigned c, int material, unsigned sides, size_t count)
{
    sword_triangle(triangle, points[a], points[b], points[c], 0);
    /* Both Bob tubes use the same twelve-texel circumference. Unwrap
     * the final segment onto the right edge of the same palette strip. */
    const unsigned index[3] = {a, b, c};
    int seam = a%sides == sides-1 || b%sides == sides-1 || c%sides == sides-1;
    for (int j = 0; j < 3; ++j) {
        unsigned side = index[j]%sides;
        if (seam && !side) side = sides;
        triangle[j*8+3] = (16*material + 1.5f + 12.0f*side/sides)/128.0f;
        triangle[j*8+4] = 0.02f + 0.96f*(index[j]/sides)/(count/sides-1);
    }
}

int csb_v22_rope_build(float *vertices, size_t capacity, int *vertex_count)
{
    size_t faces = sizeof(rope_faces)/sizeof(rope_faces[0]);
    if (!vertices || !vertex_count || capacity < faces*3u*8u) return 0;
    for (size_t i = 0; i < faces; ++i) {
        rope_triangle(vertices+i*24u, rope_points, rope_faces[i].a, rope_faces[i].b,
            rope_faces[i].c, rope_faces[i].material, 12, sizeof(rope_points)/sizeof(rope_points[0]));
    }
    *vertex_count = (int)(faces*3u);
    return 1;
}

int csb_v22_distant_rope_build(float *vertices, size_t capacity, int *vertex_count)
{
    size_t faces = sizeof(rope_far_faces)/sizeof(rope_far_faces[0]);
    if (!vertices || !vertex_count || capacity < faces*3u*8u) return 0;
    for (size_t i = 0; i < faces; ++i) {
        rope_triangle(vertices+i*24u, rope_far_points, rope_far_faces[i].a, rope_far_faces[i].b,
            rope_far_faces[i].c, rope_far_faces[i].material, 8, sizeof(rope_far_points)/sizeof(rope_far_points[0]));
    }
    *vertex_count = (int)(faces*3u);
    return 1;
}

int csb_v22_rope_textures(const uint8_t palette[16][3], uint8_t *color,
                                 uint8_t *detail, size_t capacity)
{
    static const int indices[8] = {5,3,12,12,5,3,5,3};
    static const uint8_t roughness[8] = {165,187,209,209,165,187,165,187};
    if (!blade_palette(palette, color, detail, capacity, indices, roughness)) return 0;
    /* Three twisted strands around each twelve-texel circumference. */
    for (int y = 0; y < 64; ++y) for (int x = 0; x < 128; ++x) {
        size_t i = ((size_t)y*128u+x)*4u;
        float slope = sinf((x%16)*1.57079633f - y*1.37444679f);
        detail[i] = (uint8_t)(128 + 27*slope);
        detail[i+1] = (uint8_t)(128 - 23*slope);
        detail[i+2] = (uint8_t)(255 - 5*slope*slope);
    }
    return 1;
}

/* ReDMCSB DUNGEON.C G0237:252 maps junk 44 to aspect 64.
 * DUNVIEW.C G0209:1488 adds 65 to M612 for G563. F0142:1226
 * retains this aspect in flight. M564 entry 134 names the Mirror of Dawn. */
#include "csb_v22_dawn_mirror_mesh.inc"
#include "csb_v22_dawn_mirror_far_mesh.inc"

int csb_v22_dawn_mirror_build(float *vertices, size_t capacity, int *vertex_count)
{
    size_t faces = sizeof(dawn_mirror_faces)/sizeof(dawn_mirror_faces[0]);
    if (!vertices || !vertex_count || capacity < faces*3u*8u) return 0;
    for (size_t i = 0; i < faces; ++i) {
        weapon_strip_triangle(vertices+i*24u, dawn_mirror_points,
            dawn_mirror_faces[i].a, dawn_mirror_faces[i].b,
            dawn_mirror_faces[i].c, dawn_mirror_faces[i].material);
    }
    *vertex_count = (int)(faces*3u);
    return 1;
}

int csb_v22_distant_dawn_mirror_build(float *vertices, size_t capacity, int *vertex_count)
{
    size_t faces = sizeof(dawn_mirror_far_faces)/sizeof(dawn_mirror_far_faces[0]);
    if (!vertices || !vertex_count || capacity < faces*3u*8u) return 0;
    for (size_t i = 0; i < faces; ++i) {
        weapon_strip_triangle(vertices+i*24u, dawn_mirror_far_points,
            dawn_mirror_far_faces[i].a, dawn_mirror_far_faces[i].b,
            dawn_mirror_far_faces[i].c, dawn_mirror_far_faces[i].material);
    }
    *vertex_count = (int)(faces*3u);
    return 1;
}

int csb_v22_dawn_mirror_textures(const uint8_t palette[16][3], uint8_t *color,
                                 uint8_t *detail, size_t capacity)
{
    static const int indices[8] = {14,4,14,0,15,13,15,13};
    static const uint8_t roughness[8] = {67,115,74,148,34,41,34,41};
    return blade_palette(palette, color, detail, capacity, indices, roughness);
}

/* ReDMCSB DUNGEON.C G0237:247 maps junk 39 to aspect 58.
 * DUNVIEW.C G0209:1482 adds 59 to M612 for G557. F0142:1226
 * retains this aspect in flight. M564 entry 122 names the Moonstone. */
#include "csb_v22_moonstone_mesh.inc"
#include "csb_v22_moonstone_far_mesh.inc"

int csb_v22_moonstone_build(float *vertices, size_t capacity, int *vertex_count)
{
    size_t faces = sizeof(moonstone_faces)/sizeof(moonstone_faces[0]);
    if (!vertices || !vertex_count || capacity < faces*3u*8u) return 0;
    for (size_t i = 0; i < faces; ++i) {
        weapon_strip_triangle(vertices+i*24u, moonstone_points,
            moonstone_faces[i].a, moonstone_faces[i].b,
            moonstone_faces[i].c, moonstone_faces[i].material);
    }
    *vertex_count = (int)(faces*3u);
    return 1;
}

int csb_v22_distant_moonstone_build(float *vertices, size_t capacity, int *vertex_count)
{
    size_t faces = sizeof(moonstone_far_faces)/sizeof(moonstone_far_faces[0]);
    if (!vertices || !vertex_count || capacity < faces*3u*8u) return 0;
    for (size_t i = 0; i < faces; ++i) {
        weapon_strip_triangle(vertices+i*24u, moonstone_far_points,
            moonstone_far_faces[i].a, moonstone_far_faces[i].b,
            moonstone_far_faces[i].c, moonstone_far_faces[i].material);
    }
    *vertex_count = (int)(faces*3u);
    return 1;
}

int csb_v22_moonstone_textures(const uint8_t palette[16][3], uint8_t *color,
                                 uint8_t *detail, size_t capacity)
{
    static const int indices[8] = {15,13,15,2,6,7,6,7};
    static const uint8_t roughness[8] = {80,110,62,143,43,35,43,35};
    return blade_palette(palette, color, detail, capacity, indices, roughness);
}

/* ReDMCSB DUNGEON.C G0237:248-249 maps junk 40 and 41 to aspect 59.
 * DUNVIEW.C G0209:1483 adds 60 to M612 for G558. F0142:1226
 * retains this aspect in flight. M564 entry 123 is The Hellion, 124 is Pendant Feral. */
#include "csb_v22_pendant_mesh.inc"
#include "csb_v22_pendant_far_mesh.inc"

int csb_v22_pendant_build(float *vertices, size_t capacity, int *vertex_count)
{
    size_t faces = sizeof(pendant_faces)/sizeof(pendant_faces[0]);
    if (!vertices || !vertex_count || capacity < faces*3u*8u) return 0;
    for (size_t i = 0; i < faces; ++i) {
        weapon_strip_triangle(vertices+i*24u, pendant_points,
            pendant_faces[i].a, pendant_faces[i].b,
            pendant_faces[i].c, pendant_faces[i].material);
    }
    *vertex_count = (int)(faces*3u);
    return 1;
}

int csb_v22_distant_pendant_build(float *vertices, size_t capacity, int *vertex_count)
{
    size_t faces = sizeof(pendant_far_faces)/sizeof(pendant_far_faces[0]);
    if (!vertices || !vertex_count || capacity < faces*3u*8u) return 0;
    for (size_t i = 0; i < faces; ++i) {
        weapon_strip_triangle(vertices+i*24u, pendant_far_points,
            pendant_far_faces[i].a, pendant_far_faces[i].b,
            pendant_far_faces[i].c, pendant_far_faces[i].material);
    }
    *vertex_count = (int)(faces*3u);
    return 1;
}

int csb_v22_pendant_textures(const uint8_t palette[16][3], uint8_t *color,
                                 uint8_t *detail, size_t capacity)
{
    static const int indices[8] = {0,0,0,2,8,1,8,1};
    static const uint8_t roughness[8] = {142,176,83,115,41,92,41,92};
    return blade_palette(palette, color, detail, capacity, indices, roughness);
}

/* ReDMCSB G0237:250-251 maps junk 42/43 to aspects 79/63 and F0142:1226
 * keeps those aspects in flight. G0209:1503,1487 selects G578/G562.
 * Both boxes have the same case and handle but different front clasps. */
#include "csb_v22_magical_box_mesh.inc"

static SwordPoint box_point(SwordPoint p)
{
    /* The 10-pixel front exposes three pixels of the right side.
     * Leave the cast shadow at the lower right to the renderer. */
    return (SwordPoint){0.9578263f*p.x - 0.2873479f*p.z - 1.0f,
                        p.y, 0.2873479f*p.x + 0.9578263f*p.z};
}

static int box_band_visible(int band, int blue)
{
    return band < 4 || (band >= 6) == blue;
}

static int magical_box_build(float *vertices, size_t capacity, int *vertex_count,
                             int blue)
{
    size_t faces = sizeof(magical_box_faces)/sizeof(magical_box_faces[0]);
    size_t used = 0;
    for (size_t i = 0; i < faces; ++i)
        used += box_band_visible(magical_box_faces[i].material, blue);
    if (!vertices || !vertex_count || capacity < used*24u) return 0;
    float *out = vertices;
    for (size_t i = 0; i < faces; ++i) {
        int band = magical_box_faces[i].material;
        if (!box_band_visible(band, blue)) continue;
        sword_triangle(out, box_point(magical_box_points[magical_box_faces[i].a]),
                            box_point(magical_box_points[magical_box_faces[i].b]),
                            box_point(magical_box_points[magical_box_faces[i].c]), 0);
        for (int j = 0; j < 3; ++j)
            out[j*8+3] = 0.125f*band + 0.5f*out[j*8+3];
        out += 24;
    }
    *vertex_count = (int)(used*3u);
    return 1;
}

int csb_v22_green_box_build(float *vertices, size_t capacity, int *vertex_count)
{
    return magical_box_build(vertices, capacity, vertex_count, 0);
}

int csb_v22_blue_box_build(float *vertices, size_t capacity, int *vertex_count)
{
    return magical_box_build(vertices, capacity, vertex_count, 1);
}

void csb_v22_magical_box_mirror(float *vertices, int count, float center_x)
{
    /* Reverse winding after reflection and keep each UV with its vertex. */
    for (int i = 0; i + 2 < count; i += 3) {
        float *p = vertices + i*8;
        for (int j = 0; j < 3; ++j) {
            p[j*8] = 2*center_x - p[j*8];
            p[j*8+5] = -p[j*8+5];
        }
        for (int j = 0; j < 8; ++j) {
            float swap = p[8+j];
            p[8+j] = p[16+j];
            p[16+j] = swap;
        }
    }
}

int csb_v22_green_box_textures(const uint8_t palette[16][3], uint8_t *color,
                               uint8_t *detail, size_t capacity)
{
    static const int indices[8] = {7,6,12,8,11,15,15,15};
    static const uint8_t roughness[8] = {100,135,180,112,70,42,70,70};
    return blade_palette(palette, color, detail, capacity, indices, roughness);
}

int csb_v22_blue_box_textures(const uint8_t palette[16][3], uint8_t *color,
                              uint8_t *detail, size_t capacity)
{
    static const int indices[8] = {4,14,12,0,15,15,15,15};
    static const uint8_t roughness[8] = {100,135,180,112,70,70,49,49};
    return blade_palette(palette, color, detail, capacity, indices, roughness);
}

/* ReDMCSB DUNGEON.C G0237:212 maps junk 4 to aspect 40.
 * DUNVIEW.C G0209:1464 adds 41 to M612 for G539. F0142:1226
 * retains this aspect in flight. M564 entry 146 names the Ashes. */
#include "csb_v22_ashes_mesh.inc"
#include "csb_v22_ashes_far_mesh.inc"

static void ashes_triangle(float *triangle, const SwordPoint *points,
                           int a, int b, int c, int material)
{
    sword_triangle(triangle, points[a], points[b], points[c], 0);
    /* Span each 16-texel strip without sampling neighbouring colours. */
    for (int j = 0; j < 3; ++j) {
        float *v = triangle + j*8;
        v[3] = 0.125f*material + 0.0625f + v[0]*0.2f;
        v[4] = 0.5f + v[2]*5.5f;
    }
}

int csb_v22_ashes_build(float *vertices, size_t capacity, int *vertex_count)
{
    size_t faces = sizeof(ashes_faces)/sizeof(ashes_faces[0]);
    if (!vertices || !vertex_count || capacity < faces*3u*8u) return 0;
    for (size_t i = 0; i < faces; ++i) {
        ashes_triangle(vertices+i*24u, ashes_points, ashes_faces[i].a,
            ashes_faces[i].b, ashes_faces[i].c, ashes_faces[i].material);
    }
    *vertex_count = (int)(faces*3u);
    return 1;
}

int csb_v22_distant_ashes_build(float *vertices, size_t capacity, int *vertex_count)
{
    size_t faces = sizeof(ashes_far_faces)/sizeof(ashes_far_faces[0]);
    if (!vertices || !vertex_count || capacity < faces*3u*8u) return 0;
    for (size_t i = 0; i < faces; ++i) {
        ashes_triangle(vertices+i*24u, ashes_far_points, ashes_far_faces[i].a,
            ashes_far_faces[i].b, ashes_far_faces[i].c, ashes_far_faces[i].material);
    }
    *vertex_count = (int)(faces*3u);
    return 1;
}

int csb_v22_ashes_textures(const uint8_t palette[16][3], uint8_t *color,
                                 uint8_t *detail, size_t capacity)
{
    static const int indices[8] = {13,2,1,12,13,2,1,12};
    static const uint8_t roughness[8] = {229,242,235,248,229,242,235,248};
    if (!blade_palette(palette, color, detail, capacity, indices, roughness)) return 0;
    /* Scatter small irregular grains over the broad slopes. */
    uint32_t seed = 539;
    for (size_t i = 0; i < CSB_V22_CHEST_TEXTURE_BYTES; i += 4) {
        seed = seed*1664525u + 1013904223u;
        int dx = (int)(seed >> 26)-32;
        int dy = (int)((seed >> 20) & 63)-32;
        detail[i] = (uint8_t)(128+dx);
        detail[i+1] = (uint8_t)(128+dy);
        detail[i+2] = (uint8_t)(255-(dx*dx+dy*dy)/254);
    }
    return 1;
}

/* ReDMCSB DUNGEON.C G0237:213,260 maps junk 5 and 52 to aspect 41.
 * DUNVIEW.C G0209:1465 adds 42 to M612 for G540. F0142:1226
 * retains this aspect in flight. M564 entries 147 and 198 both name Bones. */
#include "csb_v22_bones_mesh.inc"

#include "csb_v22_bones_far_mesh.inc"

static void bone_triangle(float *triangle, const SwordPoint *points,
                          unsigned a, unsigned b, unsigned c, unsigned band)
{
    sword_triangle(triangle, points[a], points[b], points[c], 0);
    /* Split each metal-mask band into two 16-texel palette strips. */
    for (int j = 0; j < 3; ++j)
        triangle[j*8+3] = 0.125f*band + 0.5f*triangle[j*8+3];
}

int csb_v22_bones_build(float *vertices, size_t capacity, int *vertex_count)
{
    size_t faces = sizeof(bones_faces)/sizeof(bones_faces[0]);
    if (!vertices || !vertex_count || capacity < faces*24u) return 0;
    for (size_t i = 0; i < faces; ++i)
        bone_triangle(vertices+i*24u, bones_points, bones_faces[i].a,
            bones_faces[i].b, bones_faces[i].c, bones_faces[i].material);
    *vertex_count = (int)(faces*3u);
    return 1;
}

int csb_v22_distant_bones_build(float *vertices, size_t capacity, int *vertex_count)
{
    size_t faces = sizeof(bones_far_faces)/sizeof(bones_far_faces[0]);
    if (!vertices || !vertex_count || capacity < faces*24u) return 0;
    for (size_t i = 0; i < faces; ++i)
        bone_triangle(vertices+i*24u, bones_far_points, bones_far_faces[i].a,
            bones_far_faces[i].b, bones_far_faces[i].c, bones_far_faces[i].material);
    *vertex_count = (int)(faces*3u);
    return 1;
}

int csb_v22_bones_textures(const uint8_t palette[16][3], uint8_t *color,
                                 uint8_t *detail, size_t capacity)
{
    static const int indices[8] = {15,13,2,1,0,0,0,0};
    static const uint8_t roughness[8] = {159,169,186,202,229,229,229,229};
    return blade_palette(palette, color, detail, capacity, indices, roughness);
}

/* Bob-authored geometry follows F31 bitmap 532. The editable source and
 * deterministic export live in tools/csb_models. */
#include "csb_v22_morningstar_mesh.inc"

int csb_v22_morningstar_build(float *vertices, size_t capacity, int *vertex_count)
{
    size_t faces = sizeof(morningstar_faces)/sizeof(morningstar_faces[0]);
    if (!vertices || !vertex_count || capacity < faces*3u*8u) return 0;
    for (size_t i = 0; i < faces; ++i) {
        sword_triangle(vertices+i*24u,
            morningstar_points[morningstar_faces[i].a],
            morningstar_points[morningstar_faces[i].b],
            morningstar_points[morningstar_faces[i].c],
            morningstar_faces[i].material);
    }
    *vertex_count = (int)(faces*3u);
    return 1;
}

int csb_v22_morningstar_textures(const uint8_t palette[16][3], uint8_t *color,
                                 uint8_t *detail, size_t capacity)
{
    static const int indices[4] = {5,12,2,13};
    if (!csb_v22_wood_club_textures(palette, color, detail, capacity)) return 0;
    for (int y = 0; y < 64; ++y) for (int x = 0; x < 128; ++x) {
        size_t i = ((size_t)y*128u+x)*4u;
        int material = x/32;
        for (int c = 0; c < 3; ++c)
            color[i+c] = (uint8_t)(palette[indices[material]][c]*255.0f/63.0f+0.5f);
        if (material == 1 || material == 2) {
            float dent = sinf(x*1.1f+y*0.7f)*cosf(y*1.3f-x*0.4f);
            detail[i] = (uint8_t)(128+dent*12);
            detail[i+1] = (uint8_t)(128+dent*9);
            detail[i+2] = 254;
            detail[i+3] = (uint8_t)(105+dent*14);
        }
    }
    return 1;
}
