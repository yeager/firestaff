/* G523 supplies the two robe-body rows. Reuse the flat CSB Bob garment,
 * retaining separate cloth and trim finishes for the fine robe. */
#include "dm1_modern_item_mesh.h"
#include "dm1_modern_item_normals.h"
#include "csb_v22_woven_robe.h"
#include <math.h>
#include <string.h>

static const DM1ModernCreatureMaterial finishes[2][2]={
    {{{0.075f,0.10f,0.20f},0.84f,0.0f,{0}},
     {{0.20f,0.18f,0.16f},0.75f,0.0f,{0}}},
    {{{0.21f,0.30f,0.46f},0.75f,0.02f,{0}},
     {{0.53f,0.56f,0.61f},0.64f,0.05f,{0}}}
};
static DM1ModernCreatureMesh mesh;
static DM1ModernCreatureSurface surfaces[2][DM1_MODERN_CREATURE_MAX_VERTICES];
static DM1ModernItemImport assets[2];

const DM1ModernItemImport *dm1_modern_woven_robe_import(unsigned subtype)
{
    unsigned variant;
    if(subtype==5u)variant=0;
    else if(subtype==7u)variant=1;
    else return NULL;
    if(assets[variant].surfaceCount)return &assets[variant];
    if(!mesh.indexCount){
        static float raw[DM1_MODERN_CREATURE_MAX_VERTICES*8u];
        int count=0;
        float zlo=INFINITY,zhi=-INFINITY,ylo=INFINITY,yhi=-INFINITY;
        if(!csb_v22_woven_robe_build(raw,sizeof(raw)/sizeof(raw[0]),&count)||
           count<=0||count>(int)DM1_MODERN_CREATURE_MAX_VERTICES||
           count>(int)DM1_MODERN_CREATURE_MAX_INDICES||count%3)return NULL;
        for(int i=0;i<count;i++){
            zlo=fminf(zlo,raw[8*i+2]);zhi=fmaxf(zhi,raw[8*i+2]);
            ylo=fminf(ylo,raw[8*i+1]);yhi=fmaxf(yhi,raw[8*i+1]);
        }
        if(!isfinite(zlo)||!isfinite(zhi)||!isfinite(ylo)||!isfinite(yhi)||
           zhi<=zlo||yhi<=ylo)return NULL;
        float sy=1.8f/(zhi-zlo);
        for(int i=0;i<count;i++){
            const float *p=raw+8*i;
            unsigned mat=(unsigned)(p[3]*4.0f);
            float nx=p[5],ny=-p[7]/sy,nz=p[6];
            float inv=1.0f/sqrtf(nx*nx+ny*ny+nz*nz);
            if(mat>=2||!isfinite(inv)){memset(&mesh,0,sizeof(mesh));return NULL;}
            nx*=inv;ny*=inv;nz*=inv;
            mesh.vertices[i]=(DM1ModernCreatureVertex){
                p[0],(zhi-p[2])*sy,p[1]-(ylo+yhi)*0.5f,nx,ny,nz,
                p[3],p[4],0.8f,(uint8_t)mat};
            mesh.indices[i]=(uint16_t)i;
        }
        mesh.vertexCount=mesh.indexCount=(unsigned)count;
        dm1_modern_item_smooth_normals(&mesh,0.72f);
    }
    for(unsigned i=0;i<mesh.vertexCount;i++){
        const DM1ModernCreatureVertex *v=mesh.vertices+i;
        const DM1ModernCreatureMaterial *m=&finishes[variant][v->material];
        surfaces[variant][i]=(DM1ModernCreatureSurface){v->u,v->v,m->roughness,m->metallic,
            {m->baseColor[0],m->baseColor[1],m->baseColor[2]},{v->nx,v->ny,v->nz}};
    }
    assets[variant]=(DM1ModernItemImport){&mesh,finishes[variant],surfaces[variant],
        mesh.indices,2,mesh.vertexCount};
    return &assets[variant];
}
