#ifndef DM1_MODERN_CABAN_H
#define DM1_MODERN_CABAN_H

#include <math.h>
#include <stdint.h>

#define DM1_CABAN_SIDE 128
/* Logical bytes contain normal X/Y, centered pigment and linear roughness. */
static const uint32_t dm1_caban_tile[DM1_CABAN_SIDE*DM1_CABAN_SIDE]={
#include "dm1_modern_caban_tile.inc"
};

static inline uint32_t dm1_caban_pixel(int x,int y){
    return dm1_caban_tile[((unsigned)y&127u)*128u+((unsigned)x&127u)];
}

/* Match the bilinear sampling of the packed GPU atlas. */
static inline void dm1_caban_sample(float u,float v,float *pigment,float *rough,
                                     float *dx,float *dy){
    float px=u*1024.0f-0.5f,py=v*512.0f-0.5f;
    int x=(int)floorf(px),y=(int)floorf(py);
    float fx=px-x,fy=py-y,value[4];
    uint32_t p[4]={dm1_caban_pixel(x,y),dm1_caban_pixel(x+1,y),
                   dm1_caban_pixel(x,y+1),dm1_caban_pixel(x+1,y+1)};
    for(int c=0;c<4;c++){
        float a=((p[0]>>(8*c))&255u)/255.0f,b=((p[1]>>(8*c))&255u)/255.0f;
        float d=((p[2]>>(8*c))&255u)/255.0f,e=((p[3]>>(8*c))&255u)/255.0f;
        float lo=a+(b-a)*fx,hi=d+(e-d)*fx;
        value[c]=lo+(hi-lo)*fy;
    }
    *pigment=value[2];*rough=value[3];
    *dx=1.0f-2.0f*value[0];*dy=1.0f-2.0f*value[1];
}

/* Shallow compression folds follow the outer elbows in the resting garment. */
static inline float dm1_wool_elbow_folds(float u,float v,float *dx,float *dy){
    *dx=*dy=0.0f;
    if(v<1.15f||v>1.80f)return 0.0f;
    float a=6.28318530718f*u,side=sinf(a);
    side*=side;side*=side;side=side*side*side;
    if(side<0.001f)return 0.0f;
    float s=(v-(1.38f+0.07f*cosf(3.0f*a+0.6f)+0.05f*sinf(a)))/0.045f;
    float t=(v-(1.56f+0.05f*sinf(2.0f*a-0.8f)))/0.032f;
    float h=expf(-s*s),j=expf(-t*t);
    float slope=side*(-0.12f*2.0f*s*h-0.075f*2.0f*t*j);
    *dx=0.25f*slope*sinf(3.0f*a+0.6f);
    *dy=slope;
    return side*(h+0.6f*j);
}
#endif
