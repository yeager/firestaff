/* G519 serves three C06 torso-plate rows. The CSB Bob model lies flat
 * in XZ; orient its breastplate toward the camera for the floor view.
 * DUNGEON.C G0237 and DUNVIEW.C G0209 select the source graphic. */
#include "dm1_modern_item_mesh.h"
#include "dm1_modern_item_normals.h"
#include "csb_v22_plate_cuirass.h"
#include <math.h>
#include <string.h>

/* Preserve the steel, bright Lyte and dark Darc finishes indicated by
 * the distinct F0033 inventory icons 77, 78 and 79. */
static const DM1ModernCreatureMaterial finishes[3][2]={
    {{{0.34f,0.39f,0.46f},0.34f,0.85f,{0}},
     {{0.58f,0.63f,0.69f},0.27f,0.89f,{0}}},
    {{{0.60f,0.65f,0.70f},0.26f,0.88f,{0}},
     {{0.77f,0.80f,0.83f},0.22f,0.91f,{0}}},
    {{{0.12f,0.15f,0.20f},0.39f,0.82f,{0}},
     {{0.29f,0.33f,0.40f},0.30f,0.86f,{0}}}
};
static DM1ModernCreatureMesh mesh;
static DM1ModernCreatureSurface surfaces[3][DM1_MODERN_CREATURE_MAX_VERTICES];
static DM1ModernItemImport assets[3];

const DM1ModernItemImport *dm1_modern_plate_cuirass_import(unsigned subtype)
{
    unsigned variant;
    switch(subtype){
    case 39:variant=0;break;
    case 44:variant=1;break;
    case 49:variant=2;break;
    default:return NULL;
    }
    if(assets[variant].surfaceCount)return &assets[variant];
    if(!mesh.indexCount){
        /* The Bob export has 4164 corners. Weld identical corners so
         * the shared runtime mesh stays within its 4096 vertex limit. */
        static float raw[8192u*8u];
        int slots[8192]={0};
        unsigned representatives[DM1_MODERN_CREATURE_MAX_VERTICES];
        int count=0;
        float zlo=INFINITY,zhi=-INFINITY,ylo=INFINITY,yhi=-INFINITY;
        if(!csb_v22_plate_cuirass_build(raw,sizeof(raw)/sizeof(raw[0]),&count) ||
           count<=0||count>8192||
           count>(int)DM1_MODERN_CREATURE_MAX_INDICES||count%3)return NULL;
        for(int i=0;i<count;i++){
            zlo=fminf(zlo,raw[8*i+2]);zhi=fmaxf(zhi,raw[8*i+2]);
            ylo=fminf(ylo,raw[8*i+1]);yhi=fmaxf(yhi,raw[8*i+1]);
        }
        if(!isfinite(zlo)||!isfinite(zhi)||!isfinite(ylo)||!isfinite(yhi)||
           zhi<=zlo||yhi<=ylo)return NULL;
        float sy=1.8f/(zhi-zlo);
        unsigned vertices=0;
        for(int i=0;i<count;i++){
            const float *p=raw+8*i;
            uint32_t hash=2166136261u;
            for(int c=0;c<8;c++){
                uint32_t bits=0;
                if(p[c]!=0.0f)memcpy(&bits,&p[c],sizeof(bits));
                hash=(hash^bits)*16777619u;
            }
            unsigned slot=hash&8191u,vertex;
            while(slots[slot]){
                vertex=(unsigned)(slots[slot]-1);
                const float *q=raw+8*representatives[vertex];
                int equal=1;
                for(int c=0;c<8;c++)if(p[c]!=q[c]){equal=0;break;}
                if(equal)break;
                slot=(slot+1u)&8191u;
            }
            if(slots[slot]){mesh.indices[i]=(uint16_t)(slots[slot]-1);continue;}
            if(vertices>=DM1_MODERN_CREATURE_MAX_VERTICES){
                memset(&mesh,0,sizeof(mesh));return NULL;
            }
            vertex=vertices++;slots[slot]=(int)vertex+1;representatives[vertex]=(unsigned)i;
            unsigned mat=(unsigned)(p[3]*4.0f);
            float nx=p[5],ny=-p[7]/sy,nz=p[6];
            float inv=1.0f/sqrtf(nx*nx+ny*ny+nz*nz);
            if(mat>=2||!isfinite(inv)){memset(&mesh,0,sizeof(mesh));return NULL;}
            nx*=inv;ny*=inv;nz*=inv;
            mesh.vertices[vertex]=(DM1ModernCreatureVertex){
                p[0],(zhi-p[2])*sy,p[1]-(ylo+yhi)*0.5f,nx,ny,nz,
                p[3],p[4],0.35f,(uint8_t)mat};
            mesh.indices[i]=(uint16_t)vertex;
        }
        mesh.vertexCount=vertices;mesh.indexCount=(unsigned)count;
        dm1_modern_item_smooth_normals(&mesh,0.82f);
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
