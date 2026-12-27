/* DM1 G571 rope. The indexed Bob model has three interwoven strands.
 * ReDMCSB DUNGEON.C G0237 and DUNVIEW.C G0209 select this graphic. */
#include "dm1_modern_item_mesh.h"
#include <math.h>
#include <string.h>

#include "dm1_modern_rope_mesh.inc"

static const DM1ModernCreatureMaterial finishes[3]={
    {{0.40f,0.22f,0.064f},0.82f,0,{0}},
    {{0.29f,0.14f,0.039f},0.87f,0,{0}},
    {{0.49f,0.29f,0.094f},0.80f,0,{0}}
};
static DM1ModernCreatureMesh mesh;
static DM1ModernCreatureSurface surfaces[DM1_MODERN_CREATURE_MAX_VERTICES];
static DM1ModernItemImport asset={&mesh,finishes,surfaces,mesh.indices,3,0};

const DM1ModernItemImport *dm1_modern_rope_import(void)
{
    const unsigned vertices=sizeof(rope_vertices)/sizeof(rope_vertices[0]);
    const unsigned indices=sizeof(rope_indices)/sizeof(rope_indices[0]);
    const float sx=1.8f/13.3f,sy=1.8f/1.06151f;
    if(mesh.indexCount)return &asset;
    if(vertices>DM1_MODERN_CREATURE_MAX_VERTICES||
       indices>DM1_MODERN_CREATURE_MAX_INDICES)return NULL;
    for(unsigned i=0;i<vertices;i++){
        unsigned mat=rope_vertices[i].mat;
        float nx=rope_vertices[i].n[0]/sx,ny=rope_vertices[i].n[1]/sy,
              nz=rope_vertices[i].n[2]/sx;
        float len=sqrtf(nx*nx+ny*ny+nz*nz);
        if(mat>=3||!(len>0.0f)||!isfinite(len))goto fail;
        nx/=len;ny/=len;nz/=len;
        const DM1ModernCreatureMaterial *m=&finishes[mat];
        mesh.vertices[i]=(DM1ModernCreatureVertex){
            (rope_vertices[i].p[0]-0.542f)*sx,(rope_vertices[i].p[1]+0.00151f)*sy,
            (rope_vertices[i].p[2]+0.39f)*sx,nx,ny,nz,0,0,m->roughness,(uint8_t)mat};
        surfaces[i]=(DM1ModernCreatureSurface){0,0,m->roughness,0,
            {m->baseColor[0],m->baseColor[1],m->baseColor[2]},{nx,ny,nz}};
    }
    memcpy(mesh.indices,rope_indices,sizeof(rope_indices));
    mesh.vertexCount=vertices;mesh.indexCount=indices;asset.surfaceCount=vertices;
    return &asset;
fail:
    memset(&mesh,0,sizeof(mesh));
    return NULL;
}
