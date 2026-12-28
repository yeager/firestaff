#include "csb_v22_shared_potion.h"
#include "dm1_modern_item_mesh.h"

#include <math.h>

typedef struct { float x, y, z; } Point;
#include "csb_v22_flask_stop_mesh.inc"

static void flask_vertex(float *v, Point p, Point normal, unsigned material)
{
    const float unit = 0.9f/82.0f;
    static const float roughness[] = {0.17f,0.73f,0.13f,0.15f};
    v[0] = p.x*unit; v[1] = p.y*unit; v[2] = p.z*unit;
    v[3] = (32.0f*material+16.0f)/128.0f;
    v[4] = (0.5f+62.0f*roughness[material])/64.0f;
    v[5] = normal.x; v[6] = normal.y; v[7] = normal.z;
}

/* ReDMCSB DUNGEON.C G0237:89-98,103 and DUNVIEW.C G0209:1426,1504.
 * Both F31 G501 and G579 have a six-pixel glass lip and a four-pixel
 * plug. Retain the fitted PC34 body and neck up to the lip at row 3. */
int csb_v22_f31_flask_build(float *vertices, size_t capacity, int *vertex_count)
{
    enum { FACES = sizeof(flask_stop_faces)/sizeof(flask_stop_faces[0]) };
    if (!vertices || !vertex_count) return 0;
    const DM1ModernItemImport *asset = dm1_modern_item_import_checked(8, 6);
    if (!asset) return 0;
    const DM1ModernCreatureMesh *mesh = asset->rest;
    size_t count = FACES*3u, n = 0;
    for (unsigned i = 0; i < mesh->indexCount; ++i) {
        unsigned m = mesh->vertices[mesh->indices[i]].material;
        if (m == 0 || m == 2) ++count;
    }
    if (capacity < count*8u) return 0;
    for (unsigned i = 0; i < mesh->indexCount; ++i) {
        const DM1ModernCreatureVertex *p = mesh->vertices + mesh->indices[i];
        if (p->material != 0 && p->material != 2) continue;
        Point pos = {10*p->x,10*p->y,10*p->z};
        Point normal = {p->nx,p->ny,p->nz};
        if (p->material == 0) {
            /* The shared body's 15 intervals are 0.6 pixels high.
             * Fit the heel and shoulder to F31 rows 17..9. Transform
             * the normal by the inverse of the local vertical scale. */
            static const float height[] = {
                0,0.37f,0.75f,1.15f,2.1f,3.1f,3.5f,3.9f,
                4.3f,4.7f,5,5.3f,5.8f,6.8f,8.2f,9
            };
            int ring = (int)lroundf(pos.y/0.6f);
            if (ring < 0 || ring > 15) return 0;
            int lo = ring > 0 ? ring-1 : ring, hi = ring < 15 ? ring+1 : ring;
            pos.y = height[ring];
            float ny = p->ny*(hi-lo)*0.6f/(height[hi]-height[lo]);
            float inv = 1.0f/sqrtf(p->nx*p->nx+ny*ny+p->nz*p->nz);
            normal = (Point){p->nx*inv,ny*inv,p->nz*inv};
        }
        flask_vertex(vertices+8*n++, pos, normal, p->material);
    }
    for (unsigned i = 0; i < FACES; ++i) {
        Point p = flask_stop_points[flask_stop_faces[i].a];
        Point q = flask_stop_points[flask_stop_faces[i].b];
        Point r = flask_stop_points[flask_stop_faces[i].c];
        Point a = {q.x-p.x,q.y-p.y,q.z-p.z}, b = {r.x-p.x,r.y-p.y,r.z-p.z};
        float x = a.y*b.z-a.z*b.y, y = a.z*b.x-a.x*b.z, z = a.x*b.y-a.y*b.x;
        float inv = 1.0f/sqrtf(x*x+y*y+z*z);
        Point normal = {x*inv,y*inv,z*inv};
        unsigned material = flask_stop_faces[i].material;
        flask_vertex(vertices+8*n++, p, normal, material);
        flask_vertex(vertices+8*n++, q, normal, material);
        flask_vertex(vertices+8*n++, r, normal, material);
    }
    *vertex_count = (int)n;
    return n == count;
}
