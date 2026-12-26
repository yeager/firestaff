#include "csb_v22_tripo_golem.h"
#include "csb_v22_actor_packet.h"

#include <math.h>
#include <string.h>

typedef struct CSB_TripoVertex { float x, y, z; } CSB_TripoVertex;
typedef struct CSB_TripoTriangle {
    unsigned short vertex[3];
} CSB_TripoTriangle;
#include "csb_v22_tripo_golem.inc"

#define TRIPO_FACE_COUNT (sizeof(tripo_golem_faces) / sizeof(tripo_golem_faces[0]))

int csb_v22_tripo_golem_vertex_count(void)
{
    return (int)(TRIPO_FACE_COUNT * 3);
}

static void pose_vertex(const CSB_TripoVertex *v, int delta, int attack, float p[3])
{
    static const float cosine[4] = {-1, 0, 1, 0};
    static const float sine[4] = {0, 1, 0, -1};
    float x = v->x, y = v->y, z = v->z;
    if (attack) {
        /* ReDMCSB DUNVIEW.C F0115:5319-5394 selects the attack aspect
         * when the live aspect has bit 7.
         * The F31 attack shows the club brought forward in both hands.
         * Lean the connected torso and club about the hips. */
        float weight = fminf(1, fmaxf(0, (y - 0.40f) / 0.15f));
        float angle = 0.55f * weight * weight * (3 - 2*weight);
        float dy = y - 0.45f;
        y = 0.45f + cosf(angle)*dy - sinf(angle)*z;
        z = sinf(angle)*dy + cosf(angle)*z;
    }
    p[0] = cosine[delta]*x + sine[delta]*z;
    p[1] = y;
    p[2] = -sine[delta]*x + cosine[delta]*z;
}

/* A three-dimensional cellular field keeps stone seams continuous around
 * the model. The gap between the two closest cells defines the fissures. */
static uint32_t stone_hash(int x, int y, int z)
{
    uint32_t h = (uint32_t)x * UINT32_C(374761393) ^
                 (uint32_t)y * UINT32_C(668265263) ^
                 (uint32_t)z * UINT32_C(2246822519);
    h = (h ^ (h >> 13)) * UINT32_C(1274126177);
    return h ^ (h >> 16);
}

static float stone_plate(const CSB_TripoVertex *v)
{
    float x = v->x / 0.105f, y = v->y / 0.105f, z = v->z / 0.105f;
    int ix = (int)floorf(x), iy = (int)floorf(y), iz = (int)floorf(z);
    float first = 100, second = 100;
    for (int dz = -1; dz <= 1; ++dz)
        for (int dy = -1; dy <= 1; ++dy)
            for (int dx = -1; dx <= 1; ++dx) {
                uint32_t h = stone_hash(ix+dx, iy+dy, iz+dz);
                float px = ix+dx + 0.15f + 0.70f*(h & 1023u)/1023.0f - x;
                float py = iy+dy + 0.15f + 0.70f*((h >> 10) & 1023u)/1023.0f - y;
                float pz = iz+dz + 0.15f + 0.70f*((h >> 20) & 1023u)/1023.0f - z;
                float d = px*px + py*py + pz*pz;
                if (d < first) { second = first; first = d; }
                else if (d < second) second = d;
            }
    {
        float t = fminf(1, fmaxf(0, (sqrtf(second)-sqrtf(first))/0.42f));
        return t*t*(3-2*t);
    }
}

static void accumulate_normals(const float (*points)[3], float (*normals)[3],
                               int count)
{
    memset(normals, 0, (size_t)count * sizeof(normals[0]));
    for (size_t i = 0; i < TRIPO_FACE_COUNT; ++i) {
        const CSB_TripoTriangle *face = &tripo_golem_faces[i];
        const float *p = points[face->vertex[0]];
        const float *q = points[face->vertex[1]];
        const float *r = points[face->vertex[2]];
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
    for (int i = 0; i < count; ++i) {
        float *n = normals[i];
        float length = sqrtf(n[0]*n[0] + n[1]*n[1] + n[2]*n[2]);
        if (length < 1e-12f) { n[0] = 0; n[1] = 1; n[2] = 0; }
        else for (int c = 0; c < 3; ++c) n[c] /= length;
    }
}

int csb_v22_tripo_golem_build(int delta, int attack, float *vertices,
                              size_t capacity)
{
    enum { vertex_count = sizeof(tripo_golem_vertices) /
                          sizeof(tripo_golem_vertices[0]) };
    float posed[vertex_count][3], normals[vertex_count][3], plates[vertex_count];
    size_t cursor = 0;
    if (delta < 0 || delta > 3 || (attack != 0 && attack != 1) ||
        !vertices || capacity < TRIPO_FACE_COUNT * 3 * 8 ||
        TRIPO_FACE_COUNT * 3 > CSB_V22_ACTOR_PACKET_EXTENDED_MAX_VERTICES)
        return 0;
    for (int i = 0; i < vertex_count; ++i)
        pose_vertex(&tripo_golem_vertices[i], delta, attack, posed[i]);
    /* Displace along the source surface normal, then recompute normals.
     * Preserve the facial features while adding shallow stone fractures. */
    accumulate_normals((const float (*)[3])posed, normals, vertex_count);
    for (int i = 0; i < vertex_count; ++i) {
        const CSB_TripoVertex *v = &tripo_golem_vertices[i];
        float strength = v->y > 0.76f && fabsf(v->x) < 0.09f ? 0.25f : 1;
        float offset;
        plates[i] = stone_plate(v);
        offset = (plates[i] - 0.75f) * 0.012f * strength;
        for (int c = 0; c < 3; ++c) posed[i][c] += normals[i][c] * offset;
    }
    accumulate_normals((const float (*)[3])posed, normals, vertex_count);
    for (size_t i = 0; i < TRIPO_FACE_COUNT; ++i) {
        const CSB_TripoTriangle *face = &tripo_golem_faces[i];
        for (int k = 0; k < 3; ++k) {
            int index = face->vertex[k];
            const CSB_TripoVertex *v = &tripo_golem_vertices[index];
            /* Smooth masks retain the F31 sockets and club without
             * introducing triangle-shaped color boundaries. */
            float eye0 = (v->x + 0.018f) / 0.018f;
            float eye1 = (v->x - 0.027f) / 0.018f;
            float ey = (v->y - 0.845f) / 0.016f;
            float eye = fminf(eye0*eye0, eye1*eye1) + ey*ey;
            float front = fminf(1, fmaxf(0, (v->z - 0.035f) / 0.02f));
            float socket = fmaxf(0, 1 - eye);
            float mouth = fmaxf(0, 1 - powf((v->x - 0.005f)/0.023f, 2)
                                       - powf((v->y - 0.802f)/0.014f, 2));
            float club = fminf(1, fmaxf(0, (-v->x - 0.16f) / 0.055f)) *
                         fminf(1, fmaxf(0, (v->y - 0.69f) / 0.06f));
            float shade = 0.54f - 0.14f * (1 - plates[index]) - 0.18f * club -
                0.42f * front * fmaxf(socket, mouth);
            if (eye < 0.25f) shade += 0.55f * front * (1 - eye / 0.25f);
            float u = fminf(1, fmaxf(0, shade));
            float t = fminf(1, fmaxf(0, 1 - v->y / 0.90f));
            for (int c = 0; c < 3; ++c) vertices[cursor++] = posed[index][c];
            vertices[cursor++] = (1.5f + 141*u) / 144;
            vertices[cursor++] = (1.5f + 93*t) / 96;
            for (int c = 0; c < 3; ++c) vertices[cursor++] = normals[index][c];
        }
    }
    return 1;
}

/* Smooth, deterministic stone variation in the generated palette texture. */
static float stone_noise(int x, int y)
{
    uint32_t n = (uint32_t)x * UINT32_C(374761393) ^
                 (uint32_t)y * UINT32_C(668265263);
    n = (n ^ (n >> 13)) * UINT32_C(1274126177);
    return (float)((n ^ (n >> 16)) & 65535u) / 65535.0f;
}

static float stone_surface(float x, float y)
{
    int ix = (int)floorf(x), iy = (int)floorf(y);
    float u = x - ix, v = y - iy;
    float a, b;
    u = u*u*(3 - 2*u);
    v = v*v*(3 - 2*v);
    a = stone_noise(ix, iy)*(1-u) + stone_noise(ix+1, iy)*u;
    b = stone_noise(ix, iy+1)*(1-u) + stone_noise(ix+1, iy+1)*u;
    return a*(1-v) + b*v;
}

int csb_v22_tripo_golem_texture(const uint8_t palette[16][3],
                                   uint8_t *rgba, size_t capacity)
{
    unsigned best[4];
    if (!palette || !rgba || capacity < CSB_V22_TRIPO_GOLEM_TEXTURE_BYTES) return 0;
    for (int i = 0; i < 16; ++i)
        for (int c = 0; c < 3; ++c)
            if (palette[i][c] > 63) return 0;
    for (int color = 0; color < 4; ++color) {
        int distance = 0x7fffffff;
        best[color] = 0;
        for (int i = 0; i < 16; ++i) {
            int d = 0;
            for (int c = 0; c < 3; ++c) {
                int diff = tripo_golem_colors[color][c]*63 - palette[i][c]*255;
                d += diff*diff;
            }
            if (d < distance) { distance = d; best[color] = (unsigned)i; }
        }
    }
    for (int y = 0; y < 96; ++y) for (int x = 0; x < 144; ++x) {
        float broad = stone_surface(x / 8.0f, y / 8.0f);
        float fine = stone_surface(x / 2.0f, y / 2.0f);
        float level = fminf(3, fmaxf(0, x / 143.0f * 3 +
            0.34f*(broad - 0.5f) + 0.15f*(fine - 0.5f)));
        int low = (int)level, high = low < 3 ? low + 1 : 3;
        float fraction = level - low;
        size_t pos = ((size_t)y * 144 + x) * 4;
        for (int c = 0; c < 3; ++c) {
            float value = palette[best[low]][c]*(1-fraction) +
                          palette[best[high]][c]*fraction;
            rgba[pos+c] = (uint8_t)(value * 255 / 63);
        }
        rgba[pos+3] = 255;
    }
    return 1;
}

int csb_v22_tripo_golem_place(const float *local, int count,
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
