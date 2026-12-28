#include "csb_v22_amulet.h"
#include "dm1_modern_item_mesh.h"

#include <math.h>

/* ReDMCSB G0237:210-211,245-246 gives junk 2, 3, 37 and 38 aspect
 * 15. G0209:1439 selects G514 and F0142:1226 retains it in flight. */
typedef struct { float x, y, z; } Point;
#include "csb_v22_amulet_mesh.inc"

static Point difference(int a, int b)
{
    Point p=amulet_points[a], q=amulet_points[b];
    return (Point){p.x-q.x, p.y-q.y, p.z-q.z};
}

int csb_v22_amulet_build(float *vertices, size_t capacity, int *vertex_count)
{
    enum { LINKS = 22, CHAIN = LINKS*8*4, POINTS = CHAIN+16*4,
           GOLD = sizeof(amulet_faces)/sizeof(amulet_faces[0])*3 };
    _Static_assert(sizeof(amulet_points)/sizeof(amulet_points[0]) == POINTS,
                   "Bob link and bezel resolution");
    const float unit = 0.9f/82.0f;
    /* The bezel takes the compact DM1 cut, independent of loose F31 gems. */
    const DM1ModernItemImport *asset = dm1_modern_item_import_checked(10, 26);
    if (!vertices || !vertex_count || capacity < (GOLD+912u)*8u ||
        !asset || asset->rest->indexCount != 912) return 0;
    const int gem_count = (int)asset->rest->indexCount;
    const float scale = (0.9f * 8 / 82.0f) / 1.8f;
    for (int i = 0; i < gem_count; ++i) {
        const DM1ModernCreatureVertex *v = asset->rest->vertices + asset->rest->indices[i];
        const DM1ModernCreatureSurface *s = asset->surfaces + asset->corners[i];
        float *out = vertices + (GOLD+i)*8u;
        out[0] = v->x*scale; out[1] = v->y*scale; out[2] = v->z*scale;
        out[4] = (0.5f + 62.0f*fminf(1, fmaxf(0, s->roughness))) / 64.0f;
        out[5] = v->nx; out[6] = v->ny; out[7] = v->nz;
    }

    /* Bob orders each torus around the wire, then around the link.
     * Symmetric chords on an ellipse are parallel to its tangents,
     * including after each link's nonuniform scaling and rotation. */
    Point normals[POINTS];
    for (int i=0; i<POINTS; ++i) {
        int major = i<CHAIN ? 8 : 16, minor = 4;
        int base = i<CHAIN ? i/32*32 : CHAIN;
        int u = (i-base)/minor, v = (i-base)%minor;
        Point a = difference(base+((u+1)%major)*minor+v,
                             base+((u+major-1)%major)*minor+v);
        Point b = difference(base+u*minor+(v+1)%minor,
                             base+u*minor+(v+minor-1)%minor);
        float x=a.y*b.z-a.z*b.y, y=a.z*b.x-a.x*b.z, z=a.x*b.y-a.y*b.x;
        float length=sqrtf(x*x+y*y+z*z);
        if (!(length>0)) return 0;
        normals[i]=(Point){x/length,y/length,z/length};
    }
    for (int i=0; i<GOLD/3; ++i) {
        int indices[3]={amulet_faces[i].a,amulet_faces[i].b,amulet_faces[i].c};
        for (int j=0; j<3; ++j) {
            Point p=amulet_points[indices[j]], n=normals[indices[j]];
            float *v=vertices+(i*3+j)*8;
            v[0]=p.x*unit; v[1]=p.y*unit; v[2]=p.z*unit;
            v[3]=0.375f; v[4]=amulet_faces[i].material ? 0.24f : 0.33f;
            v[5]=n.x; v[6]=n.y; v[7]=n.z;
        }
    }
    /* Rest the shared faceted DM1 gem in the tilted G514 bezel.
     * The short axis is compressed, so transform normals inversely. */
    float min_y=0;
    for (int i=0; i<gem_count; ++i)
        min_y=fminf(min_y,vertices[(GOLD+i)*8+2]*0.45f);
    const float ct=0.95630476f, st=0.29237170f;
    for (int i=0; i<gem_count; ++i) {
        float *v=vertices+(GOLD+i)*8;
        float x=v[0]*0.63f, z=(4*unit-v[1])*0.31f;
        float nx=v[5]/0.63f, ny=v[7]/0.45f, nz=-v[6]/0.31f;
        float inv=1/sqrtf(nx*nx+ny*ny+nz*nz);
        v[0]=4.42f*unit+ct*x+st*z;
        v[1]=v[2]*0.45f-min_y+0.22f*unit;
        v[2]=2.62f*unit-st*x+ct*z;
        v[3]=0.875f;
        v[5]=(ct*nx+st*nz)*inv; v[6]=ny*inv; v[7]=(ct*nz-st*nx)*inv;
    }
    *vertex_count=GOLD+gem_count;
    return 1;
}

int csb_v22_amulet_textures(const uint8_t palette[16][3],
                           uint8_t *color, uint8_t *detail, size_t capacity)
{
    static const int colors[4] = {5, 11, 3, 8};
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
