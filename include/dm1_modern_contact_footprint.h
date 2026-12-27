#ifndef DM1_MODERN_CONTACT_FOOTPRINT_H
#define DM1_MODERN_CONTACT_FOOTPRINT_H

#include "dm1_modern_creature_transform.h"
#include "dm1_modern_item_mesh.h"

/* The built-in stone normal is a shading perturbation on a flat
 * floor. It cannot turn a joint into a wall. Only grounded casters
 * can independently verify the floor plane at the receiving pixel. */
static inline int dm1_contact_stone_floor(const Dm1ModernScene *s)
{
    return s->sourceSmoothSurfaces && s->floorMaterialId==1 &&
        s->proceduralNormal[1] && s->materials[1].normal.rgba8==s->proceduralNormal[1];
}

/* Keep the broad shadow centered on the whole stance. The narrower
 * contacts can follow two distinct soles on the same posed mesh. */
typedef struct Dm1ContactBounds {
    float minX,maxX,minZ,maxZ;
} Dm1ContactBounds;

static inline void dm1_contact_include(Dm1ContactBounds *b,float x,float z)
{
    b->minX=fminf(b->minX,x);b->maxX=fmaxf(b->maxX,x);
    b->minZ=fminf(b->minZ,z);b->maxZ=fmaxf(b->maxZ,z);
}

static inline void dm1_contact_project(const Dm1ModernPrimitive *p,
    const Dm1ModernCamera *camera,unsigned facing,float scale,float projection,
    const Dm1ContactBounds *b,float ground[4])
{
    static const float fx[4]={0,1,0,-1},fz[4]={-1,0,1,0};
    float x=(b->minX+b->maxX)*0.5f*scale,z=(b->minZ+b->maxZ)*0.5f*scale;
    if(p->sourceItemMesh && p->sourceItemMirror && !p->sourceItemGreavesFloor)x=-x;
    /* Reflect the center in mesh space before facing and camera projection.
     * The widths of the axis-aligned leg bounds stay unchanged. */
    if(!p->sourceItemMesh && dm1_creature_mirrors_oitu_profile(p))x=-x;
    float rx=fmaxf(0.035f,fminf(0.75f,(b->maxX-b->minX)*0.70f*scale));
    float rz=fmaxf(0.035f,fminf(0.75f,(b->maxZ-b->minZ)*0.70f*scale));
    ground[0]=p->x+fz[facing]*x+fx[facing]*z;
    ground[1]=p->z-fx[facing]*x+fz[facing]*z;
    ground[0]=camera->x+(ground[0]-camera->x)*projection;
    ground[1]=camera->z+(ground[1]-camera->z)*projection;
    ground[2]=fminf(0.75f,((facing&1u)?rz:rx)*projection);
    ground[3]=fminf(0.75f,((facing&1u)?rx:rz)*projection);
}

/* contacts holds two (center X, center Z, radius X, radius Z) ellipses
 * in world space. A zero radius marks an unused entry in both renderers. */
static inline int dm1_contact_ground_footprints(const Dm1ModernPrimitive *p,
    const Dm1ModernCamera *camera,float ground[4],float contacts[8])
{
    const DM1ModernCreatureMesh *mesh=NULL;
    float scale,minY=1.0e30f;
    const Dm1ContactBounds empty={1.0e30f,-1.0e30f,1.0e30f,-1.0e30f};
    Dm1ContactBounds stance=empty,feet[2]={empty,empty};
    unsigned facing;
    for(int i=0;i<4;i++)ground[i]=0.0f;
    if(contacts)for(int i=0;i<8;i++)contacts[i]=0.0f;
    if(!p||!camera||!isfinite(p->height)||!isfinite(p->width)||p->height<=0.0f||
       p->width<=0.0f)return 0;
    if(p->sourceItemMesh){
        const DM1ModernCreatureImport *item=dm1_modern_item_pose(p);
        if(!item||p->sourceItemFacing>3u)return 0;
        mesh=item->rest;facing=p->sourceItemFacing;
        scale=dm1_creature_horizontal_scale(mesh,p->width);
    }else if(p->sourceCreatureMesh){
        if(p->sourceCreatureFacing>3u||
           (p->sourceCreatureType==19&&p->sourceMaterializerCoreOnly))return 0;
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
    /* The Mummy, skeleton, Trolin and Demon have separate soles on
     * opposite sides of local X throughout rest and attack poses. */
    int type=p->sourceCreatureType;
    int split=contacts && p->sourceCreatureMesh && !p->sourceItemMesh &&
        (type==10 || type==12 || type==16 || type==22);
    for(unsigned i=0;i<mesh->vertexCount;i++){
        const DM1ModernCreatureVertex *v=mesh->vertices+i;
        if(v->y>minY+0.18f)continue;
        float x=v->x,z=v->z;
        if(p->sourceItemMesh&&p->sourceItemGreavesFloor)dm1_greaves_floor_yaw(p,&x,&z);
        dm1_contact_include(&stance,x,z);
        if(split)dm1_contact_include(&feet[x>=0.0f],x,z);
    }
    if(stance.minX>stance.maxX || stance.minZ>stance.maxZ)return 0;
    dm1_contact_project(p,camera,facing,scale,projection,&stance,ground);
    if(!isfinite(ground[0])||!isfinite(ground[1]))return 0;
    if(split && feet[0].minX<feet[0].maxX && feet[1].minX<feet[1].maxX &&
       feet[0].maxX<0.0f && feet[1].minX>0.0f){
        for(int i=0;i<2;i++)
            dm1_contact_project(p,camera,facing,scale,projection,feet+i,contacts+i*4);
    }else if(contacts){
        for(int i=0;i<4;i++)contacts[i]=ground[i];
    }
    return 1;
}

static inline int dm1_contact_ground_footprint(const Dm1ModernPrimitive *p,
    const Dm1ModernCamera *camera,float ground[4])
{
    return dm1_contact_ground_footprints(p,camera,ground,NULL);
}
#endif
