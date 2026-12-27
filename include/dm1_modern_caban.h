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
#endif
