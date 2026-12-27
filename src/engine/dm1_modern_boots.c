/* PC34 footwear. Reuse the Bob-authored CSB geometry for the matching
 * G0209 silhouettes and retain separate DM1 leather and metal finishes. */
#include "dm1_modern_item_mesh.h"
#include "csb_v22_boots.h"
#include "csb_v22_upright_boots.h"
#include "csb_v22_leather_sandals.h"

#include <math.h>
#include <string.h>

enum { FOOTWEAR_VARIANTS=5, FOOTWEAR_SHAPES=3, RAW_POINTS=912*3 };
static const DM1ModernCreatureMaterial finishes[FOOTWEAR_VARIANTS][3]={
    {{{0.48f,0.22f,0.11f},0.76f,0,{0}},
     {{0.095f,0.044f,0.019f},0.86f,0,{0}},
     {{0.51f,0.30f,0.10f},0.39f,0.75f,{0}}},
    {{{0.34f,0.16f,0.055f},0.87f,0,{0}},
     {{0.15f,0.080f,0.032f},0.89f,0,{0}},
     {{0.49f,0.31f,0.12f},0.48f,0.64f,{0}}},
    {{{0.045f,0.32f,0.045f},0.67f,0,{0}},
     {{0.070f,0.095f,0.032f},0.81f,0,{0}},
     {{0.54f,0.37f,0.13f},0.36f,0.77f,{0}}},
    {{{0.65f,0.65f,0.62f},0.43f,0.28f,{0}},
     {{0.24f,0.21f,0.16f},0.69f,0.16f,{0}},
     {{0.66f,0.43f,0.13f},0.32f,0.83f,{0}}},
    {{{0.32f,0.14f,0.052f},0.72f,0,{0}},
     {{0.13f,0.065f,0.025f},0.86f,0,{0}},
     {{0.56f,0.35f,0.12f},0.40f,0.73f,{0}}}
};
static DM1ModernCreatureMesh meshes[FOOTWEAR_SHAPES];
static DM1ModernCreatureSurface surfaces[FOOTWEAR_VARIANTS][DM1_MODERN_CREATURE_MAX_VERTICES];
static DM1ModernItemImport assets[FOOTWEAR_VARIANTS];

/* Smooth adjoining leather faces while retaining the sharp sole and trim
 * edges. The CSB export contains face normals and duplicated corners. */
static void smooth_footwear(DM1ModernCreatureMesh *mesh,unsigned count)
{
    static float normals[RAW_POINTS][3];
    for(unsigned i=0;i<count;i++){
        const DM1ModernCreatureVertex *a=&mesh->vertices[i];
        float x=0,y=0,z=0;
        for(unsigned j=0;j<count;j++){
            const DM1ModernCreatureVertex *b=&mesh->vertices[j];
            float dot=a->nx*b->nx+a->ny*b->ny+a->nz*b->nz;
            if(a->material!=b->material || dot<0.72f ||
               fabsf(a->x-b->x)>0.000001f || fabsf(a->y-b->y)>0.000001f ||
               fabsf(a->z-b->z)>0.000001f)continue;
            x+=b->nx;y+=b->ny;z+=b->nz;
        }
        float len=sqrtf(x*x+y*y+z*z);
        if(len>0){normals[i][0]=x/len;normals[i][1]=y/len;normals[i][2]=z/len;}
        else {normals[i][0]=a->nx;normals[i][1]=a->ny;normals[i][2]=a->nz;}
    }
    for(unsigned i=0;i<count;i++){
        mesh->vertices[i].nx=normals[i][0];
        mesh->vertices[i].ny=normals[i][1];
        mesh->vertices[i].nz=normals[i][2];
    }
}

const DM1ModernItemImport *dm1_modern_boots_import(unsigned subtype)
{
    /* G507 leather, G528 suede, G556 elven, G580 speed, G554 sandals.
     * The raw subtype, not the translated object name, selects G0237. */
    unsigned variant,shape;
    switch(subtype){
    case 4: variant=0;shape=0;break;
    case 18: variant=1;shape=0;break;
    case 15: variant=2;shape=1;break;
    case 56: variant=3;shape=1;break;
    case 3: variant=4;shape=2;break;
    default:return NULL;
    }
    if(assets[variant].surfaceCount)return &assets[variant];
    DM1ModernCreatureMesh *mesh=&meshes[shape];
    if(!mesh->vertexCount){
        static float raw[RAW_POINTS*8];
        int count=0,ok=shape==0?csb_v22_boots_build(raw,RAW_POINTS*8u,&count):
            shape==1?csb_v22_upright_boots_build(raw,RAW_POINTS*8u,&count):
                     csb_v22_leather_sandals_build(raw,RAW_POINTS*8u,&count);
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
            /* The shared sandal export puts the sole before the straps. */
            if(shape==2 && mat<2)mat=1u-mat;
            float nx=p[5],ny=p[6]/sy,nz=p[7];
            float len=sqrtf(nx*nx+ny*ny+nz*nz);
            if(mat>=3||!(len>0)||!isfinite(len)){
                memset(mesh,0,sizeof(*mesh));return NULL;
            }
            mesh->vertices[i]=(DM1ModernCreatureVertex){
                p[0]-(xmin+xmax)*0.5f,(p[1]-lo)*sy,p[2]-(zmin+zmax)*0.5f,
                nx/len,ny/len,nz/len,p[3],p[4],0.7f,(uint8_t)mat};
            if(shape==2){
                /* The PC34 sandals lie diagonally. Turn the shared pair
                 * so the straps remain visible from the source viewpoint. */
                DM1ModernCreatureVertex *v=&mesh->vertices[i];
                float x=v->x,z=v->z,ax=v->nx,az=v->nz;
                v->x=0.8191520f*x-0.5735764f*z;
                v->z=0.5735764f*x+0.8191520f*z;
                v->nx=0.8191520f*ax-0.5735764f*az;
                v->nz=0.5735764f*ax+0.8191520f*az;
            }
            mesh->indices[i]=(uint16_t)i;
        }
        smooth_footwear(mesh,(unsigned)count);
        mesh->vertexCount=(unsigned)count;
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
