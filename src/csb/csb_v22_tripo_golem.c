#include "csb_v22_tripo_golem.h"
#include "csb_v22_actor_packet.h"

#include <math.h>
#include <string.h>

typedef struct CSB_TripoVertex { float x, y, z; } CSB_TripoVertex;
typedef struct CSB_TripoTriangle {
    unsigned short vertex[3];
} CSB_TripoTriangle;
#include "csb_v22_tripo_golem.inc"
#include "csb_v22_tripo_golem_rear.inc"
#include "csb_v22_tripo_golem_balance.inc"
#include "csb_v22_tripo_golem_front.inc"
#include "csb_v22_tripo_golem_side.inc"
#include "csb_v22_tripo_golem_attack.inc"
#include "csb_v22_tripo_golem_albedo.inc"
#include "csb_v22_tripo_golem_pbr.inc"
#include "csb_v22_golem_rig.inc"

#define TRIPO_FACE_COUNT (sizeof(tripo_golem_faces) / sizeof(tripo_golem_faces[0]))

const uint8_t *csb_v22_tripo_golem_pbr(void)
{
    return &tripo_golem_pbr[0][0][0];
}

int csb_v22_tripo_golem_vertex_count(void)
{
    return (int)(TRIPO_FACE_COUNT * 3);
}

static void pose_vertex(const CSB_TripoVertex *v, int delta, int attack, float p[3])
{
    static const float cosine[4] = {-1, 0, 1, 0};
    /* ReDMCSB DUNVIEW.C F0115:5242,5321-5324,5529 mirrors G610
     * for delta 1. The native profile (delta 3) faces +X. */
    static const float sine[4] = {0, -1, 0, 1};
    float x = v->x, y = v->y, z = v->z;
    if (attack) {
        /* ReDMCSB DUNVIEW.C F0115:5321-5349 only shows the attack
         * from the front. G612 keeps the crown high as the club swings.
         * Retain the old lean in non-front diagnostic poses. */
        float weight = fminf(1, fmaxf(0, (y - 0.40f) / 0.15f));
        float angle = (delta == 2 ? 0.20f : 0.55f) * weight * weight * (3 - 2*weight);
        float dy = y - 0.45f;
        y = 0.45f + cosf(angle)*dy - sinf(angle)*z;
        z = sinf(angle)*dy + cosf(angle)*z;
    }
    p[0] = cosine[delta]*x + sine[delta]*z;
    p[1] = y;
    p[2] = -sine[delta]*x + cosine[delta]*z;
}

/* Produce the same source-indexed pose for mesh expansion and skinning. */
static int golem_pose(int delta, int attack, float (*posed)[3])
{
    enum { vertex_count = sizeof(tripo_golem_vertices) /
                          sizeof(tripo_golem_vertices[0]) };
    /* G0219:1636 and DEFS.H M618:2392 give G584 + 25 + 1 = G610.
     * Both profiles use the same Bob stance. The side table stores
     * signed YZ offsets in hundred-thousandths of a dungeon square. */
    _Static_assert(sizeof(tripo_golem_side)/sizeof(tripo_golem_side[0]) == vertex_count,
                   "Regenerate the G610 pose after editing the mesh");
    /* F0115:5321-5360 uses G609 at delta 2 outside the attack.
     * The front stance shifts X only, in the same units as G610. */
    _Static_assert(sizeof(tripo_golem_front)/sizeof(tripo_golem_front[0]) == vertex_count,
                   "Regenerate the G609 pose after editing the mesh");
    int profile = (delta & 1) && !attack;
    int front = delta == 2 && !attack;
    for (int i = 0; i < vertex_count; ++i) {
        CSB_TripoVertex v = tripo_golem_vertices[i];
        if (front) v.x += tripo_golem_front[i] * 0.00001f;
        if (profile) {
            v.y += tripo_golem_side[i][0] * 0.00001f;
            v.z += tripo_golem_side[i][1] * 0.00001f;
        }
        pose_vertex(&v, delta, attack, posed[i]);
    }
    /* ReDMCSB DUNVIEW.C G0219:1636, F0115:5321-5360 and DEFS.H
     * M618:2392 select G611 for C09 from behind. Unlike G609, the
     * club clears the crown. Counterbalance shoulders and legs before
     * rebuilding normals, keeping the original mesh for UV projection. */
    if (delta == 0 && !attack) {
        for (size_t j = 0; j < sizeof(tripo_golem_rear)/sizeof(tripo_golem_rear[0]); ++j) {
            unsigned i = tripo_golem_rear[j].index;
            if (i >= vertex_count) return 0;
            pose_vertex(&tripo_golem_rear[j].point, delta, attack, posed[i]);
        }
        _Static_assert(sizeof(tripo_golem_balance)/sizeof(tripo_golem_balance[0]) == vertex_count,
                       "Regenerate the G611 pose after editing the mesh");
        for (int i = 0; i < vertex_count; ++i)
            posed[i][0] -= tripo_golem_balance[i] * 0.00001f;
    }
    /* G0219:1636 and DEFS.H M618:2392 give G584 + 25 + 3 = G612.
     * The Bob swing moves the connected forearm and club before the
     * torso lean. All affected points remain above the hip blend. */
    if (delta == 2 && attack) {
        for (size_t j = 0; j < sizeof(tripo_golem_attack)/sizeof(tripo_golem_attack[0]); ++j) {
            unsigned i = tripo_golem_attack[j].index;
            if (i >= vertex_count) return 0;
            pose_vertex(&tripo_golem_attack[j].point, delta, attack, posed[i]);
        }
    }
    return 1;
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

/* A projected texture tile is part of vertex identity at UV seams.
 * Normals are accumulated per source vertex, so (vertex,tile) identifies
 * an exact expanded vertex for every pose. */
static int golem_face_tile(const CSB_TripoTriangle *face)
{
    const CSB_TripoVertex *a = &tripo_golem_vertices[face->vertex[0]];
    const CSB_TripoVertex *b = &tripo_golem_vertices[face->vertex[1]];
    const CSB_TripoVertex *c = &tripo_golem_vertices[face->vertex[2]];
    float ab[3] = {b->x-a->x,b->y-a->y,b->z-a->z};
    float ac[3] = {c->x-a->x,c->y-a->y,c->z-a->z};
    float n[3] = {ab[1]*ac[2]-ab[2]*ac[1],
                  ab[2]*ac[0]-ab[0]*ac[2],
                  ab[0]*ac[1]-ab[1]*ac[0]};
    int axis = fabsf(n[0]) > fabsf(n[1]) ? 0 : 1;
    if (fabsf(n[2]) > fabsf(n[axis])) axis = 2;
    return axis*2 + (n[axis] < 0);
}

int csb_v22_tripo_golem_index_map(uint16_t *indices, uint16_t *representatives,
                                size_t capacity)
{
    enum { vertices = sizeof(tripo_golem_vertices)/sizeof(tripo_golem_vertices[0]) };
    int lookup[vertices][6], count = 0;
    if (!indices || !representatives || capacity < TRIPO_FACE_COUNT*3 ||
        TRIPO_FACE_COUNT*3 > UINT16_MAX) return 0;
    memset(lookup, 0xff, sizeof(lookup));
    for (size_t f = 0; f < TRIPO_FACE_COUNT; ++f) {
        int tile = golem_face_tile(&tripo_golem_faces[f]);
        for (int k = 0; k < 3; ++k) {
            int v = tripo_golem_faces[f].vertex[k];
            int *slot = &lookup[v][tile];
            size_t corner = f*3 + (size_t)k;
            if (*slot < 0) {
                *slot = count;
                representatives[count++] = (uint16_t)corner;
            }
            indices[corner] = (uint16_t)*slot;
        }
    }
    return count;
}

int csb_v22_tripo_golem_build(int delta, int attack, float *vertices,
                              size_t capacity)
{
    enum { vertex_count = sizeof(tripo_golem_vertices) /
                          sizeof(tripo_golem_vertices[0]) };
    float posed[vertex_count][3], normals[vertex_count][3];
    size_t cursor = 0;
    if (delta < 0 || delta > 3 || (attack != 0 && attack != 1) ||
        !vertices || capacity < TRIPO_FACE_COUNT * 3 * 8 ||
        TRIPO_FACE_COUNT * 3 > CSB_V22_ACTOR_PACKET_EXTENDED_MAX_VERTICES)
        return 0;
    if (!golem_pose(delta, attack, posed)) return 0;
    int profile = (delta & 1) && !attack;
    int front = delta == 2 && !attack;
    accumulate_normals((const float (*)[3])posed, normals, vertex_count);
    for (size_t i = 0; i < TRIPO_FACE_COUNT; ++i) {
        const CSB_TripoTriangle *face = &tripo_golem_faces[i];
        for (int k = 0; k < 3; ++k) {
            int index = face->vertex[k];
            const CSB_TripoVertex *v = &tripo_golem_vertices[index];
            const CSB_TripoVertex *a = &tripo_golem_vertices[face->vertex[0]];
            const CSB_TripoVertex *b = &tripo_golem_vertices[face->vertex[1]];
            const CSB_TripoVertex *c = &tripo_golem_vertices[face->vertex[2]];
            float ab[3] = {b->x-a->x, b->y-a->y, b->z-a->z};
            float ac[3] = {c->x-a->x, c->y-a->y, c->z-a->z};
            float n[3] = {ab[1]*ac[2]-ab[2]*ac[1],
                          ab[2]*ac[0]-ab[0]*ac[2],
                          ab[0]*ac[1]-ab[1]*ac[0]};
            const float p[3] = {v->x, v->y, v->z};
            const float low[3] = {-0.31f,-0.01f,-0.17f};
            const float high[3] = {0.27f,0.91f,0.17f};
            int axis = fabsf(n[0]) > fabsf(n[1]) ? 0 : 1;
            int ua, va, tile;
            float u, t;
            if (fabsf(n[2]) > fabsf(n[axis])) axis = 2;
            ua = axis == 0 ? 2 : 0;
            va = axis == 1 ? 2 : 1;
            tile = axis*2 + (n[axis] < 0);
            u = fminf(1, fmaxf(0, (p[ua]-low[ua])/(high[ua]-low[ua])));
            t = fminf(1, fmaxf(0, (p[va]-low[va])/(high[va]-low[va])));
            for (int c = 0; c < 3; ++c) vertices[cursor++] = posed[index][c];
            if (front) {
                /* The G609 material needs rest X. Y and Z do not move. */
                vertices[cursor++] = v->x + 0.5f;
                vertices[cursor++] = v->y + 0.01f;
            } else if (profile || (delta == 2 && attack)) {
                /* G610 and G612 use triplanar projection. Pass the original YZ
                 * in the UV slot, biased into (0,1). X never changes. */
                vertices[cursor++] = v->y + 0.01f;
                vertices[cursor++] = v->z + 0.5f;
            } else {
                vertices[cursor++] = ((tile%3)*192 + 1.5f + 189*u) / 576;
                vertices[cursor++] = ((tile/3)*192 + 1.5f + 189*t) / 384;
            }
            for (int c = 0; c < 3; ++c) vertices[cursor++] = normals[index][c];
        }
    }
    return 1;
}

int csb_v22_tripo_golem_texture(const uint8_t palette[16][3],
                                   uint8_t *rgba, size_t capacity)
{
    unsigned best[4];
    uint8_t ramp[256][3];
    /* Match the full tonal range of the generated stone to the active
     * palette, including its darkest neutral entry for cracks and creases. */
    static const int stops[4] = {0, 85, 155, 255};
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
    for (int value = 0; value < 256; ++value) {
        int low = 0, high;
        while (low < 2 && value > stops[low+1]) ++low;
        high = low+1;
        float f = fminf(1, fmaxf(0, (float)(value-stops[low]) /
                                         (stops[high]-stops[low])));
        for (int c = 0; c < 3; ++c)
            ramp[value][c] = (uint8_t)((palette[best[low]][c]*(1-f) +
                                        palette[best[high]][c]*f)*255/63);
    }
    for (int y = 0; y < 384; ++y) for (int x = 0; x < 576; ++x) {
        size_t pos = ((size_t)y * 576 + x) * 4;
        memcpy(rgba + pos, ramp[tripo_golem_albedo[y][x]], 3);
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

#include "csb_v22_golem_skin.inc"
