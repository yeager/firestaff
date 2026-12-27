/* ReDMCSB DUNGEON.C G0237:173-174 selects aspect 53 for both crowns.
 * G0237:207 selects aspect 84 for the golden halter.
 * Preserve the shared Bob model's gold, trim and faceted settings.
 * PC34 G552 shows blue and cyan highlights on the foreground jewel. */
#include "dm1_modern_item_mesh.h"
#include "csb_v22_jeweled_crown.h"
#include "csb_v22_golden_halter.h"
#include <math.h>
#include <stdlib.h>

static const DM1ModernCreatureMaterial finishes[]={
    {{0.56f,0.36f,0.069f},0.32f,0.80f,{0}},
    {{0.76f,0.51f,0.141f},0.24f,0.85f,{0}},
    {{0.58f,0.020f,0.009f},0.15f,0.0f,{0}},
    {{0.01f,0.29f,0.85f},0.14f,0.0f,{0}}
};

/* Both exports exceed the 4096 position limit when expanded. Keep
 * independent corner attributes so all facets survive indexing. */
enum { CAPACITY=6144 };
typedef struct {
    DM1ModernCreatureMesh mesh;
    DM1ModernCreatureSurface surfaces[CAPACITY];
    uint16_t corners[CAPACITY];
    DM1ModernItemImport asset;
} Jewelry;

static const DM1ModernItemImport *jewelry_import(int halter)
{
    static Jewelry crown,chain;
    Jewelry *item=halter?&chain:&crown;
    DM1ModernCreatureMesh *mesh=&item->mesh;
    int (*build)(float *,size_t,int *)=halter?csb_v22_golden_halter_build:
                                              csb_v22_jeweled_crown_build;
    int count=0;
    float low=INFINITY,high=-INFINITY;
    float left=INFINITY,right=-INFINITY;
    if(item->asset.surfaceCount)return &item->asset;
    float *raw=malloc(CAPACITY*8u*sizeof(float));
    if(!raw)return NULL;
    if(!build(raw,CAPACITY*8u,&count)||
       count<=0||count>CAPACITY||count>(int)DM1_MODERN_CREATURE_MAX_INDICES||
       count%3)goto fail;
    for(int i=0;i<count;i++){
        left=fminf(left,raw[8*i]);
        right=fmaxf(right,raw[8*i]);
        low=fminf(low,raw[8*i+1]);
        high=fmaxf(high,raw[8*i+1]);
    }
    if(!isfinite(low)||!isfinite(high)||high<=low)goto fail;
    /* Center the asymmetric halter before fitting its horizontal span. */
    float center=halter?0.5f*(left+right):0.0f;
    float sy=1.8f/(high-low);
    for(int i=0;i<count;i++){
        const float *p=raw+8*i;
        if(!(p[3]>=0&&p[3]<0.75f))goto fail;
        unsigned mat=(unsigned)(p[3]*4.0f);
        /* The two front settings lie entirely in the positive Z half. */
        if(!halter&&mat==2&&p[2]>0.04f)mat=3;
        const DM1ModernCreatureMaterial *m=&finishes[mat];
        float x=p[0]-center,y=(p[1]-low)*sy,nx=p[5],ny=p[6]/sy,nz=p[7];
        float len=sqrtf(nx*nx+ny*ny+nz*nz);
        if(!(len>0)||!isfinite(len))goto fail;
        nx/=len;ny/=len;nz/=len;
        unsigned j=0;
        for(;j<mesh->vertexCount;j++){
            const DM1ModernCreatureVertex *v=mesh->vertices+j;
            if(v->x==x&&v->y==y&&v->z==p[2]&&v->material==mat)break;
        }
        if(j==mesh->vertexCount){
            if(j>=DM1_MODERN_CREATURE_MAX_VERTICES)goto fail;
            mesh->vertices[mesh->vertexCount++]=(DM1ModernCreatureVertex){
                x,y,p[2],nx,ny,nz,p[3],p[4],m->roughness,(uint8_t)mat};
        }
        mesh->indices[i]=(uint16_t)j;
        item->corners[i]=(uint16_t)i;
        item->surfaces[i]=(DM1ModernCreatureSurface){p[3],p[4],m->roughness,m->metallic,
            {m->baseColor[0],m->baseColor[1],m->baseColor[2]},{nx,ny,nz}};
    }
    free(raw);
    mesh->indexCount=(unsigned)count;
    item->asset=(DM1ModernItemImport){mesh,finishes,item->surfaces,item->corners,
        halter?3u:4u,(unsigned)count};
    return &item->asset;
fail:
    free(raw);
    mesh->vertexCount=0;
    return NULL;
}

const DM1ModernItemImport *dm1_modern_jeweled_crown_import(void)
{
    return jewelry_import(0);
}

const DM1ModernItemImport *dm1_modern_golden_halter_import(void)
{
    return jewelry_import(1);
}
