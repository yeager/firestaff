/* DM1 G562 and G578 magical boxes. DUNGEON.C G0237:250-251 and
 * DUNVIEW.C G0209:1423-1508 select the two floor graphics. */
#include "dm1_modern_item_mesh.h"
#include <math.h>
#include <string.h>

typedef struct { float p[3],n[3]; unsigned char mat; } BoxPoint;
#include "dm1_modern_box_mesh.inc"
#include "dm1_modern_blue_clasp_mesh.inc"

static const DM1ModernCreatureMaterial finishes[4]={
    {{0.018f,0.23f,0.055f},0.30f,0.32f,{0}},
    {{0.52f,0.37f,0.09f},0.32f,0.86f,{0}},
    {{0.055f,0.035f,0.015f},0.43f,0.75f,{0}},
    {{0.08f,0.65f,0.13f},0.19f,0.38f,{0.003f,0.022f,0.004f}}
};
static const DM1ModernCreatureMaterial blueFinishes[3]={
    {{0.008f,0.12f,0.72f},0.30f,0.32f,{0}},
    {{0.025f,0.50f,0.62f},0.28f,0.66f,{0}},
    {{0.86f,0.89f,1.00f},0.21f,0.76f,{0}}
};

#define COUNT(a) (sizeof(a)/sizeof((a)[0]))
static const DM1ModernItemImport *build_box(int blue)
{
    static DM1ModernCreatureMesh meshes[2];
    static DM1ModernCreatureSurface surfaces[2][DM1_MODERN_CREATURE_MAX_VERTICES];
    static DM1ModernItemImport assets[2];
    DM1ModernCreatureMesh *mesh=meshes+blue;
    const DM1ModernCreatureMaterial *materials=blue?blueFinishes:finishes;
    const float sx=1.8f/1.04f,sy=1.8f/(blue?0.852f:0.9536f);
    if(assets[blue].surfaceCount)return assets+blue;
    /* The Bob export groups the common enamel and hardware before the
     * green crystal and setting. Check that boundary before replacing
     * those two groups with the G578 silver cross. */
    unsigned shared=COUNT(box_vertices),indices=COUNT(box_indices);
    if(blue){
        shared=0;
        while(shared<COUNT(box_vertices)&&box_vertices[shared].mat<2)shared++;
        for(unsigned i=shared;i<COUNT(box_vertices);i++)
            if(box_vertices[i].mat<2)return NULL;
        indices=0;
        while(indices<COUNT(box_indices)&&box_indices[indices]<shared)indices++;
        for(unsigned i=indices;i<COUNT(box_indices);i++)
            if(box_indices[i]<shared)return NULL;
        if(!shared||!indices||indices%3)return NULL;
    }
    unsigned vertices=shared+(blue?COUNT(blue_clasp_vertices):0);
    unsigned total=indices+(blue?COUNT(blue_clasp_indices):0);
    if(vertices>DM1_MODERN_CREATURE_MAX_VERTICES||
       total>DM1_MODERN_CREATURE_MAX_INDICES)return NULL;
    for(unsigned i=0;i<vertices;i++){
        const BoxPoint *v=i<shared?box_vertices+i:blue_clasp_vertices+(i-shared);
        float nx=v->n[0]/sx,ny=v->n[1]/sy,nz=v->n[2]/sx;
        float len=sqrtf(nx*nx+ny*ny+nz*nz);
        if(v->mat>=(blue?3:4)||!(len>0.0f)||!isfinite(len))return NULL;
        nx/=len;ny/=len;nz/=len;
        const DM1ModernCreatureMaterial *m=&materials[v->mat];
        mesh->vertices[i]=(DM1ModernCreatureVertex){
            v->p[0]*sx,v->p[1]*sy,(v->p[2]-0.00625f)*sx,
            nx,ny,nz,0,0,m->roughness,v->mat};
        surfaces[blue][i]=(DM1ModernCreatureSurface){0,0,m->roughness,m->metallic,
            {m->baseColor[0],m->baseColor[1],m->baseColor[2]},{nx,ny,nz}};
    }
    memcpy(mesh->indices,box_indices,indices*sizeof(box_indices[0]));
    for(unsigned i=indices;i<total;i++)
        mesh->indices[i]=(uint16_t)(shared+blue_clasp_indices[i-indices]);
    mesh->vertexCount=vertices;mesh->indexCount=total;
    DM1ModernItemImport asset={mesh,materials,surfaces[blue],mesh->indices,blue?3u:4u,vertices};
    if(!dm1_modern_item_import_valid(&asset))return NULL;
    assets[blue]=asset;
    return assets+blue;
}

const DM1ModernItemImport *dm1_modern_box_import(void)
{
    return build_box(0);
}

const DM1ModernItemImport *dm1_modern_blue_box_import(void)
{
    return build_box(1);
}
