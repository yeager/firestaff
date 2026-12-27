/* Bob exports in native pixel units. Center each XZ footprint and
 * normalize height for the common CPU and OpenGL item transform. */
#include "dm1_modern_item_mesh.h"
#include <math.h>
#include <string.h>

typedef struct { float p[3],n[3]; unsigned char mat; } BobItemPoint;
#include "dm1_modern_rabbit_foot_mesh.inc"
#include "dm1_modern_magnifier_mesh.inc"
#include "dm1_modern_leg_plate_mesh.inc"
#include "dm1_modern_elven_garment_mesh.inc"

#define COUNT(a) (sizeof(a)/sizeof((a)[0]))
static const DM1ModernItemImport *build_item(
    const BobItemPoint *vertices,unsigned points,const uint16_t *indices,unsigned count,
    const DM1ModernCreatureMaterial *finishes,unsigned materials,
    float dx,float dz,float height,
    DM1ModernCreatureMesh *mesh,DM1ModernCreatureSurface *surfaces,DM1ModernItemImport *asset)
{
    if(asset->rest)return asset;
    const float sy=1.8f/height;
    if(points>DM1_MODERN_CREATURE_MAX_VERTICES||
       count>DM1_MODERN_CREATURE_MAX_INDICES)return NULL;
    for(unsigned i=0;i<points;i++){
        const BobItemPoint *v=vertices+i;
        float nx=v->n[0],ny=v->n[1]/sy,nz=v->n[2];
        float len=sqrtf(nx*nx+ny*ny+nz*nz);
        if(v->mat>=materials||!(len>0.0f)||!isfinite(len))return NULL;
        nx/=len;ny/=len;nz/=len;
        const DM1ModernCreatureMaterial *m=finishes+v->mat;
        mesh->vertices[i]=(DM1ModernCreatureVertex){
            v->p[0]+dx,v->p[1]*sy,v->p[2]+dz,
            nx,ny,nz,0,0,m->roughness,v->mat};
        surfaces[i]=(DM1ModernCreatureSurface){0,0,m->roughness,m->metallic,
            {m->baseColor[0],m->baseColor[1],m->baseColor[2]},{nx,ny,nz}};
    }
    memcpy(mesh->indices,indices,count*sizeof(*indices));
    mesh->vertexCount=points;mesh->indexCount=count;
    DM1ModernItemImport candidate={mesh,finishes,surfaces,mesh->indices,materials,points};
    if(!dm1_modern_item_import_valid(&candidate))return NULL;
    *asset=candidate;
    return asset;
}

const DM1ModernItemImport *dm1_modern_rabbit_foot_import(void)
{
    static const DM1ModernCreatureMaterial finishes[2]={
        {{0.60f,0.59f,0.61f},0.93f,0.0f,{0}},
        {{0.22f,0.078f,0.012f},0.65f,0.0f,{0}}
    };
    static DM1ModernCreatureMesh mesh;
    static DM1ModernCreatureSurface surfaces[COUNT(rabbit_foot_vertices)];
    static DM1ModernItemImport asset;
    return build_item(rabbit_foot_vertices,COUNT(rabbit_foot_vertices),
        rabbit_foot_indices,COUNT(rabbit_foot_indices),finishes,COUNT(finishes),
        0.242513f,-0.317295f,3.193044f,&mesh,surfaces,&asset);
}

const DM1ModernItemImport *dm1_modern_magnifier_import(void)
{
    /* G577 shows a solid blue lens with a bright reflection. */
    static const DM1ModernCreatureMaterial finishes[2]={
        {{0.33f,0.36f,0.41f},0.23f,0.82f,{0}},
        {{0.004f,0.032f,0.34f},0.14f,0.12f,{0}}
    };
    static DM1ModernCreatureMesh mesh;
    static DM1ModernCreatureSurface surfaces[COUNT(magnifier_vertices)];
    static DM1ModernItemImport asset;
    if(asset.rest)return &asset;
    if(!build_item(magnifier_vertices,COUNT(magnifier_vertices),
        magnifier_indices,COUNT(magnifier_indices),finishes,COUNT(finishes),
        -0.082597f,-0.247207f,3.15f,&mesh,surfaces,&asset))return NULL;
    /* The three cyan pixels on the native lens slope up to the right.
     * Tint the surface itself so the streak mirrors with the handle. */
    for(unsigned i=0;i<mesh.vertexCount;i++){
        const BobItemPoint *v=magnifier_vertices+i;
        if(!v->mat||v->n[1]<=0.0f)continue;
        float offset=v->p[0]+0.55f*v->p[2]-2.65f;
        float weight=fmaxf(0.0f,1.0f-fabsf(offset)/1.20f);
        surfaces[i].baseColor[1]+=0.70f*weight;
        surfaces[i].baseColor[2]+=0.44f*weight;
    }
    return &asset;
}

const DM1ModernItemImport *dm1_modern_leg_plate_import(void)
{
    static const DM1ModernCreatureMaterial finishes[2]={
        {{0.43f,0.44f,0.47f},0.33f,0.82f,{0}},
        {{0.051f,0.014f,0.003f},0.78f,0.0f,{0}}
    };
    static DM1ModernCreatureMesh mesh;
    static DM1ModernCreatureSurface surfaces[COUNT(leg_plate_vertices)];
    static DM1ModernItemImport asset;
    return build_item(leg_plate_vertices,COUNT(leg_plate_vertices),
        leg_plate_indices,COUNT(leg_plate_indices),finishes,COUNT(finishes),
        -0.517125f,-1.401453f,22.939794f,&mesh,surfaces,&asset);
}

const DM1ModernItemImport *dm1_modern_elven_garment_import(void)
{
    /* G506 uses green indices 6/7, dark binding, yellow thread and red studs. */
    static const DM1ModernCreatureMaterial finishes[]={
        {{0.006f,0.31f,0.005f},0.88f,0.0f,{0}},
        {{0.046f,0.035f,0.019f},0.89f,0.0f,{0}},
        {{0.95f,0.73f,0.009f},0.68f,0.0f,{0}},
        {{0.58f,0.009f,0.003f},0.40f,0.15f,{0}}
    };
    static DM1ModernCreatureMesh mesh;
    static DM1ModernCreatureSurface surfaces[COUNT(elven_garment_vertices)];
    static DM1ModernItemImport asset;
    if(asset.rest)return &asset;
    if(!build_item(elven_garment_vertices,COUNT(elven_garment_vertices),
        elven_garment_indices,COUNT(elven_garment_indices),finishes,COUNT(finishes),
        -0.083043f,-1.5f,6.784453f,&mesh,surfaces,&asset))return NULL;
    for(unsigned i=0;i<mesh.vertexCount;i++){
        DM1ModernCreatureVertex *v=mesh.vertices+i;
        surfaces[i].u=v->u=0.5f+v->x/64.0f;
        surfaces[i].v=v->v=0.5f+v->z/25.0f;
        if(!v->material)surfaces[i].baseColor[1]+=0.12f*(v->y-0.8f);
    }
    return &asset;
}
