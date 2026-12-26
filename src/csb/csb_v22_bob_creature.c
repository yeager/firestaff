#include "csb_v22_bob_creature.h"

#include <math.h>
#include <string.h>

typedef struct CSB_BobVertex { float x, y, z; } CSB_BobVertex;
typedef struct CSB_BobFace {
    unsigned short vertex[4];
    unsigned char color;
} CSB_BobFace;

#include "csb_v22_bob_meshes.inc"

typedef struct CSB_BobModel {
    const CSB_BobVertex *vertices;
    const CSB_BobFace *faces;
    const unsigned char (*colors)[3];
    size_t face_count, color_count;
} CSB_BobModel;

#define BOB_MODEL(name) {bob_##name##_vertices, bob_##name##_faces, \
    bob_##name##_colors, sizeof(bob_##name##_faces)/sizeof(bob_##name##_faces[0]), \
    sizeof(bob_##name##_colors)/sizeof(bob_##name##_colors[0])}

static const CSB_BobModel models[] = {
    BOB_MODEL(ruster), BOB_MODEL(materializer), BOB_MODEL(lord_order),
    BOB_MODEL(mummy), BOB_MODEL(mummy_attack),
    BOB_MODEL(animated_armour), BOB_MODEL(animated_armour_attack)
};

static int nearest_color(const unsigned char color[3],
                         const uint8_t palette[16][3])
{
    int best = 0, distance = 0x7fffffff;
    for (int i = 0; i < 16; ++i) {
        int d = 0;
        for (int c = 0; c < 3; ++c) {
            int diff = (int)color[c] * 63 - (int)palette[i][c] * 255;
            d += diff * diff;
        }
        if (d < distance) { distance = d; best = i; }
    }
    return best;
}

static void build_texture(int type, const int *indices, size_t count,
                          const uint8_t palette[16][3], uint8_t *pixels,
                          const uint8_t *source, int sw, int sh)
{
    const int width = CSB_V22_BOB_TEXTURE_WIDTH;
    for (int y = 0; y < CSB_V22_BOB_TEXTURE_HEIGHT; ++y) {
        for (int x = 0; x < width; ++x) {
            size_t dst = ((size_t)y * width + x) * 4u;
            if (x < 72) {
                int sx = source ? x * sw / 72 : 0;
                int sy = source ? y * sh / 96 : 0;
                int best = 100, bx = -1, by = -1;
                if (source) {
                    /* Extend masked source colors a few pixels for the
                     * projected face. Alpha never cuts holes in the mesh. */
                    for (int dy = -4; dy <= 4; ++dy)
                        for (int dx = -4; dx <= 4; ++dx) {
                            int xx = sx + dx, yy = sy + dy;
                            int d = dx*dx + dy*dy;
                            if (xx >= 0 && xx < sw && yy >= 0 && yy < sh &&
                                source[((size_t)yy*sw+xx)*4+3] && d < best) {
                                const uint8_t *sample =
                                    source + ((size_t)yy*sw+xx)*4;
                                /* The source Mummy has black trailing
                                 * ribbons outside its body. Do not project
                                 * those flat shadows onto the limbs. */
                                if (type == 10 && yy > sh / 4 &&
                                    sample[0] + sample[1] + sample[2] < 90)
                                    continue;
                                best = d; bx = xx; by = yy;
                            }
                        }
                }
                if (bx >= 0) {
                    memcpy(pixels + dst, source + ((size_t)by*sw+bx)*4, 3);
                } else {
                    for (int c = 0; c < 3; ++c)
                        pixels[dst+c] = (uint8_t)(palette[indices[0]][c]*255/63);
                }
                pixels[dst+3] = 255;
                continue;
            }
            int part = (y / 48) * 2 + (x-72) / 36;
            int tx = (x-72) % 36, ty = y % 48;
            float u = (float)tx / 35.0f, v = (float)ty / 47.0f;
            unsigned hash = (unsigned)(tx * 374761393u) ^
                            (unsigned)(ty * 668265263u);
            float grain, pattern, shade;
            hash = (hash ^ (hash >> 13)) * 1274126177u;
            grain = (float)(hash & 255u) / 255.0f - 0.5f;
            if (type == 5) {
                /* Staggered scales on the carapace. */
                float row = floorf(v * 12.0f);
                float a = u * 13.0f + fmodf(row, 2.0f) * 0.5f;
                float b = v * 12.0f;
                float seam = fminf(fabsf(sinf(3.141593f * a)),
                                    fabsf(sinf(3.141593f * b)));
                pattern = seam < 0.28f ? -0.15f : 0.025f * seam;
            } else if (type == 18) {
                /* Brushed plate and small scratches, with darker visor slots. */
                float scratch = fabsf(sinf(93.0f*u + 3.0f*sinf(9.0f*v)));
                pattern = 0.035f*sinf(38.0f*v + 5.0f*u) -
                          (scratch < 0.075f ? 0.12f : 0.0f);
            } else if (type == 10) {
                pattern = 0.075f * sinf(67.0f*v + 5.0f*sinf(9.0f*u)) +
                          0.035f * sinf(111.0f*v - 8.0f*u);
            } else if (type == 19) {
                pattern = 0.08f * sinf(23.0f * u + 13.0f * v) +
                          0.035f * sinf(51.0f * v - 19.0f * u);
            } else {
                /* Long folds in the robe and fine worn trim. */
                pattern = part == 0 ? 0.11f * sinf(45.0f * u +
                          2.0f * sinf(7.0f * v)) :
                          0.045f * sinf(32.0f * u + 8.0f * v);
            }
            shade = 0.96f + pattern + grain * 0.055f;
            for (int c = 0; c < 3; ++c) {
                float base = palette[indices[part < (int)count ? part : 0]][c]
                             * (255.0f / 63.0f);
                pixels[dst+c] = (uint8_t)fminf(255.0f, base*shade);
            }
            pixels[dst+3] = 255;
        }
    }
}

int csb_v22_bob_creature_build(
    int creature_type, int direction_delta, int attacking,
    const uint8_t palette[16][3], uint8_t *rgba, size_t rgba_capacity,
    const uint8_t *source_rgba, int source_width, int source_height,
    int source_mirror,
    CSB_V22_MummyMesh *mesh)
{
    CSB_V22_MummyMesh candidate;
    const CSB_BobModel *model;
    uint8_t pixels[CSB_V22_BOB_TEXTURE_BYTES];
    int color_indices[4], index;
    float low[3] = {1e9f,1e9f,1e9f}, high[3] = {-1e9f,-1e9f,-1e9f};
    float view_min = 1e9f, view_max = -1e9f;
    /* Delta 2 faces the party, delta 0 faces away. */
    static const float cosine[4] = {-1, 0, 1, 0};
    static const float sine[4] = {0, 1, 0, -1};
    float cs, sn, spread;
    if (!palette || !rgba || !mesh || rgba_capacity < sizeof(pixels) ||
        direction_delta < 0 || direction_delta > 3 ||
        (source_mirror != 0 && source_mirror != 1) ||
        (source_rgba && (source_width < 1 || source_width > 160 ||
                         source_height < 1 || source_height > 112))) return 0;
    index = creature_type == 5 ? 0 : creature_type == 19 ? 1 :
            creature_type == 25 ? 2 : creature_type == 10 ? (attacking ? 4 : 3) :
            creature_type == 18 ? (attacking ? 6 : 5) : -1;
    if (index < 0) return 0;
    model = &models[index];
    if (model->face_count > CSB_V22_MUMMY_MESH_MAX_QUADS ||
        model->color_count > 4) return 0;
    for (int i = 0; i < 16; ++i) {
        for (int c = 0; c < 3; ++c) {
            if (palette[i][c] > 63) return 0;
        }
    }
    for (size_t i = 0; i < model->color_count; ++i)
        color_indices[i] = nearest_color(model->colors[i], palette);
    build_texture(creature_type, color_indices, model->color_count,
                  palette, pixels, source_rgba, source_width, source_height);
    for (size_t f = 0; f < model->face_count; ++f)
        for (int k = 0; k < 4; ++k) {
            const CSB_BobVertex *v = &model->vertices[model->faces[f].vertex[k]];
            float p[3] = {v->x, v->y, v->z};
            for (int c = 0; c < 3; ++c) {
                low[c] = fminf(low[c], p[c]);
                high[c] = fmaxf(high[c], p[c]);
            }
        }
    cs = cosine[direction_delta];
    sn = sine[direction_delta];
    spread = creature_type == 19 && attacking ? 1.18f : 1.0f;
    for (size_t f = 0; f < model->face_count; ++f)
        for (int k = 0; k < 4; ++k) {
            const CSB_BobVertex *v = &model->vertices[model->faces[f].vertex[k]];
            float x = cs*v->x + sn*v->z;
            view_min = fminf(view_min, x);
            view_max = fmaxf(view_max, x);
        }
    memset(&candidate, 0, sizeof(candidate));
    for (size_t f = 0; f < model->face_count; ++f) {
        const CSB_BobFace *face = &model->faces[f];
        CSB_V22_MummyMeshQuad q;
        float a[3], b[3], n[3], length;
        for (int k = 0; k < 4; ++k) {
            const CSB_BobVertex *v = &model->vertices[face->vertex[k]];
            q.vertices[k].x = spread * (cs*v->x + sn*v->z);
            q.vertices[k].y = v->y;
            q.vertices[k].z = spread * (-sn*v->x + cs*v->z);
        }
        a[0] = q.vertices[1].x-q.vertices[0].x;
        a[1] = q.vertices[1].y-q.vertices[0].y;
        a[2] = q.vertices[1].z-q.vertices[0].z;
        b[0] = q.vertices[2].x-q.vertices[0].x;
        b[1] = q.vertices[2].y-q.vertices[0].y;
        b[2] = q.vertices[2].z-q.vertices[0].z;
        n[0] = a[1]*b[2]-a[2]*b[1];
        n[1] = a[2]*b[0]-a[0]*b[2];
        n[2] = a[0]*b[1]-a[1]*b[0];
        length = sqrtf(n[0]*n[0]+n[1]*n[1]+n[2]*n[2]);
        if (length < 0.0000001f) continue;
        for (int c = 0; c < 3; ++c) q.normal[c] = n[c]/length;
        {
            /* Box projection in the model's unrotated coordinate system.
             * Keep samples inside each atlas tile to avoid color bleeding. */
            float local_n[3] = {cs*q.normal[0]-sn*q.normal[2],
                                q.normal[1],
                                sn*q.normal[0]+cs*q.normal[2]};
            int axis = fabsf(local_n[0]) > fabsf(local_n[1]) ? 0 : 1;
            int u_axis, v_axis;
            if (fabsf(local_n[2]) > fabsf(local_n[axis])) axis = 2;
            u_axis = axis == 0 ? 2 : 0;
            v_axis = axis == 1 ? 2 : 1;
            for (int k = 0; k < 4; ++k) {
                const CSB_BobVertex *v = &model->vertices[face->vertex[k]];
                float p[3] = {v->x, v->y, v->z};
                float u = (p[u_axis]-low[u_axis])/(high[u_axis]-low[u_axis]);
                float t = (high[v_axis]-p[v_axis])/(high[v_axis]-low[v_axis]);
                if (source_rgba && (creature_type == 10
                                      ? q.normal[2] > 0.55f
                                      : local_n[2] > 0.55f)) {
                    float front_u = creature_type == 10
                        ? (q.vertices[k].x-view_min)/(view_max-view_min)
                        : (v->x-low[0])/(high[0]-low[0]);
                    float front_v = (high[1]-v->y)/(high[1]-low[1]);
                    if (source_mirror) front_u = 1.0f-front_u;
                    q.vertices[k].u = (1.5f + 69.0f*front_u)/144.0f;
                    q.vertices[k].v = (1.5f + 93.0f*front_v)/96.0f;
                } else {
                    q.vertices[k].u = (73.5f + (face->color % 2)*36 + 33.0f*u)/144.0f;
                    q.vertices[k].v = (1.5f + (face->color / 2)*48 + 45.0f*t)/96.0f;
                }
            }
        }
        candidate.quads[candidate.quad_count++] = q;
    }
    if (!candidate.quad_count) return 0;
    memcpy(rgba, pixels, sizeof(pixels));
    *mesh = candidate;
    return 1;
}
