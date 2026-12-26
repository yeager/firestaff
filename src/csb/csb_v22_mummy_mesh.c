#include "csb_v22_mummy_mesh.h"

#include <math.h>
#include <string.h>

static int opaque(const uint8_t *rgba, int width, int height, int x, int y)
{
    return x >= 0 && x < width && y >= 0 && y < height &&
           rgba[((size_t)y * width + x) * 4u + 3u] == 255u;
}

static int tile_opaque(const uint8_t *rgba, int width, int height,
                       int x, int y, int stride)
{
    int xx, yy;
    if (x < 0 || y < 0 || x >= width || y >= height) return 0;
    for (yy = y; yy < y + stride && yy < height; ++yy)
        for (xx = x; xx < x + stride && xx < width; ++xx)
            if (opaque(rgba, width, height, xx, yy)) return 1;
    return 0;
}

/* A coarse occupied tile can have a transparent center. Side quads
 * sample a single source texel, so choose the nearest opaque texel rather
 * than letting the fragment alpha test erase the entire side. */
static void tile_sample(const uint8_t *rgba, int width, int height,
                        int x, int y, int tile_w, int tile_h, float *u, float *v)
{
    int best = 0x7fffffff, best_x = x, best_y = y;
    for (int dy = 0; dy < tile_h; ++dy) {
        for (int dx = 0; dx < tile_w; ++dx) {
            int sx = 2 * dx + 1 - tile_w;
            int sy = 2 * dy + 1 - tile_h;
            int distance = sx * sx + sy * sy;
            if (opaque(rgba, width, height, x + dx, y + dy) &&
                distance < best) {
                best = distance;
                best_x = x + dx;
                best_y = y + dy;
            }
        }
    }
    *u = ((float)best_x + 0.5f) / width;
    *v = ((float)best_y + 0.5f) / height;
}

static int add_quad(CSB_V22_MummyMesh *mesh,
                    const float positions[4][3],
                    const float uv[4][2], const float normal[3])
{
    CSB_V22_MummyMeshQuad *quad;
    int vertex;
    if (mesh->quad_count >= CSB_V22_MUMMY_MESH_MAX_QUADS) return 0;
    quad = &mesh->quads[mesh->quad_count++];
    memcpy(quad->normal, normal, sizeof(quad->normal));
    for (vertex = 0; vertex < 4; ++vertex) {
        quad->vertices[vertex].x = positions[vertex][0];
        quad->vertices[vertex].y = positions[vertex][1];
        quad->vertices[vertex].z = positions[vertex][2];
        quad->vertices[vertex].u = uv[vertex][0];
        quad->vertices[vertex].v = uv[vertex][1];
    }
    return 1;
}

static int add_edge(CSB_V22_MummyMesh *mesh,
                    float ax, float ay, float bx, float by,
                    float u, float v, const float normal[3])
{
    const float positions[4][3] = {
        {ax, ay, 0.06f}, {bx, by, 0.06f},
        {bx, by, -0.06f}, {ax, ay, -0.06f}
    };
    const float uv[4][2] = {{u,v},{u,v},{u,v},{u,v}};
    return add_quad(mesh, positions, uv, normal);
}

int csb_v22_mummy_mesh_build(
    const uint8_t *rgba, size_t rgba_size, int width, int height,
    CSB_V22_MummyMesh *output)
{
    CSB_V22_MummyMesh candidate;
    float w, dx, dy;
    int x, y, stride, opaque_count = 0;
    if (!rgba || !output || width < 1 || height < 1 ||
        width > 224 || height > 136 ||
        rgba_size < (size_t)width * height * 4u) return 0;
    for (y = 0; y < height; ++y)
        for (x = 0; x < width; ++x) {
            uint8_t alpha = rgba[((size_t)y * width + x) * 4u + 3u];
            if (alpha != 0u && alpha != 255u) return 0;
            opaque_count += alpha == 255u;
        }
    if (opaque_count == 0) return 0;
    memset(&candidate, 0, sizeof(candidate));
    w = 0.9f * (float)width / (float)height;
    dx = w / (float)width;
    dy = 0.9f / (float)height;
    /* ReDMCSB DUNVIEW.C F0115:5319-5394 chooses the original aspect and
     * F0791 blits its transparent source silhouette. V2.2 extrudes that
     * silhouette into a shallow mesh; source pixels alone are not 3D art. */
    {
        const float front[4][3] = {
            {-w*0.5f,0,0.06f}, {w*0.5f,0,0.06f},
            {w*0.5f,0.9f,0.06f}, {-w*0.5f,0.9f,0.06f}
        };
        const float back[4][3] = {
            {w*0.5f,0,-0.06f}, {-w*0.5f,0,-0.06f},
            {-w*0.5f,0.9f,-0.06f}, {w*0.5f,0.9f,-0.06f}
        };
        const float front_uv[4][2] = {{0,1},{1,1},{1,0},{0,0}};
        const float back_uv[4][2] = {{1,1},{0,1},{0,0},{1,0}};
        const float front_normal[3] = {0,0,1};
        const float back_normal[3] = {0,0,-1};
        if (!add_quad(&candidate, front, front_uv, front_normal) ||
            !add_quad(&candidate, back, back_uv, back_normal)) return 0;
    }
    for (stride = 1; stride <= 8; stride *= 2) {
        int bounded = 1;
        candidate.quad_count = 2;
        /* Dense transparency in original art can exceed the fixed side
         * mesh budget. Keep the exact source alpha on front/back; merge
         * only adjacent side cells, selecting the first bounded stride. */
        for (y = 0; y < height && bounded; y += stride) {
            for (x = 0; x < width; x += stride) {
                float left, right, top, bottom, u, v;
                int tile_w = width - x < stride ? width - x : stride;
                int tile_h = height - y < stride ? height - y : stride;
                const float n_left[3] = {-1,0,0};
                const float n_right[3] = {1,0,0};
                const float n_top[3] = {0,1,0};
                const float n_bottom[3] = {0,-1,0};
                if (!tile_opaque(rgba, width, height, x, y, stride)) continue;
                left = -w * 0.5f + x * dx;
                right = left + tile_w * dx;
                top = 0.9f - y * dy;
                bottom = top - tile_h * dy;
                /* F0115 supplies the source silhouette. Only the V2.2
                 * extrusion is coarsened when the quad budget is reached. */
                tile_sample(rgba, width, height, x, y, tile_w, tile_h, &u, &v);
                if ((!tile_opaque(rgba, width, height,
                                  x - stride, y, stride) &&
                     !add_edge(&candidate, left, bottom, left, top,
                               u, v, n_left)) ||
                    (!tile_opaque(rgba, width, height,
                                  x + stride, y, stride) &&
                     !add_edge(&candidate, right, top, right, bottom,
                               u, v, n_right)) ||
                    (!tile_opaque(rgba, width, height,
                                  x, y - stride, stride) &&
                     !add_edge(&candidate, left, top, right, top,
                               u, v, n_top)) ||
                    (!tile_opaque(rgba, width, height,
                                  x, y + stride, stride) &&
                     !add_edge(&candidate, right, bottom, left, bottom,
                               u, v, n_bottom))) {
                    bounded = 0;
                    break;
                }
            }
        }
        if (bounded) {
            *output = candidate;
            return 1;
        }
    }
    return 0;
}

int csb_v22_creature_volume_mesh_build(
    const uint8_t *rgba, size_t rgba_size, int width, int height,
    CSB_V22_MummyMesh *output)
{
    CSB_V22_MummyMesh mesh;
    float half_width;
    int grid = 6, sides;
    if (!output || !csb_v22_mummy_mesh_build(
            rgba, rgba_size, width, height, &mesh)) return 0;
    sides = mesh.quad_count - 2;
    /* Reserve space for both rounded surfaces without dropping source edges. */
    while (grid > 1 && sides + 2 * grid * grid >
            CSB_V22_MUMMY_MESH_MAX_QUADS) --grid;
    if (sides + 2 * grid * grid > CSB_V22_MUMMY_MESH_MAX_QUADS) return 0;
    memmove(mesh.quads + 2 * grid * grid, mesh.quads + 2,
            (size_t)sides * sizeof(mesh.quads[0]));
    mesh.quad_count = 0;
    half_width = 0.45f * (float)width / (float)height;
    for (int face = 0; face < 2; ++face) {
        float sign = face == 0 ? 1.0f : -1.0f;
        for (int y = 0; y < grid; ++y) {
            for (int x = 0; x < grid; ++x) {
                float positions[4][3], uv[4][2], normal[3];
                const int corner_x[4] = {0, 1, 1, 0};
                const int corner_y[4] = {1, 1, 0, 0};
                float sx = 2.0f * ((float)x + 0.5f) / grid - 1.0f;
                float sy = 1.0f - 2.0f * ((float)y + 0.5f) / grid;
                float nx = 0.28f * sx * (1.0f - sy * sy) / half_width;
                float ny = 0.28f * sy * (1.0f - sx * sx) / 0.45f;
                float length = sqrtf(nx * nx + ny * ny + 1.0f);
                normal[0] = nx / length;
                normal[1] = ny / length;
                normal[2] = sign / length;
                for (int corner = 0; corner < 4; ++corner) {
                    int index = face == 0 ? corner : 3 - corner;
                    float u = (float)(x + corner_x[index]) / grid;
                    float v = (float)(y + corner_y[index]) / grid;
                    float a = 2.0f * u - 1.0f, b = 1.0f - 2.0f * v;
                    positions[corner][0] = a * half_width;
                    positions[corner][1] = (1.0f - v) * 0.9f;
                    positions[corner][2] = sign *
                        (0.06f + 0.14f * (1.0f - a * a) * (1.0f - b * b));
                    uv[corner][0] = u;
                    uv[corner][1] = v;
                }
                if (!add_quad(&mesh, positions, uv, normal)) return 0;
            }
        }
    }
    mesh.quad_count += sides;
    *output = mesh;
    return 1;
}
