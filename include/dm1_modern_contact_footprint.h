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
    if(!p->sourceItemMesh && dm1_creature_mirrors_stance(p))x=-x;
    float rx=fmaxf(0.035f,fminf(0.75f,(b->maxX-b->minX)*0.70f*scale));
    float rz=fmaxf(0.035f,fminf(0.75f,(b->maxZ-b->minZ)*0.70f*scale));
    ground[0]=p->x+fz[facing]*x+fx[facing]*z;
    ground[1]=p->z-fx[facing]*x+fz[facing]*z;
    ground[0]=camera->x+(ground[0]-camera->x)*projection;
    ground[1]=camera->z+(ground[1]-camera->z)*projection;
    ground[2]=fminf(0.75f,((facing&1u)?rz:rx)*projection);
    ground[3]=fminf(0.75f,((facing&1u)?rx:rz)*projection);
}

/* Scanned items are pitched towards the viewer to match their floor graphics.
 * Follow the camera ray through each low point of the drawn mesh to the
 * floor, so the shadow meets the drawn edge. Boots are two equal halves of
 * the vertex list and get a contact each. */
static inline int dm1_contact_scanned_item(const Dm1ModernPrimitive *p,
    const Dm1ModernCamera *camera,const DM1ModernCreatureMesh *mesh,
    float ground[4],float contacts[8])
{
    const Dm1ContactBounds empty={1.0e30f,-1.0e30f,1.0e30f,-1.0e30f};
    Dm1ContactBounds stance=empty,part[2]={empty,empty};
    float scale=dm1_creature_horizontal_scale(mesh,p->width);
    int pair=p->sourceItemType==THING_TYPE_ARMOUR&&(p->sourceItemSubtype==4||
        p->sourceItemSubtype==15||p->sourceItemSubtype==18||p->sourceItemSubtype==56);
    unsigned half=mesh->vertexCount/2u;
    if(!isfinite(scale)||scale<=0.0f)return 0;
    Dm1ModernPrimitive posed=*p;
    posed.sourceCreatureFacing=p->sourceItemFacing;
    float low[2]={0,0},pos[3],normal[3];
    for(int pass=0;pass<2;pass++){
        for(unsigned i=0;i<mesh->vertexCount;i++){
            if(mesh->vertices[i].y>0.25f)continue;
            int k=pair&&i>=half;
            dm1_creature_transform(&posed,mesh->vertices+i,scale,pos,normal);
            if(!pass){low[k]=fminf(low[k],pos[1]);continue;}
            /* Points drawn higher up lie behind the resting edge. */
            if(pos[1]>0.92f*low[k])continue;
            /* Bring the soft shadow slightly forward to show below the edge. */
            float reach=-0.45f/pos[1];
            float x=camera->x+(pos[0]-camera->x)*reach,z=camera->z+(pos[2]-camera->z)*reach;
            dm1_contact_include(&stance,x,z);
            dm1_contact_include(part+k,x,z);
        }
        /* Match the horizon and depth limits of the upright models. */
        for(int k=0;k<1+pair;k++)
            if(!isfinite(low[k])||low[k]>=-0.125f||low[k]< -0.75f)return 0;
    }
    for(int k=0;k<(contacts?3:1);k++){
        const Dm1ContactBounds *b=k?part+k-1:&stance;
        float *out=k?contacts+(k-1)*4:ground;
        if(b->minX>b->maxX)continue;
        out[0]=(b->minX+b->maxX)*0.5f;out[1]=(b->minZ+b->maxZ)*0.5f;
        out[2]=(b->maxX-b->minX)*0.95f;out[3]=(b->maxZ-b->minZ)*0.95f;
        /* A level edge still rests on a strip with some depth. */
        float least=0.55f*fmaxf(out[2],out[3]);
        for(int c=2;c<4;c++)out[c]=fmaxf(0.035f,fminf(0.75f,fmaxf(out[c],least)));
    }
    return stance.minX<=stance.maxX;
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
    if(!p||!camera||p->sourceWallRing||!isfinite(p->height)||!isfinite(p->width)||p->height<=0.0f||
       p->width<=0.0f)return 0;
    if(p->sourceItemMesh){
        const DM1ModernCreatureImport *item=dm1_modern_item_pose(p);
        if(!item||p->sourceItemFacing>3u)return 0;
        if(p->sourceItemDisplayTilt==DM1_MODERN_SCAN_FLOOR_TILT)
            return dm1_contact_scanned_item(p,camera,item->rest,ground,contacts);
        mesh=item->rest;facing=p->sourceItemFacing;
        scale=dm1_creature_horizontal_scale(mesh,p->width);
    }else if(p->sourceCreatureMesh){
        if(p->sourceCreatureFacing>3u||
           (p->sourceCreatureType==19&&p->sourceMaterializerForm))return 0;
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

/* G822, G819 and G823 end just below the horizon on PC34 G78. Their world
 * floor rays can land beyond the back wall. Project each posed sole
 * into the actual raster and require the complete receiving patch to
 * belong to restored, visible G78. Never project a broad shadow here. */
static inline int dm1_contact_mummy_floor(const Dm1ModernScene *s,
    const Dm1ModernCamera *camera,int width,int height,float contacts[8])
{
    if((s->sourceMummyFloor!=DM1_MUMMY_BEYOND_THRESHOLD &&
        !(s->sourceMummyFloor==DM1_MUMMY_BEHIND_GRATE && s->sourceFramePaint)) ||
       s->primitiveCount!=1 ||
       !s->sourceSurfaceOwner || s->sourceSurfaceOwnerStride!=224 ||
       !s->sourceSurfaceLuminance || !dm1_modern_source_floor_active(s) ||
       s->floorMaterialId!=1)return 0;
    const Dm1ModernPrimitive *p=s->primitives;
    const Dm1ModernTexture *mask=&p->sourceVisibility;
    int pixels=dm1_modern_source_pixel_scale(width,height);
    if(!pixels || !p->sourceCreatureMesh || p->sourceCreatureType!=10 ||
       p->sourceItemMesh || p->sourceCreatureFacing>3 || !mask->rgba8 ||
       mask->width!=224 || mask->height!=136 || mask->strideBytes!=224*4)return 0;
    const DM1ModernCreatureMesh *m=dm1_creature_cached_mesh(10,p->creaturePhase,
                                                         p->creatureAttack);
    if(!m)return 0;
    float scale=dm1_creature_pose_horizontal_scale(m,p->width,p->height,10);
    float fx=cosf(camera->yawRadians),fz=sinf(camera->yawRadians);
    float focal=width/(2.0f*tanf(camera->fieldOfViewRadians*0.5f));
    float low=1.0e30f;
    const Dm1ContactBounds empty={1.0e30f,-1.0e30f,1.0e30f,-1.0e30f};
    Dm1ContactBounds feet[2]={empty,empty};
    for(unsigned i=0;i<m->vertexCount;i++)low=fminf(low,m->vertices[i].y);
    for(unsigned i=0;i<m->vertexCount;i++){
        const DM1ModernCreatureVertex *v=m->vertices+i;
        if(v->y>low+0.18f)continue;
        float pos[3],normal[3];
        dm1_creature_transform(p,v,scale,pos,normal);
        float dx=pos[0]-camera->x,dz=pos[2]-camera->z,d=dx*fx+dz*fz;
        if(!(d>0.05f))return 0;
        float x=width*0.5f+(dz*fx-dx*fz)*focal/d+camera->jitterX;
        float y=height*0.5f-pos[1]*focal/d+camera->jitterY;
        if(!isfinite(x)||!isfinite(y))return 0;
        dm1_contact_include(&feet[v->x>=0.0f],x,y);
    }
    for(int i=0;i<2;i++){
        /* Bounds are now in raster X,Y. Center on the bottom edge,
         * with foreshortening along the viewing direction. */
        const Dm1ContactBounds *b=feet+i;
        float *c=contacts+i*4;
        c[0]=(b->minX+b->maxX)*0.5f;c[1]=b->maxZ;
        c[2]=(b->maxX-b->minX)*0.70f;c[3]=(b->maxZ-b->minZ)*0.40f;
        if(!(c[2]>0 && c[3]>0 && c[2]<=5*pixels && c[3]<=3*pixels &&
             c[0]-c[2]>=pixels && c[0]+c[2]<width-pixels &&
             c[1]-c[3]>=height/2 && c[1]+c[3]<height-pixels))return 0;
        for(int y=(int)((c[1]-c[3])/pixels);y<=(int)((c[1]+c[3])/pixels);y++)
            for(int x=(int)((c[0]-c[2])/pixels);x<=(int)((c[0]+c[2])/pixels);x++){
                int k=y*224+x;
                if(s->sourceSurfaceOwner[k]!=2u || mask->rgba8[k*4+3]!=255u)return 0;
            }
    }
    /* The two front/back stances have separated soles. */
    return fabsf(contacts[0]-contacts[4])>contacts[2]+contacts[6];
}

static inline int dm1_contact_ground_footprint(const Dm1ModernPrimitive *p,
    const Dm1ModernCamera *camera,float ground[4])
{
    return dm1_contact_ground_footprints(p,camera,ground,NULL);
}
#endif
