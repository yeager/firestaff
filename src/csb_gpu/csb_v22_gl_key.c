#include "csb_v22_key.h"

#include <math.h>

typedef struct { float x, y, z; } Point;
#include "csb_v22_key_mesh.inc"

enum { SIDES = 24, BOW = 8*SIDES*6,
       BLADE = 3*sizeof(key_faces)/sizeof(key_faces[0]) };

static void key_vertex(float *v, float x, float y, float z,
                       float nx, float ny, float nz, int material)
{
    const float unit = 0.9f/82.0f;
    v[0] = x*unit; v[1] = y*unit; v[2] = z*unit;
    v[3] = (32.0f*material+16.0f)/128.0f;
    v[4] = (0.5f+62.0f*0.35f)/64.0f;
    v[5] = nx; v[6] = ny; v[7] = nz;
}

int csb_v22_key_build(float *vertices, size_t capacity, int *vertex_count)
{
    /* F31 517 and 561 show a bow, shaft and two teeth. The keys lie
     * horizontally on the floor. The bow has a bevel on both faces. */
    static const float r[] = {1.15f,1.35f,1.9f,2.1f,2.1f,1.9f,1.35f,1.15f,1.15f};
    static const float h[] = {0.25f,0.5f,0.5f,0.3f,-0.3f,-0.5f,-0.5f,-0.25f,0.25f};
    enum { RINGS = sizeof(r)/sizeof(r[0]) };
    const int count = BOW + BLADE;
    int n = 0;
    if (!vertices || !vertex_count || capacity < (size_t)count*8u) return 0;
    for (int ring = 0; ring < RINGS-1; ++ring) {
        float dr = r[ring+1]-r[ring], dy = h[ring+1]-h[ring];
        float inv = 1.0f/sqrtf(dr*dr+dy*dy);
        for (int side = 0; side < SIDES; ++side) {
            static const int corners[6][2] = {
                {0,0},{1,1},{1,0},{0,0},{0,1},{1,1}
            };
            for (int c = 0; c < 6; ++c) {
                int k = ring+corners[c][0], a = side+corners[c][1];
                float angle = 6.28318530718f*a/SIDES;
                float dx = cosf(angle), dz = sinf(angle);
                key_vertex(vertices+n++*8, -5.8f+r[k]*dx, 0.5f+h[k],
                    r[k]*dz, -dy*inv*dx, dr*inv, -dy*inv*dz, ring == 3 ? 2 : 0);
            }
        }
    }
    /* The Bob profile joins both teeth to the shaft without internal
     * box faces, preserving the shared DM1 key import dimensions. */
    for (int i = 0; i < BLADE/3; ++i) {
        Point v[] = {key_points[key_faces[i].a], key_points[key_faces[i].b],
                     key_points[key_faces[i].c]};
        Point a = {v[1].x-v[0].x, v[1].y-v[0].y, v[1].z-v[0].z};
        Point b = {v[2].x-v[0].x, v[2].y-v[0].y, v[2].z-v[0].z};
        float x = a.y*b.z-a.z*b.y, y = a.z*b.x-a.x*b.z, z = a.x*b.y-a.y*b.x;
        float inv = 1.0f/sqrtf(x*x+y*y+z*z);
        for (int j = 0; j < 3; ++j)
            key_vertex(vertices+n++*8, v[j].x, v[j].y, v[j].z,
                       x*inv, y*inv, z*inv, 0);
    }
    *vertex_count = n;
    return n == count;
}

/* ReDMCSB G0237:217-232 and G0209:1442,1486. Both F31 key
 * silhouettes lean left below the shaft. G561 has a broader bow
 * and a lower shaft. Fit the shared mesh only in the CSB cache. */
int csb_v22_key_fit_f31(float *vertices, int count, int gold)
{
    if (!vertices || count != BOW+BLADE || (gold != 0 && gold != 1)) return 0;
    const float unit = 0.9f/82.0f;
    for (int i = 0; i < count; ++i) {
        float *v = vertices + i*8;
        int bow = i < BOW;
        float sx = bow ? (gold ? 1.10f : 1.06f) : 1.03f;
        float sz = bow ? (gold ? 1.13f : 0.95f) : 1.18f;
        float shear = bow ? -0.54f : -0.35f;
        float x = bow ? v[0]+5.8f*unit : v[0];
        float offset = bow ? (gold ? -5.0f : -5.22f) : 1.16f;
        if (bow) {
            /* Widen the band inwards. Bow normals have no tangential
             * component, so only their radial component needs scaling. */
            float radial = gold ? 1.86f : 1.45f;
            float radius = hypotf(x, v[2]);
            float scale = radial + (1.0f-radial)*2.1f*unit/radius;
            x *= scale;
            v[2] *= scale;
            v[5] /= radial;
            v[7] /= radial;
        }
        v[0] = offset*unit+sx*x+shear*v[2];
        v[2] = sz*v[2] + (bow ? (gold ? 0.2f : 0.065f) : (gold ? 0 : -0.5f))*unit;
        /* Inverse transpose of the scale and shear. */
        v[5] /= sx;
        v[7] = (v[7]-shear*v[5])/sz;
        float inv = 1.0f/sqrtf(v[5]*v[5]+v[6]*v[6]+v[7]*v[7]);
        for (int c = 5; c < 8; ++c) v[c] *= inv;
    }
    return 1;
}

int csb_v22_key_textures(int gold, const uint8_t palette[16][3],
                         uint8_t *color, uint8_t *detail, size_t capacity)
{
    static const int colors[2][4] = {{13,15,1,0},{11,9,5,0}};
    if (gold < 0 || gold > 1 || !palette || !color || !detail ||
        capacity < CSB_V22_CHEST_TEXTURE_BYTES) return 0;
    for (int i = 0; i < 16; ++i)
        for (int c = 0; c < 3; ++c) if (palette[i][c] > 63) return 0;
    for (int y = 0; y < 64; ++y) for (int x = 0; x < 128; ++x) {
        size_t i = ((size_t)y*128u+x)*4u;
        for (int c = 0; c < 3; ++c)
            color[i+c] = (uint8_t)(palette[colors[gold][x/32]][c]*255.0f/63.0f+0.5f);
        color[i+3] = 255;
        detail[i] = detail[i+1] = 128; detail[i+2] = 255;
        detail[i+3] = (uint8_t)(y*255.0f/63.0f+0.5f);
    }
    return 1;
}
