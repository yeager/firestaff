#include "csb_v22_tripo_skeleton.h"
#include "csb_v22_actor_packet.h"

#include <math.h>
#include <string.h>

typedef struct CSB_TripoVertex { float x, y, z; } CSB_TripoVertex;
typedef struct CSB_TripoTriangle {
    unsigned short vertex[3];
    unsigned char color;
} CSB_TripoTriangle;
#include "csb_v22_tripo_skeleton.inc"

#define TRIPO_FACE_COUNT (sizeof(tripo_skeleton_faces) / sizeof(tripo_skeleton_faces[0]))

int csb_v22_tripo_skeleton_vertex_count(void)
{
    return (int)(TRIPO_FACE_COUNT * 3);
}

static void pose_vertex(const CSB_TripoVertex *v, int delta, int attack, float p[3])
{
    static const float cosine[4] = {-1, 0, 1, 0};
    static const float sine[4] = {0, 1, 0, -1};
    float x = v->x, y = v->y, z = v->z;
    if (attack) {
        /* F0115 selects the attack aspect when the live aspect has bit 7.
         * Turn the raised blade at the grip, then bring the arm forward
         * around the shoulder. The body and shield remain in their pose. */
        float blade = fminf(1, fmaxf(0, (-0.25f - x) / 0.08f)) *
                      fminf(1, fmaxf(0, (y - 0.42f) / 0.07f));
        float angle = 1.30f * blade;
        float dy = y - 0.44f, dz = z - 0.02f;
        y = 0.44f + cosf(angle)*dy - sinf(angle)*dz;
        z = 0.02f + sinf(angle)*dy + cosf(angle)*dz;
        {
            float weight = fminf(1, fmaxf(0, (-x - 0.075f) / 0.10f));
            angle = -0.90f * weight;
            dy = y - 0.68f;
            dz = z;
            y = 0.68f + cosf(angle)*dy - sinf(angle)*dz;
            z = sinf(angle)*dy + cosf(angle)*dz;
        }
    }
    p[0] = cosine[delta]*x + sine[delta]*z;
    p[1] = y;
    p[2] = -sine[delta]*x + cosine[delta]*z;
}

int csb_v22_tripo_skeleton_build(int delta, int attack, float *vertices,
                                 size_t capacity)
{
    enum { vertex_count = sizeof(tripo_skeleton_vertices) /
                          sizeof(tripo_skeleton_vertices[0]) };
    float posed[vertex_count][3], normals[vertex_count][3] = {{0}};
    size_t cursor = 0;
    if (delta < 0 || delta > 3 || (attack != 0 && attack != 1) ||
        !vertices || capacity < TRIPO_FACE_COUNT * 3 * 8 ||
        TRIPO_FACE_COUNT * 3 > CSB_V22_ACTOR_PACKET_EXTENDED_MAX_VERTICES)
        return 0;
    for (int i = 0; i < vertex_count; ++i)
        pose_vertex(&tripo_skeleton_vertices[i], delta, attack, posed[i]);
    /* Accumulate area-weighted normals on the reduced source topology.
     * Each pose is built only once by the viewport cache. */
    for (size_t i = 0; i < TRIPO_FACE_COUNT; ++i) {
        const CSB_TripoTriangle *face = &tripo_skeleton_faces[i];
        const float *p = posed[face->vertex[0]];
        const float *q = posed[face->vertex[1]];
        const float *r = posed[face->vertex[2]];
        float a[3], b[3], n[3];
        for (int c = 0; c < 3; ++c) {
            a[c] = q[c] - p[c];
            b[c] = r[c] - p[c];
        }
        n[0] = a[1]*b[2] - a[2]*b[1];
        n[1] = a[2]*b[0] - a[0]*b[2];
        n[2] = a[0]*b[1] - a[1]*b[0];
        for (int k = 0; k < 3; ++k)
            for (int c = 0; c < 3; ++c)
                normals[face->vertex[k]][c] += n[c];
    }
    for (int i = 0; i < vertex_count; ++i) {
        float *n = normals[i];
        float length = sqrtf(n[0]*n[0] + n[1]*n[1] + n[2]*n[2]);
        if (length < 1e-12f) { n[0] = 0; n[1] = 1; n[2] = 0; }
        else for (int c = 0; c < 3; ++c) n[c] /= length;
    }
    for (size_t i = 0; i < TRIPO_FACE_COUNT; ++i) {
        const CSB_TripoTriangle *face = &tripo_skeleton_faces[i];
        for (int k = 0; k < 3; ++k) {
            int index = face->vertex[k];
            const CSB_TripoVertex *v = &tripo_skeleton_vertices[index];
            float u = (v->x + 0.35f) / 0.70f;
            float t = 1.0f - v->y / 0.90f;
            u = fminf(1, fmaxf(0, u));
            t = fminf(1, fmaxf(0, t));
            for (int c = 0; c < 3; ++c) vertices[cursor++] = posed[index][c];
            vertices[cursor++] = (face->color * 36 + 1.5f + 33*u) / 144;
            vertices[cursor++] = (1.5f + 93*t) / 96;
            for (int c = 0; c < 3; ++c) vertices[cursor++] = normals[index][c];
        }
    }
    return 1;
}

int csb_v22_tripo_skeleton_texture(const uint8_t palette[16][3],
                                   uint8_t *rgba, size_t capacity)
{
    unsigned best[4];
    if (!palette || !rgba || capacity < CSB_V22_TRIPO_TEXTURE_BYTES) return 0;
    for (int i = 0; i < 16; ++i)
        for (int c = 0; c < 3; ++c)
            if (palette[i][c] > 63) return 0;
    for (int color = 0; color < 4; ++color) {
        int distance = 0x7fffffff;
        best[color] = 0;
        for (int i = 0; i < 16; ++i) {
            int d = 0;
            for (int c = 0; c < 3; ++c) {
                int diff = tripo_skeleton_colors[color][c]*63 - palette[i][c]*255;
                d += diff*diff;
            }
            if (d < distance) { distance = d; best[color] = (unsigned)i; }
        }
    }
    for (int y = 0; y < 96; ++y) for (int x = 0; x < 144; ++x) {
        int color = x / 36;
        unsigned grain = ((unsigned)x * 374761393u) ^ ((unsigned)y * 668265263u);
        int shade = (int)((grain ^ (grain >> 13)) & 7u) - 3;
        size_t pos = ((size_t)y * 144 + x) * 4;
        for (int c = 0; c < 3; ++c) {
            int value = palette[best[color]][c]*255/63 + shade;
            rgba[pos+c] = (uint8_t)(value < 0 ? 0 : value > 255 ? 255 : value);
        }
        rgba[pos+3] = 255;
    }
    return 1;
}

int csb_v22_tripo_skeleton_place(const float *local, int count,
                                 float x, float z, float *world,
                                 size_t capacity)
{
    if (!local || !world || count < 1 ||
        count > CSB_V22_ACTOR_PACKET_EXTENDED_MAX_VERTICES ||
        capacity < (size_t)count * 8 || !isfinite(x) || !isfinite(z)) return 0;
    memcpy(world, local, (size_t)count * 8 * sizeof(float));
    for (int i = 0; i < count; ++i) {
        world[i*8] += x;
        world[i*8+2] += z;
    }
    return 1;
}

/* The Skeleton study's Blender materials use 4-octave noise and a
 * 0.0016-distance bump at strength 0.42. Its GLB retains the base PBR
 * factors but omits those nodes. Sample a deterministic 2-D approximation
 * in the fitted mesh's rest UVs. The four bands follow
 * csb_v22_shared_skeleton_build, including the separately assigned hilt.
 * The active F31 DAC supplies the hues, so lighting and map palettes remain
 * owned by the game. G619 uses white, black and brown inks. */
static float skeleton_noise(int x, int y)
{
    uint32_t h = (uint32_t)x * 374761393u + (uint32_t)y * 668265263u;
    h = (h ^ (h >> 13)) * 1274126177u;
    return (float)((h ^ (h >> 16)) & 65535u) / 65535.0f;
}

static float skeleton_field(float x, float y)
{
    float value = 0, weight = 0.5333333f;
    for (int octave = 0; octave < 4; ++octave) {
        int ix = (int)floorf(x), iy = (int)floorf(y);
        float u = x-ix, v = y-iy;
        u = u*u*(3-2*u);
        v = v*v*(3-2*v);
        float a = skeleton_noise(ix,iy)*(1-u) + skeleton_noise(ix+1,iy)*u;
        float b = skeleton_noise(ix,iy+1)*(1-u) + skeleton_noise(ix+1,iy+1)*u;
        value += weight*(a*(1-v)+b*v);
        x = 2*x + 17.13f;
        y = 2*y + 9.71f;
        weight *= 0.5f;
    }
    return value;
}

int csb_v22_skeleton_surface(const uint8_t palette[16][3],
                              uint8_t *albedo, uint8_t *detail, size_t capacity)
{
    /* Blender skeleton.blend: noise scales 80, 135 and 137; roughness
     * from the aged ivory, chestnut hide and honed steel materials.
     * Slot 1 is the recessed shield edge, not an emissive eye. */
    static const float roughness[4] = {0.54f, 0.76f, 0.62f, 0.24f};
    static const float frequency[4] = {80, 96, 135, 137};
    if (!palette || !albedo || !detail || albedo == detail ||
        capacity < CSB_V22_SKELETON_SURFACE_BYTES) return 0;
    for (int i = 0; i < 16; ++i)
        for (int c = 0; c < 3; ++c)
            if (palette[i][c] > 63) return 0;
    for (int y = 0; y < CSB_V22_SKELETON_SURFACE_HEIGHT; ++y)
        for (int x = 0; x < CSB_V22_SKELETON_SURFACE_WIDTH; ++x) {
            int band = x / (CSB_V22_SKELETON_SURFACE_WIDTH/4);
            float u = (float)(x % (CSB_V22_SKELETON_SURFACE_WIDTH/4)) /
                      (CSB_V22_SKELETON_SURFACE_WIDTH/4-1);
            float v = (float)y/(CSB_V22_SKELETON_SURFACE_HEIGHT-1);
            float f = frequency[band], px = u*f + 13*band, py = v*f;
            float grain = skeleton_field(px,py);
            float dx = skeleton_field(px+0.12f,py)-skeleton_field(px-0.12f,py);
            float dy = skeleton_field(px,py+0.12f)-skeleton_field(px,py-0.12f);
            float nx = -0.75f*dx, ny = -0.75f*dy;
            float inv = 1/sqrtf(1+nx*nx+ny*ny);
            float t = fminf(1, fmaxf(0, (grain-0.24f)/0.49f));
            size_t i = 4u*((size_t)y*CSB_V22_SKELETON_SURFACE_WIDTH+x);
            for (int c = 0; c < 3; ++c) {
                /* White/grey bone, dark recess, brown wood and pale steel
                 * correspond to F31 G619. Retain the current map's DAC. */
                float dark, light;
                if (band == 0) { dark = palette[13][c]; light = palette[15][c]; }
                else if (band == 1) { dark = palette[0][c]; light = palette[3][c]; }
                else if (band == 2) { dark = palette[3][c]; light = palette[10][c]; }
                else { dark = palette[13][c]; light = palette[15][c]; }
                /* Preserve the Tripo study's four authored color
                 * tendencies without replacing the active F31 DAC or
                 * lifting black at low light. */
                const unsigned char *source = tripo_skeleton_colors[band];
                float mean = (source[0]+source[1]+source[2])/3.0f;
                float tint = 1.0f + 0.18f*(source[c]/mean - 1.0f);
                float color = (dark*(1-t)+light*t)*(255.0f/63.0f)*tint;
                albedo[i+c] = (uint8_t)(fminf(255, color)+0.5f);
            }
            albedo[i+3] = 255;
            detail[i] = (uint8_t)(127.5f+127.5f*nx*inv+0.5f);
            detail[i+1] = (uint8_t)(127.5f+127.5f*ny*inv+0.5f);
            detail[i+2] = (uint8_t)(127.5f+127.5f*inv+0.5f);
            detail[i+3] = (uint8_t)(255*(roughness[band]+0.08f*(0.5f-grain))+0.5f);
        }
    return 1;
}
