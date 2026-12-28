#ifndef DM1_MODERN_DOF_H
#define DM1_MODERN_DOF_H

#include "dm1_modern_scene.h"
#include "dm1_modern_focus.h"
#include <math.h>

/* Test the center sight line against the same solid cells and door-side
 * convention used by the scene ray marcher. Focus is a presentation hint. */
static inline int dm1_modern_dof_visible(const Dm1ModernScene *s,
    float x,float z,float dx,float dz)
{
    float targetX=x+dx,targetZ=z+dz;
    if(!s||!isfinite(x)||!isfinite(z)||!isfinite(targetX)||!isfinite(targetZ)||
       x<0.0f||z<0.0f||targetX<0.0f||targetZ<0.0f||
       x>=DM1_MODERN_GRID_SIZE||z>=DM1_MODERN_GRID_SIZE||
       targetX>=DM1_MODERN_GRID_SIZE||targetZ>=DM1_MODERN_GRID_SIZE)return 0;
    int cx=(int)floorf(x),cz=(int)floorf(z);
    int tx=(int)floorf(targetX),tz=(int)floorf(targetZ);
    int sx=dx<0.0f?-1:1,sz=dz<0.0f?-1:1;
    float deltaX=fabsf(dx)>0.00001f?fabsf(1.0f/dx):1.0e30f;
    float deltaZ=fabsf(dz)>0.00001f?fabsf(1.0f/dz):1.0e30f;
    float edgeX=(sx>0?cx+1.0f-x:x-cx)*deltaX;
    float edgeZ=(sz>0?cz+1.0f-z:z-cz)*deltaZ;
    int westEast=fabsf(dx)>=fabsf(dz);
    if(cx<0||cz<0||tx<0||tz<0||cx>=DM1_MODERN_GRID_SIZE||
       cz>=DM1_MODERN_GRID_SIZE||tx>=DM1_MODERN_GRID_SIZE||tz>=DM1_MODERN_GRID_SIZE)return 0;
    for(int k=0;k<2*DM1_MODERN_GRID_SIZE+2;k++){
        if(cx==tx&&cz==tz)return 1;
        /* A ray ending on a cell boundary must not step beyond its
         * destination on an axis that has already reached it. */
        if(cx!=tx&&(cz==tz||edgeX<edgeZ)){cx+=sx;edgeX+=deltaX;}
        else {cz+=sz;edgeZ+=deltaZ;}
        if(cx<0||cz<0||cx>=DM1_MODERN_GRID_SIZE||cz>=DM1_MODERN_GRID_SIZE)return 0;
        if(s->solid[cz][cx]&&!dm1_modern_source_door_side(s,cx,cz,westEast))return 0;
    }
    return 0;
}

/* Select the same visible target for eye and source-center focus. */
static inline const Dm1ModernPrimitive *dm1_modern_dof_target(
    const Dm1ModernScene *scene,const Dm1ModernCamera *camera,float *depthOut)
{
    float best=1.0e30f;
    const Dm1ModernPrimitive *target=NULL;
    if(depthOut)*depthOut=0.0f;
    if(!scene||!camera||scene->primitiveCount<0||
       scene->primitiveCount>DM1_MODERN_PRIMITIVE_CAPACITY||
       !isfinite(camera->yawRadians)||!isfinite(camera->fieldOfViewRadians)||
       camera->fieldOfViewRadians<=0.1f||camera->fieldOfViewRadians>=3.0f)return NULL;
    float fx=cosf(camera->yawRadians),fz=sinf(camera->yawRadians);
    float plane=tanf(camera->fieldOfViewRadians*0.5f);
    for(int i=0;i<scene->primitiveCount;i++){
        const Dm1ModernPrimitive *p=&scene->primitives[i];
        if(p->kind!=DM1_MODERN_CREATURE)continue;
        float dx=p->x-camera->x,dz=p->z-camera->z;
        float depth=dx*fx+dz*fz,side=dz*fx-dx*fz;
        if(!isfinite(depth)||!isfinite(side)||depth<0.25f||fabsf(side)>depth*plane||
           !dm1_modern_dof_visible(scene,camera->x,camera->z,dx,dz))continue;
        float score=fabsf(side)/depth+0.015f*depth;
        if(score<best){best=score;target=p;if(depthOut)*depthOut=depth;}
    }
    return target;
}

/* Depth is camera-forward distance, matching both postprocessors. */
static inline float dm1_modern_dof_focus(const Dm1ModernScene *scene,
                                         const Dm1ModernCamera *camera)
{
    float focus=0.0f;
    int verifiedEye=0;
    if(dm1_modern_creature_focus(scene,camera,&focus,&verifiedEye)&&verifiedEye)
        return focus;
    const Dm1ModernPrimitive *p=dm1_modern_dof_target(scene,camera,&focus);
    if(p){
        /* Keep the floor at the visible feet in focus for source cutouts. */
        float bottom=p->y-0.5f*p->height;
        if(p->sourceCreatureMesh&&p->sprite.rgba8&&isfinite(bottom)&&bottom<0.0f)
            focus=fmaxf(focus,fminf(2.0f*focus,0.5f*focus/-bottom));
    }
    return focus;
}

static inline void dm1_modern_dof_configure(Dm1ModernPostFx *fx,
    const Dm1ModernScene *scene,const Dm1ModernCamera *camera,const char *setting)
{
    if(!fx)return;
    fx->dofFocusDistance=dm1_modern_dof_focus(scene,camera);
    fx->dofAperture=(!setting||setting[0]!='0')&&fx->dofFocusDistance>0.0f?3.0f:0.0f;
}

typedef struct Dm1ModernFocusHistory {
    float distance;
    uint64_t milliseconds;
} Dm1ModernFocusHistory;

/* Rack focus over time. Cuts and newly visible targets start in focus. */
static inline void dm1_modern_dof_smooth_focus(Dm1ModernPostFx *fx,
    Dm1ModernFocusHistory *history,uint64_t now,int cut)
{
    if(!fx||!history)return;
    float target=fx->dofFocusDistance;
    if(!(fx->dofAperture>0.0f&&target>0.0f)){
        *history=(Dm1ModernFocusHistory){0};
        return;
    }
    if(cut||history->distance<=0.0f||now<history->milliseconds||
       now-history->milliseconds>500u)history->distance=target;
    else {
        float dt=(float)(now-history->milliseconds)*0.001f;
        history->distance+=(target-history->distance)*(1.0f-expf(-8.0f*dt));
    }
    history->milliseconds=now;
    fx->dofFocusDistance=history->distance;
}

/* Far-field circle of confusion. Keep foreground interactions sharp and
 * bound the sample footprint on large render targets. */
static inline float dm1_modern_dof_radius(float depth,float focus,float aperture,
                                          int width)
{
    if(!isfinite(depth)||!isfinite(focus)||!isfinite(aperture)||
       depth<=0.0f||focus<=0.0f||aperture<=0.0f||width<=0)return 0.0f;
    return fminf(12.0f,aperture*((float)width/448.0f)*
                      fmaxf(0.0f,1.0f-focus/depth));
}
#endif
