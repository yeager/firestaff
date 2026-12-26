#include "dm1_modern_mummy_mesh.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(void)
{
    DM1ModernMummyMesh *a=calloc(1,sizeof(*a)),*b=calloc(1,sizeof(*b));
    unsigned materials[3]={0};
    float minX=10,minY=10,minZ=10,maxX=-10,maxY=-10,maxZ=-10;
    int ok=a&&b&&dm1_modern_mummy_mesh_build(a)&&
        dm1_modern_mummy_mesh_build(b);
    if(!ok||a->vertexCount<1000u||a->indexCount<3000u||
       a->vertexCount>DM1_MODERN_MUMMY_MAX_VERTICES||
       a->indexCount>DM1_MODERN_MUMMY_MAX_INDICES||
       a->indexCount%3u||a->vertexCount!=b->vertexCount||
       a->indexCount!=b->indexCount||
       memcmp(a->vertices,b->vertices,a->vertexCount*sizeof(a->vertices[0]))||
       memcmp(a->indices,b->indices,a->indexCount*sizeof(a->indices[0])))ok=0;
    if(ok)for(unsigned i=0;i<a->vertexCount;i++) {
        const DM1ModernMummyVertex *v=&a->vertices[i];
        float length=v->nx*v->nx+v->ny*v->ny+v->nz*v->nz;
        if(!isfinite(v->x)||!isfinite(v->y)||!isfinite(v->z)||
           !isfinite(length)||fabsf(length-1.0f)>0.001f||
           !isfinite(v->u)||!isfinite(v->v)||
           !isfinite(v->roughness)||v->roughness<0.0f||
           v->roughness>1.0f||v->material>DM1_MODERN_MUMMY_SHADOW) {
            ok=0;break;
        }
        materials[v->material]++;
        if(v->x<minX)minX=v->x;
        if(v->x>maxX)maxX=v->x;
        if(v->y<minY)minY=v->y;
        if(v->y>maxY)maxY=v->y;
        if(v->z<minZ)minZ=v->z;
        if(v->z>maxZ)maxZ=v->z;
    }
    if(ok)for(unsigned i=0;i<a->indexCount;i+=3) {
        unsigned ia=a->indices[i],ib=a->indices[i+1],ic=a->indices[i+2];
        const DM1ModernMummyVertex *p,*q,*r;
        float ux,uy,uz,vx,vy,vz,facing;
        if(ia>=a->vertexCount||ib>=a->vertexCount||ic>=a->vertexCount||
           ia==ib||ib==ic||ia==ic){ok=0;break;}
        p=&a->vertices[ia];q=&a->vertices[ib];r=&a->vertices[ic];
        ux=q->x-p->x;uy=q->y-p->y;uz=q->z-p->z;
        vx=r->x-p->x;vy=r->y-p->y;vz=r->z-p->z;
        facing=(uy*vz-uz*vy)*(p->nx+q->nx+r->nx)+
            (uz*vx-ux*vz)*(p->ny+q->ny+r->ny)+
            (ux*vy-uy*vx)*(p->nz+q->nz+r->nz);
        if(!isfinite(facing)||facing<=0.00000001f){ok=0;break;}
    }
    if(!materials[0]||!materials[1]||!materials[2]||
       minX < -0.55f||maxX > 0.55f||minY < -0.001f||maxY > 1.81f||
       minZ < -0.35f||maxZ > 0.35f)ok=0;
    printf("mummy vertices=%u triangles=%u materials=%u/%u/%u bounds=(%.3f %.3f %.3f)..(%.3f %.3f %.3f)\n",
        a?a->vertexCount:0u,a?a->indexCount/3u:0u,
        materials[0],materials[1],materials[2],
        minX,minY,minZ,maxX,maxY,maxZ);
    free(a);free(b);
    return ok?0:1;
}
