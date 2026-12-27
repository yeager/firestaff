#ifndef DM1_MODERN_ENVIRONMENT_SAMPLE_H
#define DM1_MODERN_ENVIRONMENT_SAMPLE_H

#include "dm1_modern_scene.h"
#include "dm1_modern_longitude.h"
#include <math.h>
#include <stddef.h>

/* Reconstruct linear HDR radiance at texel centers. Longitude wraps at the
 * equirectangular seam and latitude clamps at the poles. */
static inline void dm1_modern_environment_sample(
 const Dm1ModernEnvironment *environment,const float fallback[3],
 const float direction[3],float out[3]){
 float u,v,x,y,tx,ty;
 int x0,x1,y0,y1,c;
 if(!environment||!environment->linearRgb||environment->width<1||
    environment->height<1||environment->strideFloats<environment->width*3){
  for(c=0;c<3;c++)out[c]=fallback[c];
  return;
 }
 u=dm1_modern_longitude(direction[0],direction[2]);
 v=acosf(fmaxf(-1.0f,fminf(1.0f,direction[1])))/3.14159265f;
 x=u*environment->width-0.5f;
 y=v*environment->height-0.5f;
 x0=(int)floorf(x);y0=(int)floorf(y);
 tx=x-x0;ty=y-y0;
 x1=(x0+1)%environment->width;
 x0=(x0+environment->width)%environment->width;
 y1=y0+1;
 if(y0<0)y0=0;
 if(y0>=environment->height)y0=environment->height-1;
 if(y1<0)y1=0;
 if(y1>=environment->height)y1=environment->height-1;
 for(c=0;c<3;c++){
  const float *rgb=environment->linearRgb;
  int stride=environment->strideFloats;
  float a=fmaxf(0.0f,rgb[(size_t)y0*stride+x0*3+c]);
  float b=fmaxf(0.0f,rgb[(size_t)y0*stride+x1*3+c]);
  float d=fmaxf(0.0f,rgb[(size_t)y1*stride+x0*3+c]);
  float e=fmaxf(0.0f,rgb[(size_t)y1*stride+x1*3+c]);
  out[c]=(a+(b-a)*tx)*(1.0f-ty)+(d+(e-d)*tx)*ty;
 }
}

#endif
