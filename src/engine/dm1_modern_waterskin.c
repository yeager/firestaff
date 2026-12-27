/* DM1 G505 waterskin. The shared CSB F31 builder uses the same 40x13
 * source silhouette. Preserve its body, strap and cap, then add a sewn
 * leather seam and cap rings. Local coordinates are Y-up. */
#include "dm1_modern_item_mesh.h"
#include "csb_v22_waterskin.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

static const DM1ModernCreatureMaterial finishes[] = {
    {{0.25f,0.082f,0.022f},0.78f,0,{0}},
    {{0.095f,0.029f,0.008f},0.85f,0,{0}},
    {{0.16f,0.32f,0.34f},0.34f,0.55f,{0}},
    {{0.52f,0.30f,0.12f},0.83f,0,{0}}
};
static DM1ModernCreatureMesh mesh;
static DM1ModernCreatureSurface surfaces[DM1_MODERN_CREATURE_MAX_VERTICES];
static DM1ModernItemImport asset = {
    &mesh, finishes, surfaces, mesh.indices, 4,
    0
};

/* The shared builder's native units use 0.9/82 world units per pixel.
 * Normalize its 40x8x40 volume to the item transform's nominal height.
 * The inverse transpose preserves normals under that nonuniform scale. */
static int point(float x,float y,float z,float nx,float ny,float nz,unsigned mat)
{
    const float sx=1.8f/40.0f,sy=1.8f/8.0f;
    float inv;
    x*=sx;y*=sy;z*=sx;nx/=sx;ny/=sy;nz/=sx;
    inv=1.0f/sqrtf(nx*nx+ny*ny+nz*nz);
    if(!isfinite(inv)||mat>=4)return -1;
    nx*=inv;ny*=inv;nz*=inv;
    for(unsigned i=0;i<mesh.vertexCount;i++){
        const DM1ModernCreatureVertex *v=&mesh.vertices[i];
        if(v->material==mat&&fabsf(v->x-x)<0.00001f&&fabsf(v->y-y)<0.00001f&&
           fabsf(v->z-z)<0.00001f&&fabsf(v->nx-nx)<0.00001f&&
           fabsf(v->ny-ny)<0.00001f&&fabsf(v->nz-nz)<0.00001f)return (int)i;
    }
    if(mesh.vertexCount>=DM1_MODERN_CREATURE_MAX_VERTICES)return -1;
    unsigned i=mesh.vertexCount++;
    mesh.vertices[i]=(DM1ModernCreatureVertex){
        x,y,z,nx,ny,nz,0,0,finishes[mat].roughness,(uint8_t)mat};
    surfaces[i]=(DM1ModernCreatureSurface){0,0,finishes[mat].roughness,
        finishes[mat].metallic,
        {finishes[mat].baseColor[0],finishes[mat].baseColor[1],finishes[mat].baseColor[2]},
        {nx,ny,nz}};
    return (int)i;
}
static int triangle(int a,int b,int c)
{
    if(a<0||b<0||c<0)return 0;
    if(a==b||b==c||a==c)return 1;
    if(mesh.indexCount+3>DM1_MODERN_CREATURE_MAX_INDICES)return 0;
    mesh.indices[mesh.indexCount++]=(uint16_t)a;
    mesh.indices[mesh.indexCount++]=(uint16_t)b;
    mesh.indices[mesh.indexCount++]=(uint16_t)c;
    return 1;
}
static int quad(int a,int b,int c,int d)
{
    return triangle(a,b,c)&&triangle(a,c,d);
}

/* Small raised thread stitches cross the shared body's equatorial seam. */
static int stitch(float angle)
{
    float ca=cosf(angle),sa=sinf(angle);
    int ring[2][6];
    for(int end=0;end<2;end++)for(int j=0;j<6;j++){
        float a=6.28318530718f*j/6.0f,ct=cosf(a),st=sinf(a);
        float shift=(end?0.35f:-0.35f);
        float x=-2.0f+13.04f*ca-shift*sa+0.12f*ct*ca;
        float z=6.04f*sa+shift*ca+0.12f*ct*sa;
        float y=4.0f+(end?0.65f:-0.65f)+0.12f*st;
        ring[end][j]=point(x,y,z,ct*ca,st,ct*sa,3);
        if(ring[end][j]<0)return 0;
    }
    for(int j=0;j<6;j++)
        if(!quad(ring[0][j],ring[0][(j+1)%6],ring[1][(j+1)%6],ring[1][j]))return 0;
    return 1;
}
static int cap_ring(float x)
{
    int ring[24][6];
    for(int i=0;i<24;i++)for(int j=0;j<6;j++){
        float a=6.28318530718f*i/24.0f,b=6.28318530718f*j/6.0f;
        float ca=cosf(a),sa=sinf(a),cb=cosf(b),sb=sinf(b);
        ring[i][j]=point(x+0.18f*sb,4+(1.6f+0.18f*cb)*ca,
                         (1.6f+0.18f*cb)*sa,sb,cb*ca,cb*sa,2);
        if(ring[i][j]<0)return 0;
    }
    for(int i=0;i<24;i++)for(int j=0;j<6;j++)
        if(!quad(ring[i][j],ring[(i+1)%24][j],
                 ring[(i+1)%24][(j+1)%6],ring[i][(j+1)%6]))return 0;
    return 1;
}

const DM1ModernItemImport *dm1_modern_waterskin_import(void)
{
    enum { RAW_POINTS=16*32*6+48*6+24*9 };
    const float unit=0.9f/82.0f;
    int count=0;
    float *raw;
    if(mesh.indexCount)return &asset;
    raw=malloc((size_t)RAW_POINTS*8u*sizeof(float));
    if(!raw||!csb_v22_waterskin_build(raw,(size_t)RAW_POINTS*8u,&count)||
       count!=RAW_POINTS){free(raw);return NULL;}
    for(int i=0;i<count;i+=3){
        int v[3];
        for(int j=0;j<3;j++){
            const float *p=raw+(i+j)*8;
            unsigned mat=(unsigned)(p[3]*4.0f);
            v[j]=point(p[0]/unit,p[1]/unit,p[2]/unit,p[5],p[6],p[7],mat);
        }
        if(!triangle(v[0],v[1],v[2]))goto fail;
    }
    free(raw);raw=NULL;
    for(int i=0;i<32;i++)if(!stitch(6.28318530718f*(i+0.5f)/32.0f))goto fail;
    if(!cap_ring(11.0f)||!cap_ring(14.4f))goto fail;
    asset.surfaceCount=mesh.vertexCount;
    return &asset;
fail:
    free(raw);memset(&mesh,0,sizeof(mesh));return NULL;
}
