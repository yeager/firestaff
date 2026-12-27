/* G508 is shared by PC34 C06 armour subtypes 25, 26, 27 and 36.
 * G551 uses the hinged visor and neck guard from the CSB model.
 * G509 has a wooden body, a metal rim and a raised grip.
 * DUNVIEW.C G0209 and DUNGEON.C G0237 own the source selection. */
#include "dm1_modern_item_mesh.h"
#include "csb_v22_iron_helmet.h"
#include "csb_v22_closed_helmet.h"
#include "csb_v22_wooden_shield.h"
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

static const DM1ModernCreatureMaterial shieldFinishes[3]={
    {{0.23f,0.076f,0.018f},0.78f,0.0f,{0}},
    {{0.39f,0.40f,0.42f},0.36f,0.85f,{0}},
    {{0.14f,0.14f,0.15f},0.48f,0.80f,{0}}
};

enum ArmourModel { IRON_HELMET, CLOSED_HELMET, WOODEN_SHIELD, ROUND_SHIELD, MODEL_COUNT };

/* All three Bob exports store the material in the U atlas quarter. */
static const DM1ModernItemImport *armour_import(enum ArmourModel variant)
{
    static DM1ModernCreatureMesh meshes[MODEL_COUNT];
    static DM1ModernCreatureSurface surfaces[MODEL_COUNT][DM1_MODERN_CREATURE_MAX_VERTICES];
    static DM1ModernItemImport assets[MODEL_COUNT];
    static float raw[DM1_MODERN_CREATURE_MAX_VERTICES*8u];
    static const DM1ModernCreatureMaterial *const finishesByModel[]={
        finishes,closedFinishes,shieldFinishes,shieldFinishes
    };
    static int (*const builders[])(float *,size_t,int *)={
        csb_v22_iron_helmet_build,csb_v22_closed_helmet_build,
        csb_v22_wooden_shield_build,csb_v22_wooden_shield_build
    };
    DM1ModernCreatureMesh *mesh=&meshes[variant];
    const DM1ModernCreatureMaterial *materials=finishesByModel[variant];
    int count=0;
    float low=INFINITY,high=-INFINITY;
    if(mesh->indexCount)return &assets[variant];
    if(!builders[variant](raw,sizeof(raw)/sizeof(raw[0]),&count) ||
       count<=0 || count>(int)DM1_MODERN_CREATURE_MAX_VERTICES ||
       count>(int)DM1_MODERN_CREATURE_MAX_INDICES || count%3)return NULL;
    for(int i=0;i<count;i++){
        low=fminf(low,raw[8*i+1]);high=fmaxf(high,raw[8*i+1]);
    }
    if(!isfinite(low)||!isfinite(high)||high<=low)return NULL;
    /* Match prepare_wooden_shield in csb_v22_gl_viewport.c:505-520
     * using the PC34 G553 and G509 dimensions. Transform normals
     * by the inverse scale before smoothing coincident corners. */
    float sx=variant==ROUND_SHIELD?57.0f/70.0f:1.0f;
    float sz=variant==ROUND_SHIELD?23.0f/20.0f:1.0f;
    float sy=1.8f/(high-low);
    for(int i=0;i<count;i++){
        const float *p=raw+8*i;
        unsigned mat=(unsigned)(p[3]*4.0f);
        float nx=p[5]/sx,ny=p[6]/sy,nz=p[7]/sz;
        float inv=1.0f/sqrtf(nx*nx+ny*ny+nz*nz);
        if(mat>=3 || !isfinite(inv))goto fail;
        nx*=inv;ny*=inv;nz*=inv;
        const DM1ModernCreatureMaterial *m=&materials[mat];
        mesh->vertices[i]=(DM1ModernCreatureVertex){
            p[0]*sx,(p[1]-low)*sy,p[2]*sz,nx,ny,nz,p[3],p[4],m->roughness,(uint8_t)mat};
        mesh->indices[i]=(uint16_t)i;
    }
    mesh->vertexCount=mesh->indexCount=(unsigned)count;
    if(variant!=IRON_HELMET)dm1_modern_item_smooth_normals(mesh,0.80f);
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

const DM1ModernItemImport *dm1_modern_helmet_import(int closed)
{
    return armour_import(closed?CLOSED_HELMET:IRON_HELMET);
}

const DM1ModernItemImport *dm1_modern_shield_import(int roundShield)
{
    return armour_import(roundShield?ROUND_SHIELD:WOODEN_SHIELD);
}
