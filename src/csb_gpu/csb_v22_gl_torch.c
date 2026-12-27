#include "csb_v22_torch.h"

#include <math.h>

typedef struct { float x, y, z; } TorchPoint;

/* Bob coordinates are exported in native pixels with Y up. */
#include "csb_v22_torch_mesh.inc"

static int torch_build(int lit, float *vertices, size_t capacity, int *vertex_count)
{
    size_t faces = sizeof(torch_faces)/sizeof(torch_faces[0]);
    const float unit = 0.9f/82.0f;
    size_t written = 0;
    if (!vertices || !vertex_count || capacity < faces*24u) return 0;
    for (size_t i = 0; i < faces; ++i) {
        if (!lit && torch_faces[i].material == 2) continue;
        const TorchPoint p[] = {
            torch_points[torch_faces[i].a],
            torch_points[torch_faces[i].b],
            torch_points[torch_faces[i].c]
        };
        float a[3] = {p[1].x-p[0].x,p[1].y-p[0].y,p[1].z-p[0].z};
        float b[3] = {p[2].x-p[0].x,p[2].y-p[0].y,p[2].z-p[0].z};
        float n[3] = {a[1]*b[2]-a[2]*b[1],a[2]*b[0]-a[0]*b[2],
                      a[0]*b[1]-a[1]*b[0]};
        float length = sqrtf(n[0]*n[0]+n[1]*n[1]+n[2]*n[2]);
        if (!(length > 0) || !isfinite(length)) return 0;
        for (int c = 0; c < 3; ++c) {
            float *v = vertices + written*24u + c*8u;
            float ax = fabsf(n[0]), ay = fabsf(n[1]), az = fabsf(n[2]);
            float u = ax > ay && ax > az ? p[c].z : p[c].x;
            float t = ay >= ax && ay >= az ? p[c].z : p[c].y - 1;
            v[0] = p[c].x*unit; v[1] = p[c].y*unit; v[2] = p[c].z*unit;
            v[3] = (torch_faces[i].material + 0.08f +
                    0.84f*fminf(1,fmaxf(0,(u+32)/64))) / 4;
            v[4] = 0.02f + 0.96f*fminf(1,fmaxf(0,(t+6)/12));
            v[5] = n[0]/length; v[6] = n[1]/length; v[7] = n[2]/length;
        }
        ++written;
    }
    *vertex_count = (int)(written*3u);
    return 1;
}

int csb_v22_torch_build(float *vertices, size_t capacity, int *vertex_count)
{
    return torch_build(0, vertices, capacity, vertex_count);
}

int csb_v22_torch_lit_build(float *vertices, size_t capacity, int *vertex_count)
{
    return torch_build(1, vertices, capacity, vertex_count);
}

void csb_v22_torch_flame_center(float position[3])
{
    float low[3] = {INFINITY, INFINITY, INFINITY};
    float high[3] = {-INFINITY, -INFINITY, -INFINITY};
    if (!position) return;
    for (size_t i = 0; i < sizeof(torch_faces)/sizeof(torch_faces[0]); ++i) {
        if (torch_faces[i].material != 2) continue;
        const unsigned short indices[] = {
            torch_faces[i].a, torch_faces[i].b, torch_faces[i].c
        };
        for (int j = 0; j < 3; ++j) {
            TorchPoint p = torch_points[indices[j]];
            float coordinates[] = {p.x, p.y, p.z};
            for (int axis = 0; axis < 3; ++axis) {
                low[axis] = fminf(low[axis], coordinates[axis]);
                high[axis] = fmaxf(high[axis], coordinates[axis]);
            }
        }
    }
    for (int axis = 0; axis < 3; ++axis)
        position[axis] = (low[axis] + high[axis]) * (0.5f * 0.9f / 82.0f);
}

int csb_v22_torch_textures(const uint8_t palette[16][3],
    uint8_t *color, uint8_t *detail, size_t capacity)
{
    if (!palette || !color || !detail || capacity < CSB_V22_CHEST_TEXTURE_BYTES)
        return 0;
    for (int i = 0; i < 16; ++i)
        for (int c = 0; c < 3; ++c) if (palette[i][c] > 63) return 0;
    for (int y = 0; y < 64; ++y) for (int x = 0; x < 128; ++x) {
        size_t i = ((size_t)y*128u+x)*4u;
        int band = x/32;
        float grain = sinf(x*0.8f)*cosf(y*0.7f);
        for (int c = 0; c < 3; ++c) {
            float value = band == 2 ? 0.55f*palette[8][c]+0.45f*palette[11][c] :
                band == 1 ? 0.5f*palette[2][c]+0.5f*palette[6][c] :
                0.65f*palette[4][c]+0.35f*palette[6][c];
            color[i+c] = (uint8_t)(value*(0.91f+0.07f*grain)*255.0f/63.0f+0.5f);
        }
        color[i+3] = 255;
        detail[i] = (uint8_t)(128 + 9*grain);
        detail[i+1] = 128;
        detail[i+2] = 254;
        detail[i+3] = (uint8_t)(band == 2 ? 120 : 198 + 9*grain);
    }
    return 1;
}
