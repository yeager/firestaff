#ifndef DM1_MODERN_ATMOSPHERE_H
#define DM1_MODERN_ATMOSPHERE_H

#include "dm1_modern_scene.h"
#include "dm1_modern_longitude.h"
#include "dm1_modern_sunlight.h"
#include <math.h>

/* Integrate density along the actual camera-to-hit segment. The eye is
 * half a cell above the floor. The nearly horizontal limit avoids
 * cancellation when both ends have almost the same density. */
static inline float dm1_modern_air_opacity(const Dm1ModernAtmosphere *air,
    float distance,float rise,unsigned material)
{
    float density=fminf(air->density,0.25f);
    float k=fminf(fmaxf(air->heightFalloff,0.0f),4.0f);
    float dh=k*fminf(fmaxf(rise,-0.5f),1.0f);
    float mean=expf(-0.5f*k)*(fabsf(dh)<0.001f?1.0f-0.5f*dh:(1.0f-expf(-dh))/dh);
    float cap=fminf(air->maxOpacity,material>=2?0.15f:0.35f);
    return fminf(1.0f-expf(-distance*density*mean),cap);
}

/* Isotropic single scattering by the physical F0337 emitter. Clip
 * integration to both the first surface and the light sphere. Each
 * midpoint queries the existing radial depth map independently, so a
 * wall can shadow part of the air even if the visible surface is lit.
 * Scattering is bounded by the same extinction as the background. */
static inline float dm1_modern_air_light(const Dm1ModernScene *s,
    const float *shadow,const float eye[3],const float ray[3],float distance)
{
    float radius=s->pointLightRadius;
    if(!shadow || !s->pointLightPhysical || !(s->pointLightIntensity>0.0f) ||
       !(radius>0.0f) || !(distance>0.0001f))return 0.0f;
    float offset[3],along=0.0f,disc=radius*radius;
    for(int c=0;c<3;c++){
        offset[c]=eye[c]-s->pointLightPosition[c];
        along-=offset[c]*ray[c]/distance;
        disc-=offset[c]*offset[c];
    }
    disc+=along*along;
    if(disc<=0.0f)return 0.0f;
    float halfSpan=sqrtf(disc);
    float start=fmaxf(0.0f,along-halfSpan);
    float end=fminf(distance,along+halfSpan);
    if(start>=end)return 0.0f;
    float step=(end-start)/(distance*4.0f),sum=0.0f;
    for(int i=0;i<4;i++){
        float t=start/distance+(i+0.5f)*step;
        float x=offset[0]+t*ray[0],y=offset[1]+t*ray[1],z=offset[2]+t*ray[2];
        float azimuth=dm1_modern_longitude(x,z);
        int bin=(int)((azimuth-floorf(azimuth))*DM1_MODERN_POINT_SHADOW_BINS);
        float blocker=shadow[bin<DM1_MODERN_POINT_SHADOW_BINS?bin:0];
        float radial2=x*x+z*z;
        if(radial2>blocker*blocker)continue;
        float r2=radial2+y*y,ratio2=r2/(radius*radius);
        float window=fmaxf(0.0f,1.0f-ratio2*ratio2);
        sum+=window*window/fmaxf(0.0625f,r2);
    }
    return fminf(1.0f,sum*step*s->pointLightIntensity/12.5663706f);
}

static inline void dm1_modern_air_shade(const Dm1ModernScene *s,const Dm1ModernCamera *camera,
    const float position[3],unsigned material,const float *shadow,float color[3])
{
    const Dm1ModernAtmosphere *air=&s->atmosphere;
    if(!(air->density>0.0f) || !(air->maxOpacity>0.0f))return;
    float eye[3]={camera->x,0.0f,camera->z};
    float ray[3]={position[0]-eye[0],position[1],position[2]-eye[2]};
    float distance=sqrtf(ray[0]*ray[0]+ray[1]*ray[1]+ray[2]*ray[2]);
    float opacity=dm1_modern_air_opacity(air,distance,ray[1],material);
    float point=dm1_modern_air_light(s,shadow,eye,ray,distance);
    float sun=dm1_modern_sun_scatter(s,eye,ray);
    for(int c=0;c<3;c++){
        float incoming=fmaxf(0.0f,air->color[c])*s->srgbToLinear[s->sourceRoomWhite]+
            fmaxf(0.0f,s->pointLightColor[c])*point;
        if(sun>0.0f)incoming+=fmaxf(0.0f,s->lightColor[c])*sun;
        color[c]+=(incoming-color[c])*opacity;
    }
}

#endif
