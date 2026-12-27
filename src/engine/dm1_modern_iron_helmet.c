/* G508 is shared by PC34 C06 armour subtypes 25, 26, 27 and 36.
 * G551 uses the hinged visor and neck guard from the CSB model.
 * DUNVIEW.C G0209 and DUNGEON.C G0237 own the source selection. */
#include "dm1_modern_item_mesh.h"
#include "csb_v22_iron_helmet.h"
#include "csb_v22_closed_helmet.h"
#include "dm1_modern_item_normals.h"
#include <math.h>
#include <string.h>

static const DM1ModernCreatureMaterial finishes[3]={
    {{0.26f,0.29f,0.34f},0.38f,0.82f,{0}},
    {{0.48f,0.52f,0.57f},0.29f,0.88f,{0}},
    {{0.20f,0.09f,0.04f},0.72f,0.02f,{0}}
};
static const DM1ModernCreatureMaterial closedFinishes[3]={
    {{0.29f,0.29f,0.30f},0.34f,0.80f,{0}},
    {{0.47f,0.47f,0.49f},0.25f,0.85f,{0}},
    {{0.019f,0.018f,0.018f},0.71f,0.0f,{0}}
};

const DM1ModernItemImport *dm1_modern_helmet_import(int closed)
{
    static DM1ModernCreatureMesh meshes[2];
    static DM1ModernCreatureSurface surfaces[2][DM1_MODERN_CREATURE_MAX_VERTICES];
    static DM1ModernItemImport assets[2];
    static float raw[DM1_MODERN_CREATURE_MAX_VERTICES*8u];
    unsigned variant=!!closed;
    DM1ModernCreatureMesh *mesh=&meshes[variant];
    const DM1ModernCreatureMaterial *materials=closed?closedFinishes:finishes;
    int (*build)(float *,size_t,int *)=closed?csb_v22_closed_helmet_build:
                                              csb_v22_iron_helmet_build;
    int count=0;
    float low=INFINITY,high=-INFINITY;
    if(mesh->indexCount)return &assets[variant];
    if(!build(raw,sizeof(raw)/sizeof(raw[0]),&count) ||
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
        const DM1ModernCreatureMaterial *m=&materials[mat];
        mesh->vertices[i]=(DM1ModernCreatureVertex){
            p[0],(p[1]-low)*sy,p[2],nx,ny,nz,p[3],p[4],m->roughness,(uint8_t)mat};
        mesh->indices[i]=(uint16_t)i;
    }
    mesh->vertexCount=mesh->indexCount=(unsigned)count;
    if(closed)dm1_modern_item_smooth_normals(mesh,0.80f);
    for(int i=0;i<count;i++){
        const DM1ModernCreatureVertex *v=mesh->vertices+i;
        const DM1ModernCreatureMaterial *m=&materials[v->material];
        surfaces[variant][i]=(DM1ModernCreatureSurface){v->u,v->v,m->roughness,m->metallic,
            {m->baseColor[0],m->baseColor[1],m->baseColor[2]},{v->nx,v->ny,v->nz}};
    }
    assets[variant]=(DM1ModernItemImport){mesh,materials,surfaces[variant],
        mesh->indices,3,(unsigned)count};
    return &assets[variant];
fail:
    memset(mesh,0,sizeof(*mesh));
    return NULL;
}
