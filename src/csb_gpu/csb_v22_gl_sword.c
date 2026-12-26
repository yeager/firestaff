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

int csb_v22_morningstar_build(float *vertices, size_t capacity, int *vertex_count)
{
    /* F31 532 shows a diagonal haft, a loose chain and a spiked head.
     * DUNGEON.C G0237 line 126 identifies the Morningstar. */
    enum { HS = 8, HR = 4, LINKS = 8, LS = 8, LT = 4,
           SS = 10, SR = 5, SPIKES = 13,
           COUNT = (HR-1)*HS*6+2*HS*3 + LINKS*LS*LT*6 +
                   (SR-1)*SS*6+2*SS*3 + SPIKES*4*3 };
    SwordPoint haft[HR][HS], ball[SR][SS];
    const float hx[HR] = {-38,-35,-10,-6}, hz[HR] = {6,5.4f,0.2f,-0.6f};
    const float hr[HR] = {1.25f,1.05f,1.1f,0.8f};
    const float pi = 3.14159265359f;
    int n = 0;
    if (!vertices || !vertex_count || capacity < (size_t)COUNT*8u) return 0;
    for (int r = 0; r < HR; ++r) for (int s = 0; s < HS; ++s) {
        float a = 2*pi*s/HS;
        haft[r][s] = (SwordPoint){hx[r],1.5f+hr[r]*cosf(a),hz[r]+hr[r]*sinf(a)};
    }
    for (int r = 0; r < HR-1; ++r) for (int s = 0; s < HS; ++s) {
        int j = (s+1)%HS;
        sword_quad(vertices+n*8,haft[r][s],haft[r][j],haft[r+1][j],
                   haft[r+1][s],r == 1 ? 0 : 1);
        n += 6;
    }
    for (int end = 0; end < 2; ++end) for (int s = 0; s < HS; ++s) {
        int r = end ? HR-1 : 0, j = (s+1)%HS;
        sword_triangle(vertices+n*8,(SwordPoint){hx[r],1.5f,hz[r]},
                       haft[r][end ? s : j],haft[r][end ? j : s],1);
        n += 3;
    }
    for (int link = 0; link < LINKS; ++link) {
        float t = (link+0.5f)/LINKS, cx = -5.0f+31.0f*t;
        float cz = -0.6f+5.0f*sinf(pi*t);
        float slope = 5.0f*pi*cosf(pi*t)/31.0f;
        float inv = 1.0f/sqrtf(1+slope*slope);
        float ex = inv, ez = slope*inv;
        float bx = link%2 ? 0 : -ez, by = link%2 ? 1 : 0;
        float bz = link%2 ? 0 : ex;
        /* Cross product of the longitudinal and transverse axes. */
        float nx = -ez*by, ny = ez*bx-ex*bz, nz = ex*by;
        SwordPoint p[LS][LT];
        for (int s = 0; s < LS; ++s) for (int q = 0; q < LT; ++q) {
            float a = 2*pi*s/LS, b = 2*pi*q/LT;
            float ca = cosf(a), sa = sinf(a), cb = 0.32f*cosf(b);
            float sb = 0.32f*sinf(b);
            float along = (2.05f+cb)*ca, across = (1.15f+cb)*sa;
            p[s][q] = (SwordPoint){cx+ex*along+bx*across+nx*sb,
                1.65f+by*across+ny*sb,cz+ez*along+bz*across+nz*sb};
        }
        for (int s = 0; s < LS; ++s) for (int q = 0; q < LT; ++q) {
            int j = (s+1)%LS, k = (q+1)%LT;
            sword_quad(vertices+n*8,p[s][q],p[j][q],p[j][k],p[s][k],1);
            n += 6;
        }
    }
    for (int r = 0; r < SR; ++r) for (int s = 0; s < SS; ++s) {
        float lat = -1.15f+2.3f*r/(SR-1), a = 2*pi*s/SS;
        float rad = 3.8f*cosf(lat);
        ball[r][s] = (SwordPoint){30+rad*cosf(a),5.8f+3.8f*sinf(lat),
                                   -0.6f+rad*sinf(a)};
    }
    for (int r = 0; r < SR-1; ++r) for (int s = 0; s < SS; ++s) {
        int j = (s+1)%SS;
        sword_quad(vertices+n*8,ball[r][s],ball[r+1][s],ball[r+1][j],
                   ball[r][j],2);
        n += 6;
    }
    for (int end = 0; end < 2; ++end) for (int s = 0; s < SS; ++s) {
        int r = end ? SR-1 : 0, j = (s+1)%SS;
        sword_triangle(vertices+n*8,(SwordPoint){30,5.8f+(end ? 3.8f : -3.8f),-0.6f},
                       ball[r][end ? j : s],ball[r][end ? s : j],2);
        n += 3;
    }
    for (int s = 0; s < SPIKES; ++s) {
        float a = s < 8 ? 2*pi*s/8 : 2*pi*(s-8)/4;
        float dx = s == 12 ? 0 : cosf(a)*(s < 8 ? 1 : 0.7f);
        float dz = s == 12 ? 0 : sinf(a)*(s < 8 ? 1 : 0.7f);
        float dy = s < 8 ? 0 : s == 12 ? 1 : 0.7141428f;
        float len = sqrtf(dx*dx+dy*dy+dz*dz);
        dx /= len; dy /= len; dz /= len;
        /* A perpendicular frame for each four-sided spike. */
        float ux = fabsf(dy) > 0.9f ? 1 : -dz;
        float uy = 0, uz = fabsf(dy) > 0.9f ? 0 : dx;
        len = sqrtf(ux*ux+uz*uz); ux /= len; uz /= len;
        float vx = dy*uz-dz*uy, vy = dz*ux-dx*uz, vz = dx*uy-dy*ux;
        SwordPoint tip = {30+6.1f*dx,5.8f+6.1f*dy,-0.6f+6.1f*dz};
        for (int q = 0; q < 4; ++q) {
            SwordPoint p[2];
            for (int k = 0; k < 2; ++k) {
                float b = 2*pi*(q+k)/4, c = 0.7f*cosf(b), d = 0.7f*sinf(b);
                p[k] = (SwordPoint){30+3.4f*dx+c*ux+d*vx,
                    5.8f+3.4f*dy+c*uy+d*vy,-0.6f+3.4f*dz+c*uz+d*vz};
            }
            sword_triangle(vertices+n*8,p[0],p[1],tip,1);
            n += 3;
        }
    }
    *vertex_count = n;
    return n == COUNT;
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
