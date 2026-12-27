#include "csb_v22_shared_scroll.h"

#include <math.h>

static void scroll_vertex(float *out, float x, float y, float z,
                          float nx, float ny, float nz, int material,
                          float roughness)
{
    out[0] = x; out[1] = y; out[2] = z;
    out[3] = (32.0f * material + 16.0f) / 128.0f;
    out[4] = (0.5f + 62.0f * roughness) / 64.0f;
    out[5] = nx; out[6] = ny; out[7] = nz;
}

/* ReDMCSB DUNGEON.C F0141:1147-1148, G0237:81 select aspect 1.
 * DUNVIEW.C G0209:1425 and F0115:4927-4933 add 2 to DEFS.H M612:2391.
 * Both F31 G500 decodes have offset rolls and exposed wooden ends. */
typedef struct { float x, y, z; } ScrollPoint;
#include "csb_v22_scroll_mesh.inc"

int csb_v22_shared_scroll_build(float *vertices, size_t capacity,
                                 int *vertex_count)
{
    const size_t faces = sizeof(scroll_faces)/sizeof(scroll_faces[0]);
    const float unit = 0.9f/82.0f;
    if (!vertices || !vertex_count || capacity < faces*24u) return 0;
    for (size_t i = 0; i < faces; ++i) {
        const ScrollPoint p[3] = {scroll_points[scroll_faces[i].a],
                                  scroll_points[scroll_faces[i].b],
                                  scroll_points[scroll_faces[i].c]};
        float ux = p[1].x-p[0].x, uy = p[1].y-p[0].y, uz = p[1].z-p[0].z;
        float vx = p[2].x-p[0].x, vy = p[2].y-p[0].y, vz = p[2].z-p[0].z;
        float nx = uy*vz-uz*vy, ny = uz*vx-ux*vz, nz = ux*vy-uy*vx;
        float length = sqrtf(nx*nx+ny*ny+nz*nz);
        if (!(length > 0.0f)) return 0;
        int material = scroll_faces[i].material;
        for (int j = 0; j < 3; ++j)
            scroll_vertex(vertices+i*24u+j*8, p[j].x*unit, p[j].y*unit, p[j].z*unit,
                          nx/length, ny/length, nz/length, material,
                          material < 2 ? 0.84f : 0.68f);
    }
    *vertex_count = (int)(faces*3u);
    return 1;
}

int csb_v22_shared_scroll_textures(const uint8_t palette[16][3],
                                    uint8_t *color, uint8_t *detail,
                                    size_t capacity)
{
    static const int colors[4] = {15, 13, 5, 3};
    if (!palette || !color || !detail || capacity < CSB_V22_CHEST_TEXTURE_BYTES)
        return 0;
    for (int i = 0; i < 16; ++i)
        for (int c = 0; c < 3; ++c) if (palette[i][c] > 63) return 0;
    for (int y = 0; y < 64; ++y) for (int x = 0; x < 128; ++x) {
        size_t i = ((size_t)y * 128u + x) * 4u;
        for (int c = 0; c < 3; ++c)
            color[i+c] = (uint8_t)(palette[colors[x/32]][c]*255.0f/63.0f + 0.5f);
        color[i+3] = 255;
        detail[i] = detail[i+1] = 128; detail[i+2] = 255;
        detail[i+3] = (uint8_t)(y*255.0f/63.0f + 0.5f);
    }
    return 1;
}
