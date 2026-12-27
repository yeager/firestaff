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

static void sword_quad(float *out, SwordPoint a, SwordPoint b,
                       SwordPoint c, SwordPoint d, int material)
{
    sword_triangle(out, a, b, c, material);
    sword_triangle(out+24, a, c, d, material);
}

int csb_v22_sword_build(float *vertices, size_t capacity, int *vertex_count)
{
    /* The blade has four facets. The grip and pommel use elliptical
     * cross sections, with raised bands derived from the native grip pattern. */
    enum { BLADE = 4*6 + 4*3, SIDES = 12, RINGS = 9,
           HILT = (RINGS-1)*SIDES*6 + SIDES*3, GUARD = 6*6,
           COUNT = BLADE+HILT+GUARD };
    static const float hx[RINGS] = {-35,-34,-32,-30,-28,-26,-24,-22,-9};
    static const float hr[RINGS] = {0.35f,1.35f,1.45f,1.1f,1.4f,1.1f,1.4f,1.1f,1.05f};
    static const SwordPoint base[4] = {
        {-7,0.65f,0},{-7,1.2f,2},{-7,1.9f,0},{-7,1.2f,-2}
    };
    static const SwordPoint shoulder[4] = {
        {29,0.7f,0},{29,1.2f,1.4f},{29,1.8f,0},{29,1.2f,-1.4f}
    };
    const SwordPoint tip = {36,1.2f,0};
    static const SwordPoint guard[4] = {
        {-8,1.2f,-4},{-6,1.2f,-3},{-6,1.2f,3},{-8,1.2f,4}
    };
    int n = 0;
    if (!vertices || !vertex_count || capacity < (size_t)COUNT*8u) return 0;
    for (int i = 0; i < 4; ++i) {
        int j = (i+1)%4;
        sword_quad(vertices+n*8, base[j], base[i], shoulder[i], shoulder[j],
                   i == 1 || i == 2 ? 0 : 1);
        n += 6;
        sword_triangle(vertices+n*8, shoulder[j], shoulder[i], tip,
                       i == 1 || i == 2 ? 0 : 1);
        n += 3;
    }
    for (int r = 0; r < RINGS-1; ++r) for (int s = 0; s < SIDES; ++s) {
        SwordPoint p[4];
        for (int k = 0; k < 4; ++k) {
            int ring = r+(k >= 2), side = s+(k == 1 || k == 2);
            float angle = 6.28318530718f*side/SIDES;
            p[k] = (SwordPoint){hx[ring], 1.2f+hr[ring]*0.75f*cosf(angle),
                                 hr[ring]*sinf(angle)};
        }
        sword_quad(vertices+n*8, p[0],p[1],p[2],p[3],
                   r < 2 ? 2 : (r%2 ? 3 : 4));
        n += 6;
    }
    for (int s = 0; s < SIDES; ++s) {
        SwordPoint p[2];
        for (int k = 0; k < 2; ++k) {
            float angle = 6.28318530718f*(s+k)/SIDES;
            p[k] = (SwordPoint){hx[0], 1.2f+hr[0]*0.75f*cosf(angle),
                                 hr[0]*sinf(angle)};
        }
        sword_triangle(vertices+n*8, (SwordPoint){hx[0],1.2f,0},p[1],p[0],2);
        n += 3;
    }
    for (int side = 0; side < 2; ++side) {
        SwordPoint p[4];
        for (int i = 0; i < 4; ++i) {
            p[i] = guard[i];
            p[i].y = side ? 1.85f : 0.55f;
        }
        if (side) sword_quad(vertices+n*8,p[3],p[2],p[1],p[0],2);
        else sword_quad(vertices+n*8,p[0],p[1],p[2],p[3],2);
        n += 6;
    }
    for (int i = 0; i < 4; ++i) {
        int j = (i+1)%4;
        SwordPoint a=guard[i], b=guard[j], c=guard[j], d=guard[i];
        a.y=b.y=0.55f; c.y=d.y=1.85f;
        sword_quad(vertices+n*8,b,a,d,c,2);
        n += 6;
    }
    *vertex_count = n;
    return n == COUNT;
}

int csb_v22_dagger_build(float *vertices, size_t capacity, int *vertex_count)
{
    /* F31 bitmap 516 is a 26 by 9 diagonal dagger. Reuse the sword's
     * construction at the native length and rotate it on the floor.
     * Transform normals by the inverse transpose of the scale. */
    const float sx = 0.35f, sy = 0.65f, sz = 0.55f;
    const float cosine = 0.9396926f, sine = -0.3420201f;
    if (!csb_v22_sword_build(vertices, capacity, vertex_count)) return 0;
    for (int i = 0; i < *vertex_count; ++i) {
        float *v = vertices + i*8;
        float x = v[0]*sx, z = v[2]*sz;
        float nx = v[5]/sx, ny = v[6]/sy, nz = v[7]/sz;
        float length = sqrtf(nx*nx+ny*ny+nz*nz);
        v[0] = cosine*x-sine*z; v[1] *= sy; v[2] = sine*x+cosine*z;
        v[5] = (cosine*nx-sine*nz)/length;
        v[6] = ny/length;
        v[7] = (sine*nx+cosine*nz)/length;
    }
    return 1;
}

int csb_v22_sword_textures(const uint8_t palette[16][3], uint8_t *color,
                           uint8_t *detail, size_t capacity)
{
    static const int indices[4] = {15,13,11,5};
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
        detail[i] = detail[i+1] = 128; detail[i+2] = 255;
        detail[i+3] = (uint8_t)(y*255.0f/63.0f+0.5f);
    }
    return 1;
}

int csb_v22_axe_build(float *vertices, size_t capacity, int *vertex_count)
{
    /* F31 bitmap 512 is a 64x17 double-bit axe. The head follows its
     * crescent outline and the turned haft extends to the right. */
    enum { SECTIONS = 9, SIDES = 12, RINGS = 8,
           COUNT = (SECTIONS-1)*4*6 + 2*2*3 +
                   (RINGS-1)*SIDES*6 + 2*SIDES*3 };
    static const float z[SECTIONS] = {-8,-7,-5,-3,0,3,5,7,8};
    static const float edge[SECTIONS] = {-18,-24,-29,-31,-32,-32,-31,-28,-23};
    static const float inner[SECTIONS] = {-16,-13,-12,-14,-13,-14,-15,-19,-22};
    static const float hx[RINGS] = {-26,-24,-21,-17,-10,8,27,32};
    static const float radius[RINGS] = {1.5f,1.8f,1.8f,1.3f,1.1f,1.0f,1.1f,1.35f};
    SwordPoint sections[SECTIONS][4];
    int n = 0;
    if (!vertices || !vertex_count || capacity < (size_t)COUNT*8u) return 0;
    for (int r = 0; r < SECTIONS; ++r) {
        float middle = edge[r] + (inner[r]-edge[r])*0.58f;
        float thickness = 0.35f + 0.65f*(1.0f-fabsf(z[r])/10.0f);
        sections[r][0] = (SwordPoint){edge[r],1.5f,z[r]};
        sections[r][1] = (SwordPoint){middle,1.5f+thickness,z[r]};
        sections[r][2] = (SwordPoint){inner[r],1.5f,z[r]};
        sections[r][3] = (SwordPoint){middle,1.5f-thickness,z[r]};
    }
    for (int r = 0; r < SECTIONS-1; ++r) for (int s = 0; s < 4; ++s) {
        int j = (s+1)%4;
        sword_quad(vertices+n*8, sections[r][s], sections[r][j],
                   sections[r+1][j], sections[r+1][s], s == 0 || s == 3 ? 0 : 1);
        n += 6;
    }
    for (int end = 0; end < 2; ++end) {
        SwordPoint *p = sections[end ? SECTIONS-1 : 0];
        if (end) {
            sword_triangle(vertices+n*8,p[0],p[1],p[2],1); n += 3;
            sword_triangle(vertices+n*8,p[0],p[2],p[3],1); n += 3;
        } else {
            sword_triangle(vertices+n*8,p[2],p[1],p[0],1); n += 3;
            sword_triangle(vertices+n*8,p[3],p[2],p[0],1); n += 3;
        }
    }
    for (int r = 0; r < RINGS-1; ++r) for (int s = 0; s < SIDES; ++s) {
        SwordPoint p[4];
        for (int k = 0; k < 4; ++k) {
            int ring = r+(k >= 2), side = s+(k == 1 || k == 2);
            float a = 6.28318530718f*side/SIDES;
            p[k] = (SwordPoint){hx[ring],1.5f+radius[ring]*cosf(a),
                                 radius[ring]*sinf(a)};
        }
        sword_quad(vertices+n*8,p[0],p[1],p[2],p[3],r < 3 || r == 6 ? 2 : 3);
        n += 6;
    }
    for (int end = 0; end < 2; ++end) for (int s = 0; s < SIDES; ++s) {
        int r = end ? RINGS-1 : 0;
        SwordPoint p[2];
        for (int k = 0; k < 2; ++k) {
            float a = 6.28318530718f*(s+k)/SIDES;
            p[k] = (SwordPoint){hx[r],1.5f+radius[r]*cosf(a),radius[r]*sinf(a)};
        }
        sword_triangle(vertices+n*8,(SwordPoint){hx[r],1.5f,0},
                       p[end ? 0 : 1],p[end ? 1 : 0],2);
        n += 3;
    }
    *vertex_count = n;
    return n == COUNT;
}

int csb_v22_stone_club_build(float *vertices, size_t capacity, int *vertex_count)
{
    /* F31 bitmap 543 is a 63x19 stone club. Its head is broad at the
     * left and the handle slopes down toward the right. */
    enum { RINGS = 12, SIDES = 10, COUNT = (RINGS-1)*SIDES*6 + 2*SIDES*3 };
    static const float x[RINGS] = {-31,-29,-26,-22,-17,-11,-5,2,10,19,27,31};
    static const float radius[RINGS] = {2.1f,5.3f,7.0f,7.2f,6.1f,5.0f,
                                       4.1f,3.2f,2.7f,2.5f,2.2f,1.3f};
    SwordPoint rings[RINGS][SIDES];
    int n = 0;
    if (!vertices || !vertex_count || capacity < (size_t)COUNT*8u) return 0;
    for (int r = 0; r < RINGS; ++r) for (int s = 0; s < SIDES; ++s) {
        float a = 6.28318530718f * (s + (r%2 ? 0.18f : 0.0f))/SIDES;
        float irregular = 1.0f + (r < 7 ? 0.11f : 0.035f) *
            sinf((float)(r*13+s*7)*1.71f);
        float rad = radius[r]*irregular;
        float center_z = -2.0f + (x[r]+31.0f)*0.115f;
        rings[r][s] = (SwordPoint){x[r],0.4f+radius[r]*0.72f+rad*0.68f*cosf(a),
                                    center_z+rad*sinf(a)};
    }
    for (int r = 0; r < RINGS-1; ++r) for (int s = 0; s < SIDES; ++s) {
        int j = (s+1)%SIDES;
        int material = r < 6 ? ((r*3+s*5)%11 == 0 ? 1 : 0) : 2;
        sword_quad(vertices+n*8,rings[r][s],rings[r][j],rings[r+1][j],
                   rings[r+1][s],material);
        n += 6;
    }
    for (int end = 0; end < 2; ++end) for (int s = 0; s < SIDES; ++s) {
        int r = end ? RINGS-1 : 0, j = (s+1)%SIDES;
        SwordPoint center = {x[r],0.4f+radius[r]*0.72f,-2.0f+(x[r]+31.0f)*0.115f};
        sword_triangle(vertices+n*8,center,rings[r][end ? s : j],
                       rings[r][end ? j : s],end ? 2 : 1);
        n += 3;
    }
    *vertex_count = n;
    return n == COUNT;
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

int csb_v22_wood_club_build(float *vertices, size_t capacity, int *vertex_count)
{
    /* F31 542 is a 64x10 club, with a narrow grip at the left and
     * a rounded, thicker head at the right. */
    enum { RINGS = 11, SIDES = 12, COUNT = (RINGS-1)*SIDES*6 + 2*SIDES*3 };
    static const float x[RINGS] = {-31,-29,-24,-17,-8,0,6,12,20,27,31};
    static const float radius[RINGS] = {0.5f,1.3f,1.7f,1.7f,2.0f,2.5f,
                                       3.3f,4.1f,4.6f,4.1f,1.9f};
    SwordPoint rings[RINGS][SIDES];
    int n = 0;
    if (!vertices || !vertex_count || capacity < (size_t)COUNT*8u) return 0;
    for (int r = 0; r < RINGS; ++r) for (int s = 0; s < SIDES; ++s) {
        float a = 6.28318530718f*s/SIDES;
        float rad = radius[r]*(1.0f+0.035f*sinf((float)(s*7+r*3)));
        rings[r][s] = (SwordPoint){x[r],0.35f+radius[r]+rad*cosf(a),
                                    -1.0f+rad*sinf(a)};
    }
    for (int r = 0; r < RINGS-1; ++r) for (int s = 0; s < SIDES; ++s) {
        int j = (s+1)%SIDES;
        sword_quad(vertices+n*8,rings[r][s],rings[r][j],rings[r+1][j],
                   rings[r+1][s],r < 2 ? 2 : (s%5 == 0 ? 1 : 0));
        n += 6;
    }
    for (int end = 0; end < 2; ++end) for (int s = 0; s < SIDES; ++s) {
        int r = end ? RINGS-1 : 0, j = (s+1)%SIDES;
        SwordPoint center = {x[r],0.35f+radius[r],-1.0f};
        sword_triangle(vertices+n*8,center,rings[r][end ? s : j],
                       rings[r][end ? j : s],2);
        n += 3;
    }
    *vertex_count = n;
    return n == COUNT;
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

int csb_v22_bow_build(float *vertices, size_t capacity, int *vertex_count)
{
    /* F31 513 is an 80x17 bow. The source shows a curved stave and a
     * straight string between its tips. Both lie in the floor plane. */
    enum { RINGS = 17, SIDES = 8, STRING_SIDES = 6,
           COUNT = (RINGS-1)*SIDES*6 + STRING_SIDES*6 };
    SwordPoint rings[RINGS][SIDES];
    const float pi = 3.14159265359f;
    int n = 0;
    if (!vertices || !vertex_count || capacity < (size_t)COUNT*8u) return 0;
    for (int r = 0; r < RINGS; ++r) {
        float t = (float)r/(RINGS-1);
        float x = -39.0f + 78.0f*t;
        float z = 7.5f - 15.0f*t - 8.0f*sinf(pi*t);
        float dz = (-15.0f - 8.0f*pi*cosf(pi*t))/78.0f;
        float inv = 1.0f/sqrtf(1.0f+dz*dz);
        float radius = 0.55f + 1.15f*sinf(pi*t);
        for (int s = 0; s < SIDES; ++s) {
            float a = 2.0f*pi*s/SIDES, lateral = radius*sinf(a);
            rings[r][s] = (SwordPoint){x-dz*inv*lateral,
                0.45f+radius*0.8f+radius*0.8f*cosf(a), z+inv*lateral};
        }
    }
    for (int r = 0; r < RINGS-1; ++r) for (int s = 0; s < SIDES; ++s) {
        int j = (s+1)%SIDES;
        sword_quad(vertices+n*8,rings[r][s],rings[r][j],rings[r+1][j],
                   rings[r+1][s],r >= 7 && r <= 8 ? 2 : 0);
        n += 6;
    }
    /* A taut string joins the two tips along the chord. */
    for (int s = 0; s < STRING_SIDES; ++s) {
        SwordPoint p[4];
        for (int k = 0; k < 4; ++k) {
            int side = s + (k == 1 || k == 2);
            float a = 2.0f*pi*side/STRING_SIDES;
            int end = k >= 2;
            p[k] = (SwordPoint){end ? 39.0f : -39.0f,
                0.89f+0.18f*cosf(a), (end ? -7.5f : 7.5f)+0.18f*sinf(a)};
        }
        sword_quad(vertices+n*8,p[0],p[1],p[2],p[3],3);
        n += 6;
    }
    *vertex_count = n;
    return n == COUNT;
}

int csb_v22_bow_textures(const uint8_t palette[16][3], uint8_t *color,
                        uint8_t *detail, size_t capacity)
{
    static const int indices[4] = {13,2,3,12};
    if (!csb_v22_wood_club_textures(palette, color, detail, capacity)) return 0;
    for (int y = 0; y < 64; ++y) for (int x = 0; x < 128; ++x) {
        size_t i = ((size_t)y*128u+x)*4u;
        int material = indices[x/32];
        for (int c = 0; c < 3; ++c)
            color[i+c] = (uint8_t)(palette[material][c]*255.0f/63.0f+0.5f);
    }
    return 1;
}

int csb_v22_crossbow_build(float *vertices, size_t capacity, int *vertex_count)
{
    /* DUNGEON.C G0237 (lines 129-130) identifies the crossbow.
     * DUNVIEW.C G0209 (lines 1216 onward) defines object aspects.
     * F31 544 is 73x25. A transverse prod crosses the left end of
     * the sloping stock. The bolt sits in a raised longitudinal rail. */
    enum { BOW = 804, RINGS = 8, SIDES = 8,
           STOCK = (RINGS-1)*SIDES*6 + 2*SIDES*3, BOLT = 4*6 + 4*3,
           COUNT = BOW+STOCK+BOLT };
    static const float x[RINGS] = {-30,-27,-20,-10,2,15,28,35};
    static const float radius[RINGS] = {1.6f,2.4f,2.7f,2.4f,2.1f,2.7f,3.8f,3.0f};
    const float co = 0.84f, si = -0.5425864f, scale = 0.53f;
    SwordPoint rings[RINGS][SIDES];
    int n = 0;
    if (!vertices || !vertex_count || capacity < (size_t)COUNT*8u) return 0;
    if (!csb_v22_bow_build(vertices, capacity, &n) || n != BOW) return 0;
    /* Rotate the prod into the crossbow plane. The uniform scale leaves
     * normals unchanged apart from the rotation. */
    for (int i = 0; i < n; ++i) {
        float *v = vertices+i*8;
        float px=v[0], pz=v[2], nx=v[5], nz=v[7];
        v[0] = -17.0f*0.9f/82 + scale*(co*px-si*pz);
        v[1] *= scale;
        v[2] = -2.0f*0.9f/82 + scale*(si*px+co*pz);
        v[5] = co*nx-si*nz; v[7] = si*nx+co*nz;
        if (v[3] < 0.25f) v[3] = 0.375f;
    }
    for (int r = 0; r < RINGS; ++r) for (int s = 0; s < SIDES; ++s) {
        float a = 6.28318530718f*s/SIDES;
        float z = -4.5f+(x[r]+30.0f)*0.20f;
        rings[r][s] = (SwordPoint){x[r],0.5f+radius[r]*0.7f+
            radius[r]*0.7f*cosf(a),z+radius[r]*sinf(a)};
    }
    for (int r = 0; r < RINGS-1; ++r) for (int s = 0; s < SIDES; ++s) {
        int j = (s+1)%SIDES;
        sword_quad(vertices+n*8,rings[r][s],rings[r][j],rings[r+1][j],
                   rings[r+1][s],r == 0 ? 1 : 0);
        n += 6;
    }
    for (int end = 0; end < 2; ++end) for (int s = 0; s < SIDES; ++s) {
        int r = end ? RINGS-1 : 0, j = (s+1)%SIDES;
        SwordPoint center = {x[r],0.5f+radius[r]*0.7f,-4.5f+(x[r]+30)*0.20f};
        sword_triangle(vertices+n*8,center,rings[r][end ? s : j],
                       rings[r][end ? j : s],0);
        n += 3;
    }
    /* Four facets form the bolt head and shaft above the stock. */
    for (int s = 0; s < 4; ++s) {
        SwordPoint p[4];
        for (int k = 0; k < 4; ++k) {
            int side = s + (k == 1 || k == 2), end = k >= 2;
            float a = 6.28318530718f*side/4;
            float bx = end ? 25.0f : -25.0f;
            p[k] = (SwordPoint){bx,4.7f+0.65f*cosf(a),
                -4.5f+(bx+30)*0.20f+0.65f*sinf(a)};
        }
        sword_quad(vertices+n*8,p[0],p[1],p[2],p[3],1);
        n += 6;
        sword_triangle(vertices+n*8,p[1],p[0],(SwordPoint){-30,4.7f,-4.5f},1);
        n += 3;
    }
    *vertex_count = n;
    return n == COUNT;
}

int csb_v22_crossbow_textures(const uint8_t palette[16][3], uint8_t *color,
                              uint8_t *detail, size_t capacity)
{
    static const int indices[4] = {5,12,3,2};
    if (!csb_v22_wood_club_textures(palette, color, detail, capacity)) return 0;
    for (int y = 0; y < 64; ++y) for (int x = 0; x < 128; ++x) {
        size_t i = ((size_t)y*128u+x)*4u;
        int material = indices[x/32];
        for (int c = 0; c < 3; ++c)
            color[i+c] = (uint8_t)(palette[material][c]*255.0f/63.0f+0.5f);
        if (x >= 32 && x < 64) {
            detail[i] = detail[i+1] = 128;
            detail[i+2] = 255;
            detail[i+3] = 85;
        }
    }
    return 1;
}

int csb_v22_slayer_build(float *vertices, size_t capacity, int *vertex_count)
{
    /* F31 545 is a 47x7 Slayer with a left-facing head and right fletching.
     * The shaft is turned wood and the head has four metal facets. */
    enum { SIDES = 8, SHAFT = SIDES*6 + 2*SIDES*3,
           HEAD = 4*6, FLETCH = 4*6, COUNT = SHAFT+HEAD+FLETCH };
    SwordPoint rings[2][SIDES];
    int n = 0;
    if (!vertices || !vertex_count || capacity < (size_t)COUNT*8u) return 0;
    for (int r = 0; r < 2; ++r) for (int s = 0; s < SIDES; ++s) {
        float a = 6.28318530718f*s/SIDES;
        rings[r][s] = (SwordPoint){r ? 22.0f : -17.0f,
                                   0.85f+0.38f*cosf(a),0.38f*sinf(a)};
    }
    for (int s = 0; s < SIDES; ++s) {
        int j = (s+1)%SIDES;
        sword_quad(vertices+n*8,rings[0][s],rings[0][j],
                   rings[1][j],rings[1][s],0);
        n += 6;
    }
    for (int r = 0; r < 2; ++r) for (int s = 0; s < SIDES; ++s) {
        int j = (s+1)%SIDES;
        sword_triangle(vertices+n*8,(SwordPoint){r ? 22.0f : -17.0f,0.85f,0},
                       rings[r][r ? s : j],rings[r][r ? j : s],0);
        n += 3;
    }
    for (int s = 0; s < 4; ++s) {
        float a = 1.57079632679f*s, b = 1.57079632679f*(s+1);
        SwordPoint p = {-17.5f,1.1f+0.65f*cosf(a),2.6f*sinf(a)};
        SwordPoint q = {-17.5f,1.1f+0.65f*cosf(b),2.6f*sinf(b)};
        sword_triangle(vertices+n*8,(SwordPoint){-23.0f,1.1f,0},q,p,1);
        n += 3;
        sword_triangle(vertices+n*8,(SwordPoint){-15.5f,0.85f,0},p,q,1);
        n += 3;
    }
    /* Thin paired vanes meet at the shaft. */
    for (int s = 0; s < 4; ++s) {
        float a = 1.57079632679f*s;
        float dy = 0.65f*cosf(a), dz = 2.4f*sinf(a);
        SwordPoint root = {14,0.85f,0}, end = {22,0.85f,0};
        SwordPoint outer = {21.5f,0.85f+dy,dz};
        SwordPoint lead = {17.5f,0.85f+dy*0.75f,dz*0.75f};
        sword_quad(vertices+n*8,root,lead,outer,end,2);
        n += 6;
    }
    *vertex_count = n;
    return n == COUNT;
}

int csb_v22_slayer_textures(const uint8_t palette[16][3], uint8_t *color,
                           uint8_t *detail, size_t capacity)
{
    static const int indices[4] = {5,12,15,2};
    if (!csb_v22_wood_club_textures(palette, color, detail, capacity)) return 0;
    for (int y = 0; y < 64; ++y) for (int x = 0; x < 128; ++x) {
        size_t i = ((size_t)y*128u+x)*4u;
        int material = indices[x/32];
        for (int c = 0; c < 3; ++c)
            color[i+c] = (uint8_t)(palette[material][c]*255.0f/63.0f+0.5f);
        if (x >= 32 && x < 64) detail[i+3] = 85;
        if (x >= 64 && x < 96) detail[i+3] = 215;
    }
    return 1;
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

int csb_v22_arrow_build(float *vertices, size_t capacity, int *vertex_count)
{
    /* DUNGEON.C G0237 lines 131-132 identify Arrow and Slayer.
     * F31 515 is a 46x5 arrow. Its head faces right, opposite the
     * broader 47x7 Slayer. Rotate the shared construction and narrow it. */
    const float sy = 0.75f, sz = 0.65f, unit = 0.9f/82.0f;
    if (!csb_v22_slayer_build(vertices, capacity, vertex_count)) return 0;
    for (int i = 0; i < *vertex_count; ++i) {
        float *v = vertices+i*8;
        v[0] = -v[0]-0.5f*unit;
        v[1] *= sy;
        v[2] *= -sz;
        float nx = -v[5], ny = v[6]/sy, nz = -v[7]/sz;
        float inv = 1.0f/sqrtf(nx*nx+ny*ny+nz*nz);
        v[5] = nx*inv; v[6] = ny*inv; v[7] = nz*inv;
    }
    return 1;
}

int csb_v22_flamitt_build(float *vertices, size_t capacity, int *vertex_count)
{
    /* G536 is a 24x8 short weapon. Its dark blade has a wavering edge
     * and a broad red hilt at the right of the source aspect. */
    enum { BLADE = 6, GRIP = 4, SIDES = 8,
           COUNT = (BLADE-1)*4*6 + 4*3 + (GRIP-1)*SIDES*6 +
                   2*SIDES*3 + 6*6 };
    static const float bx[BLADE] = {-11,-8,-5,-2,1,4};
    static const float bz[BLADE] = {0,0.65f,-0.5f,0.6f,-0.3f,0};
    static const float bw[BLADE] = {0.15f,1.15f,1.55f,1.2f,1.7f,1.3f};
    static const float gx[GRIP] = {4.7f,5.5f,9.3f,10.8f};
    static const float gr[GRIP] = {1.05f,0.9f,0.95f,1.35f};
    SwordPoint blade[BLADE][4], grip[GRIP][SIDES];
    if (!vertices || !vertex_count || capacity < (size_t)COUNT*8u) return 0;
    for (int r = 0; r < BLADE; ++r) {
        blade[r][0] = (SwordPoint){bx[r],0.65f,bz[r]};
        blade[r][1] = (SwordPoint){bx[r],0.48f,bz[r]+bw[r]};
        blade[r][2] = (SwordPoint){bx[r],0.10f,bz[r]};
        blade[r][3] = (SwordPoint){bx[r],0.48f,bz[r]-bw[r]};
    }
    for (int r = 0; r < GRIP; ++r) for (int i = 0; i < SIDES; ++i) {
        float a = 6.28318530718f*i/SIDES;
        grip[r][i] = (SwordPoint){gx[r],0.85f+gr[r]*0.55f*cosf(a),gr[r]*sinf(a)};
    }
    int n = 0;
    for (int r = 0; r < BLADE-1; ++r) for (int i = 0; i < 4; ++i) {
        int j = (i+1)%4;
        sword_quad(vertices+n*8,blade[r][j],blade[r][i],blade[r+1][i],
                   blade[r+1][j],i == 0 || i == 3 ? 0 : 1);
        n += 6;
    }
    for (int i = 0; i < 4; ++i) {
        sword_triangle(vertices+n*8,(SwordPoint){-11.4f,0.47f,0},
                       blade[0][(i+1)%4],blade[0][i],0); n += 3;
    }
    for (int r = 0; r < GRIP-1; ++r) for (int i = 0; i < SIDES; ++i) {
        int j = (i+1)%SIDES;
        sword_quad(vertices+n*8,grip[r][i],grip[r][j],grip[r+1][j],grip[r+1][i],
                   r == 1 ? 2 : 3); n += 6;
    }
    for (int end = 0; end < 2; ++end) for (int i = 0; i < SIDES; ++i) {
        int r = end ? GRIP-1 : 0, j = (i+1)%SIDES;
        sword_triangle(vertices+n*8,(SwordPoint){gx[r],0.85f,0},
                       grip[r][end ? i : j],grip[r][end ? j : i],3); n += 3;
    }
    for (int side = 0; side < 6; ++side) {
        static const float x[6] = {3.8f,4.7f,5.2f,4.7f,3.8f,3.4f};
        static const float z[6] = {-2.7f,-2.4f,0,2.4f,2.7f,0};
        int j = (side+1)%6;
        SwordPoint a={x[side],0.15f,z[side]}, b={x[j],0.15f,z[j]};
        SwordPoint c={x[j],1.2f,z[j]}, d={x[side],1.2f,z[side]};
        sword_quad(vertices+n*8,b,a,d,c,3); n += 6;
    }
    *vertex_count = n;
    return n == COUNT;
}

int csb_v22_flamitt_textures(const uint8_t palette[16][3], uint8_t *color,
                              uint8_t *detail, size_t capacity)
{
    static const int indices[4] = {8,0,12,8};
    if (!csb_v22_sword_textures(palette, color, detail, capacity)) return 0;
    for (int y = 0; y < 64; ++y) for (int x = 0; x < 128; ++x) {
        size_t i = ((size_t)y*128u+x)*4u;
        int band = x/32;
        float grain = sinf(x*0.8f+y*1.1f)*cosf(y*0.9f);
        for (int c = 0; c < 3; ++c)
            color[i+c] = (uint8_t)(palette[indices[band]][c]*255.0f/63.0f+0.5f);
        detail[i] = (uint8_t)(128+grain*7);
        detail[i+1] = (uint8_t)(128+grain*8);
        detail[i+2] = 254;
        detail[i+3] = (uint8_t)(95+grain*8);
    }
    return 1;
}

int csb_v22_stick_build(float *vertices, size_t capacity, int *vertex_count)
{
    /* G549 shows a crooked branch with a short offshoot. Cross sections
     * retain the changing thickness of the source silhouette. */
    static const SwordPoint centers[] = {
        {-29,1.15f,3.8f},{-25,1.2f,3.1f},{-19,1.1f,2.6f},
        {-13,1.15f,1.8f},{-7,1.2f,1.1f},{0,1.1f,0.5f},
        {7,1.2f,0},{14,1.1f,-0.5f},{21,1.0f,-1.1f},{29,0.8f,-1.6f}
    };
    static const float radius[] = {1.15f,1.35f,1.15f,1.3f,1.1f,1.2f,1.1f,1.05f,0.85f,0.55f};
    static const SwordPoint twig[] = {
        {7,1.2f,0},{9,1.05f,-1.8f},{10.5f,0.8f,-3.6f},{11,0.65f,-5.1f}
    };
    static const float twig_radius[] = {0.85f,0.72f,0.55f,0.25f};
    enum { SIDES = 8, MAIN = 10, TWIG = 4,
           COUNT = (MAIN+TWIG-2)*SIDES*6 + 4*SIDES*3 };
    if (!vertices || !vertex_count || capacity < (size_t)COUNT*8u) return 0;
    int n = 0;
    for (int branch = 0; branch < 2; ++branch) {
        const SwordPoint *center = branch ? twig : centers;
        const float *r = branch ? twig_radius : radius;
        int rings = branch ? TWIG : MAIN;
        for (int ring = 0; ring < rings-1; ++ring) for (int side = 0; side < SIDES; ++side) {
            SwordPoint p[4];
            for (int k = 0; k < 4; ++k) {
                int row = ring+(k >= 2), col = side+(k == 1 || k == 2);
                float a = 6.28318530718f*col/SIDES;
                float rough = 1.0f + 0.09f*sinf(row*1.7f+(col%SIDES)*2.1f);
                p[k] = (SwordPoint){center[row].x + r[row]*cosf(a)*0.13f,
                    center[row].y+r[row]*cosf(a)*0.75f*rough,
                    center[row].z+r[row]*sinf(a)*rough};
            }
            sword_quad(vertices+n*8,p[0],p[1],p[2],p[3],side%3);
            n += 6;
        }
        for (int end = 0; end < 2; ++end) for (int side = 0; side < SIDES; ++side) {
            int row = end ? rings-1 : 0;
            SwordPoint p[2];
            for (int k = 0; k < 2; ++k) {
                float a = 6.28318530718f*(side+k)/SIDES;
                float rough = 1.0f + 0.09f*sinf(row*1.7f+((side+k)%SIDES)*2.1f);
                p[k] = (SwordPoint){center[row].x+r[row]*cosf(a)*0.13f,
                    center[row].y+r[row]*cosf(a)*0.75f*rough,
                    center[row].z+r[row]*sinf(a)*rough};
            }
            sword_triangle(vertices+n*8,center[row],p[end ? 0 : 1],p[end ? 1 : 0],1);
            n += 3;
        }
    }
    *vertex_count = n;
    return n == COUNT;
}

/* A planar cord follows the source sling's folded floor silhouette. */
static void sling_cord_segment(float *vertices, const SwordPoint *a,
                               const SwordPoint *b, int material)
{
    const float radius = 0.19f;
    float dx = b->x-a->x, dz = b->z-a->z;
    float length = sqrtf(dx*dx+dz*dz);
    float tx = -dz/length, tz = dx/length;
    for (int i = 0; i < 6; ++i) {
        SwordPoint p[4];
        for (int k = 0; k < 4; ++k) {
            const SwordPoint *center = k >= 2 ? b : a;
            float angle = 6.28318530718f*(i+(k == 1 || k == 2))/6;
            p[k] = (SwordPoint){center->x+radius*tx*cosf(angle),
                center->y+radius*sinf(angle), center->z+radius*tz*cosf(angle)};
        }
        sword_quad(vertices+i*48, p[0],p[1],p[2],p[3],material);
    }
}

int csb_v22_sling_build(float *vertices, size_t capacity, int *vertex_count)
{
    /* G546 is 13x7. The folded leather pocket occupies the left side,
     * with two thin cords extending to the right. */
    static const SwordPoint paths[2][6] = {
        {{-4,0.6f,-1.3f},{-2,0.45f,-2.0f},{0,0.35f,-2.5f},
         {3,0.3f,-2.0f},{5.6f,0.3f,-1.0f},{6.1f,0.3f,0}},
        {{-4,0.6f,1.3f},{-2,0.45f,1.9f},{0,0.35f,1.4f},
         {3,0.3f,0.8f},{5.3f,0.3f,0.7f},{6.1f,0.3f,0}}
    };
    enum { SEGMENTS = 10, POCKET = 4*6*4, COUNT = SEGMENTS*6*6 + POCKET };
    if (!vertices || !vertex_count || capacity < (size_t)COUNT*8u) return 0;
    int n = 0;
    for (int path = 0; path < 2; ++path)
        for (int i = 0; i < 5; ++i) {
            sling_cord_segment(vertices+n*8, &paths[path][i], &paths[path][i+1], 2);
            n += 36;
        }
    for (int i = 0; i < 4; ++i) {
        float x0 = -6.3f+i*0.85f, x1 = x0+0.85f;
        float z0 = (float[]){0.55f,1.25f,1.55f,1.35f}[i];
        float z1 = (float[]){1.25f,1.55f,1.35f,0.75f}[i];
        SwordPoint a = {x0,0.45f,-z0}, b = {x1,0.45f,-z1};
        SwordPoint c = {x1,0.45f,z1}, d = {x0,0.45f,z0};
        sword_quad(vertices+n*8,a,d,c,b,0); n += 6;
        a.y=b.y=c.y=d.y=0.15f;
        sword_quad(vertices+n*8,a,b,c,d,1); n += 6;
        SwordPoint e=a, f=b, g=c, h=d;
        e.y=f.y=g.y=h.y=0.45f;
        sword_quad(vertices+n*8,a,e,f,b,1); n += 6;
        sword_quad(vertices+n*8,d,c,g,h,1); n += 6;
    }
    *vertex_count = n;
    return n == COUNT;
}

int csb_v22_sling_textures(const uint8_t palette[16][3], uint8_t *color,
                            uint8_t *detail, size_t capacity)
{
    static const int indices[4] = {12,2,2,0};
    if (!csb_v22_wood_club_textures(palette, color, detail, capacity)) return 0;
    for (int y = 0; y < 64; ++y) for (int x = 0; x < 128; ++x) {
        size_t i = ((size_t)y*128u+x)*4u;
        int band = x/32;
        float weave = sinf(x*0.9f+y*1.7f)*cosf(y*0.7f-x*0.4f);
        for (int c = 0; c < 3; ++c)
            color[i+c] = (uint8_t)(palette[indices[band]][c]*255.0f/63.0f+0.5f);
        detail[i] = (uint8_t)(128+weave*15);
        detail[i+1] = (uint8_t)(128+weave*12);
        detail[i+2] = 254;
        detail[i+3] = 205;
    }
    return 1;
}

int csb_v22_throwing_star_build(float *vertices, size_t capacity, int *vertex_count)
{
    /* G548 has a 15x9 floor aspect. Interpret its crossing metal edges as
     * four tapered blades with a raised, faceted center and a thin bevel. */
    enum { SIDES = 8, COUNT = SIDES*(3+6+6+3) };
    SwordPoint edge[SIDES], inset[SIDES], bottom[SIDES];
    if (!vertices || !vertex_count || capacity < (size_t)COUNT*8u) return 0;
    for (int i = 0; i < SIDES; ++i) {
        float angle = 6.28318530718f*i/SIDES + 0.20f;
        float radius = i%2 ? 2.35f : 7.5f;
        float x = radius*cosf(angle), z = radius*sinf(angle);
        edge[i] = (SwordPoint){x, 0.32f, z};
        inset[i] = (SwordPoint){x*0.84f, 0.58f, z*0.84f};
        bottom[i] = (SwordPoint){x*0.94f, 0.04f, z*0.94f};
    }
    int n = 0;
    for (int i = 0; i < SIDES; ++i) {
        int j = (i+1)%SIDES;
        sword_triangle(vertices+n*8, (SwordPoint){0,1.35f,0},
                       inset[j], inset[i], i%2 ? 0 : 1); n += 3;
        sword_quad(vertices+n*8, inset[i], inset[j], edge[j], edge[i], 1); n += 6;
        sword_quad(vertices+n*8, edge[i], edge[j], bottom[j], bottom[i], 2); n += 6;
        sword_triangle(vertices+n*8, (SwordPoint){0,0.04f,0},
                       bottom[i], bottom[j], 0); n += 3;
    }
    *vertex_count = n;
    return n == COUNT;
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
        v[0] = x + dx[direction]*px + dz[direction]*py;
        v[1] = 0.5f - pz;
        v[2] = z + dz[direction]*px - dx[direction]*py;
        v[5] = dx[direction]*nx + dz[direction]*ny;
        v[6] = -nz;
        v[7] = dz[direction]*nx - dx[direction]*ny;
    }
    /* The flight basis has determinant -1. Preserve outward faces for culling. */
    reverse_flight_triangle_winding(vertices, vertex_count);
    return 1;
}

int csb_v22_dart_build(float *vertices, size_t capacity, int *vertex_count)
{
    /* F31 G547 is 27x5, with a left-facing head and a short vane.
     * Reuse the Slayer's closed shaft and facets at the source proportions. */
    const float sx = 27.0f/47.0f, cross = 5.0f/7.0f;
    if (!csb_v22_slayer_build(vertices, capacity, vertex_count)) return 0;
    for (int i = 0; i < *vertex_count; ++i) {
        float *v = vertices + i*8;
        float nx = v[5]/sx, ny = v[6]/cross, nz = v[7]/cross;
        float length = sqrtf(nx*nx + ny*ny + nz*nz);
        v[0] *= sx; v[1] *= cross; v[2] *= cross;
        v[5] = nx/length; v[6] = ny/length; v[7] = nz/length;
    }
    return 1;
}

int csb_v22_dart_textures(const uint8_t palette[16][3], uint8_t *color,
                          uint8_t *detail, size_t capacity)
{
    static const int indices[4] = {1, 8, 4, 0};
    if (!csb_v22_slayer_textures(palette, color, detail, capacity)) return 0;
    for (int y = 0; y < 64; ++y) for (int x = 0; x < 128; ++x) {
        size_t i = ((size_t)y*128u+x)*4u;
        for (int c = 0; c < 3; ++c)
            color[i+c] = (uint8_t)(palette[indices[x/32]][c]*255.0f/63.0f + 0.5f);
    }
    return 1;
}

int csb_v22_arrow_flight_transform(float *vertices, int vertex_count,
                                    int relative_direction, float x, float z)
{
    if (relative_direction < 0 || relative_direction > 3 ||
        !csb_v22_slayer_flight_transform(vertices, vertex_count,
                                         (relative_direction+2)&3, x, z)) return 0;
    for (int i = 0; i < vertex_count; ++i)
        vertices[i*8+1] += 0.85f*0.25f*0.9f/82.0f;
    return 1;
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
        float px = v[0], pz = v[1] - (graphic == 516 ? 0.009f : 0.0132f);
        float nx = v[5], ny = v[6], nz = v[7];
        v[0] = x + dx[direction]*px + dz[direction]*pz;
        v[1] = 0.5f - v[2];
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

int csb_v22_staff_build(float *vertices, size_t capacity, int *vertex_count)
{
    /* F31 510 is a 64x4 shaft with a bright left cap. Multiple
     * weapon identities share this native object aspect. */
    enum { RINGS = 10, SIDES = 10, COUNT = (RINGS-1)*SIDES*6 + 2*SIDES*3 };
    static const float x[RINGS] = {-31.5f,-30.5f,-27,-25,-12,4,18,27,30,31.5f};
    static const float radius[RINGS] = {0.8f,1.8f,1.8f,1.3f,1.45f,
                                       1.4f,1.35f,1.3f,1.4f,0.75f};
    SwordPoint rings[RINGS][SIDES];
    int n = 0;
    if (!vertices || !vertex_count || capacity < (size_t)COUNT*8u) return 0;
    for (int r = 0; r < RINGS; ++r) for (int s = 0; s < SIDES; ++s) {
        float a = 6.28318530718f*s/SIDES;
        rings[r][s] = (SwordPoint){x[r],2.0f+radius[r]*cosf(a),
                                    radius[r]*sinf(a)};
    }
    for (int r = 0; r < RINGS-1; ++r) for (int s = 0; s < SIDES; ++s) {
        int j = (s+1)%SIDES;
        int material = r < 3 || r > 7 ? 1 : r == 3 ? 2 : 0;
        sword_quad(vertices+n*8,rings[r][s],rings[r][j],rings[r+1][j],
                   rings[r+1][s],material);
        n += 6;
    }
    for (int end = 0; end < 2; ++end) for (int s = 0; s < SIDES; ++s) {
        int r = end ? RINGS-1 : 0, j = (s+1)%SIDES;
        sword_triangle(vertices+n*8,(SwordPoint){x[r],2,0},
                       rings[r][end ? s : j],rings[r][end ? j : s],1);
        n += 3;
    }
    *vertex_count = n;
    return n == COUNT;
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
