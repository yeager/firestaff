/* PC34 G575 and CSB share the boulder. The Bob model preserves the
 * fractured outcrops and its flat base in native floor coordinates. */
#include "dm1_modern_item_mesh.h"
#include "csb_v22_boulder.h"
#include <math.h>
#include <string.h>

static const DM1ModernCreatureMaterial stone[]={
    {{0.24f,0.22f,0.19f},0.91f,0.0f,{0}}
};
static DM1ModernCreatureMesh mesh;
static DM1ModernCreatureSurface surfaces[DM1_MODERN_CREATURE_MAX_VERTICES];
static DM1ModernItemImport asset={&mesh,stone,surfaces,mesh.indices,1,0};

const DM1ModernItemImport *dm1_modern_boulder_import(void)
{
    static float raw[DM1_MODERN_CREATURE_MAX_VERTICES*8u];
    int count=0;
    float low=INFINITY;
    if(mesh.indexCount)return &asset;
    if(!csb_v22_boulder_build(raw,sizeof(raw)/sizeof(raw[0]),&count)||
       count<=0||count>(int)DM1_MODERN_CREATURE_MAX_VERTICES||
       count>(int)DM1_MODERN_CREATURE_MAX_INDICES||count%3)return NULL;
    for(int i=0;i<count;i++)low=fminf(low,raw[8*i+1]);
    if(!isfinite(low))return NULL;
    for(int i=0;i<count;i++){
        const float *p=raw+8*i;
        float len=sqrtf(p[5]*p[5]+p[6]*p[6]+p[7]*p[7]);
        if(!(len>0.0f)||!isfinite(len))goto fail;
        float nx=p[5]/len,ny=p[6]/len,nz=p[7]/len;
        /* Use the full UV range for the Modern mineral detail texture. */
        float u=(p[3]-0.02f)/0.21f,v=p[4];
        mesh.vertices[i]=(DM1ModernCreatureVertex){
            p[0],p[1]-low,p[2],nx,ny,nz,u,v,stone[0].roughness,0};
        surfaces[i]=(DM1ModernCreatureSurface){u,v,stone[0].roughness,0,
            {stone[0].baseColor[0],stone[0].baseColor[1],stone[0].baseColor[2]},
            {nx,ny,nz}};
        mesh.indices[i]=(uint16_t)i;
    }
    mesh.vertexCount=mesh.indexCount=(unsigned)count;
    asset.surfaceCount=(unsigned)count;
    return &asset;
fail:
    memset(&mesh,0,sizeof(mesh));
    return NULL;
}
