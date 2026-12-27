/* G508 is shared by PC34 C06 armour subtypes 25, 26, 27 and 36.
 * Reuse the Bob-authored CSB cap, trim and straps with DM1 PBR finishes.
 * DUNVIEW.C G0209 and DUNGEON.C G0237 own the source selection. */
#include "dm1_modern_item_mesh.h"
#include "csb_v22_iron_helmet.h"
#include <math.h>
#include <string.h>

static const DM1ModernCreatureMaterial finishes[3]={
    {{0.26f,0.29f,0.34f},0.38f,0.82f,{0}},
    {{0.48f,0.52f,0.57f},0.29f,0.88f,{0}},
    {{0.20f,0.09f,0.04f},0.72f,0.02f,{0}}
};
static DM1ModernCreatureMesh mesh;
static DM1ModernCreatureSurface surfaces[DM1_MODERN_CREATURE_MAX_VERTICES];
static DM1ModernItemImport asset={&mesh,finishes,surfaces,mesh.indices,3,0};

const DM1ModernItemImport *dm1_modern_iron_helmet_import(void)
{
    static float raw[DM1_MODERN_CREATURE_MAX_INDICES*8u];
    int count=0;
    float low=INFINITY,high=-INFINITY;
    if(mesh.indexCount)return &asset;
    if(!csb_v22_iron_helmet_build(raw,sizeof(raw)/sizeof(raw[0]),&count) ||
       count<=0 || count>(int)DM1_MODERN_CREATURE_MAX_VERTICES ||
       count>(int)DM1_MODERN_CREATURE_MAX_INDICES || count%3)return NULL;
    for(int i=0;i<count;i++){
        low=fminf(low,raw[8*i+1]);high=fmaxf(high,raw[8*i+1]);
    }
    if(!isfinite(low)||!isfinite(high)||high<=low)return NULL;
    float sy=1.8f/(high-low);
    for(int i=0;i<count;i++){
        const float *p=raw+8*i;
        unsigned mat=(unsigned)(p[3]*4.0f);
        float nx=p[5],ny=p[6]/sy,nz=p[7];
        float inv=1.0f/sqrtf(nx*nx+ny*ny+nz*nz);
        if(mat>=3 || !isfinite(inv))goto fail;
        nx*=inv;ny*=inv;nz*=inv;
        const DM1ModernCreatureMaterial *m=&finishes[mat];
        mesh.vertices[i]=(DM1ModernCreatureVertex){
            p[0],(p[1]-low)*sy,p[2],nx,ny,nz,p[3],p[4],m->roughness,(uint8_t)mat};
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
