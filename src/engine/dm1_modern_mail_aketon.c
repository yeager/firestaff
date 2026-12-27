/* G518 provides the Mail Aketon and Mithral Aketon. The CSB Bob mesh
 * lies flat in XZ. Leg Mail, Hosen and Flamebain retain their own paths.
 * DUNGEON.C G0237 and DUNVIEW.C G0209 select the source graphic. */
#include "dm1_modern_item_mesh.h"
#include "csb_v22_mail_aketon.h"
#include <math.h>
#include <string.h>

static const DM1ModernCreatureMaterial finishes[2][1]={
    {{{0.34f,0.38f,0.43f},0.55f,0.82f,{0}}},
    {{{0.63f,0.68f,0.74f},0.34f,0.90f,{0}}}
};
static DM1ModernCreatureMesh mesh;
static DM1ModernCreatureSurface surfaces[2][DM1_MODERN_CREATURE_MAX_VERTICES];
static DM1ModernItemImport assets[2];

const DM1ModernItemImport *dm1_modern_mail_aketon_import(unsigned subtype)
{
    unsigned variant;
    if(subtype==32u)variant=0;
    else if(subtype==34u)variant=1;
    else return NULL;
    if(assets[variant].surfaceCount)return &assets[variant];
    if(!mesh.indexCount){
        static float raw[DM1_MODERN_CREATURE_MAX_VERTICES*8u];
        int count=0;
        float zlo=INFINITY,zhi=-INFINITY,ylo=INFINITY,yhi=-INFINITY;
        if(!csb_v22_mail_aketon_build(raw,sizeof(raw)/sizeof(raw[0]),&count) ||
           count<=0||count>(int)DM1_MODERN_CREATURE_MAX_VERTICES ||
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
            float nx=p[5],ny=-p[7]/sy,nz=p[6];
            float inv=1.0f/sqrtf(nx*nx+ny*ny+nz*nz);
            if(!isfinite(inv)){memset(&mesh,0,sizeof(mesh));return NULL;}
            nx*=inv;ny*=inv;nz*=inv;
            mesh.vertices[i]=(DM1ModernCreatureVertex){
                p[0],(zhi-p[2])*sy,p[1]-(ylo+yhi)*0.5f,nx,ny,nz,
                p[3],p[4],0.5f,0};
            mesh.indices[i]=(uint16_t)i;
        }
        mesh.vertexCount=mesh.indexCount=(unsigned)count;
    }
    for(unsigned i=0;i<mesh.vertexCount;i++){
        const DM1ModernCreatureVertex *v=mesh.vertices+i;
        const DM1ModernCreatureMaterial *m=&finishes[variant][0];
        surfaces[variant][i]=(DM1ModernCreatureSurface){v->u,v->v,m->roughness,m->metallic,
            {m->baseColor[0],m->baseColor[1],m->baseColor[2]},{v->nx,v->ny,v->nz}};
    }
    assets[variant]=(DM1ModernItemImport){&mesh,finishes[variant],surfaces[variant],
        mesh.indices,1,mesh.vertexCount};
    return &assets[variant];
}
