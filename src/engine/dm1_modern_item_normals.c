#include "dm1_modern_item_normals.h"

#include <math.h>

void dm1_modern_item_smooth_normals(DM1ModernCreatureMesh *mesh, float minDot)
{
    float normals[DM1_MODERN_CREATURE_MAX_VERTICES][3];
    if(!mesh || mesh->vertexCount>DM1_MODERN_CREATURE_MAX_VERTICES ||
       !isfinite(minDot) || minDot< -1.0f || minDot>1.0f)return;
    for(unsigned i=0;i<mesh->vertexCount;i++){
        const DM1ModernCreatureVertex *a=&mesh->vertices[i];
        float x=0,y=0,z=0;
        for(unsigned j=0;j<mesh->vertexCount;j++){
            const DM1ModernCreatureVertex *b=&mesh->vertices[j];
            if(a->material!=b->material || fabsf(a->x-b->x)>0.000001f ||
               fabsf(a->y-b->y)>0.000001f || fabsf(a->z-b->z)>0.000001f)continue;
            float dot=a->nx*b->nx+a->ny*b->ny+a->nz*b->nz;
            if(dot<minDot)continue;
            x+=b->nx;y+=b->ny;z+=b->nz;
        }
        float len=sqrtf(x*x+y*y+z*z);
        if(len>0 && isfinite(len)){
            normals[i][0]=x/len;normals[i][1]=y/len;normals[i][2]=z/len;
        }else{
            normals[i][0]=a->nx;normals[i][1]=a->ny;normals[i][2]=a->nz;
        }
    }
    for(unsigned i=0;i<mesh->vertexCount;i++){
        mesh->vertices[i].nx=normals[i][0];
        mesh->vertices[i].ny=normals[i][1];
        mesh->vertices[i].nz=normals[i][2];
    }
}
