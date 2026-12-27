/* PC34 DUNGEON.C G0237:217-232 and DUNVIEW.C G0209:1423-1508.
 * The two floor aspects share a beveled bow, shaft and teeth. The
 * individual inventory silhouettes remain owned by OBJECT.C F0033. */
#include "dm1_modern_item_mesh.h"
#include "csb_v22_key.h"
#include <math.h>

static const DM1ModernCreatureMaterial finishes[2][2]={
    {{{0.64f,0.68f,0.72f},0.32f,0.82f,{0}},
     {{0.27f,0.30f,0.33f},0.48f,0.80f,{0}}},
    {{{0.94f,0.64f,0.09f},0.27f,0.87f,{0}},
     {{0.51f,0.24f,0.03f},0.42f,0.82f,{0}}}
};

const DM1ModernItemImport *dm1_modern_key_import_checked(unsigned subtype)
{
    enum { CAPACITY=1260 };
    static DM1ModernCreatureMesh mesh;
    static DM1ModernCreatureSurface surfaces[2][CAPACITY];
    static DM1ModernItemImport assets[2];
    if(subtype<9||subtype>24)return NULL;
    unsigned gold=subtype>=17;
    if(assets[gold].surfaceCount)return &assets[gold];
    if(!mesh.indexCount){
        float raw[CAPACITY*8u];
        int count=0;
        if(!csb_v22_key_build(raw,CAPACITY*8u,&count)||count!=CAPACITY||
           CAPACITY>DM1_MODERN_CREATURE_MAX_VERTICES||
           CAPACITY>DM1_MODERN_CREATURE_MAX_INDICES)return NULL;
        /* The bow is thicker than the shaft. Rotate the key until both
         * its lower bevel (-3.9,0) and shaft tip (6.7,0.2) touch down. */
        const float unit=82.0f/0.9f,t=0.2f/10.6f,c=1.0f/sqrtf(1+t*t);
        const float sy=1.8f/((1+3.8f*t)*c);
        for(int i=0;i<count;i++){
            const float *p=raw+8*i;
            float x=p[0]*unit,y=p[1]*unit,z=p[2]*unit;
            float nx=(p[5]+t*p[6])*c,ny=(p[6]-t*p[5])*c/sy,nz=p[7];
            float len=sqrtf(nx*nx+ny*ny+nz*nz);
            if(!(len>0)||!isfinite(len))return NULL;
            unsigned mat=p[3]>0.5f;
            mesh.vertices[i]=(DM1ModernCreatureVertex){
                ((x+0.6f)+t*(y-0.5f))*c,fmaxf(0,(y-t*(x+3.9f))*c*sy),z,
                nx/len,ny/len,nz/len,(x+7.9f)/14.6f,(z+2.1f)/4.2f,
                finishes[0][mat].roughness,(uint8_t)mat};
            mesh.indices[i]=(uint16_t)i;
        }
        mesh.vertexCount=mesh.indexCount=(unsigned)count;
    }
    for(unsigned i=0;i<mesh.vertexCount;i++){
        const DM1ModernCreatureVertex *v=mesh.vertices+i;
        const DM1ModernCreatureMaterial *m=&finishes[gold][v->material];
        surfaces[gold][i]=(DM1ModernCreatureSurface){v->u,v->v,m->roughness,m->metallic,
            {m->baseColor[0],m->baseColor[1],m->baseColor[2]},{v->nx,v->ny,v->nz}};
    }
    DM1ModernItemImport asset={&mesh,finishes[gold],surfaces[gold],mesh.indices,2,mesh.vertexCount};
    if(!dm1_modern_item_import_valid(&asset))return NULL;
    assets[gold]=asset;
    return &assets[gold];
}
