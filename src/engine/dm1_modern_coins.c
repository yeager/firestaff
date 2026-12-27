/* G503 SAR/gold and G582 silver. Reuse the CSB F31 radial profile.
 * The PC34 inventory icons distinguish the three metal finishes. */
#include "dm1_modern_item_mesh.h"
#include "csb_v22_coin.h"
#include <math.h>
#include <string.h>

static const DM1ModernCreatureMaterial finishes[3][3]={
    {{{0.55f,0.19f,0.065f},0.39f,0.88f,{0}},
     {{0.72f,0.31f,0.10f},0.32f,0.91f,{0}},
     {{0.30f,0.080f,0.024f},0.51f,0.83f,{0}}},
    {{{0.83f,0.53f,0.105f},0.32f,0.90f,{0}},
     {{0.94f,0.70f,0.23f},0.27f,0.92f,{0}},
     {{0.44f,0.23f,0.038f},0.45f,0.86f,{0}}},
    {{{0.72f,0.76f,0.80f},0.34f,0.91f,{0}},
     {{0.88f,0.91f,0.94f},0.28f,0.93f,{0}},
     {{0.35f,0.39f,0.44f},0.48f,0.85f,{0}}}
};
static DM1ModernCreatureMesh mesh;
static DM1ModernCreatureSurface surfaces[3][DM1_MODERN_CREATURE_MAX_VERTICES];
static DM1ModernItemImport assets[3]={
    {&mesh,finishes[0],surfaces[0],mesh.indices,3,0},
    {&mesh,finishes[1],surfaces[1],mesh.indices,3,0},
    {&mesh,finishes[2],surfaces[2],mesh.indices,3,0}
};

/* Raw shared profile uses ten units of diameter and 0.95 of thickness.
 * Normalize to the standard 1.8-unit item width without flattening the coin. */
static int point(float x,float y,float z,float nx,float ny,float nz,unsigned mat)
{
    const float scale=1.8f/10.0f;
    float inv=1.0f/sqrtf(nx*nx+ny*ny+nz*nz);
    if(!isfinite(inv)||mat>=3)return -1;
    x*=scale;y*=scale;z*=scale;nx*=inv;ny*=inv;nz*=inv;
    for(unsigned i=0;i<mesh.vertexCount;i++){
        const DM1ModernCreatureVertex *v=&mesh.vertices[i];
        if(v->material==mat&&fabsf(v->x-x)<0.00001f&&fabsf(v->y-y)<0.00001f&&
           fabsf(v->z-z)<0.00001f&&fabsf(v->nx-nx)<0.00001f&&
           fabsf(v->ny-ny)<0.00001f&&fabsf(v->nz-nz)<0.00001f)return (int)i;
    }
    if(mesh.vertexCount>=DM1_MODERN_CREATURE_MAX_VERTICES)return -1;
    unsigned i=mesh.vertexCount++;
    mesh.vertices[i]=(DM1ModernCreatureVertex){x,y,z,nx,ny,nz,0,0,
                                              finishes[0][mat].roughness,(uint8_t)mat};
    for(int variant=0;variant<3;variant++){
        const DM1ModernCreatureMaterial *m=&finishes[variant][mat];
        surfaces[variant][i]=(DM1ModernCreatureSurface){0,0,m->roughness,m->metallic,
            {m->baseColor[0],m->baseColor[1],m->baseColor[2]},{nx,ny,nz}};
    }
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

/* Raised narrow concentric die ring. */
static int die_ring(void)
{
    int ring[64][3];
    for(int i=0;i<64;i++){
        float a=6.28318530718f*i/64.0f,ca=cosf(a),sa=sinf(a);
        for(int j=0;j<3;j++){
            float r=j==0?3.12f:j==1?3.23f:3.34f;
            float y=j==1?0.79f:0.721f;
            float slope=j==0?-0.55f:j==2?0.55f:0;
            ring[i][j]=point(r*ca,y,r*sa,slope*ca,1,slope*sa,1);
            if(ring[i][j]<0)return 0;
        }
    }
    for(int i=0;i<64;i++)for(int j=0;j<2;j++)
        if(!quad(ring[i][j],ring[(i+1)%64][j],ring[(i+1)%64][j+1],ring[i][j+1]))
            return 0;
    return 1;
}
/* Fine milling along the edge, inset into the shared solid rim. */
static int mill_edge(void)
{
    for(int i=0;i<48;i++){
        float a=6.28318530718f*(i+0.5f)/48.0f;
        int v[4];
        for(int j=0;j<4;j++){
            float angle=a+(j==0||j==3?-0.015f:0.015f);
            float ca=cosf(angle),sa=sinf(angle);
            float y=j<2?0.20f:0.65f;
            v[j]=point(5.015f*ca,y,5.015f*sa,ca,0,sa,2);
        }
        if(!quad(v[0],v[3],v[2],v[1]))return 0;
    }
    return 1;
}

const DM1ModernItemImport *dm1_modern_coin_import(unsigned variant)
{
    enum { RAW_POINTS=7*32*6 };
    const float unit=0.9f/82.0f;
    float raw[RAW_POINTS*8];
    int count=0;
    if(variant>2)return NULL;
    if(mesh.indexCount)return &assets[variant];
    if(!csb_v22_coin_build(raw,RAW_POINTS*8u,&count)||count!=RAW_POINTS)return NULL;
    for(int i=0;i<count;i+=3){
        int v[3];
        for(int j=0;j<3;j++){
            const float *p=raw+(i+j)*8;
            v[j]=point(p[0]/unit,p[1]/unit,p[2]/unit,p[5],p[6],p[7],
                       (unsigned)(p[3]*4.0f));
        }
        if(!triangle(v[0],v[1],v[2]))goto fail;
    }
    if(!die_ring()||!mill_edge())goto fail;
    for(int i=0;i<3;i++)assets[i].surfaceCount=mesh.vertexCount;
    return &assets[variant];
fail:
    memset(&mesh,0,sizeof(mesh));return NULL;
}
