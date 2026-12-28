#include "csb_v22_corbum.h"

#include <math.h>

typedef struct Point { float x,y,z; } Point;

/* ReDMCSB DUNGEON.C G0237:255,259 gives junk 47 and 51 aspect 74.
 * DUNVIEW.C G0209:1498 adds 75 to M612 (498). F0142:1226 retains
 * this aspect in flight. M564 entries 138 and 197 name the two objects. */
#include "csb_v22_corbum_mesh.inc"
#include "csb_v22_corbum_far_mesh.inc"

static void triangle(float *out, Point a, Point b, Point c, int band)
{
    float ux=b.x-a.x, uy=b.y-a.y, uz=b.z-a.z;
    float vx=c.x-a.x, vy=c.y-a.y, vz=c.z-a.z;
    float nx=uy*vz-uz*vy, ny=uz*vx-ux*vz, nz=ux*vy-uy*vx;
    const float unit=0.9f/82.0f;
    float inv=1.0f/sqrtf(nx*nx+ny*ny+nz*nz);
    Point points[3]={a,b,c};
    for (int i=0;i<3;++i) {
        out[i*8]=points[i].x*unit;
        out[i*8+1]=points[i].y*unit;
        out[i*8+2]=points[i].z*unit;
        out[i*8+3]=(band+0.5f)/8.0f;
        out[i*8+4]=0.5f;
        out[i*8+5]=nx*inv; out[i*8+6]=ny*inv; out[i*8+7]=nz*inv;
    }
}

int csb_v22_corbum_build(float *vertices, size_t capacity, int *count)
{
    const size_t faces=sizeof(corbum_faces)/sizeof(corbum_faces[0]);
    if (!vertices || !count || capacity<faces*24u) return 0;
    for (size_t i=0;i<faces;++i)
        triangle(vertices+i*24u,corbum_points[corbum_faces[i].a],
                 corbum_points[corbum_faces[i].b],corbum_points[corbum_faces[i].c],
                 corbum_faces[i].material);
    *count=(int)(faces*3u);
    return 1;
}

int csb_v22_distant_corbum_build(float *vertices, size_t capacity, int *count)
{
    const size_t faces=sizeof(corbum_far_faces)/sizeof(corbum_far_faces[0]);
    if (!vertices || !count || capacity<faces*24u) return 0;
    for (size_t i=0;i<faces;++i)
        triangle(vertices+i*24u,corbum_far_points[corbum_far_faces[i].a],
                 corbum_far_points[corbum_far_faces[i].b],corbum_far_points[corbum_far_faces[i].c],
                 corbum_far_faces[i].material);
    *count=(int)(faces*3u);
    return 1;
}

int csb_v22_corbum_textures(const uint8_t palette[16][3], uint8_t *color,
                            uint8_t *detail, size_t bytes)
{
    static const uint8_t indices[8]={8,11,5,0,4,4,4,4};
    static const uint8_t roughness[8]={98,63,157,175,44,44,44,44};
    if (!palette || !color || !detail || color==detail || bytes<128u*64u*4u) return 0;
    for (int i=0;i<5;++i) for (int c=0;c<3;++c)
        if (palette[indices[i]][c]>63) return 0;
    for (size_t p=0;p<128u*64u;++p) {
        size_t band=(p%128u)/16u;
        for (int c=0;c<3;++c)
            color[p*4u+c]=(uint8_t)((palette[indices[band]][c]*255u+31u)/63u);
        color[p*4u+3]=255;
        detail[p*4u]=detail[p*4u+1]=128;
        detail[p*4u+2]=255; detail[p*4u+3]=roughness[band];
    }
    return 1;
}
