#ifndef DM1_MODERN_DOF_H
#define DM1_MODERN_DOF_H

#include "dm1_modern_scene.h"
#include "dm1_modern_focus.h"
#include <math.h>

/* Focus on the most central visible creature. Depth is camera-forward
 * distance, matching the depth buffer used by both postprocessors. */
static inline float dm1_modern_dof_focus(const Dm1ModernScene *scene,
                                         const Dm1ModernCamera *camera)
{
    float best=1.0e30f,focus=0.0f;
    if(!scene||!camera)return focus;
    int verifiedEye=0;
    if(dm1_modern_creature_focus(scene,camera,&focus,&verifiedEye)&&verifiedEye)
        return focus;
    focus=0.0f;
    float fx=cosf(camera->yawRadians),fz=sinf(camera->yawRadians);
    for(int i=0;i<scene->primitiveCount&&i<DM1_MODERN_PRIMITIVE_CAPACITY;i++){
        const Dm1ModernPrimitive *p=&scene->primitives[i];
        if(p->kind!=DM1_MODERN_CREATURE)continue;
        float dx=p->x-camera->x,dz=p->z-camera->z;
        float depth=dx*fx+dz*fz,side=dz*fx-dx*fz;
        if(!isfinite(depth)||!isfinite(side)||depth<0.25f)continue;
        float score=fabsf(side)/depth+0.015f*depth;
        if(score<best){best=score;focus=depth;}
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
