/* PC34 footwear. Reuse the Bob-authored CSB geometry for the matching
 * G0209 silhouettes and retain separate DM1 leather and metal finishes. */
#include "dm1_modern_item_mesh.h"
#include "dm1_modern_item_normals.h"
#include "csb_v22_upright_boots.h"

#include <math.h>
#include <string.h>

enum { FOOTWEAR_VARIANTS=2, RAW_POINTS=912*3 };
static const DM1ModernCreatureMaterial finishes[FOOTWEAR_VARIANTS][3]={
    {{{0.045f,0.32f,0.045f},0.67f,0,{0}},
     {{0.070f,0.095f,0.032f},0.81f,0,{0}},
     {{0.54f,0.37f,0.13f},0.36f,0.77f,{0}}},
    {{{0.65f,0.65f,0.62f},0.43f,0.28f,{0}},
     {{0.24f,0.21f,0.16f},0.69f,0.16f,{0}},
     {{0.66f,0.43f,0.13f},0.32f,0.83f,{0}}},
};
static DM1ModernCreatureMesh upright;
static DM1ModernCreatureSurface surfaces[FOOTWEAR_VARIANTS][DM1_MODERN_CREATURE_MAX_VERTICES];
static DM1ModernItemImport assets[FOOTWEAR_VARIANTS];

const DM1ModernItemImport *dm1_modern_display_sandals_import(void);
const DM1ModernItemImport *dm1_modern_tall_boots_import(unsigned subtype);

const DM1ModernItemImport *dm1_modern_boots_import(unsigned subtype)
{
    /* G507 leather, G528 suede, G556 elven, G580 speed, G554 sandals.
     * The raw subtype, not the translated object name, selects G0237. */
    unsigned variant;
    switch(subtype){
    case 4: case 18: return dm1_modern_tall_boots_import(subtype);
    case 15: variant=0;break;
    case 56: variant=1;break;
    case 3: return dm1_modern_display_sandals_import();
    default:return NULL;
    }
    if(assets[variant].surfaceCount)return &assets[variant];
    DM1ModernCreatureMesh *mesh=&upright;
    if(!mesh->vertexCount){
        static float raw[RAW_POINTS*8];
        int count=0,ok=csb_v22_upright_boots_build(raw,RAW_POINTS*8u,&count);
        if(!ok||count<=0||count>(int)DM1_MODERN_CREATURE_MAX_VERTICES||
           count>(int)DM1_MODERN_CREATURE_MAX_INDICES||count%3)return NULL;
        float lo=raw[1],hi=raw[1],xmin=raw[0],xmax=raw[0],zmin=raw[2],zmax=raw[2];
        for(int i=0;i<count;i++){
            const float *p=raw+i*8;
            lo=fminf(lo,p[1]);hi=fmaxf(hi,p[1]);
            xmin=fminf(xmin,p[0]);xmax=fmaxf(xmax,p[0]);
            zmin=fminf(zmin,p[2]);zmax=fmaxf(zmax,p[2]);
        }
        if(!(hi>lo))return NULL;
        float sy=1.8f/(hi-lo);
        for(int i=0;i<count;i++){
            const float *p=raw+i*8;
            unsigned mat=(unsigned)(p[3]*4.0f);
            float nx=p[5],ny=p[6]/sy,nz=p[7];
            float len=sqrtf(nx*nx+ny*ny+nz*nz);
            if(mat>=3||!(len>0)||!isfinite(len)){
                memset(mesh,0,sizeof(*mesh));return NULL;
            }
            mesh->vertices[i]=(DM1ModernCreatureVertex){
                p[0]-(xmin+xmax)*0.5f,(p[1]-lo)*sy,p[2]-(zmin+zmax)*0.5f,
                nx/len,ny/len,nz/len,p[3],p[4],0.7f,(uint8_t)mat};
            mesh->indices[i]=(uint16_t)i;
        }
        mesh->vertexCount=(unsigned)count;
        dm1_modern_item_smooth_normals(mesh,0.72f);
        mesh->indexCount=(unsigned)count;
    }
    for(unsigned i=0;i<mesh->vertexCount;i++){
        const DM1ModernCreatureVertex *v=&mesh->vertices[i];
        const DM1ModernCreatureMaterial *m=&finishes[variant][v->material];
        surfaces[variant][i]=(DM1ModernCreatureSurface){v->u,v->v,m->roughness,m->metallic,
            {m->baseColor[0],m->baseColor[1],m->baseColor[2]},{v->nx,v->ny,v->nz}};
    }
    assets[variant]=(DM1ModernItemImport){mesh,finishes[variant],surfaces[variant],
        mesh->indices,3,mesh->vertexCount};
    return &assets[variant];
}
