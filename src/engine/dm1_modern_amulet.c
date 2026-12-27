/* DM1 G514 Jewel Symal and Illumulet. Both use the same floor graphic.
 * Reuse the CSB F31 chain and faceted gem, with DM1 metal and ruby finishes. */
#include "dm1_modern_item_mesh.h"
#include "csb_v22_amulet.h"
#include <math.h>
#include <string.h>

static const DM1ModernCreatureMaterial finishes[2]={
    {{0.55f,0.36f,0.095f},0.34f,0.86f,{0}},
    {{0.48f,0.018f,0.009f},0.18f,0.25f,{0.002f,0,0}}
};
static DM1ModernCreatureMesh mesh;
static DM1ModernCreatureSurface surfaces[DM1_MODERN_CREATURE_MAX_VERTICES];
static DM1ModernItemImport asset={&mesh,finishes,surfaces,mesh.indices,2,0};

static int point(const float *p,unsigned mat)
{
    const float unit=0.9f/82.0f,sx=1.8f/(31.0f*unit),sy=1.8f/(2.5f*unit);
    float x=p[0]*sx,y=p[1]*sy,z=p[2]*sx;
    float nx=p[5]/sx,ny=p[6]/sy,nz=p[7]/sx;
    float inv=1.0f/sqrtf(nx*nx+ny*ny+nz*nz);
    if(mat>=2||!isfinite(inv))return -1;
    nx*=inv;ny*=inv;nz*=inv;
    for(unsigned i=0;i<mesh.vertexCount;i++){
        const DM1ModernCreatureVertex *v=&mesh.vertices[i];
        if(v->material==mat&&fabsf(v->x-x)<0.00001f&&fabsf(v->y-y)<0.00001f&&
           fabsf(v->z-z)<0.00001f&&fabsf(v->nx-nx)<0.00001f&&
           fabsf(v->ny-ny)<0.00001f&&fabsf(v->nz-nz)<0.00001f)return (int)i;
    }
    if(mesh.vertexCount>=DM1_MODERN_CREATURE_MAX_VERTICES)return -1;
    unsigned i=mesh.vertexCount++;
    const DM1ModernCreatureMaterial *m=&finishes[mat];
    mesh.vertices[i]=(DM1ModernCreatureVertex){x,y,z,nx,ny,nz,p[3],p[4],m->roughness,(uint8_t)mat};
    surfaces[i]=(DM1ModernCreatureSurface){p[3],p[4],m->roughness,m->metallic,
        {m->baseColor[0],m->baseColor[1],m->baseColor[2]},{nx,ny,nz}};
    return (int)i;
}

const DM1ModernItemImport *dm1_modern_amulet_import(void)
{
    enum { RAW_POINTS=24*8*4*6+912 };
    static float raw[RAW_POINTS*8];
    int count=0;
    if(mesh.indexCount)return &asset;
    if(!csb_v22_amulet_build(raw,RAW_POINTS*8u,&count)||count!=RAW_POINTS||
       count>DM1_MODERN_CREATURE_MAX_INDICES)return NULL;
    for(int i=0;i<count;i++){
        const float *p=raw+i*8;
        unsigned source=(unsigned)(p[3]*4.0f);
        if(source!=1u&&source!=3u)goto fail;
        int index=point(p,source==3u?1u:0u);
        if(index<0)goto fail;
        mesh.indices[mesh.indexCount++]=(uint16_t)index;
    }
    asset.surfaceCount=mesh.vertexCount;
    return &asset;
fail:
    memset(&mesh,0,sizeof(mesh));
    return NULL;
}
