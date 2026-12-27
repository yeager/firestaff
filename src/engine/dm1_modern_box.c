/* DM1 G562 magical box. ReDMCSB DUNGEON.C G0237 and DUNVIEW.C G0209
 * select the source graphic. The Bob model has an enamel body, metal lid,
 * inset setting and a faceted crystal. */
#include "dm1_modern_item_mesh.h"
#include <math.h>
#include <string.h>

#include "dm1_modern_box_mesh.inc"

static const DM1ModernCreatureMaterial finishes[4]={
    {{0.018f,0.23f,0.055f},0.30f,0.32f,{0}},
    {{0.52f,0.37f,0.09f},0.32f,0.86f,{0}},
    {{0.055f,0.035f,0.015f},0.43f,0.75f,{0}},
    {{0.08f,0.65f,0.13f},0.19f,0.38f,{0.003f,0.022f,0.004f}}
};
static DM1ModernCreatureMesh mesh;
static DM1ModernCreatureSurface surfaces[DM1_MODERN_CREATURE_MAX_VERTICES];
static DM1ModernItemImport asset={&mesh,finishes,surfaces,mesh.indices,4,0};

const DM1ModernItemImport *dm1_modern_box_import(void)
{
    const unsigned vertices=sizeof(box_vertices)/sizeof(box_vertices[0]);
    const unsigned indices=sizeof(box_indices)/sizeof(box_indices[0]);
    const float sx=1.8f/1.04f,sy=1.8f/0.9536f;
    if(mesh.indexCount)return &asset;
    if(vertices>DM1_MODERN_CREATURE_MAX_VERTICES||
       indices>DM1_MODERN_CREATURE_MAX_INDICES)return NULL;
    for(unsigned i=0;i<vertices;i++){
        unsigned mat=box_vertices[i].mat;
        float nx=box_vertices[i].n[0]/sx,ny=box_vertices[i].n[1]/sy,
              nz=box_vertices[i].n[2]/sx;
        float len=sqrtf(nx*nx+ny*ny+nz*nz);
        if(mat>=4||!(len>0.0f)||!isfinite(len))goto fail;
        nx/=len;ny/=len;nz/=len;
        const DM1ModernCreatureMaterial *m=&finishes[mat];
        mesh.vertices[i]=(DM1ModernCreatureVertex){
            box_vertices[i].p[0]*sx,box_vertices[i].p[1]*sy,
            (box_vertices[i].p[2]-0.00625f)*sx,nx,ny,nz,0,0,m->roughness,(uint8_t)mat};
        surfaces[i]=(DM1ModernCreatureSurface){0,0,m->roughness,m->metallic,
            {m->baseColor[0],m->baseColor[1],m->baseColor[2]},{nx,ny,nz}};
    }
    memcpy(mesh.indices,box_indices,sizeof(box_indices));
    mesh.vertexCount=vertices;mesh.indexCount=indices;asset.surfaceCount=vertices;
    return &asset;
fail:
    memset(&mesh,0,sizeof(mesh));
    return NULL;
}
