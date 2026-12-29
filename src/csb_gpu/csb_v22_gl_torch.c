#include "csb_v22_torch.h"

#include <math.h>

typedef struct { float x, y, z; } TorchPoint;

/* Bob coordinates are exported in native pixels with Y up. */
#include "csb_v22_torch_mesh.inc"

static float torch_noise(uint32_t sample, uint16_t handle)
{
    uint32_t v = sample ^ ((uint32_t)handle * UINT32_C(0x9e3779b9));
    v ^= v >> 16;
    v *= UINT32_C(0x7feb352d);
    v ^= v >> 15;
    v *= UINT32_C(0x846ca68b);
    v ^= v >> 16;
    return (float)(v & 65535u) / 65535.0f;
}

static float torch_noise_interpolated(uint32_t tick, uint16_t handle, unsigned interval)
{
    uint32_t sample = tick / interval;
    float t = (float)(tick % interval) / (float)interval;
    t = t*t*(3.0f-2.0f*t);
    float a = torch_noise(sample, handle), b = torch_noise(sample+1u, handle);
    return a + (b-a)*t;
}

float csb_v22_torch_flicker(uint32_t tick, uint16_t handle)
{
    /* Two slow bands keep nearby lights independent and avoid abrupt flashes.
     * The source clock is deterministic and is frozen while gameplay pauses. */
    float slow = torch_noise_interpolated(tick, handle, 9u);
    float fast = torch_noise_interpolated(tick, (uint16_t)(handle ^ 0x5a5au), 4u);
    return 0.86f + 0.26f*(0.62f*slow + 0.38f*fast);
}

int csb_v22_torch_animate(float *vertices, int vertex_count,
                          uint32_t tick, uint16_t handle)
{
    float low = INFINITY, high = -INFINITY;
    if (!vertices || vertex_count < 3 || vertex_count % 3) return 0;
    for (int i = 0; i < vertex_count; ++i) {
        const float *v = vertices + i*8;
        if (v[3] >= 0.5f && v[3] < 0.75f) {
            low = fminf(low, v[0]);
            high = fmaxf(high, v[0]);
        }
    }
    if (!isfinite(low) || !(high > low)) return 0;
    float height = high-low;
    float sway_y = (torch_noise_interpolated(tick, handle ^ 0x3210u, 5u)-0.5f)*0.20f*height;
    float sway_z = (torch_noise_interpolated(tick, handle ^ 0x7321u, 7u)-0.5f)*0.28f*height;
    for (int i = 0; i < vertex_count; ++i) {
        float *v = vertices + i*8;
        if (v[3] < 0.5f || v[3] >= 0.75f) continue;
        float t = fminf(1.0f, fmaxf(0.0f, (v[0]-low)/height));
        float dy = 2.0f*t*sway_y/height, dz = 2.0f*t*sway_z/height;
        v[1] += t*t*sway_y;
        v[2] += t*t*sway_z;
        float nx = v[5]-dy*v[6]-dz*v[7], ny = v[6], nz = v[7];
        float length = sqrtf(nx*nx+ny*ny+nz*nz);
        v[5] = nx/length; v[6] = ny/length; v[7] = nz/length;
    }
    return 1;
}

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
        float u = (float)(x%32)/31.0f, v = (float)y/63.0f;
        /* ReDMCSB DUNVIEW.C F0115 selects the floor graphic and F0133
         * masks ink 10. F31 G534 has a brown shaft and neutral head.
         * Grain and the wrapped surface are inferred Modern details. */
        float phase = 70.0f*v + 2.8f*sinf(9.0f*u + 3.0f*v);
        float grain = 0.65f*sinf(phase) + 0.35f*sinf(2.3f*phase);
        float wrap = sinf(49.0f*u + 8.0f*v);
        for (int c = 0; c < 3; ++c) {
            float value = band == 2 ? 0.55f*palette[8][c]+0.45f*palette[11][c] :
                band == 1 ? 0.55f*palette[12][c]+0.45f*palette[1][c] :
                0.65f*palette[3][c]+0.35f*palette[5][c];
            float variation = band == 2 ? 1.0f : band == 1 ?
                0.96f+0.035f*wrap : 0.96f+0.055f*grain;
            color[i+c] = (uint8_t)(value*variation*255.0f/63.0f+0.5f);
        }
        color[i+3] = 255;
        float nx = band == 1 ? 0.09f*wrap : 0.0f;
        float ny = band == 0 ? 0.10f*grain : 0.0f;
        float inv = 1.0f/sqrtf(1.0f+nx*nx+ny*ny);
        detail[i] = (uint8_t)(127.5f*(1+nx*inv)+0.5f);
        detail[i+1] = (uint8_t)(127.5f*(1+ny*inv)+0.5f);
        detail[i+2] = (uint8_t)(127.5f*(1+inv)+0.5f);
        detail[i+3] = (uint8_t)(band == 2 ? 120 : band == 1 ?
                                211+5*wrap : 194+7*grain);
    }
    return 1;
}
