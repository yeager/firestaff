/* G572 Rabbit Foot. Bob's native pixel measurements are centered on
 * the XZ footprint. Preserve the paw, toes and cord on one plane. */
#include "dm1_modern_item_mesh.h"
#include <math.h>
#include <string.h>

typedef struct { float p[3],n[3]; unsigned char mat; } FootPoint;
#include "dm1_modern_rabbit_foot_mesh.inc"

static const DM1ModernCreatureMaterial finishes[2]={
    {{0.60f,0.59f,0.61f},0.93f,0.0f,{0}},
    {{0.22f,0.078f,0.012f},0.65f,0.0f,{0}}
};

const DM1ModernItemImport *dm1_modern_rabbit_foot_import(void)
{
    enum { POINTS=sizeof(rabbit_foot_vertices)/sizeof(*rabbit_foot_vertices),
           INDICES=sizeof(rabbit_foot_indices)/sizeof(*rabbit_foot_indices) };
    static DM1ModernCreatureMesh mesh;
    static DM1ModernCreatureSurface surfaces[POINTS];
    static DM1ModernItemImport asset;
    const float sy=1.8f/3.193044f;
    if(asset.rest)return &asset;
    if(POINTS>DM1_MODERN_CREATURE_MAX_VERTICES||
       INDICES>DM1_MODERN_CREATURE_MAX_INDICES)return NULL;
    for(unsigned i=0;i<POINTS;i++){
        const FootPoint *v=rabbit_foot_vertices+i;
        float nx=v->n[0],ny=v->n[1]/sy,nz=v->n[2];
        float len=sqrtf(nx*nx+ny*ny+nz*nz);
        if(v->mat>=2||!(len>0.0f)||!isfinite(len))return NULL;
        nx/=len;ny/=len;nz/=len;
        const DM1ModernCreatureMaterial *m=finishes+v->mat;
        mesh.vertices[i]=(DM1ModernCreatureVertex){
            v->p[0]+0.242513f,v->p[1]*sy,v->p[2]-0.317295f,
            nx,ny,nz,0,0,m->roughness,v->mat};
        surfaces[i]=(DM1ModernCreatureSurface){0,0,m->roughness,m->metallic,
            {m->baseColor[0],m->baseColor[1],m->baseColor[2]},{nx,ny,nz}};
    }
    memcpy(mesh.indices,rabbit_foot_indices,sizeof(rabbit_foot_indices));
    mesh.vertexCount=POINTS;mesh.indexCount=INDICES;
    DM1ModernItemImport candidate={&mesh,finishes,surfaces,mesh.indices,2,POINTS};
    if(!dm1_modern_item_import_valid(&candidate))return NULL;
    asset=candidate;
    return &asset;
}
