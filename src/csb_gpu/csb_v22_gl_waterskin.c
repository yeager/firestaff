#include "csb_v22_waterskin.h"

#include "dm1_modern_item_mesh.h"
#include <math.h>

typedef struct { float x, y, z; } Point;
#include "csb_v22_waterskin_strap_mesh.inc"
#include "csb_v22_waterskin_far_mesh.inc"

static void skin_vertex(float *v, float x, float y, float z,
                        float nx, float ny, float nz, int material)
{
    const float unit = 0.9f/82.0f;
    v[0] = x*unit; v[1] = y*unit; v[2] = z*unit;
    v[3] = (32.0f*material+16.0f)/128.0f;
    v[4] = (0.5f+62.0f*(material == 2 ? 0.35f : 0.78f))/64.0f;
    v[5] = nx; v[6] = ny; v[7] = nz;
}

int csb_v22_waterskin_build(float *vertices, size_t capacity, int *vertex_count)
{
    /* F31 graphic 505 shows a leather body, a closure and an outer strap.
     * Dimensions are an interpretation of its 40x13 source silhouette. */
    enum { LAT = 16, SIDE = 32, STRAP = 48, CAP = 24 };
    const int count = LAT*SIDE*6 + STRAP*6 + CAP*9;
    int n = 0;
    if (!vertices || !vertex_count || capacity < (size_t)count*8u) return 0;
    static const int corners[6][2] = {
        {0,0},{1,0},{1,1},{0,0},{1,1},{0,1}
    };
    for (int lat = 0; lat < LAT; ++lat) for (int side = 0; side < SIDE; ++side)
        for (int c = 0; c < 6; ++c) {
            float a = -1.57079632679f + 3.14159265359f*(lat+corners[c][0])/LAT;
            float b = 6.28318530718f*(side+corners[c][1])/SIDE;
            float dx = cosf(a)*cosf(b), dy = sinf(a), dz = cosf(a)*sinf(b);
            float nx = dx/13.0f, ny = dy/4.0f, nz = dz/6.0f;
            float inv = 1.0f/sqrtf(nx*nx+ny*ny+nz*nz);
            skin_vertex(vertices+n++*8, -2+13*dx, 4+4*dy, 6*dz,
                        nx*inv, ny*inv, nz*inv, lat == 7 ? 1 : 0);
        }
    /* A narrow leather strap follows the perimeter on the floor. */
    for (int side = 0; side < STRAP; ++side)
        for (int c = 0; c < 6; ++c) {
            float a = 6.28318530718f*(side+corners[c][0])/STRAP;
            float d = corners[c][1] ? 0.45f : -0.45f;
            skin_vertex(vertices+n++*8, (19+d)*cosf(a), 0.35f,
                        (8+d)*sinf(a), 0, 1, 0, 1);
        }
    /* The closure projects from the narrow end of the pouch. */
    for (int side = 0; side < CAP; ++side) for (int c = 0; c < 6; ++c) {
        static const int cap_corners[6][2] = {
            {0,0},{1,1},{1,0},{0,0},{0,1},{1,1}
        };
        float a = 6.28318530718f*(side+cap_corners[c][1])/CAP;
        float dy = cosf(a), dz = sinf(a);
        skin_vertex(vertices+n++*8, 10.0f+5.0f*cap_corners[c][0],
                    4+1.6f*dy, 1.6f*dz, 0, dy, dz, 2);
    }
    for (int side = 0; side < CAP; ++side) {
        skin_vertex(vertices+n++*8, 15, 4, 0, 1, 0, 0, 2);
        for (int corner = 0; corner < 2; ++corner) {
            float a = 6.28318530718f*(side + corner)/CAP;
            skin_vertex(vertices+n++*8, 15, 4+1.6f*cosf(a),
                        1.6f*sinf(a), 1, 0, 0, 2);
        }
    }
    *vertex_count = n;
    return n == count;
}

/* G0237:209 and G0209:1430 select G505 for both states of C10/1.
 * Fit the shared stitched leather to the broad heel and curved neck.
 * The samples give the centre line and half-width scale by column. */
static void fit_pouch(float x, float z, float *row, float *width, float *slope)
{
    static const struct { float column, centre, scale; } profile[] = {
        {4.65f,6.5f,1.38f}, {7,6.5f,1.17f}, {10,6.51f,1.07f},
        {12,6.17f,1.06f}, {16,5.91f,0.94f}, {19,5.4f,0.84f},
        {22,4.52f,0.69f}, {25,4.04f,0.64f}, {28,4.43f,0.62f},
        {30,5.19f,0.71f}, {32,6.26f,0.92f}, {35,6.20f,1.16f}
    };
    size_t i = 1;
    while (i+1 < sizeof(profile)/sizeof(profile[0]) && x > profile[i].column) ++i;
    float span = profile[i].column-profile[i-1].column;
    float t = (x-profile[i-1].column)/span;
    float dc = profile[i].centre-profile[i-1].centre;
    float ds = profile[i].scale-profile[i-1].scale;
    *width = profile[i-1].scale+t*ds;
    *row = profile[i-1].centre+t*dc+z*(*width);
    *slope = (dc+z*ds)/span;
}

/* The F31 thong replaces the flat elliptical strap. Keep the outer
 * ferrule of the DM1 cap. Its inner ring is buried in the bent neck. */
static int keep_face(const DM1ModernCreatureMesh *mesh, unsigned i)
{
    const DM1ModernCreatureVertex *p = mesh->vertices + mesh->indices[i];
    if (p->material == 1 && p->y < 0.1f) return 0;
    for (int j = 0; j < 3; ++j) {
        p = mesh->vertices + mesh->indices[i+j];
        if (p->material != 2 || p->x < 10.8f*1.8f/40 || p->x > 11.2f*1.8f/40)
            return 1;
    }
    return 0;
}

/* Derive thread and strap normals from their bent cross sections. */
static void skin_face(float *vertices, const Point p[3], int material)
{
    Point a = {p[1].x-p[0].x,p[1].y-p[0].y,p[1].z-p[0].z};
    Point b = {p[2].x-p[0].x,p[2].y-p[0].y,p[2].z-p[0].z};
    float x = a.y*b.z-a.z*b.y, y = a.z*b.x-a.x*b.z, z = a.x*b.y-a.y*b.x;
    float inv = 1.0f/sqrtf(x*x+y*y+z*z);
    for (int j = 0; j < 3; ++j)
        skin_vertex(vertices+j*8,p[j].x,p[j].y,p[j].z,x*inv,y*inv,z*inv,material);
}

enum { STRAP_FACES = sizeof(waterskin_strap_faces)/sizeof(waterskin_strap_faces[0]) };

static int append_strap(float *vertices, int n)
{
    for (int i = 0; i < STRAP_FACES; ++i) {
        Point p[] = {waterskin_strap_points[waterskin_strap_faces[i].a],
                     waterskin_strap_points[waterskin_strap_faces[i].b],
                     waterskin_strap_points[waterskin_strap_faces[i].c]};
        skin_face(vertices+n*8, p, 3);
        n += 3;
    }
    return n;
}

int csb_v22_distant_waterskin_build(float *vertices, size_t capacity, int *vertex_count)
{
    enum { FACES = sizeof(waterskin_far_faces)/sizeof(waterskin_far_faces[0]) };
    if (!vertices || !vertex_count || capacity < (FACES+STRAP_FACES)*24u) return 0;
    for (int i = 0; i < FACES; ++i) {
        Point p[] = {waterskin_far_points[waterskin_far_faces[i].a],
                     waterskin_far_points[waterskin_far_faces[i].b],
                     waterskin_far_points[waterskin_far_faces[i].c]};
        skin_face(vertices+i*24, p, waterskin_far_faces[i].material);
    }
    *vertex_count = append_strap(vertices, FACES*3);
    return 1;
}

int csb_v22_f31_waterskin_build(float *vertices, size_t capacity, int *vertex_count)
{
    if (!vertices || !vertex_count) return 0;
    const DM1ModernItemImport *asset = dm1_modern_item_import_checked(10, 1);
    if (!asset) return 0;
    const DM1ModernCreatureMesh *mesh = asset->rest;
    enum { CAP = 24 };
    const float c = 0.6691306f, s = 0.7431448f;
    const float cap_x = 32.81f, cap_row = 6.61f;
    int count = (STRAP_FACES+CAP)*3, n = 0;
    for (unsigned i = 0; i < mesh->indexCount; i += 3)
        if (keep_face(mesh, i)) count += 3;
    if (capacity < (size_t)count*8u) return 0;
    for (unsigned i = 0; i < mesh->indexCount; i += 3) {
        if (!keep_face(mesh, i)) continue;
        Point thread[3];
        int stitch = mesh->vertices[mesh->indices[i]].material == 3;
        for (int j = 0; j < 3; ++j) {
            const DM1ModernCreatureVertex *p = mesh->vertices + mesh->indices[i+j];
            float x = p->x*40/1.8f, y = p->y*8/1.8f, z = p->z*40/1.8f;
            float nx = p->nx, ny = p->ny*5, nz = p->nz;
            float column, row;
            if (p->material == 2) {
                /* Turn the cap towards the near right corner. */
                column = cap_x + c*1.09f*(x-10)-s*1.38f*z;
                row = cap_row + s*1.09f*(x-10)+c*1.38f*z;
                y = 4+1.38f*(y-4);
                nx = c*p->nx/1.09f-s*p->nz/1.38f;
                nz = s*p->nx/1.09f+c*p->nz/1.38f;
                ny /= 1.38f;
            } else {
                float width, slope;
                column = 4.65f+1.14f*(x+15);
                fit_pouch(column,z,&row,&width,&slope);
                /* Inverse transpose of longitudinal scale, taper and bend. */
                nz /= width;
                nx = nx/1.14f-slope*nz;
            }
            if (stitch) {
                thread[j] = (Point){column-19.5f,y,row-6};
                continue;
            }
            float inv = 1.0f/sqrtf(nx*nx+ny*ny+nz*nz);
            skin_vertex(vertices+n++*8, column-19.5f,y,row-6,
                        nx*inv,ny*inv,nz*inv,p->material);
        }
        if (stitch) {
            skin_face(vertices+n*8, thread, 3);
            n += 3;
        }
    }
    /* The wider, angled closure exposes part of the shared cylinder's
     * open base. Close it against the leather at the original 24 sides. */
    for (int i = 0; i < CAP; ++i) {
        skin_vertex(vertices+n++*8,cap_x-19.5f,4,cap_row-6,-c,0,-s,2);
        for (int j = 1; j >= 0; --j) {
            float angle = 6.28318530718f*(i+j)/CAP;
            float radius = 1.6f*1.38f, z = radius*sinf(angle);
            skin_vertex(vertices+n++*8,cap_x-19.5f-s*z,4+radius*cosf(angle),
                        cap_row-6+c*z,-c,0,-s,2);
        }
    }
    n = append_strap(vertices, n);
    *vertex_count = n;
    return n == count;
}

int csb_v22_waterskin_textures(const uint8_t palette[16][3],
                              uint8_t *color, uint8_t *detail, size_t capacity)
{
    static const int colors[4] = {5, 3, 12, 0};
    if (!palette || !color || !detail || capacity < CSB_V22_CHEST_TEXTURE_BYTES)
        return 0;
    for (int i = 0; i < 16; ++i)
        for (int c = 0; c < 3; ++c) if (palette[i][c] > 63) return 0;
    for (int y = 0; y < 64; ++y) for (int x = 0; x < 128; ++x) {
        size_t i = ((size_t)y*128u+x)*4u;
        for (int c = 0; c < 3; ++c)
            color[i+c] = (uint8_t)(palette[colors[x/32]][c]*255.0f/63.0f+0.5f);
        color[i+3] = 255;
        detail[i] = detail[i+1] = 128; detail[i+2] = 255;
        detail[i+3] = (uint8_t)(y*255.0f/63.0f+0.5f);
    }
    return 1;
}
