#ifndef DM1_MODERN_CONTACT_FOOTPRINT_H
#define DM1_MODERN_CONTACT_FOOTPRINT_H

#include "dm1_modern_creature_transform.h"
#include "dm1_modern_item_mesh.h"

/* Derive a soft ground footprint from the lowest posed vertices. The same
 * world-space ellipse is used by the CPU and GL contact passes. */
static inline int dm1_contact_ground_footprint(const Dm1ModernPrimitive *p,
    const Dm1ModernCamera *camera,float ground[4])
{
    const DM1ModernCreatureMesh *mesh=NULL;
    float scale,minY=1.0e30f,minX=1.0e30f,maxX=-1.0e30f;
    float minZ=1.0e30f,maxZ=-1.0e30f;
    unsigned facing;
    for(int i=0;i<4;i++)ground[i]=0.0f;
    if(!p||!camera||!isfinite(p->height)||!isfinite(p->width)||p->height<=0.0f||
       p->width<=0.0f)return 0;
    if(p->sourceItemMesh){
        const DM1ModernCreatureImport *item=dm1_modern_item_pose(p);
        if(!item||p->sourceItemFacing>3u)return 0;
        mesh=item->rest;facing=p->sourceItemFacing;
        scale=dm1_creature_horizontal_scale(mesh,p->width);
    }else if(p->sourceCreatureMesh){
        if(p->sourceCreatureFacing>3u)return 0;
        mesh=dm1_creature_cached_mesh(p->sourceCreatureType,p->creaturePhase,
                                      p->creatureAttack);
        if(!mesh)return 0;
        facing=p->sourceCreatureFacing;
        scale=dm1_creature_pose_horizontal_scale(mesh,p->width,p->height,
                                                p->sourceCreatureType);
    }else return 0;
    if(!mesh||!isfinite(scale)||scale<=0.0f)return 0;
    for(unsigned i=0;i<mesh->vertexCount;i++)minY=fminf(minY,mesh->vertices[i].y);
    /* PC34 rectangles fit the authored mesh in screen space, so its
     * transformed sole need not land on the world floor. Project that
     * sole along the camera ray onto the floor to keep contact visible
     * beneath the rendered feet. Reject horizon crossings and large
     * corrections, which cannot establish a reliable floor contact. */
    float bottom=p->y+(minY/1.8f-0.5f)*p->height;
    if(!isfinite(bottom)||bottom>=-0.125f||bottom< -0.75f)return 0;
    float projection=-0.5f/bottom;
    for(unsigned i=0;i<mesh->vertexCount;i++){
        const DM1ModernCreatureVertex *v=mesh->vertices+i;
        if(v->y>minY+0.18f)continue;
        float x=v->x,z=v->z;
        if(p->sourceItemMesh&&p->sourceItemGreavesFloor)dm1_greaves_floor_yaw(p,&x,&z);
        minX=fminf(minX,x);maxX=fmaxf(maxX,x);
        minZ=fminf(minZ,z);maxZ=fmaxf(maxZ,z);
    }
    if(minX>maxX||minZ>maxZ)return 0;
    static const float fx[4]={0,1,0,-1},fz[4]={-1,0,1,0};
    float x=(minX+maxX)*0.5f*scale,z=(minZ+maxZ)*0.5f*scale;
    if(p->sourceItemMesh && p->sourceItemMirror && !p->sourceItemGreavesFloor)x=-x;
    float rx=fmaxf(0.035f,fminf(0.75f,(maxX-minX)*0.70f*scale));
    float rz=fmaxf(0.035f,fminf(0.75f,(maxZ-minZ)*0.70f*scale));
    ground[0]=p->x+fz[facing]*x+fx[facing]*z;
    ground[1]=p->z-fx[facing]*x+fz[facing]*z;
    ground[0]=camera->x+(ground[0]-camera->x)*projection;
    ground[1]=camera->z+(ground[1]-camera->z)*projection;
    ground[2]=fminf(0.75f,((facing&1u)?rz:rx)*projection);
    ground[3]=fminf(0.75f,((facing&1u)?rx:rz)*projection);
    if(!isfinite(ground[0])||!isfinite(ground[1]))return 0;
    return 1;
}
#endif
