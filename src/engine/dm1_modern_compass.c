/* DM1 G533 compass. ReDMCSB DUNGEON.C G0237 and DUNVIEW.C G0209
 * select the compass graphic. The CSB F31 compass uses the same graphic.
 * Reuse the authored Bob case, inset dial and needle with DM1 PBR finishes. */
#include "dm1_modern_item_mesh.h"
#include "csb_v22_compass.h"
#include <math.h>
#include <string.h>

static const DM1ModernCreatureMaterial finishes[3]={
    {{0.43f,0.27f,0.072f},0.39f,0.82f,{0}},
    {{0.065f,0.052f,0.034f},0.76f,0.12f,{0}},
    {{0.74f,0.52f,0.19f},0.29f,0.89f,{0}}
};
static DM1ModernCreatureMesh mesh;
static DM1ModernCreatureSurface surfaces[DM1_MODERN_CREATURE_MAX_VERTICES];
static DM1ModernItemImport asset={&mesh,finishes,surfaces,mesh.indices,3,0};

const DM1ModernItemImport *dm1_modern_compass_import(void)
{
    enum { CAPACITY=DM1_MODERN_CREATURE_MAX_VERTICES };
    const float unit=0.9f/82.0f;
    const float sx=1.8f/15.388f,sy=1.8f/2.9327929f;
    float raw[CAPACITY*8];
    int count=0;
    if(mesh.indexCount)return &asset;
    if(!csb_v22_compass_build(raw,CAPACITY*8u,&count)||count<=0||
       count>CAPACITY||count%3)return NULL;
    for(int i=0;i<count;i++){
        const float *r=raw+i*8;
        unsigned mat=(unsigned)(r[3]*4.0f);
        float nx=r[5]/sx,ny=r[6]/sy,nz=r[7]/sx;
        float len=sqrtf(nx*nx+ny*ny+nz*nz);
        if(mat>=3||!(len>0.0f)||!isfinite(len))goto fail;
        nx/=len;ny/=len;nz/=len;
        const DM1ModernCreatureMaterial *m=&finishes[mat];
        mesh.vertices[i]=(DM1ModernCreatureVertex){
            (r[0]/unit+0.526f)*sx,(r[1]/unit+0.65f)*sy,r[2]/unit*sx,
            nx,ny,nz,r[3],r[4],m->roughness,(uint8_t)mat};
        mesh.indices[i]=(uint16_t)i;
        surfaces[i]=(DM1ModernCreatureSurface){r[3],r[4],m->roughness,m->metallic,
            {m->baseColor[0],m->baseColor[1],m->baseColor[2]},{nx,ny,nz}};
        /* Distinguish the north tip from its counterweight in the
         * direction-dependent inventory view. */
        if(mat==2&&r[0]/unit+0.526f>0.65f){
            surfaces[i].baseColor[0]=0.72f;
            surfaces[i].baseColor[1]=0.18f;
            surfaces[i].baseColor[2]=0.055f;
        }
    }
    mesh.vertexCount=mesh.indexCount=(unsigned)count;
    asset.surfaceCount=(unsigned)count;
    return &asset;
fail:
    memset(&mesh,0,sizeof(mesh));
    return NULL;
}
