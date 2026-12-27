/* G522 is shared by several PC34 armour rows. Only C06 subtype 16
 * is the leather jerkin; capes and trousers need different geometry.
 * Reuse the Bob-authored CSB garment, with its flattened floor orientation.
 * DUNGEON.C G0237 and DUNVIEW.C G0209 select the source graphic. */
#include "dm1_modern_item_mesh.h"
#include "csb_v22_leather_jerkin.h"
#include <math.h>
#include <string.h>

static const DM1ModernCreatureMaterial finishes[2]={
    {{0.25f,0.12f,0.053f},0.79f,0.0f,{0}},
    {{0.46f,0.27f,0.12f},0.72f,0.0f,{0}}
};
static DM1ModernCreatureMesh mesh;
static DM1ModernCreatureSurface surfaces[DM1_MODERN_CREATURE_MAX_VERTICES];
static DM1ModernItemImport asset={&mesh,finishes,surfaces,mesh.indices,2,0};

const DM1ModernItemImport *dm1_modern_leather_jerkin_import(void)
{
    static float raw[DM1_MODERN_CREATURE_MAX_VERTICES*8u];
    int count=0;
    float zlo=INFINITY,zhi=-INFINITY,ylo=INFINITY,yhi=-INFINITY;
    if(mesh.indexCount)return &asset;
    if(!csb_v22_leather_jerkin_build(raw,sizeof(raw)/sizeof(raw[0]),&count) ||
       count<=0 || count>(int)DM1_MODERN_CREATURE_MAX_VERTICES ||
       count>(int)DM1_MODERN_CREATURE_MAX_INDICES || count%3)return NULL;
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
        /* The shared model lies in XZ. Rotate its top toward the viewer
         * while preserving the original long axis and surface normals. */
        float nx=p[5],ny=-p[7]/sy,nz=p[6];
        float inv=1.0f/sqrtf(nx*nx+ny*ny+nz*nz);
        if(mat>=2||!isfinite(inv))goto fail;
        nx*=inv;ny*=inv;nz*=inv;
        const DM1ModernCreatureMaterial *m=&finishes[mat];
        mesh.vertices[i]=(DM1ModernCreatureVertex){
            p[0],(zhi-p[2])*sy,p[1]-(ylo+yhi)*0.5f,nx,ny,nz,
            p[3],p[4],m->roughness,(uint8_t)mat};
        surfaces[i]=(DM1ModernCreatureSurface){p[3],p[4],m->roughness,m->metallic,
            {m->baseColor[0],m->baseColor[1],m->baseColor[2]},{nx,ny,nz}};
        mesh.indices[i]=(uint16_t)i;
    }
    mesh.vertexCount=mesh.indexCount=(unsigned)count;
    asset.surfaceCount=(unsigned)count;
    return &asset;
fail:
    memset(&mesh,0,sizeof(mesh));
    return NULL;
}
