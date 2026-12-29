#include "csb_v22_bob_creature.h"

#include <math.h>
#include <string.h>

typedef struct CSB_BobVertex { float x, y, z; } CSB_BobVertex;
typedef struct CSB_BobFace {
    unsigned short vertex[4];
    unsigned char color;
} CSB_BobFace;

#include "csb_v22_bob_meshes.inc"
#include "csb_v22_humanoid_rig.inc"

typedef struct CSB_BobModel {
    const CSB_BobVertex *vertices;
    const CSB_BobFace *faces;
    const unsigned char (*colors)[3];
    size_t face_count, color_count, vertex_count;
} CSB_BobModel;

#define BOB_MODEL(name) {bob_##name##_vertices, bob_##name##_faces, \
    bob_##name##_colors, sizeof(bob_##name##_faces)/sizeof(bob_##name##_faces[0]), \
    sizeof(bob_##name##_colors)/sizeof(bob_##name##_colors[0]), \
    sizeof(bob_##name##_vertices)/sizeof(bob_##name##_vertices[0])}

static const CSB_BobModel ruster = BOB_MODEL(ruster);
static const CSB_BobModel materializer = BOB_MODEL(materializer);
static const CSB_BobModel materializer_attack = BOB_MODEL(materializer_attack);
static const CSB_BobModel lord_order = BOB_MODEL(lord_order);
static const CSB_BobModel mummy = BOB_MODEL(mummy);
static const CSB_BobModel mummy_walk = BOB_MODEL(mummy_walk);
static const CSB_BobModel mummy_rear = BOB_MODEL(mummy_rear);
static const CSB_BobModel mummy_attack = BOB_MODEL(mummy_attack);
static const CSB_BobModel armour = BOB_MODEL(animated_armour);
static const CSB_BobModel armour_walk = BOB_MODEL(animated_armour_walk);
static const CSB_BobModel armour_rear = BOB_MODEL(animated_armour_rear);
static const CSB_BobModel armour_attack = BOB_MODEL(animated_armour_attack);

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

static int projected_sample_valid(int type, const uint8_t *sample, int y, int h)
{
    return sample[3] && !(type == 10 && y > h / 4 &&
                          sample[0] + sample[1] + sample[2] < 90);
}

/* Interpolate the source colors in the Modern atlas. Transparent pixels and
 * the Mummy's detached black ribbons must not bleed onto the mesh. */
static int projected_sample(int type, const uint8_t *source, int w, int h,
                            int x, int y, uint8_t color[3])
{
    float sx = (float)x * (w - 1) / 71.0f;
    float sy = (float)y * (h - 1) / 95.0f;
    int ix = (int)sx, iy = (int)sy;
    float fx = sx - ix, fy = sy - iy, sum = 0, rgb[3] = {0, 0, 0};
    for (int dy = 0; dy < 2; ++dy) {
        for (int dx = 0; dx < 2; ++dx) {
            int xx = ix + dx, yy = iy + dy;
            float weight = (dx ? fx : 1 - fx) * (dy ? fy : 1 - fy);
            if (xx >= w || yy >= h || weight <= 0) continue;
            const uint8_t *p = source + ((size_t)yy * w + xx) * 4;
            if (!projected_sample_valid(type, p, yy, h)) continue;
            sum += weight;
            for (int c = 0; c < 3; ++c) rgb[c] += weight * p[c];
        }
    }
    if (sum > 0) {
        for (int c = 0; c < 3; ++c)
            color[c] = (uint8_t)fminf(255, rgb[c] / sum + 0.5f);
        return 1;
    }
    return 0;
}

static float mummy_cloth_phase(float u, float v, float bands)
{
    return 6.28318530718f * (bands*v + 1.3f*u +
                            0.12f*sinf(8.0f*u + 3.0f*v));
}

/* Keep the F31 wrap boundaries. The bitmap already contains the folds;
 * adding a second periodic set of bands creates false crossing seams. */
static void mummy_projected_cloth(uint8_t color[3], int x, int y)
{
    float thread = sinf(0.91f*x + 0.17f*y) * sinf(0.23f*y - 0.11f*x);
    float shade = 0.985f + 0.015f*thread;
    for (int c = 0; c < 3; ++c)
        color[c] = (uint8_t)(color[c]*shade + 0.5f);
}

/* The authored armour has four face-color groups. Box projection below
 * maps them to four 36x48 tiles in the right half of the atlas. The source
 * identifies the creature as Animated Armour (ReDMCSB DUNVIEW.C G0219:1645);
 * F31 contains no physical channels. Estimate brushed iron for those tiles,
 * using the same scratch coordinates as the albedo, with a rougher dark
 * fourth group for recesses. The unused left half repeats the tiles. */
static float armour_height(float u, float v)
{
    float scratch = fabsf(sinf(93.0f*u + 3.0f*sinf(9.0f*v)));
    float groove = fmaxf(0.0f, 1.0f - scratch / 0.20f);
    return 0.20f*sinf(38.0f*v + 5.0f*u) - 0.40f*groove*groove;
}

int csb_v22_bob_armour_detail(uint8_t *rgba, size_t capacity)
{
    const float du = 1.0f/35.0f, dv = 1.0f/47.0f;
    if (!rgba || capacity < CSB_V22_BOB_TEXTURE_BYTES) return 0;
    for (int y = 0; y < CSB_V22_BOB_TEXTURE_HEIGHT; ++y) {
        for (int x = 0; x < CSB_V22_BOB_TEXTURE_WIDTH; ++x) {
            int tx = x < 72 ? x % 36 : (x-72) % 36;
            int ty = y % 48;
            int group = (y/48)*2 + (x < 72 ? x/36 : (x-72)/36);
            float u = tx/35.0f, v = ty/47.0f;
            float dx = -0.45f*(armour_height(u+du, v)-armour_height(u-du, v));
            float dy = -0.45f*(armour_height(u, v+dv)-armour_height(u, v-dv));
            float inv = 1.0f/sqrtf(1.0f + dx*dx + dy*dy);
            float scratch = fabsf(sinf(93.0f*u + 3.0f*sinf(9.0f*v)));
            float rough = (group == 3 ? 0.49f : 0.28f) +
                          0.10f*fmaxf(0.0f, 1.0f-scratch/0.20f);
            size_t i = ((size_t)y * CSB_V22_BOB_TEXTURE_WIDTH + x)*4u;
            rgba[i] = (uint8_t)(127.5f*(1.0f+dx*inv)+0.5f);
            rgba[i+1] = (uint8_t)(127.5f*(1.0f+dy*inv)+0.5f);
            rgba[i+2] = (uint8_t)(127.5f*(1.0f+inv)+0.5f);
            rgba[i+3] = (uint8_t)(255.0f*rough+0.5f);
        }
    }
    return 1;
}

int csb_v22_bob_mummy_detail(uint8_t *rgba, size_t capacity)
{
    const float tau = 6.28318530718f;
    if (!rgba || capacity < CSB_V22_BOB_TEXTURE_BYTES) return 0;
    for (int y = 0; y < CSB_V22_BOB_TEXTURE_HEIGHT; ++y) {
        for (int x = 0; x < CSB_V22_BOB_TEXTURE_WIDTH; ++x) {
            /* The front projects the F31 wrapping. The other tiles cover
             * individual box-projected faces of the authored mesh. */
            float u = x < 72 ? x / 71.0f : ((x - 72) % 36) / 35.0f;
            float v = x < 72 ? y / 95.0f : (y % 48) / 47.0f;
            float bands = x < 72 ? 13.0f : 5.0f;
            float phase = mummy_cloth_phase(u, v, bands);
            float fold = sinf(phase) + 0.30f*sinf(2.0f*phase);
            float thread = sinf(tau*(u*16.0f + v*2.0f));
            float nx = 0.09f*fold + 0.025f*thread;
            float ny = 0.32f*fold;
            float inv = 1.0f/sqrtf(nx*nx + ny*ny + 1.0f);
            size_t i = ((size_t)y * CSB_V22_BOB_TEXTURE_WIDTH + x) * 4u;
            rgba[i] = (uint8_t)(127.5f*(1.0f + nx*inv) + 0.5f);
            rgba[i+1] = (uint8_t)(127.5f*(1.0f + ny*inv) + 0.5f);
            rgba[i+2] = (uint8_t)(127.5f*(1.0f + inv) + 0.5f);
            rgba[i+3] = (uint8_t)(255.0f*(0.90f - 0.035f*fabsf(fold)) + 0.5f);
        }
    }
    return 1;
}

/* Derive relief from the exact atlas sampled by the mesh. In the projected
 * half this follows each F31 view's wrap boundaries. In the other half it
 * follows the matching box-projected cloth tiles. Never differentiate across
 * tile borders, which would introduce false ridges between materials. */
/* The visible armour uses the selected F31 image. Its highlights describe
 * lighting as well as relief, so use only a restrained gradient for the
 * normal. Retain the brushed-iron field on the box-projected hidden faces. */
int csb_v22_bob_armour_surface_detail(const uint8_t *albedo, size_t albedo_size,
                                      uint8_t *detail, size_t capacity)
{
    if (!albedo || !detail || albedo == detail ||
        albedo_size < CSB_V22_BOB_TEXTURE_BYTES ||
        capacity < CSB_V22_BOB_TEXTURE_BYTES ||
        !csb_v22_bob_armour_detail(detail, capacity)) return 0;
    for (int y = 0; y < 96; ++y) for (int x = 0; x < 72; ++x) {
        int xl = x > 1 ? x-2 : 0, xr = x < 70 ? x+2 : 71;
        int yu = y > 1 ? y-2 : 0, yd = y < 94 ? y+2 : 95;
        float dx = 0, dy = 0, center = 0;
        static const float weight[3] = {0.2126f, 0.7152f, 0.0722f};
        for (int c = 0; c < 3; ++c) {
            dx += weight[c]*(albedo[(y*144+xr)*4+c]-albedo[(y*144+xl)*4+c]);
            dy += weight[c]*(albedo[(yd*144+x)*4+c]-albedo[(yu*144+x)*4+c]);
            center += weight[c]*albedo[(y*144+x)*4+c];
        }
        float nx = -0.22f*dx/255, ny = -0.28f*dy/255;
        float inv = 1/sqrtf(1+nx*nx+ny*ny);
        size_t i = 4u*((size_t)y*144+x);
        detail[i] = (uint8_t)(127.5f*(1+nx*inv)+0.5f);
        detail[i+1] = (uint8_t)(127.5f*(1+ny*inv)+0.5f);
        detail[i+2] = (uint8_t)(127.5f*(1+inv)+0.5f);
        detail[i+3] = (uint8_t)(255*(0.39f+0.12f*(1-center/255))+0.5f);
    }
    return 1;
}

int csb_v22_bob_mummy_surface_detail(const uint8_t *albedo, size_t albedo_size,
                                      uint8_t *detail, size_t capacity)
{
    if (!albedo || !detail || albedo == detail ||
        albedo_size < CSB_V22_BOB_TEXTURE_BYTES ||
        capacity < CSB_V22_BOB_TEXTURE_BYTES) return 0;
    for (int y = 0; y < 96; ++y) for (int x = 0; x < 144; ++x) {
        int left = x < 72 ? 0 : 72 + ((x-72)/36)*36;
        int right = x < 72 ? 71 : left+35;
        int top = x < 72 ? 0 : (y/48)*48;
        int bottom = x < 72 ? 95 : top+47;
        int xl = x-2 < left ? left : x-2, xr = x+2 > right ? right : x+2;
        int yu = y-2 < top ? top : y-2, yd = y+2 > bottom ? bottom : y+2;
        float dx = 0, dy = 0, center = 0;
        for (int c = 0; c < 3; ++c) {
            static const float weight[3] = {0.2126f, 0.7152f, 0.0722f};
            dx += weight[c]*(albedo[(y*144+xr)*4+c]-albedo[(y*144+xl)*4+c]);
            dy += weight[c]*(albedo[(yd*144+x)*4+c]-albedo[(yu*144+x)*4+c]);
            center += weight[c]*albedo[(y*144+x)*4+c];
        }
        float thread = sinf(0.91f*x + 0.17f*y)*sinf(0.23f*y - 0.11f*x);
        float nx = -0.65f*dx/255.0f + 0.018f*thread;
        float ny = -1.05f*dy/255.0f + 0.012f*thread;
        float inv = 1.0f/sqrtf(1+nx*nx+ny*ny);
        size_t i = ((size_t)y*144+x)*4u;
        detail[i] = (uint8_t)(127.5f*(1+nx*inv)+0.5f);
        detail[i+1] = (uint8_t)(127.5f*(1+ny*inv)+0.5f);
        detail[i+2] = (uint8_t)(127.5f*(1+inv)+0.5f);
        detail[i+3] = (uint8_t)(255*(0.91f-0.035f*center/255.0f)+0.5f);
    }
    return 1;
}

/* G647 and G648 are progressively sparser views of the G650 form.
 * Every face projects through the same mask, including the back of
 * each fold. Filling a hole with a nearby color would hide the effect.
 * Give each column two texels, with clear padding on all four sides. */
static void zytaz_texture(uint8_t *pixels, const uint8_t *source, int width)
{
    memset(pixels, 0, CSB_V22_BOB_TEXTURE_BYTES);
    for (int y = 0; y < 83; ++y) {
        uint8_t *row = pixels + ((y + 6)*144 + 72 - width)*4;
        for (int x = 0; x < width; ++x) {
            const uint8_t *p = source + (y*width + x)*4;
            if (!p[3]) continue;
            memcpy(row + 8*x, p, 4);
            memcpy(row + 8*x + 4, p, 4);
        }
    }
}

int csb_v22_bob_zytaz_detail(uint8_t *rgba, size_t capacity)
{
    if (!rgba || capacity < CSB_V22_BOB_TEXTURE_BYTES) return 0;
    for (int y = 0; y < 96; ++y) for (int x = 0; x < 144; ++x) {
        float dx = (x - 74.5f)/23.0f, dy = (y - 23.0f)/9.0f;
        int eye = dx*dx + dy*dy < 1;
        float phase = 0.63f*x + 2.5f*sinf(0.13f*y + 0.09f*x);
        float nx = eye ? 0 : 0.14f*sinf(phase);
        float ny = eye ? 0 : 0.06f*cosf(phase + 0.21f*y);
        float inv = 1.0f/sqrtf(nx*nx + ny*ny + 1);
        size_t i = ((size_t)y * 144 + x)*4;
        rgba[i] = (uint8_t)(128 + 127*nx*inv);
        rgba[i+1] = (uint8_t)(128 + 127*ny*inv);
        rgba[i+2] = (uint8_t)(128 + 127*inv);
        rgba[i+3] = eye ? 47 : (uint8_t)(173 + 18*sinf(phase));
    }
    return 1;
}

/* The C25 source has no visible pixels. The distinct robe, skin, gilding
 * and eyes are authored in lord_order.pipe. Keep their finish attached to
 * the same four box-projected atlas tiles as the corresponding faces. */
int csb_v22_bob_lord_order_detail(uint8_t *rgba, size_t capacity)
{
    if (!rgba || capacity < CSB_V22_BOB_TEXTURE_BYTES) return 0;
    for (int y = 0; y < 96; ++y) for (int x = 0; x < 144; ++x) {
        int tile = x < 72 ? 0 : (y / 48) * 2 + (x - 72) / 36;
        float u = ((x < 72 ? x : x - 72) % 36) / 35.0f;
        float v = (y % 48) / 47.0f;
        float phase = 35.0f*u + 2.0f*sinf(6.0f*v);
        float nx = tile == 0 ? 0.24f*cosf(phase) +
            0.035f*cosf(142.0f*u + 13.0f*v) : 0.025f*sinf(79.0f*u);
        float ny = tile == 0 ? 0.035f*cosf(121.0f*v + 9.0f*u) : 0.018f*cosf(53.0f*v);
        float inv = 1.0f/sqrtf(1.0f + nx*nx + ny*ny);
        size_t i = ((size_t)y * 144 + x)*4;
        rgba[i] = (uint8_t)(127.5f*(1.0f+nx*inv)+0.5f);
        rgba[i+1] = (uint8_t)(127.5f*(1.0f+ny*inv)+0.5f);
        rgba[i+2] = (uint8_t)(127.5f*(1.0f+inv)+0.5f);
        rgba[i+3] = tile == 2 ? 80 : tile == 0 ? 205 : 155;
    }
    return 1;
}

static void build_texture(int type, const int *indices, size_t count,
                          const uint8_t palette[16][3], uint8_t *pixels,
                          const uint8_t *source, int sw, int sh)
{
    const int width = CSB_V22_BOB_TEXTURE_WIDTH;
    for (int y = 0; y < CSB_V22_BOB_TEXTURE_HEIGHT; ++y) {
        for (int x = 0; x < width; ++x) {
            size_t dst = ((size_t)y * width + x) * 4u;
            if (type == 25) {
                /* G669 is empty. Do not project the unrelated Grey Lord
                 * image or quantize the authored gold and skin to the map
                 * palette. Match the four face colors in lord_order.pipe. */
                int tile = x < 72 ? 0 : (y / 48) * 2 + (x - 72) / 36;
                float u = ((x < 72 ? x : x - 72) % 36) / 35.0f;
                float v = (y % 48) / 47.0f;
                float shade = tile == 0
                    ? 0.95f + 0.065f*sinf(35.0f*u + 2.0f*sinf(6.0f*v))
                    : 0.97f + 0.025f*sinf(79.0f*u + 11.0f*v);
                for (int c = 0; c < 3; ++c)
                    pixels[dst+c] = (uint8_t)fminf(255.0f,
                        bob_lord_order_colors[tile][c]*shade + 0.5f);
                pixels[dst+3] = 255;
                continue;
            }
            if (x < 72) {
                if (source && projected_sample(type, source, sw, sh, x, y,
                                                pixels + dst)) {
                    if (type == 10) mummy_projected_cloth(pixels + dst, x, y);
                    pixels[dst+3] = 255;
                    continue;
                }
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
                                d < best) {
                                const uint8_t *sample =
                                    source + ((size_t)yy*sw+xx)*4;
                                /* The source Mummy has black trailing
                                 * ribbons outside its body. Do not project
                                 * those flat shadows onto the limbs. */
                                if (!projected_sample_valid(type, sample, yy, sh))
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
                if (type == 10) mummy_projected_cloth(pixels + dst, x, y);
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
                float phase = mummy_cloth_phase(u, v, 5.0f);
                pattern = -0.07f - 0.16f*powf(fmaxf(0, cosf(phase)), 12.0f);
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
                /* G613-G616 use DAC 2, 13 and 15 for the shroud and
                 * its recesses. Keep the unprojected sides neutral too,
                 * rather than quantizing the authored beige to one ink. */
                static const int mummy_inks[3] = {13, 15, 2};
                /* G643-G646 use neutral steel, bright edges and dark
                 * visor pixels. Keep these inks on the hidden plate faces. */
                static const int armour_inks[4] = {2, 13, 15, 12};
                int ink = type == 10 ? mummy_inks[part < 3 ? part : 0]
                        : type == 18 ? armour_inks[part]
                        : indices[part < (int)count ? part : 0];
                float base = palette[ink][c] * (255.0f / 63.0f);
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
    int color_indices[4];
    float low[3] = {1e9f,1e9f,1e9f}, high[3] = {-1e9f,-1e9f,-1e9f};
    float view_min = 1e9f, view_max = -1e9f;
    /* Delta 2 faces the party, delta 0 faces away. */
    static const float cosine[4] = {-1, 0, 1, 0};
    static const float sine[4] = {0, 1, 0, -1};
    float cs, sn, spread;
    float smooth[2048][3] = {{0}};
    if (!palette || !rgba || !mesh || rgba_capacity < sizeof(pixels) ||
        direction_delta < 0 || direction_delta > 3 ||
        (source_mirror != 0 && source_mirror != 1) ||
        (source_rgba && (source_width < 1 || source_width > 160 ||
                         source_height < 1 || source_height > 112))) return 0;
    /* ReDMCSB DUNVIEW.C F0115:5321-5334 selects the side and rear
     * views before considering an attack. */
    switch (creature_type) {
    case 5: model = &ruster; break;
    case 19:
        if (source_rgba && (!direction_delta || source_height != 83 ||
            source_width != (direction_delta & 1 ? 61 : 64))) return 0;
        model = attacking && direction_delta == 2 ? &materializer_attack : &materializer;
        break;
    case 25: model = &lord_order; break;
    case 10:
        if (direction_delta & 1) model = &mummy_walk;
        else if (!direction_delta) model = &mummy_rear;
        else model = attacking ? &mummy_attack : &mummy;
        break;
    case 18:
        if (source_rgba &&
            (source_width != ((direction_delta & 1) ? 63 :
                              !direction_delta ? 55 : 60) ||
             source_height != ((direction_delta & 1) ? 88 : 89))) return 0;
        if (direction_delta & 1) model = &armour_walk;
        /* G0243:712 (0xA3BD) selects G645 before the attack
         * bit at delta zero (DUNVIEW.C F0115:5331-5334). */
        else if (!direction_delta) model = &armour_rear;
        else model = attacking ? &armour_attack : &armour;
        break;
    default: return 0;
    }
    if (model->face_count > CSB_V22_MUMMY_MESH_MAX_QUADS ||
        model->color_count > 4 || model->vertex_count > 2048) return 0;
    for (int i = 0; i < 16; ++i) {
        for (int c = 0; c < 3; ++c) {
            if (palette[i][c] > 63) return 0;
        }
    }
    int zytaz = creature_type == 19 && source_rgba;
    if (zytaz) {
        zytaz_texture(pixels, source_rgba, source_width);
    } else {
        for (size_t i = 0; i < model->color_count; ++i)
            color_indices[i] = nearest_color(model->colors[i], palette);
        build_texture(creature_type, color_indices, model->color_count,
                      palette, pixels, source_rgba, source_width, source_height);
    }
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
    /* ReDMCSB DUNVIEW.C F0115:5321-5334,5465-5468 draws the G614/G644
     * stride at either side, facing left at delta 1 and right at 3. */
    sn = (creature_type == 10 || creature_type == 18) ? -sine[direction_delta] : sine[direction_delta];
    int flip_mesh = source_mirror && direction_delta == 2 &&
                    (creature_type == 18 || (creature_type == 10 && attacking));
    spread = 1.0f;
    if (zytaz) {
        /* G648 retains the full eye and hanging folds in profile. */
        cs = 1;
        sn = 0;
        spread = source_width/64.0f;
        flip_mesh = source_mirror;
    }
    for (size_t f = 0; f < model->face_count; ++f)
        for (int k = 0; k < 4; ++k) {
            const CSB_BobVertex *v = &model->vertices[model->faces[f].vertex[k]];
            float x = cs*v->x + sn*v->z;
            view_min = fminf(view_min, x);
            view_max = fmaxf(view_max, x);
        }
    memset(&candidate, 0, sizeof(candidate));
    int smooth_surface = creature_type == 10 || creature_type == 18 ||
                         creature_type == 25 || zytaz;
    if (smooth_surface) {
        /* Accumulate area-weighted normals at shared Bob vertices. Separate
         * objects keep their own indices, so band edges remain separate. */
        for (size_t f = 0; f < model->face_count; ++f) {
            const CSB_BobFace *face = &model->faces[f];
            const CSB_BobVertex *p = &model->vertices[face->vertex[0]];
            const CSB_BobVertex *q = &model->vertices[face->vertex[1]];
            const CSB_BobVertex *r = &model->vertices[face->vertex[2]];
            float a[3] = {q->x-p->x, q->y-p->y, q->z-p->z};
            float b[3] = {r->x-p->x, r->y-p->y, r->z-p->z};
            float n[3] = {a[1]*b[2]-a[2]*b[1], a[2]*b[0]-a[0]*b[2],
                          a[0]*b[1]-a[1]*b[0]};
            for (int k = 0; k < 4; ++k) {
                int duplicate = 0;
                for (int j = 0; j < k; ++j)
                    duplicate |= face->vertex[j] == face->vertex[k];
                if (!duplicate)
                    for (int c = 0; c < 3; ++c)
                        smooth[face->vertex[k]][c] += n[c];
            }
        }
    }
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
        if (smooth_surface) {
            candidate.smooth_normals = 1;
            for (int k = 0; k < 4; ++k) {
                const float *s = smooth[face->vertex[k]];
                float nx = (cs*s[0] + sn*s[2])/spread;
                float ny = s[1];
                float nz = (-sn*s[0] + cs*s[2])/spread;
                float magnitude = sqrtf(nx*nx + ny*ny + nz*nz);
                float dot = magnitude > 1e-12f
                    ? (nx*q.normal[0] + ny*q.normal[1] + nz*q.normal[2])/magnitude : 0;
                for (int c = 0; c < 3; ++c)
                    q.corner_normals[k][c] = q.normal[c];
                /* Smooth the curved plates, keeping the sword edges,
                 * trim and visor slots sharp. */
                if (creature_type == 18 ? face->color == 0 && dot > 0.7f : dot > 0.35f) {
                    q.corner_normals[k][0] = nx/magnitude;
                    q.corner_normals[k][1] = ny/magnitude;
                    q.corner_normals[k][2] = nz/magnitude;
                }
            }
        } else {
            memset(q.corner_normals, 0, sizeof(q.corner_normals));
        }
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
                if (zytaz) {
                    const float unit = 0.90f / 82.0f;
                    q.vertices[k].u = (72 + 2*q.vertices[k].x/unit)/144;
                    q.vertices[k].v = (6 + 83 - q.vertices[k].y/unit)/96;
                } else if (source_rgba && creature_type != 25 &&
                    !(creature_type == 10 && face->color == 2) &&
                    (creature_type == 10 || creature_type == 18
                                      ? q.normal[2] > 0.55f
                                      : local_n[2] > 0.55f)) {
                    float front_u = (creature_type == 10 || creature_type == 18)
                        ? (q.vertices[k].x-view_min)/(view_max-view_min)
                        : (v->x-low[0])/(high[0]-low[0]);
                    float front_v = (high[1]-v->y)/(high[1]-low[1]);
                    if (source_mirror && !flip_mesh) front_u = 1.0f-front_u;
                    q.vertices[k].u = (1.5f + 69.0f*front_u)/144.0f;
                    q.vertices[k].v = (1.5f + 93.0f*front_v)/96.0f;
                } else {
                    q.vertices[k].u = (73.5f + (face->color % 2)*36 + 33.0f*u)/144.0f;
                    q.vertices[k].v = (1.5f + (face->color / 2)*48 + 45.0f*t)/96.0f;
                }
            }
        }
        /* G616 and G643/G646 can also flip independently. Preserve winding and
         * keep each UV attached to its original vertex. */
        if (flip_mesh) {
            static const int quad[4] = {0, 3, 2, 1}, triangle[4] = {0, 2, 1, 1};
            const int *order = face->vertex[2] == face->vertex[3] ? triangle : quad;
            CSB_V22_MummyMeshQuad original = q;
            q.normal[0] *= -1;
            for (int k = 0; k < 4; ++k) {
                q.vertices[k] = original.vertices[order[k]];
                q.vertices[k].x *= -1;
                memcpy(q.corner_normals[k], original.corner_normals[order[k]],
                       sizeof(q.corner_normals[k]));
                q.corner_normals[k][0] *= -1;
            }
        }
        candidate.quads[candidate.quad_count++] = q;
    }
    if (!candidate.quad_count) return 0;
    memcpy(rgba, pixels, sizeof(pixels));
    *mesh = candidate;
    return 1;
}

#include "csb_v22_humanoid_skin.inc"
