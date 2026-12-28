#include "csb_v22_item_lod.h"
#include "csb_v22_shared_food.h"
#include "dm1_modern_item_mesh.h"

#include <math.h>

typedef struct { float x, y, z; } Point;
#include "csb_v22_corn_husk_mesh.inc"
#include "csb_v22_cheese_wax_mesh.inc"
#include "csb_v22_apple_stem_mesh.inc"
typedef struct { unsigned short a, b, c; unsigned char material; } FoodFace;
#include "csb_v22_bread_mesh.inc"
#include "csb_v22_corn_far_mesh.inc"
#include "csb_v22_cheese_far_mesh.inc"
#include "csb_v22_worm_round_mesh.inc"
#include "csb_v22_worm_round_far_mesh.inc"
#include "csb_v22_screamer_slice_mesh.inc"
#include "csb_v22_screamer_slice_far_mesh.inc"
#include "csb_v22_shank_bone_mesh.inc"
#include "csb_v22_dragon_steak_mesh.inc"
#include "csb_v22_dragon_steak_far_mesh.inc"
#include "csb_v22_shank_far_mesh.inc"
#include "csb_v22_apple_far_mesh.inc"
#include "csb_v22_bread_far_mesh.inc"

static unsigned shank_band(unsigned band, float col, float h, float z)
{
    if (band == 2) return col > 2.4f && h > 1 ? 4 : 2;
    if (band == 3) return col > 21.75f || h < 3.8f ? 1 : 3;
    int grain = (col > 6 && col < 11 && fabsf(h-2.5f) < 0.39f) ||
                (col > 11 && col < 13 && fabsf(h-3.5f) < 0.39f) ||
                (col > 15 && col < 18 && fabsf(h-4.5f) < 0.39f);
    int edge = (col > 8 && col < 13 && h < 0.7f) ||
               (col > 13 && col < 19 && h < 1.8f);
    return edge || (z > 0 && grain);
}

/* ReDMCSB DUNGEON.C G0237:243 and DUNVIEW.C G0209:1429,
 * F0115:4927-4933 select G504. F31E names C174 SHANK. The black
 * silhouette in both G504 and icon G047 C174 is the dark roast.
 * Fit the shared meat to the long taper and add the two joint ends. */
static int shank_build(const DM1ModernCreatureMesh *mesh, float *vertices,
                       size_t capacity, int *vertex_count)
{
    enum { FACES = sizeof(shank_bone_faces)/sizeof(shank_bone_faces[0]) };
    static const struct { float col, base, scale; } profile[] = {
        {2,-2.16f,1.27f},{4,-2,1.215f},{5,-1.27f,1},{7,-0.81f,0.975f},
        {8,-0.52f,0.9f},{11,0,0.965f},{12,0.16f,0.96f},{13,0.66f,0.9f},
        {14,0.69f,0.941f},{16,0.65f,0.94f},{18,0.51f,0.96f},
        {19,1.1f,0.92f},{20,1.53f,0.85f},{21,0.74f,0.89f},{22.5f,-0.52f,1.03f}
    };
    const float unit = 0.9f/82;
    size_t count = FACES*3u, n = 0;
    for (unsigned i = 0; i < mesh->indexCount; ++i)
        if (mesh->vertices[mesh->indices[i]].material == 1) ++count;
    if (count > capacity/8u) return 0;
    for (unsigned i = 0; i < mesh->indexCount; ++i) {
        const DM1ModernCreatureVertex *p = mesh->vertices + mesh->indices[i];
        if (p->material != 1) continue;
        float *v = vertices+8u*n++;
        float col = 10.55f+p->x*(11/1.8f)*2.31f, y = p->y*(11/1.8f);
        size_t k = 1;
        while (k+1 < sizeof(profile)/sizeof(profile[0]) && col > profile[k].col) ++k;
        float width = profile[k].col-profile[k-1].col;
        float ds = (profile[k].scale-profile[k-1].scale)/width;
        float db = (profile[k].base-profile[k-1].base)/width;
        float sy = profile[k-1].scale+ds*(col-profile[k-1].col);
        float h = sy*y+profile[k-1].base+db*(col-profile[k-1].col);
        float ny = p->ny/sy, nx = p->nx/2.31f-(db+y*ds)*ny, nz = p->nz/1.6f;
        float inv = 1.0f/sqrtf(nx*nx+ny*ny+nz*nz);
        v[0] = (col-11)*unit; v[1] = fminf(11,h)*unit;
        v[2] = p->z*(11/1.8f)*1.6f*unit;
        v[3] = 0.0625f; v[4] = 0.45f;
        v[5] = nx*inv; v[6] = ny*inv; v[7] = nz*inv;
    }
    /* The broken light streak below the centre follows the grain
     * down to the underside. Keep material indices constant per face. */
    for (size_t i = 0; i < n; i += 3) {
        float *p = vertices+8*i;
        float col = 11+(p[0]+p[8]+p[16])/(3*unit);
        float h = (p[1]+p[9]+p[17])/(3*unit);
        float z = (p[2]+p[10]+p[18])/(3*unit);
        if (shank_band(0, col, h, z))
            p[3] = p[11] = p[19] = 0.1875f;
    }
    for (unsigned i = 0; i < FACES; ++i) {
        Point p[] = {shank_bone_points[shank_bone_faces[i].a],
                     shank_bone_points[shank_bone_faces[i].b],
                     shank_bone_points[shank_bone_faces[i].c]};
        Point a = {p[1].x-p[0].x,p[1].y-p[0].y,p[1].z-p[0].z};
        Point b = {p[2].x-p[0].x,p[2].y-p[0].y,p[2].z-p[0].z};
        float x = a.y*b.z-a.z*b.y, y = a.z*b.x-a.x*b.z, z = a.x*b.y-a.y*b.x;
        float inv = 1.0f/sqrtf(x*x+y*y+z*z);
        unsigned band = shank_bone_faces[i].material;
        float col = 11+(p[0].x+p[1].x+p[2].x)/3;
        float h = (p[0].y+p[1].y+p[2].y)/3;
        band = shank_band(band, col, h, 0);
        for (int j = 0; j < 3; ++j) {
            float *v = vertices+8u*n++;
            v[0] = p[j].x*unit; v[1] = p[j].y*unit; v[2] = p[j].z*unit;
            v[3] = (band+0.5f)/8; v[4] = band == 3 ? 0.37f : 0.46f;
            v[5] = x*inv; v[6] = y*inv; v[7] = z*inv;
        }
    }
    *vertex_count = (int)n;
    return n == count;
}

/* ReDMCSB DUNGEON.C G0237:239 and DUNVIEW.C G0209:1449,
 * F0115:4927-4933 select G524. The F31 loaf has a straight cut face
 * (G047, C170) and a raised lip above the lower crust.
 * G0237:242 and G0209:1494 select G569 for C173. Both F31 editions
 * show a green cut surface, a dark bore and a red outer wall.
 * G0237:241 and G0209:1495 select G570 for C172. Its uppermost
 * row is shadow, leaving 23 rows of flesh, blue rim and green skin.
 * G0237:244 and G0209:1490 select G565 for C175. The fork visible
 * on G047 runs across the cut above the pale lower rim. */
enum { CUT_BREAD, CUT_SLICE, CUT_WORM, CUT_STEAK, CUT_SLICE_FAR,
       CUT_WORM_FAR, CUT_CORN_FAR, CUT_CHEESE_FAR, CUT_STEAK_FAR, CUT_SHANK_FAR, CUT_APPLE_FAR,
       CUT_BREAD_FAR };

static int cut_food_build(int index, float *vertices, size_t capacity, int *vertex_count)
{
    static const struct {
        const Point *points;
        const FoodFace *faces;
        size_t count;
        float width, depth, height, bands;
    } food[] = {
        {bread_points,bread_faces,sizeof(bread_faces)/sizeof(FoodFace),26,12,16,4},
        {screamer_slice_points,screamer_slice_faces,
         sizeof(screamer_slice_faces)/sizeof(FoodFace),21,16,23,8},
        {worm_round_points,worm_round_faces,
         sizeof(worm_round_faces)/sizeof(FoodFace),27,28,23,8},
        {dragon_steak_points,dragon_steak_faces,
         sizeof(dragon_steak_faces)/sizeof(FoodFace),25,10,10,8},
        {screamer_slice_far_points,screamer_slice_far_faces,
         sizeof(screamer_slice_far_faces)/sizeof(FoodFace),21,16,23,8},
        {worm_round_far_points,worm_round_far_faces,
         sizeof(worm_round_far_faces)/sizeof(FoodFace),27,28,23,8},
        {corn_far_points,corn_far_faces,sizeof(corn_far_faces)/sizeof(FoodFace),27,6,10,4},
        {cheese_far_points,cheese_far_faces,sizeof(cheese_far_faces)/sizeof(FoodFace),25,20,15,4},
        {dragon_steak_far_points,dragon_steak_far_faces,
         sizeof(dragon_steak_far_faces)/sizeof(FoodFace),25,10,10,8},
        {shank_far_points,shank_far_faces,sizeof(shank_far_faces)/sizeof(FoodFace),23,9,11,8},
        {apple_far_points,apple_far_faces,sizeof(apple_far_faces)/sizeof(FoodFace),15,14,13,4},
        {bread_far_points,bread_far_faces,sizeof(bread_far_faces)/sizeof(FoodFace),26,12,16,4}
    };
    const Point *points = food[index].points;
    const FoodFace *faces = food[index].faces;
    size_t count = food[index].count;
    const float width = food[index].width, depth = food[index].depth;
    const float height = food[index].height, bands = food[index].bands;
    if (capacity < count*3u*8u) return 0;
    const float unit = 0.9f/82;
    for (size_t i = 0; i < count; ++i) {
        Point p[] = {points[faces[i].a],points[faces[i].b],points[faces[i].c]};
        Point a = {p[1].x-p[0].x,p[1].y-p[0].y,p[1].z-p[0].z};
        Point b = {p[2].x-p[0].x,p[2].y-p[0].y,p[2].z-p[0].z};
        float x = a.y*b.z-a.z*b.y, y = a.z*b.x-a.x*b.z, z = a.x*b.y-a.y*b.x;
        float inv = 1.0f/sqrtf(x*x+y*y+z*z);
        unsigned band = faces[i].material;
        if (index == CUT_SHANK_FAR)
            band = shank_band(band, 11+(p[0].x+p[1].x+p[2].x)/3,
                (p[0].y+p[1].y+p[2].y)/3, (p[0].z+p[1].z+p[2].z)/3);
        for (int j = 0; j < 3; ++j) {
            float *v = vertices+(i*3+j)*8u;
            float u = fabsf(x) > fabsf(z) && fabsf(x) > fabsf(y) ? p[j].z/depth : p[j].x/width;
            float t = fabsf(y) > fabsf(z) && fabsf(y) >= fabsf(x) ? p[j].z/depth : p[j].y/height-0.5f;
            v[0] = p[j].x*unit; v[1] = p[j].y*unit; v[2] = p[j].z*unit;
            if (index == CUT_APPLE_FAR) {
                unsigned shade = band;
                if (!band && (p[j].y < 1.6f || p[j].y > 9.5f || x*inv > 0.8f)) shade = 1;
                v[3] = (shade+0.5f)/bands;
                v[4] = !band ? 0.25f : band == 2 ? 0.76f : 0.49f;
            } else if (index == CUT_SHANK_FAR) {
                v[3] = (band+0.5f)/bands;
                v[4] = faces[i].material == 0 ? 0.45f : band == 3 ? 0.37f : 0.46f;
            } else if (index == CUT_CORN_FAR) {
                /* Match the near cob and husk roughness bands. */
                v[3] = (faces[i].material+0.5f)/bands;
                v[4] = (faces[i].material & 1) ? 0.63f : 0.37f;
            } else if (index == CUT_CHEESE_FAR) {
                v[3] = (faces[i].material+0.5f)/bands;
                v[4] = faces[i].material == 2 ? 0.32f : 0.72f;
            } else {
                v[3] = (faces[i].material+0.5f+0.92f*u)/bands;
                v[4] = 0.5f+0.96f*t;
            }
            v[5] = x*inv; v[6] = y*inv; v[7] = z*inv;
        }
    }
    *vertex_count = (int)count*3;
    return 1;
}

/* ReDMCSB DUNGEON.C G0237:237 and DUNVIEW.C G0209:1451,
 * F0115:4927-4933 select G526 for C168. Both F31 sprites show a
 * broad fruit and a notched shoulder. The two leaves and the bend in
 * the stalk are clearer in icon C168 (G047, column 8). */
static int apple_build(const DM1ModernCreatureMesh *mesh, float *vertices,
                       size_t capacity, int *vertex_count)
{
    enum { FACES = sizeof(apple_stem_faces)/sizeof(apple_stem_faces[0]) };
    const float unit = 0.9f/82;
    size_t count = FACES*3u, n = 0;
    for (unsigned i = 0; i < mesh->indexCount; ++i)
        if (!mesh->vertices[mesh->indices[i]].material) ++count;
    if (count > capacity/8u) return 0;
    /* Fit the shared lobes by height. The right shoulder rises
     * slightly higher and the left side flares out at row 4. */
    static const struct { float height, scale, shift; } fit[] = {
        {0,1.6f,0},{1.5f,1.39f,0},{2.5f,1.43f,0},{4.5f,1.45f,0},
        {5.75f,1.54f,0},{7.5f,1.54f,0},{8.5f,1.55f,-0.5f},
        {9.5f,1.57f,0},{10.5f,1.60f,0},{12,1.86f,0.75f}
    };
    for (unsigned i = 0; i < mesh->indexCount; ++i) {
        const DM1ModernCreatureVertex *p = mesh->vertices + mesh->indices[i];
        if (p->material) continue;
        float *v = vertices+8u*n++;
        float x = p->x*(13/1.8f), h = p->y*(13/1.8f)*0.97f;
        size_t k = 1;
        while (k+1 < sizeof(fit)/sizeof(fit[0]) && h > fit[k].height) ++k;
        float dh = fit[k].height-fit[k-1].height;
        float ds = (fit[k].scale-fit[k-1].scale)/dh;
        float dc = (fit[k].shift-fit[k-1].shift)/dh;
        float scale = fit[k-1].scale+ds*(h-fit[k-1].height);
        float col = x*scale+fit[k-1].shift+dc*(h-fit[k-1].height);
        float notch = h > 10 ? 0.465f*expf(-(col-1)*(col-1)/(0.92f*0.92f)) : 0;
        /* Apply the inverse transpose of the fit and stem depression. */
        float ny = (p->ny/0.97f-(x*ds+dc)*p->nx/scale)/(1-notch);
        float nx = p->nx/scale-ny*2*(col-1)*notch*(h-10)/(0.92f*0.92f);
        float nz = p->nz/1.43f;
        float inv = 1.0f/sqrtf(nx*nx+ny*ny+nz*nz);
        v[0] = col*unit; v[1] = (h-notch*(h-10))*unit;
        v[2] = p->z*(13/1.8f)*1.43f*unit;
        v[3] = h < 1.6f || h > 9.5f || nx*inv > 0.8f ? 0.375f : 0.125f;
        v[4] = 0.25f;
        v[5] = nx*inv; v[6] = ny*inv; v[7] = nz*inv;
    }
    for (unsigned i = 0; i < FACES; ++i) {
        Point p[] = {apple_stem_points[apple_stem_faces[i].a],
                     apple_stem_points[apple_stem_faces[i].b],
                     apple_stem_points[apple_stem_faces[i].c]};
        Point a = {p[1].x-p[0].x,p[1].y-p[0].y,p[1].z-p[0].z};
        Point b = {p[2].x-p[0].x,p[2].y-p[0].y,p[2].z-p[0].z};
        float x = a.y*b.z-a.z*b.y, y = a.z*b.x-a.x*b.z, z = a.x*b.y-a.y*b.x;
        float inv = 1.0f/sqrtf(x*x+y*y+z*z);
        for (int j = 0; j < 3; ++j) {
            float *v = vertices+8u*n++;
            v[0] = p[j].x*unit; v[1] = p[j].y*unit; v[2] = p[j].z*unit;
            v[3] = (apple_stem_faces[i].material+0.5f)*0.25f;
            v[4] = apple_stem_faces[i].material == 2 ? 0.76f : 0.49f;
            v[5] = x*inv; v[6] = y*inv; v[7] = z*inv;
        }
    }
    *vertex_count = (int)n;
    return n == count;
}

/* ReDMCSB DUNGEON.C G0237:240 and DUNVIEW.C G0209:1450,
 * F0115:4927-4933 select G525 for C171. The wheel fills 25 of the
 * 29 columns before the cast shadow. Compress the wheel below its
 * poured cap and round the heel over the bottom two native rows. */
static void cheese_vertex(float *v, const DM1ModernCreatureVertex *p)
{
    const float unit = 0.9f/82;
    float y = p->y/0.12f;
    float h = 0.96f*y + 1.42f*fminf(y,0.5f)*fmaxf(0,1-y/2);
    float slope = y < 0.5f ? 0.96f+1.42f*(1-y) : y < 2 ? 0.605f : 0.96f;
    float nx = p->nx/1.74f, ny = p->ny/slope, nz = p->nz/1.5f;
    float inv = 1.0f/sqrtf(nx*nx+ny*ny+nz*nz);
    v[0] = p->x*1.74f*unit/0.12f;
    v[1] = h*unit;
    v[2] = p->z*1.5f*unit/0.12f;
    v[3] = y < 0.5f || nx > 0.51f ? 0.375f : 0.125f;
    v[4] = 0.72f;
    v[5] = nx*inv; v[6] = ny*inv; v[7] = nz*inv;
}

static int cheese_build(const DM1ModernCreatureMesh *mesh, float *vertices,
                        size_t capacity, int *vertex_count)
{
    /* bake_dm1_food.py cheese() leaves a small open ring at each
     * pole of the 48 by 24 wheel. Close both before fitting the wax. */
    enum { SIDES = 48, RINGS = 25, STRIDE = SIDES+1,
           FACES = sizeof(cheese_wax_faces)/sizeof(cheese_wax_faces[0]),
           BODY = (RINGS-1)*SIDES*6,
           COUNT = BODY + 2*(SIDES-2)*3 + FACES*3 };
    const float unit = 0.9f/82;
    if (capacity < COUNT*8u || mesh->indexCount < BODY ||
        mesh->vertexCount < STRIDE*RINGS) return 0;
    size_t n = 0;
    for (unsigned i = 0; i < BODY; ++i) {
        const DM1ModernCreatureVertex *p = mesh->vertices + mesh->indices[i];
        if (p->material) return 0;
        cheese_vertex(vertices+8*n++, p);
    }
    for (int top = 0; top <= 1; ++top) {
        const DM1ModernCreatureVertex *ring = mesh->vertices + top*(RINGS-1)*STRIDE;
        for (int j = 1; j < SIDES-1; ++j) {
            cheese_vertex(vertices+8*n++, ring);
            cheese_vertex(vertices+8*n++, ring+j+top);
            cheese_vertex(vertices+8*n++, ring+j+1-top);
        }
    }
    for (unsigned i = 0; i < FACES; ++i) {
        Point p[] = {cheese_wax_points[cheese_wax_faces[i].a],
                     cheese_wax_points[cheese_wax_faces[i].b],
                     cheese_wax_points[cheese_wax_faces[i].c]};
        Point a = {p[1].x-p[0].x,p[1].y-p[0].y,1.5f*(p[1].z-p[0].z)};
        Point b = {p[2].x-p[0].x,p[2].y-p[0].y,1.5f*(p[2].z-p[0].z)};
        float x = a.y*b.z-a.z*b.y, y = a.z*b.x-a.x*b.z, z = a.x*b.y-a.y*b.x;
        float inv = 1.0f/sqrtf(x*x+y*y+z*z);
        for (int j = 0; j < 3; ++j) {
            float *v = vertices+8u*n++;
            v[0] = p[j].x*unit; v[1] = p[j].y*unit; v[2] = p[j].z*1.5f*unit;
            v[3] = (cheese_wax_faces[i].material+0.5f)*0.25f; v[4] = 0.32f;
            v[5] = x*inv; v[6] = y*inv; v[7] = z*inv;
        }
    }
    *vertex_count = (int)n;
    return n == COUNT;
}

/* ReDMCSB DUNGEON.C G0237:238 (C169, aspect 28), DUNVIEW.C G0209:1452
 * and F0115:4927-4933 select G527. Both F31 editions show the tapered
 * cob in columns 0..21 and three splayed green points at 14, 19 and 26.
 * Keep the shared DM1 kernels and replace its compact husk. */
static int corn_build(const DM1ModernCreatureMesh *mesh, float *vertices,
                      size_t capacity, int *vertex_count)
{
    enum { FACES = sizeof(corn_husk_faces)/sizeof(corn_husk_faces[0]) };
    const float unit = 0.9f/82;
    size_t count = FACES*3u, n = 0;
    for (unsigned i = 0; i < mesh->indexCount; ++i)
        if (!mesh->vertices[mesh->indices[i]].material) ++count;
    if (count > capacity/8u) return 0;
    for (unsigned i = 0; i < mesh->indexCount; ++i) {
        const DM1ModernCreatureVertex *p = mesh->vertices + mesh->indices[i];
        if (p->material) continue;
        float *v = vertices+8u*n++;
        float col = 10.4f + p->x*(2.28f/0.18f);
        float y = p->y/0.18f;
        /* Fit the taper to the source rows. The slope feeds the
         * inverse transpose so the raised kernels keep their highlights. */
        static const struct { float col, top, scale; } fit[] = {
            {-1,10.43f,0.60f},{3,9.92f,0.63f},{5,9.81f,0.62f},{6,9.64f,0.61f},
            {10,9.12f,0.57f},{13,8.86f,0.55f},{17,8.5f,0.58f},
            {22,8,0.58f}
        };
        size_t k = 1;
        while (k+1 < sizeof(fit)/sizeof(fit[0]) && col > fit[k].col) ++k;
        float span = fit[k].col-fit[k-1].col;
        float ds = (fit[k].scale-fit[k-1].scale)/span;
        float dt = (fit[k].top-fit[k-1].top)/span;
        float sy = fit[k-1].scale+ds*(col-fit[k-1].col);
        float slope = dt+ds*(y-10);
        float height = sy*(y-10)+fit[k-1].top+dt*(col-fit[k-1].col);
        float ny = p->ny/sy, nx = p->nx/2.28f-slope*ny;
        float inv = 1.0f/sqrtf(nx*nx+ny*ny+p->nz*p->nz);
        v[0] = (col-13)*unit; v[1] = fminf(10,height)*unit; v[2] = p->z*unit/0.18f;
        /* bake_dm1_food.py corn() emits a 25 by 21 cob grid before
         * its 48 individual kernels. Use brown in exposed crevices. */
        v[3] = mesh->indices[i] < 25*21 ? 0.625f : 0.125f;
        v[4] = 0.37f;
        v[5] = nx*inv; v[6] = ny*inv; v[7] = p->nz*inv;
    }
    /* At the poles of the kernel ellipsoids the source mesh can use
     * an upward fallback normal even on a downward-facing triangle. */
    for (size_t i = 0; i < n; i += 3) {
        float *p = vertices+8*i;
        Point a = {p[8]-p[0],p[9]-p[1],p[10]-p[2]};
        Point b = {p[16]-p[0],p[17]-p[1],p[18]-p[2]};
        float x = a.y*b.z-a.z*b.y, y = a.z*b.x-a.x*b.z, z = a.x*b.y-a.y*b.x;
        for (int j = 0; j < 3; ++j) {
            float *v = p+j*8;
            if (v[5]*x+v[6]*y+v[7]*z < 0) {
                v[5] = -v[5]; v[6] = -v[6]; v[7] = -v[7];
            }
        }
    }
    for (unsigned i = 0; i < FACES; ++i) {
        Point p[] = {corn_husk_points[corn_husk_faces[i].a],
                     corn_husk_points[corn_husk_faces[i].b],
                     corn_husk_points[corn_husk_faces[i].c]};
        Point a = {p[1].x-p[0].x,p[1].y-p[0].y,p[1].z-p[0].z};
        Point b = {p[2].x-p[0].x,p[2].y-p[0].y,p[2].z-p[0].z};
        float x = a.y*b.z-a.z*b.y, y = a.z*b.x-a.x*b.z, z = a.x*b.y-a.y*b.x;
        float inv = 1.0f/sqrtf(x*x+y*y+z*z);
        for (int j = 0; j < 3; ++j) {
            float *v = vertices+8u*n++;
            v[0] = p[j].x*unit; v[1] = p[j].y*unit; v[2] = p[j].z*unit;
            v[3] = z < 0 ? 0.875f : 0.375f;
            v[4] = 0.63f;
            v[5] = x*inv; v[6] = y*inv; v[7] = z*inv;
        }
    }
    *vertex_count = (int)n;
    return n == count;
}

static int distant_food_index(int subtype)
{
    switch (subtype) {
    case 29: return CUT_APPLE_FAR;
    case 30: return CUT_CORN_FAR;
    case 31: return CUT_BREAD_FAR;
    case 32: return CUT_CHEESE_FAR;
    case 33: return CUT_SLICE_FAR;
    case 34: return CUT_WORM_FAR;
    case 35: return CUT_SHANK_FAR;
    case 36: return CUT_STEAK_FAR;
    default: return -1;
    }
}

int csb_v22_food_uses_distant_model(int subtype, int depth, int view_cell)
{
    return csb_v22_item_is_distant(depth, view_cell) &&
           distant_food_index(subtype) >= 0;
}

int csb_v22_distant_food_build(int subtype, float *vertices, size_t capacity, int *vertex_count)
{
    int index = distant_food_index(subtype);
    if (!vertices || !vertex_count || index < 0) return 0;
    return cut_food_build(index, vertices, capacity, vertex_count);
}

int csb_v22_shared_food_build(int subtype, float *vertices, size_t capacity,
                              int *vertex_count)
{
    if (subtype < 29 || subtype > 36 || !vertices || !vertex_count) return 0;
    switch (subtype) {
    case 31: return cut_food_build(CUT_BREAD, vertices, capacity, vertex_count);
    case 33: return cut_food_build(CUT_SLICE, vertices, capacity, vertex_count);
    case 34: return cut_food_build(CUT_WORM, vertices, capacity, vertex_count);
    case 36: return cut_food_build(CUT_STEAK, vertices, capacity, vertex_count);
    }
    const DM1ModernItemImport *asset = dm1_modern_item_import_checked(10, subtype);
    if (!asset || asset->rest->indexCount > capacity / 8u ||
        asset->materialCount > 4) return 0;
    if (subtype == 29) return apple_build(asset->rest, vertices, capacity, vertex_count);
    if (subtype == 30) return corn_build(asset->rest, vertices, capacity, vertex_count);
    if (subtype == 32) return cheese_build(asset->rest, vertices, capacity, vertex_count);
    return shank_build(asset->rest, vertices, capacity, vertex_count);
}

int csb_v22_shared_food_textures(int subtype, const uint8_t palette[16][3],
                                 uint8_t *color, uint8_t *detail,
                                 size_t capacity)
{
    if (subtype < 29 || subtype > 36 || !palette || !color || !detail ||
        capacity < CSB_V22_CHEST_TEXTURE_BYTES) return 0;
    int nearest[8] = {0};
    for (int i = 0; i < 16; ++i)
        for (int c = 0; c < 3; ++c) if (palette[i][c] > 63) return 0;
    if (subtype == 29) {
        /* Native G526 skin and shoulder, G047 stem and leaves. */
        nearest[0] = 8; nearest[1] = 5; nearest[2] = 3; nearest[3] = 7;
    } else if (subtype == 30) {
        /* Native G527 kernels, husk, exposed cob and leaf undersides. */
        nearest[0] = 11; nearest[1] = 7; nearest[2] = 5; nearest[3] = 6;
    } else if (subtype == 31) {
        /* Native G524 crust, ridges, crumb flecks and lower seam. */
        nearest[0] = 3; nearest[1] = 5; nearest[2] = 13; nearest[3] = 12;
    } else if (subtype == 32) {
        /* Native G525 rind, darker heel and red wax. */
        nearest[0] = 5; nearest[1] = 3; nearest[2] = 8;
    } else if (subtype == 33) {
        nearest[0] = 15; nearest[1] = 14; nearest[2] = 6; nearest[3] = 7;
        nearest[4] = 4; nearest[5] = 0;
    } else if (subtype == 34) {
        nearest[0] = 8; nearest[1] = 5; nearest[2] = 3; nearest[3] = 7;
        nearest[4] = 6; nearest[5] = 11; nearest[6] = 13; nearest[7] = 1;
    } else if (subtype == 35) {
        nearest[0] = 0; nearest[1] = 12; nearest[2] = 15; nearest[3] = 8; nearest[4] = 13;
    } else {
        nearest[0] = 8; nearest[1] = 13; nearest[2] = 15; nearest[3] = 1;
    }
    for (int y = 0; y < 64; ++y) for (int x = 0; x < 128; ++x) {
        size_t i = ((size_t)y*128u+x)*4u;
        int material = x / (subtype >= 33 ? 16 : 32);
        float shade = 0.72f + 0.28f*(float)(x % 32)/31.0f;
        if (subtype == 33) {
            float fibre = cosf(4*x+1.6f*sinf(y*0.41f))*sinf(0.7f*y);
            float pore = sinf(7*x+3*y)*cosf(4*x-9*y);
            float grain = material < 2 ? fibre : pore;
            shade = 0.91f+0.085f*grain;
            detail[i] = (uint8_t)(128+grain*15);
            detail[i+1] = (uint8_t)(128+pore*8);
            detail[i+2] = 254;
            detail[i+3] = (uint8_t)((material < 2 ? 80 : 132)+grain*12);
        } else if (subtype == 34) {
            float grain = cosf(4*x-7*y)*sinf(5*x+3*y);
            shade = 0.93f+0.06f*grain;
            detail[i] = (uint8_t)(128+grain*10);
            detail[i+1] = (uint8_t)(128+cosf(4*x+7*y)*12);
            detail[i+2] = 254;
            detail[i+3] = (uint8_t)((material < 3 ? 136 : 93)+grain*9);
        } else if (subtype == 36) {
            float fibre = sinf(6*x-0.8f*y+cosf(0.66f*y))*cosf(2*x+3*y);
            shade = 0.94f+0.06f*fibre;
            detail[i] = (uint8_t)(128+fibre*12);
            detail[i+1] = (uint8_t)(128+cosf(8*x-y)*8);
            detail[i+2] = 254;
            detail[i+3] = (uint8_t)((material == 2 ? 132 : 94)+fibre*9);
        } else if (subtype == 31) {
            float grain = sinf(17*x+3*y)*cosf(11*y-2*x);
            float pore = material == 2 && grain < -0.75f ? 0.34f : 0;
            shade = 0.91f + 0.08f*grain - pore;
            detail[i] = (uint8_t)(128+grain*12);
            detail[i+1] = (uint8_t)(128+cosf(3*x+11*y)*10);
            detail[i+2] = 254;
            detail[i+3] = (uint8_t)(214+grain*14);
        } else {
            if (subtype == 35) shade = 0.94f;
            detail[i] = detail[i+1] = 128; detail[i+2] = 255;
            detail[i+3] = (uint8_t)(y*255.0f/63.0f + 0.5f);
        }
        for (int c = 0; c < 3; ++c)
            color[i+c] = (uint8_t)(palette[nearest[material]][c]*255.0f/63.0f*shade + 0.5f);
        color[i+3] = 255;
    }
    return 1;
}
